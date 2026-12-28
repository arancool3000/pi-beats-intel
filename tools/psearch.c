/* psearch WORD PATH... : find a fixed word in all files below PATH. Prints the same lines as
   LC_ALL=C.UTF-8 grep -rnIF WORD PATH, sorted by file name. All cores; many files in flight if they are still on the drive.
   Options: -l only file names; -t N workers (4); -T N workers when files are not in memory (32).   gcc -O3 -pthread psearch.c -o psearch */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/syscall.h>
#include <arm_neon.h>
#define CH 98304
#define BATCH 32
struct job { struct job*next; char*dir; int n; char*name[BATCH]; };  /* n==0: read the folder itself */
struct res { char*path; char*text; size_t len; };
static struct job*head; static pthread_mutex_t qm=PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t qc=PTHREAD_COND_INITIALIZER; static long pending; static int idle; static _Atomic int cold,nthr,bad; static int T1=4,T2=32,only; static pthread_t th[64];
static struct res*R; static size_t nR,cR; static pthread_mutex_t rm=PTHREAD_MUTEX_INITIALIZER;
static const char*W; static size_t M,I1,I2; static uint8_t B1,B2;
static void*xm(size_t n){ void*p=malloc(n); if(!p){fputs("psearch: out of memory\n",stderr);exit(2);} return p; }
static void push(struct job*j){ pthread_mutex_lock(&qm); j->next=head; head=j; pending++; if(idle)pthread_cond_signal(&qc); pthread_mutex_unlock(&qm); }
static void err(const char*p){ fprintf(stderr,"psearch: %s: %s\n",p,strerror(errno)); bad=1; }
static int rank(uint8_t c){ static const char*f=" etaoinsrlhdcumpfg\n_.,()-ybwv'\"=:/0123456789<>kSTAECIRNDOLPMFxUBGHVWjqz;*[]{}#"; const char*p=c?strchr(f,c):0; return p?100-(int)(p-f):(c>=128?20:1); }
/* first place of the word in h[0..n) or 0: look for its two rarest letters 64 places at a time, then check the whole word */
static const char*find(const char*h,size_t n){ if(n<M)return 0; size_t last=n-M,i=0; const uint8x16_t a=vdupq_n_u8(B1),b=vdupq_n_u8(B2); const uint8_t*p=(const uint8_t*)h+I1,*q=(const uint8_t*)h+I2;
  for(;i+63<=last;i+=64){ uint8x16_t m0=vandq_u8(vceqq_u8(vld1q_u8(p+i),a),vceqq_u8(vld1q_u8(q+i),b)),m1=vandq_u8(vceqq_u8(vld1q_u8(p+i+16),a),vceqq_u8(vld1q_u8(q+i+16),b)),m2=vandq_u8(vceqq_u8(vld1q_u8(p+i+32),a),vceqq_u8(vld1q_u8(q+i+32),b)),m3=vandq_u8(vceqq_u8(vld1q_u8(p+i+48),a),vceqq_u8(vld1q_u8(q+i+48),b));
    uint8x16_t o=vorrq_u8(vorrq_u8(m0,m1),vorrq_u8(m2,m3)); if(vgetq_lane_u64(vreinterpretq_u64_u8(vpmaxq_u8(o,o)),0)){ uint8x16_t mm[4]={m0,m1,m2,m3}; for(int k=0;k<4;k++){ uint64_t z=vget_lane_u64(vreinterpret_u64_u8(vshrn_n_u16(vreinterpretq_u16_u8(mm[k]),4)),0); while(z){ int t=__builtin_ctzll(z)>>2; const char*c=h+i+k*16+t; if(!memcmp(c,W,M))return c; z&=~(0xFull<<(t*4)); } } } }
  for(;i<=last;i++)if(p[i]==B1&&q[i]==B2&&!memcmp(h+i,W,M))return h+i;
  return 0; }
static size_t lines(const char*p,size_t n){ size_t c=0,i=0; const uint8x16_t nl=vdupq_n_u8('\n'); while(i+16<=n){ size_t e=i+255*16; if(e>n-15)e=n-15; uint8x16_t s=vdupq_n_u8(0); for(;i<e;i+=16)s=vsubq_u8(s,vceqq_u8(vld1q_u8((const uint8_t*)p+i),nl)); c+=vaddlvq_u8(s); } for(;i<n;i++)c+=p[i]=='\n'; return c; }
static int utf8(const uint8_t*s,size_t n){ for(size_t i=0;i<n;){ uint8_t c=s[i]; if(c<0x80){i++;continue;} int k=c>=0xF0?3:c>=0xE0?2:1; if(c<0xC2||c>0xF4||i+k>=n)return 0; uint8_t d=s[i+1]; if((c==0xE0&&d<0xA0)||(c==0xED&&d>0x9F)||(c==0xF0&&d<0x90)||(c==0xF4&&d>0x8F))return 0; for(int j=1;j<=k;j++)if((s[i+j]&0xC0)!=0x80)return 0; i+=k+1; } return 1; }
struct out { char*p; size_t n,cap; };
static void put(struct out*o,const char*s,size_t n){ if(o->n+n>o->cap){ o->cap=(o->n+n)*2+256; o->p=realloc(o->p,o->cap); if(!o->p)exit(2); } memcpy(o->p+o->n,s,n); o->n+=n; }
static void *worker(void*);
static void gocold(void){ if(!atomic_exchange(&cold,1)) while(nthr<T2){ int i=nthr++; if(pthread_create(&th[i],0,worker,0)){ nthr--; break; } } }
static void file(int dfd,const char*dir,const char*name,char**bufp,size_t*capp){
  int fd=openat(dfd,name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC|O_NOATIME); if(fd<0&&errno==EPERM)fd=openat(dfd,name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC); if(fd<0){ if(errno!=ELOOP)err(name); return; }
  char*b=*bufp; size_t have=0; uint64_t line=1; struct out o={0}; char*path=0; size_t pl=0; int first=1; off_t pos=0;
  for(;;){ if(have+CH>*capp){ *capp=*capp*2+CH; b=realloc(b,*capp); if(!b)exit(2); *bufp=b; }
    ssize_t k=-1; if(!cold){ struct iovec v={b+have,CH}; k=preadv2(fd,&v,1,pos,RWF_NOWAIT); if(k<0&&errno==EAGAIN)gocold(); }
    if(k<=0){ if(cold&&first)posix_fadvise(fd,0,1<<20,POSIX_FADV_WILLNEED); k=pread(fd,b+have,CH,pos); } if(k<0){ if(errno==EINTR)continue; if(errno!=EISDIR)err(name); break; }
    pos+=k; if(k&&memchr(b+have,0,k))break; first=0; size_t n=have+k,use; int eof=!k; if(eof)use=n; else { char*e=memrchr(b+have,'\n',k); if(!e){have=n;continue;} use=e+1-b; }
    const char*p=b,*end=b+use,*cnt=b,*m; while(p<end&&(m=find(p,end-p))){ const char*ls=memrchr(b,'\n',m-b); ls=ls?ls+1:b; const char*le=memchr(m,'\n',end-m); size_t ll=(le?le:end)-ls; line+=lines(cnt,ls-cnt); cnt=ls;
      if(utf8((const uint8_t*)ls,ll)){ if(!path){ size_t x=strlen(dir),y=strlen(name); path=xm(x+y+2); if(x){memcpy(path,dir,x);path[x++]='/';} memcpy(path+x,name,y+1); pl=x+y; }
        if(only)break; char num[24]; int d=snprintf(num,sizeof num,":%llu:",(unsigned long long)line); put(&o,path,pl); put(&o,num,d); put(&o,ls,ll); put(&o,"\n",1); }
      p=le?le+1:end; }
    if(only&&path){ put(&o,path,pl); put(&o,"\n",1); break; }
    if(eof)break; line+=lines(cnt,end-cnt); have=n-use; memmove(b,b+use,have); }
  close(fd); if(path&&o.n){ pthread_mutex_lock(&rm); if(nR==cR){ cR=cR?cR*2:1024; R=realloc(R,cR*sizeof*R); if(!R)exit(2);} R[nR++]=(struct res){path,o.p,o.n}; pthread_mutex_unlock(&rm); } else { free(path); free(o.p); } }
static void folder(struct job*j){ int f=open(j->dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC); if(f<0){err(j->dir);return;} char gb[1<<16]; long k; struct job*b=0; size_t dl=strlen(j->dir);
  while((k=syscall(SYS_getdents64,f,gb,sizeof gb))>0) for(long p=0;p<k;){ struct dirent64*e=(void*)(gb+p); p+=e->d_reclen; char*n=e->d_name; if(n[0]=='.'&&(!n[1]||(n[1]=='.'&&!n[2])))continue; int t=e->d_type; if(t==DT_UNKNOWN){ struct stat z; if(fstatat(f,n,&z,AT_SYMLINK_NOFOLLOW)<0)continue; t=S_ISREG(z.st_mode)?DT_REG:S_ISDIR(z.st_mode)?DT_DIR:DT_LNK; }
      if(t==DT_DIR){ struct job*d=xm(sizeof*d); size_t nl=strlen(n); d->n=0; d->dir=xm(dl+nl+2); memcpy(d->dir,j->dir,dl); d->dir[dl]='/'; memcpy(d->dir+dl+1,n,nl+1); push(d); }
      else if(t==DT_REG){ if(!b){ b=xm(sizeof*b); b->dir=j->dir; b->n=0; } b->name[b->n++]=strdup(n); if(b->n==BATCH){push(b);b=0;} } }
  if(b)push(b); close(f); }
static void *worker(void*a){ (void)a; unshare(CLONE_FILES); size_t cap=2*CH; char*buf=xm(cap);
  for(;;){ pthread_mutex_lock(&qm); while(!head&&pending){ idle++; pthread_cond_wait(&qc,&qm); idle--; } struct job*j=head; if(!j){ pthread_cond_broadcast(&qc); pthread_mutex_unlock(&qm); return 0; } head=j->next; pthread_mutex_unlock(&qm);
    if(!j->n)folder(j); else { int d=open(j->dir,O_PATH|O_DIRECTORY|O_CLOEXEC); if(d<0)err(j->dir); else { for(int i=0;i<j->n;i++){ file(d,j->dir,j->name[i],&buf,&cap); free(j->name[i]); } close(d); } } free(j);
    pthread_mutex_lock(&qm); if(!--pending)pthread_cond_broadcast(&qc); pthread_mutex_unlock(&qm); } }
static int cmp(const void*x,const void*y){ return strcmp(((struct res*)x)->path,((struct res*)y)->path); }
int main(int c,char**a){ int o; while((o=getopt(c,a,"lt:T:"))!=-1)switch(o){case'l':only=1;break;case't':T1=atoi(optarg);break;case'T':T2=atoi(optarg);break;default:return 2;}
  if(c-optind<2||T1<1||T2<T1||T2>64){fputs("use: psearch [-l] WORD PATH...\n",stderr);return 2;} W=a[optind++]; M=strlen(W); if(!M||strchr(W,'\n')){fputs("psearch: give one word or phrase\n",stderr);return 2;}
  int r1=999,r2=999; for(size_t i=0;i<M;i++){ int r=rank(W[i]); if(r<r1){r2=r1;I2=I1;r1=r;I1=i;} else if(r<r2){r2=r;I2=i;} } if(M==1)I2=I1; B1=W[I1]; B2=W[I2];
  size_t cap=2*CH; char*buf=xm(cap);
  for(;optind<c;optind++){ char*p=a[optind]; struct stat s; if(stat(p,&s)<0){err(p);continue;} if(S_ISDIR(s.st_mode)){ size_t n=strlen(p); while(n>1&&p[n-1]=='/')p[--n]=0; struct job*j=xm(sizeof*j); j->n=0; j->dir=p; push(j); } else { cold=1; file(AT_FDCWD,"",p,&buf,&cap); cold=0; } }
  nthr=T1; for(int i=0;i<T1;i++)pthread_create(&th[i],0,worker,0); for(int i=0;i<nthr;i++)pthread_join(th[i],0);
  qsort(R,nR,sizeof*R,cmp); for(size_t i=0;i<nR;i++)fwrite(R[i].text,1,R[i].len,stdout); if(fflush(stdout))return 2; _exit(bad?2:nR?0:1); }
