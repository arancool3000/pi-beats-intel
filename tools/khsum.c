/* khsum: SHA-256 of files, same output as sha256sum. One core per file; when there are more files than cores,
   each core hashes two files at once. "khsum FILE..." prints sums, "khsum -c LIST" checks them. -j N = cores. */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
void kh256_x1(uint32_t*st,const uint8_t*p,size_t blocks);
void kh256_x2(uint32_t*sa,const uint8_t*pa,size_t blocks,uint32_t*sb,const uint8_t*pb);
#define SMALL (256*1024)          /* smaller files are read, larger ones are mapped */
#define WIN (2u<<20)              /* mapped files are done 2 MB at a time */
#define AHEAD (8u<<20)            /* and the drive is asked for the next 8 MB */
typedef struct{const char*name;off_t size;int err;char hex[65];}job;
static job*J;static int nj;static int*order;static atomic_int nextj,started;static int nthr=4;static atomic_int cold;
static const uint32_t IV[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
typedef struct{int j,fd,stream,eof;off_t size,off;uint64_t total;uint8_t*map;const uint8_t*p;size_t blocks;int last;
  uint32_t st[8]__attribute__((aligned(16)));uint8_t tail[128];uint8_t*buf;}lane;
static void bus(int s){(void)s;static const char m[]="khsum: a file became shorter or could not be read while it was being checked\n";if(write(2,m,sizeof m-1)){}_exit(1);}
static void pad(uint8_t*at,size_t rem,uint64_t total,size_t*blocks){size_t n=rem+9<=64?64:128;at[rem]=0x80;memset(at+rem+1,0,n-rem-9);uint64_t b=__builtin_bswap64(total*8);memcpy(at+n-8,&b,8);*blocks=n/64;}
static void hexout(job*j,const uint32_t*st){for(int i=0;i<8;i++)sprintf(j->hex+8*i,"%08x",st[i]);}
static void finish(lane*l,int err){job*j=&J[l->j];if(err)j->err=err;else hexout(j,l->st);
  if(l->map)munmap(l->map,l->size);if(l->fd>0)close(l->fd);l->map=0;l->fd=-1;l->j=-1;}
static ssize_t rd(int fd,uint8_t*b,size_t n,off_t off,int stream){size_t g=0;while(g<n){ssize_t r;
  if(stream)r=read(fd,b+g,n-g);else{struct iovec v={b+g,n-g};r=-1;if(!atomic_load_explicit(&cold,memory_order_relaxed)){r=preadv2(fd,&v,1,off+g,RWF_NOWAIT);if(r<0){if(errno==EAGAIN)atomic_store(&cold,1);}}
    if(r<=0)r=pread(fd,b+g,n-g,off+g);}
  if(r<0){if(errno==EINTR)continue;return -1;}if(!r)break;g+=r;}return g;}
/* ask the drive for a part that is not in memory yet; the kernel cuts every request to a small maximum, so ask in 128 KB steps */
static void ahead(lane*l,off_t a,off_t b){if(b>l->size)b=l->size;for(;a<b;a+=WIN){char c;struct iovec v={&c,1};if(preadv2(l->fd,&v,1,a,RWF_NOWAIT)==1)continue;
  for(off_t o=a;o<a+(off_t)WIN&&o<b;o+=131072)posix_fadvise(l->fd,o,131072,POSIX_FADV_WILLNEED);}}
/* make the next run of blocks ready; 0 = this file is finished */
static int more(lane*l){
  while(l->j>=0&&!l->blocks){
    if(l->last){finish(l,0);return 0;}
    if(l->map){ size_t left=l->size-l->off;
      if(left>=64){size_t w=left<WIN?left:WIN;ahead(l,l->off+AHEAD,l->off+AHEAD+WIN);
        madvise(l->map+l->off,(w+4095)&~4095ul,MADV_POPULATE_READ);
        l->p=l->map+l->off;l->blocks=w/64;l->off+=l->blocks*64;}
      else{memcpy(l->tail,l->map+l->off,left);pad(l->tail,left,l->size,&l->blocks);l->p=l->tail;l->last=1;}}
    else{ ssize_t g=rd(l->fd,l->buf,SMALL,l->off,l->stream);if(g<0){finish(l,errno);return 0;}
      l->off+=g;l->total+=g;l->p=l->buf;l->blocks=g/64;
      if(g<SMALL){size_t b;pad(l->buf+(g&~63l),g&63,l->total,&b);l->blocks+=b;l->last=1;}}}
  return l->j>=0;}
static int take(lane*l){int k;while((k=atomic_fetch_add(&nextj,1))<nj){int j=order[k];job*q=&J[j];memcpy(l->st,IV,32);l->j=j;l->off=0;l->total=0;l->map=0;l->blocks=0;l->last=0;l->stream=0;
    if(!strcmp(q->name,"-")){l->fd=0;l->stream=1;}else{l->fd=open(q->name,O_RDONLY|O_CLOEXEC);struct stat s;
      if(l->fd<0||fstat(l->fd,&s)<0){finish(l,errno);continue;}
      if(S_ISDIR(s.st_mode)){finish(l,EISDIR);continue;}
      l->size=s.st_size;l->stream=!S_ISREG(s.st_mode);
      if(!l->stream&&l->size>SMALL){l->map=mmap(0,l->size,PROT_READ,MAP_SHARED,l->fd,0);if(l->map==MAP_FAILED)l->map=0;else ahead(l,0,AHEAD);}}
    if(more(l))return 1;}
  return 0;}
static void*work(void*a){(void)a;lane L[2];uint8_t*m=mmap(0,2*(SMALL+4096),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);if(m==MAP_FAILED){perror("khsum");exit(1);}
  for(int i=0;i<2;i++){L[i].buf=m+i*(SMALL+4096);L[i].j=-1;L[i].map=0;}
  int one=take(&L[0]);atomic_fetch_add(&started,1);int two=0;
  for(;;){
    if(!one)one=take(&L[0]);
    if(!two&&atomic_load(&started)>=nthr)two=take(&L[1]);
    if(!one&&!two)break;
    if(one&&two){size_t n=L[0].blocks<L[1].blocks?L[0].blocks:L[1].blocks;kh256_x2(L[0].st,L[0].p,n,L[1].st,L[1].p);
      for(int i=0;i<2;i++){L[i].p+=n*64;L[i].blocks-=n;}if(!L[0].blocks)one=more(&L[0]);if(!L[1].blocks)two=more(&L[1]);}
    else{lane*l=one?&L[0]:&L[1];size_t n=l->blocks;
      if(atomic_load(&nextj)<nj&&n>1024)n=1024;      /* come back soon: another file is waiting to be paired */
      kh256_x1(l->st,l->p,n);l->p+=n*64;l->blocks-=n;if(!l->blocks){int r=more(l);if(l==&L[0])one=r;else two=r;}}}
  munmap(m,2*(SMALL+4096));return 0;}
static int cmp(const void*a,const void*b){int x=*(const int*)a,y=*(const int*)b;off_t p=J[x].size,q=J[y].size;return p>q?-1:p<q?1:x-y;}
static void run(void){order=malloc((nj+1)*sizeof(int));for(int i=0;i<nj;i++)order[i]=i;
  if(nj>1&&nj<=4096){for(int i=0;i<nj;i++){struct stat s;J[i].size=stat(J[i].name,&s)?0:s.st_size;if(J[i].size<(1<<20))J[i].size=0;}qsort(order,nj,sizeof(int),cmp);}
  if(nthr>nj)nthr=nj;pthread_t t[64];int n=0;for(int i=1;i<nthr;i++)if(!pthread_create(&t[n],0,work,0))n++;else atomic_fetch_add(&started,1);
  /* files that must come from the drive: more readers, so the drive always has requests waiting */
  int extra=0;pthread_t e[32];if(nj>64){for(int i=0;i<200&&atomic_load(&nextj)<64&&!atomic_load(&cold);i++)usleep(50);}
  if(nj>64&&nthr>1&&atomic_load(&cold))for(int i=0;i<28;i++)if(!pthread_create(&e[extra],0,work,0))extra++;
  if(nthr)work(0);for(int i=0;i<n;i++)pthread_join(t[i],0);for(int i=0;i<extra;i++)pthread_join(e[i],0);}
static void pname(const char*s,int esc){if(!esc){fputs(s,stdout);return;}for(;*s;s++)if(*s=='\\')fputs("\\\\",stdout);else if(*s=='\n')fputs("\\n",stdout);else if(*s=='\r')fputs("\\r",stdout);else putchar(*s);}
static int hexok(const char*s){for(int i=0;i<64;i++)if(!strchr("0123456789abcdefABCDEF",s[i])||!s[i])return 0;return 1;}
int main(int c,char**v){int o,chk=0;while((o=getopt(c,v,"cbtj:h"))!=-1){if(o=='c')chk=1;else if(o=='j')nthr=atoi(optarg);else if(o=='b'||o=='t');else{fputs("khsum [-j CORES] FILE...    print SHA-256 sums, as sha256sum does\nkhsum -c LIST...           check files against a list\n",stderr);return o!='h';}}
  if(nthr<1)nthr=1;if(nthr>32)nthr=32;
  if(!(getauxval(AT_HWCAP)&HWCAP_SHA2)){fputs("khsum: this processor has no SHA-256 instructions\n",stderr);return 1;}
  signal(SIGBUS,bus);char*dash[]={"-"};char**f=v+optind;int nf=c-optind;if(!nf){f=dash;nf=1;}int bad=0;
  if(!chk){J=calloc(nf,sizeof(job));nj=nf;for(int i=0;i<nf;i++)J[i].name=f[i];run();fflush(stdout);
    for(int i=0;i<nj;i++){if(J[i].err){fflush(stdout);fprintf(stderr,"khsum: %s: %s\n",J[i].name,strerror(J[i].err));bad=1;continue;}
      int esc=strpbrk(J[i].name,"\\\n\r")!=0;if(esc)putchar('\\');fputs(J[i].hex,stdout);fputs("  ",stdout);pname(J[i].name,esc);putchar('\n');}
    if(fflush(stdout)||ferror(stdout)){perror("khsum");bad=1;}return bad;}
  char**want=0;int cap=0,junk=0,fail=0,unread=0;
  for(int i=0;i<nf;i++){FILE*q=strcmp(f[i],"-")?fopen(f[i],"r"):stdin;if(!q){fprintf(stderr,"khsum: %s: %s\n",f[i],strerror(errno));return 1;}
    char*l=0;size_t m=0;ssize_t n;while((n=getline(&l,&m,q))>0){if(l[n-1]=='\n')l[--n]=0;int esc=l[0]=='\\';char*p=l+esc;
      if(n-esc<67||!hexok(p)||p[64]!=' '||(p[65]!=' '&&p[65]!='*')){junk++;continue;}
      if(nj==cap){cap=cap?cap*2:256;J=realloc(J,cap*sizeof(job));want=realloc(want,cap*sizeof(char*));}
      memset(&J[nj],0,sizeof(job));want[nj]=strndup(p,64);for(char*h=want[nj];*h;h++)if(*h>='A'&&*h<='F')*h+=32;
      char*s=strdup(p+66);if(esc){char*w=s;for(char*r=s;*r;r++)if(*r=='\\'&&r[1]){r++;*w++=*r=='n'?'\n':*r=='r'?'\r':*r;}else*w++=*r;*w=0;}J[nj++].name=s;}
    free(l);if(q!=stdin)fclose(q);}
  if(!nj){fputs("khsum: no properly formatted checksum lines found\n",stderr);return 1;}
  run();for(int i=0;i<nj;i++){int esc=strpbrk(J[i].name,"\\\n\r")!=0;if(J[i].err){fflush(stdout);fprintf(stderr,"khsum: %s: %s\n",J[i].name,strerror(J[i].err));unread++;}
    int ok=!J[i].err&&!strcmp(J[i].hex,want[i]);if(!ok&&!J[i].err)fail++;if(esc)putchar('\\');pname(J[i].name,esc);puts(J[i].err?": FAILED open or read":ok?": OK":": FAILED");}
  if(fflush(stdout)||ferror(stdout)){perror("khsum");return 1;}
  if(junk)fprintf(stderr,"khsum: WARNING: %d line%s improperly formatted\n",junk,junk==1?" is":"s are");
  if(unread)fprintf(stderr,"khsum: WARNING: %d listed file%s could not be read\n",unread,unread==1?"":"s");
  if(fail)fprintf(stderr,"khsum: WARNING: %d computed checksum%s did NOT match\n",fail,fail==1?"":"s");
  return fail||unread;}
