/* fz: pack and unpack .zip and .gz on all cores, with the libdeflate library that Ubuntu already has.
   fz unzip  file.zip outdir      fz zip   [-1..-12] out.zip folder
   fz gunzip file.gz  outfile     fz gzip  [-1..-12] infile out.gz
   It never writes over a file that exists. What it cannot do (passwords, over 4 GB) it refuses, and changes nothing. */
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>
#include <time.h>
#include <unistd.h>
typedef struct libdeflate_compressor C; typedef struct libdeflate_decompressor D;
extern C *libdeflate_alloc_compressor(int);
extern size_t libdeflate_deflate_compress(C *, const void *, size_t, void *, size_t);
extern size_t libdeflate_deflate_compress_bound(C *, size_t);
extern D *libdeflate_alloc_decompressor(void);
extern int libdeflate_deflate_decompress(D *, const void *, size_t, void *, size_t, size_t *);
extern int libdeflate_gzip_decompress_ex(D *, const void *, size_t, void *, size_t, size_t *, size_t *);
extern uint32_t libdeflate_crc32(uint32_t, const void *, size_t);
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static u16 r2(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static u32 r4(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static u64 r8(const u8 *p) { u64 v; memcpy(&v, p, 8); return v; }
static u8 *w2(u8 *p, u32 v) { u16 x = v; memcpy(p, &x, 2); return p + 2; }
static u8 *w4(u8 *p, u32 v) { memcpy(p, &v, 4); return p + 4; }
static void die(const char *f, ...) { va_list a; va_start(a, f); fputs("fz: ", stderr); vfprintf(stderr, f, a); fputc('\n', stderr); exit(1); }
static void *xm(size_t n) { void *p = malloc(n ? n : 1); if (!p) die("not enough memory"); return p; }
static int nth; static int bad; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static void fail(const char *n, const char *w) { fprintf(stderr, "fz: %s: %s\n", n, w); __atomic_store_n(&bad, 1, __ATOMIC_RELAXED); }
static void par(void *(*f)(void *)) { pthread_t t[64]; for (int i = 0; i < nth; i++) if (pthread_create(t + i, 0, f, 0)) die("no thread"); for (int i = 0; i < nth; i++) pthread_join(t[i], 0); }
static int wall(int fd, const u8 *p, size_t n) { while (n) { ssize_t k = write(fd, p, n > 1 << 30 ? 1 << 30 : n); if (k < 0) { if (errno == EINTR) continue; return -1; } p += k; n -= k; } return 0; }
static int pwall(int fd, const u8 *p, size_t n, off_t o) { while (n) { ssize_t k = pwrite(fd, p, n > 1 << 30 ? 1 << 30 : n, o); if (k < 0) { if (errno == EINTR) continue; return -1; } p += k; n -= k; o += k; } return 0; }
static const u8 *in; static size_t inl; static struct stat ist;
static void mapin(const char *f) {
  int fd = open(f, O_RDONLY | O_CLOEXEC); if (fd < 0 || fstat(fd, &ist) || !S_ISREG(ist.st_mode)) die("cannot open %s", f);
  inl = ist.st_size; if (!inl) { in = (const u8 *)""; return; }
  in = mmap(0, inl, PROT_READ, MAP_SHARED, fd, 0); if (in == MAP_FAILED) die("cannot read %s", f);
  madvise((void *)in, inl, MADV_WILLNEED); close(fd);
}
static int newfile(const char *f, int mode) { int fd = open(f, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, mode); if (fd < 0) die("cannot make %s: %s", f, strerror(errno)); return fd; }

/* ---------- gzip: 2 MB blocks, each an ordinary gzip member that also says how long it is ---------- */
#define BL (2u << 20)
#define HD 20
#define RING 32
static int lvl = 6, ofd; static size_t nb, nxt, wr; static struct { u8 *p; size_t n; int ok; } ring[RING];
static void *gz(void *u) {
  (void)u; C *c = libdeflate_alloc_compressor(lvl); if (!c) die("memory");
  size_t bnd = libdeflate_deflate_compress_bound(c, BL) + HD + 8;
  for (;;) {
    pthread_mutex_lock(&mu); while (nxt < nb && nxt >= wr + RING) pthread_cond_wait(&cv, &mu);
    size_t i = nxt++; pthread_mutex_unlock(&mu); if (i >= nb) break;
    const u8 *s = in + i * (size_t)BL; size_t n = inl - i * (size_t)BL; if (n > BL) n = BL;
    u8 *o = ring[i % RING].p; if (!o) o = ring[i % RING].p = xm(bnd);
    size_t k = libdeflate_deflate_compress(c, s, n, o + HD, bnd - HD - 8); if (!k) die("packing failed");
    size_t all = HD + k + 8; u8 *h = o;
    *h++ = 31; *h++ = 139; *h++ = 8; *h++ = 4; h = w4(h, (u32)ist.st_mtime); *h++ = 0; *h++ = 3; h = w2(h, 8); *h++ = 'F'; *h++ = 'Z'; h = w2(h, 4); w4(h, all);
    w4(w4(o + HD + k, libdeflate_crc32(0, s, n)), n);
    pthread_mutex_lock(&mu); ring[i % RING].n = all; ring[i % RING].ok = 1; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu);
  }
  return 0;
}
static int do_gzip(const char *a, const char *b) {
  mapin(a); ofd = newfile(b, ist.st_mode & 0666); nb = inl ? (inl + BL - 1) / BL : 1;
  pthread_t t[64]; for (int i = 0; i < nth; i++) if (pthread_create(t + i, 0, gz, 0)) die("no thread");
  for (size_t i = 0; i < nb; i++) {
    pthread_mutex_lock(&mu); while (!ring[i % RING].ok) pthread_cond_wait(&cv, &mu); pthread_mutex_unlock(&mu);
    if (wall(ofd, ring[i % RING].p, ring[i % RING].n)) { unlink(b); die("cannot write %s: %s", b, strerror(errno)); }
    pthread_mutex_lock(&mu); ring[i % RING].ok = 0; wr = i + 1; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&mu);
  }
  for (int i = 0; i < nth; i++) pthread_join(t[i], 0);
  if (close(ofd)) { unlink(b); die("cannot write %s", b); } return 0;
}
static struct mb { size_t off, len, out; u32 n; } *mb;
static void *ugz(void *u) {
  (void)u; D *d = libdeflate_alloc_decompressor(); u8 *o = 0; size_t cap = 0;
  for (;;) {
    size_t i = __atomic_fetch_add(&nxt, 1, __ATOMIC_RELAXED); if (i >= nb || __atomic_load_n(&bad, __ATOMIC_RELAXED)) break;
    if (cap < mb[i].n || !o) { free(o); o = xm(cap = mb[i].n + 64); }
    size_t a, g; if (libdeflate_gzip_decompress_ex(d, in + mb[i].off, mb[i].len, o, mb[i].n, &a, &g) || a != mb[i].len || g != mb[i].n) { fail("gz", "the file is damaged"); break; }
    if (pwall(ofd, o, g, mb[i].out)) { fail("gz", strerror(errno)); break; }
  }
  free(o); return 0;
}
static int do_gunzip(const char *a, const char *b) {
  mapin(a); if (inl < 18 || in[0] != 31 || in[1] != 139) die("%s is not a gzip file", a);
  size_t cap = 0, o = 0, tot = 0; nb = 0;
  while (o + HD + 8 <= inl && in[o] == 31 && in[o + 1] == 139 && in[o + 2] == 8 && in[o + 3] == 4 && r2(in + o + 10) == 8 && in[o + 12] == 'F' && in[o + 13] == 'Z') {
    size_t l = r4(in + o + 16); if (l < HD + 8 || l > inl - o) break;
    if (nb == cap) { mb = realloc(mb, (cap = cap * 2 + 256) * sizeof *mb); if (!mb) die("memory"); }
    u32 n = r4(in + o + l - 4); if (n > 64u << 20) break;
    mb[nb++] = (struct mb){o, l, tot, n}; tot += n; o += l;
  }
  ofd = newfile(b, ist.st_mode & 0666);
  if (nb && o == inl) { par(ugz); if (close(ofd)) bad = 1; if (bad) unlink(b); return bad; }
  /* an ordinary .gz: one stream, so one core */
  struct sysinfo si; sysinfo(&si); size_t lim = (size_t)si.freeram * si.mem_unit / 2 + (1u << 28);
  D *d = libdeflate_alloc_decompressor(); size_t cc = (size_t)r4(in + inl - 4) + 1; if (cc > inl * 1040) cc = inl * 4; if (cc < 65536) cc = 65536; u8 *u = 0;
  for (o = 0; o < inl;) {
    if (o && (inl - o < 18 || in[o] != 31 || in[o + 1] != 139)) { size_t z = o; while (z < inl && !in[z]) z++; if (z == inl) break; fail(a, "rubbish after the end, ignored"); bad = 0; break; }
    size_t x, g; int r;
    for (;;) { if (cc > lim) { unlink(b); die("%s needs too much memory this way: use gzip -d", a); } if (!u) u = xm(cc); r = libdeflate_gzip_decompress_ex(d, in + o, inl - o, u, cc, &x, &g); if (r != 3) break; free(u); u = 0; cc *= 2; }
    if (r) { unlink(b); die("%s is damaged", a); }
    if (wall(ofd, u, g)) { unlink(b); die("cannot write %s: %s", b, strerror(errno)); } o += x;
  }
  if (close(ofd)) { unlink(b); die("cannot write %s", b); } return 0;
}

/* ---------- zip ---------- */
struct en { char *name, *path; u64 cs, us, off; u32 crc, attr, dos; time_t mt; u16 meth; u8 link, dir; };
static struct en *e; static size_t ne, ce; static size_t *ord;
static int bysize(const void *a, const void *b) { u64 x = e[*(size_t *)a].us, y = e[*(size_t *)b].us; return x < y ? 1 : x > y ? -1 : 0; }
static int byname(const void *a, const void *b) { return strcmp(((struct en *)a)->name, ((struct en *)b)->name); }
static struct en *add(void) { if (ne == ce) { e = realloc(e, (ce = ce * 2 + 1024) * sizeof *e); if (!e) die("memory"); } memset(e + ne, 0, sizeof *e); return e + ne++; }
static void order(void) { ord = xm(ne * sizeof *ord); for (size_t i = 0; i < ne; i++) ord[i] = i; qsort(ord, ne, sizeof *ord, bysize); }
static char *outdir;
static int safe(const char *n) { if (!*n || *n == '/' || strchr(n, '\\')) return 0; for (const char *p = n; p; p = strchr(p, '/'), p = p ? p + 1 : 0) if (!strncmp(p, "..", 2) && (!p[2] || p[2] == '/')) return 0; return 1; }
static void mkdirs(char *p, size_t from) { for (char *s = p + from; (s = strchr(s, '/')); s++) { *s = 0; if (mkdir(p, 0777) && errno != EEXIST) die("cannot make folder %s", p); *s = '/'; } }
static void *uz(void *u) {
  (void)u; D *d = libdeflate_alloc_decompressor(); u8 *o = 0; size_t cap = 0;
  for (;;) {
    size_t q = __atomic_fetch_add(&nxt, 1, __ATOMIC_RELAXED); if (q >= ne || __atomic_load_n(&bad, __ATOMIC_RELAXED)) break;
    struct en *x = e + ord[q]; if (x->dir) continue;
    if (x->off + 30 > inl || r4(in + x->off) != 0x04034b50) { fail(x->name, "damaged zip"); break; }
    size_t s = x->off + 30 + r2(in + x->off + 26) + r2(in + x->off + 28); if (s > inl || x->cs > inl - s) { fail(x->name, "damaged zip"); break; }
    const u8 *src = in + s, *res = src; size_t g = x->us;
    if (x->meth == 8) {
      if (x->us > x->cs * 1040 + 1024) { fail(x->name, "damaged zip"); break; }
      if (cap < x->us || !o) { free(o); cap = x->us < 1 << 20 ? 1 << 20 : x->us; o = xm(cap); }
      if (libdeflate_deflate_decompress(d, src, x->cs, o, x->us, &g) || g != x->us) { fail(x->name, "damaged"); break; } res = o;
    } else if (x->cs != x->us) { fail(x->name, "damaged"); break; }
    if (libdeflate_crc32(0, res, g) != x->crc) { fail(x->name, "wrong checksum"); break; }
    if (x->link) { x->path = 0; char *t = xm(g + 1); memcpy(t, res, g); t[g] = 0; x->path = t; continue; }
    int fd = open(x->path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0666); if (fd < 0) { fail(x->path, strerror(errno)); break; }
    int w = wall(fd, res, g); u32 md = x->attr >> 16 & 0777; if (md) fchmod(fd, md);
    struct timespec ts[2] = {{x->mt, 0}, {x->mt, 0}}; futimens(fd, ts); if (close(fd) || w) { fail(x->path, "cannot write"); break; }
  }
  free(o); return 0;
}
static time_t dost(u32 v) { struct tm t = {0}; t.tm_year = (v >> 25) + 80; t.tm_mon = (int)(v >> 21 & 15) - 1; t.tm_mday = v >> 16 & 31; t.tm_hour = v >> 11 & 31; t.tm_min = v >> 5 & 63; t.tm_sec = (v & 31) * 2; t.tm_isdst = -1; return mktime(&t); }
static int do_unzip(const char *z, const char *dir) {
  mapin(z); if (inl < 22) die("%s is not a zip", z);
  size_t p = inl - 22; while (r4(in + p) != 0x06054b50) { if (!p || inl - p > 65557) die("%s is not a zip", z); p--; }
  u64 n = r2(in + p + 10), off = r4(in + p + 16);
  if (p >= 20 && r4(in + p - 20) == 0x07064b50) { u64 q = r8(in + p - 12); if (q + 56 > inl || r4(in + q) != 0x06064b50) die("damaged zip"); n = r8(in + q + 32); off = r8(in + q + 48); }
  outdir = strdup(dir); size_t dl = strlen(outdir); int unk = 0;
  for (u64 i = 0; i < n; i++) {
    if (off + 46 > inl || r4(in + off) != 0x02014b50) die("%s is damaged", z);
    const u8 *h = in + off; u32 nl = r2(h + 28), xl = r2(h + 30), cl = r2(h + 32); if (off + 46 + nl + xl + cl > inl) die("%s is damaged", z);
    struct en *x = add(); x->name = xm(nl + 1); memcpy(x->name, h + 46, nl); x->name[nl] = 0;
    if (strlen(x->name) != nl || !safe(x->name)) die("this zip holds a file name that points outside the folder: refused");
    x->meth = r2(h + 10); x->crc = r4(h + 16); x->cs = r4(h + 20); x->us = r4(h + 24); x->off = r4(h + 42); x->attr = h[5] == 3 ? r4(h + 38) : 0; x->mt = dost(r4(h + 12));
    const u8 *q = h + 46 + nl, *qe = q + xl;
    while (q + 4 <= qe) { u32 id = r2(q), l = r2(q + 2); const u8 *v = q + 4; if (v + l > qe) break;
      if (id == 1) { const u8 *ve = v + l; if (x->us == 0xffffffff && v + 8 <= ve) x->us = r8(v), v += 8; if (x->cs == 0xffffffff && v + 8 <= ve) x->cs = r8(v), v += 8; if (x->off == 0xffffffff && v + 8 <= ve) x->off = r8(v); }
      else if (id == 0x5455 && l >= 5 && (v[0] & 1)) x->mt = (int32_t)r4(v + 1);
      q += 4 + l; }
    x->dir = nl && x->name[nl - 1] == '/'; x->link = (x->attr >> 16 & S_IFMT) == S_IFLNK;
    if (!x->dir && ((r2(h + 8) & 1) || (x->meth != 0 && x->meth != 8))) unk++;
    off += 46 + nl + xl + cl;
  }
  if (unk) die("%d files use a password or another kind of packing: use 7z x", unk);
  if (mkdir(outdir, 0777) && errno != EEXIST) die("cannot make %s", outdir);
  char last[8192] = "";
  for (size_t i = 0; i < ne; i++) {
    char *f = xm(dl + strlen(e[i].name) + 2); sprintf(f, "%s/%s", outdir, e[i].name); char *s = strrchr(f, '/'); size_t k = s - f;
    if (k >= sizeof last) die("name too long"); if (strncmp(last, f, k) || last[k]) { mkdirs(f, dl + 1); memcpy(last, f, k); last[k] = 0; } e[i].path = f;
  }
  order(); par(uz);
  if (!bad) { char *f = xm(dl + 70000); for (size_t i = 0; i < ne; i++) if (e[i].link) { sprintf(f, "%s/%s", outdir, e[i].name); if (symlink(e[i].path, f)) fail(f, strerror(errno)); } /* links last, so nothing is written through one */
    for (size_t i = ne; i--;) if (e[i].dir) { sprintf(f, "%s/%s", outdir, e[i].name); u32 md = e[i].attr >> 16 & 0777; if (md) chmod(f, md); struct timespec ts[2] = {{e[i].mt, 0}, {e[i].mt, 0}}; utimensat(AT_FDCWD, f, ts, 0); } }
  return bad;
}
static struct stat ost;
static void walk(const char *path, const char *rel) {
  DIR *d = opendir(path); if (!d) die("cannot open folder %s", path); struct dirent *q;
  while ((q = readdir(d))) {
    if (!strcmp(q->d_name, ".") || !strcmp(q->d_name, "..")) continue;
    char *f, *r; if (asprintf(&f, "%s/%s", path, q->d_name) < 0 || asprintf(&r, "%s%s", rel, q->d_name) < 0) die("memory");
    struct stat s; if (lstat(f, &s)) die("cannot look at %s", f); if (s.st_ino == ost.st_ino && s.st_dev == ost.st_dev) continue;
    int isd = S_ISDIR(s.st_mode); if (!isd && !S_ISREG(s.st_mode) && !S_ISLNK(s.st_mode)) continue;
    if (s.st_size >= 0xf0000000LL && !isd) { fail(f, "over 4 GB: use 7z"); continue; }
    if (isd) { r = realloc(r, strlen(r) + 2); strcat(r, "/"); }
    if (strlen(r) > 60000) die("name too long");
    struct en *x = add(); x->name = r; x->path = f; x->attr = (u32)s.st_mode << 16 | (isd ? 16 : 0); x->mt = s.st_mtime; x->dir = isd; x->link = S_ISLNK(s.st_mode); x->us = isd ? 0 : s.st_size;
    struct tm t; localtime_r(&s.st_mtime, &t); if (t.tm_year < 80) x->dos = 1 << 21 | 1 << 16; else x->dos = (u32)(t.tm_year - 80) << 25 | (t.tm_mon + 1) << 21 | t.tm_mday << 16 | t.tm_hour << 11 | t.tm_min << 5 | t.tm_sec / 2;
    if (isd) walk(f, r);
  }
  closedir(d);
}
static u64 pos;
static u8 *tail(u8 *h, struct en *x) { h = w4(h, x->dos); h = w4(h, x->crc); h = w4(h, x->cs); h = w4(h, x->us); h = w2(h, strlen(x->name)); return w2(h, 9); }
static u8 *ut(u8 *h, struct en *x) { h = w2(h, 0x5455); h = w2(h, 5); *h++ = 1; return w4(h, (u32)x->mt); }
static void *zp(void *u) {
  (void)u; C *c = libdeflate_alloc_compressor(lvl); u8 *s = 0, *o = 0; size_t sc = 0, oc = 0;
  for (;;) {
    size_t q = __atomic_fetch_add(&nxt, 1, __ATOMIC_RELAXED); if (q >= ne || __atomic_load_n(&bad, __ATOMIC_RELAXED)) break;
    struct en *x = e + ord[q]; size_t nl = strlen(x->name), hd = 30 + nl + 9;
    if (sc < x->us + 1) { free(s); s = xm(sc = x->us + 1 < 1 << 20 ? 1 << 20 : x->us + 1); }
    if (oc < hd + x->us + 64) { free(o); size_t w = hd + x->us + 64; o = xm(oc = w < 1 << 20 ? 1 << 20 : w); }
    if (x->link) { ssize_t k = readlink(x->path, (char *)s, x->us + 1); if (k < 0 || (u64)k != x->us) { fail(x->path, "changed while packing"); break; } }
    else if (!x->dir) { int fd = open(x->path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC); size_t g = 0; ssize_t k = 0; if (fd < 0) { fail(x->path, strerror(errno)); break; }
      while (g <= x->us && (k = read(fd, s + g, x->us + 1 - g)) > 0) g += k; close(fd); if (k < 0 || g != x->us) { fail(x->path, "changed while packing"); break; } }
    x->crc = libdeflate_crc32(0, s, x->us); x->cs = 0; x->meth = 0;
    if (x->us > 8 && !x->link) x->cs = libdeflate_deflate_compress(c, s, x->us, o + hd, x->us - 1);
    if (x->cs) x->meth = 8; else { memcpy(o + hd, s, x->us); x->cs = x->us; }
    u8 *h = w4(o, 0x04034b50); h = w2(h, 20); h = w2(h, 0x800); h = w2(h, x->meth); h = tail(h, x); memcpy(h, x->name, nl); ut(h + nl, x);
    x->off = __atomic_fetch_add(&pos, hd + x->cs, __ATOMIC_RELAXED); if (x->off + hd + x->cs > 0xf0000000ULL) { fail("zip", "over 4 GB: use 7z"); break; }
    if (pwall(ofd, o, hd + x->cs, x->off)) { fail("zip", strerror(errno)); break; }
  }
  free(s); free(o); return 0;
}
static int do_zip(const char *z, const char *dir) {
  ofd = newfile(z, 0666); fstat(ofd, &ost); struct stat s; if (stat(dir, &s) || !S_ISDIR(s.st_mode)) { unlink(z); die("%s is not a folder", dir); }
  walk(dir, ""); if (ne > 65000) bad = (fail("zip", "over 65,000 files: use 7z"), 1);
  if (!bad) { qsort(e, ne, sizeof *e, byname); order(); par(zp); }
  if (!bad) { size_t n = 22; for (size_t i = 0; i < ne; i++) n += 46 + strlen(e[i].name) + 9; u8 *o = xm(n), *h = o;
    for (size_t i = 0; i < ne; i++) { struct en *x = e + i; size_t nl = strlen(x->name); h = w4(h, 0x02014b50); h = w2(h, 3 << 8 | 30); h = w2(h, 20); h = w2(h, 0x800); h = w2(h, x->meth); h = tail(h, x); h = w2(h, 0); h = w2(h, 0); h = w2(h, 0); h = w4(h, x->attr); h = w4(h, x->off); memcpy(h, x->name, nl); h = ut(h + nl, x); }
    u64 cd = h - o; h = w4(h, 0x06054b50); h = w4(h, 0); h = w2(h, ne); h = w2(h, ne); h = w4(h, cd); h = w4(h, pos); h = w2(h, 0); if (pwall(ofd, o, h - o, pos)) fail(z, "cannot write"); }
  if (close(ofd)) bad = 1; if (bad) unlink(z); return bad;
}
int main(int c, char **v) {
  nth = sysconf(_SC_NPROCESSORS_ONLN); const char *t = getenv("FZ_THREADS"); if (t) nth = atoi(t); if (nth < 1) nth = 1; if (nth > 64) nth = 64;
  const char *m = c > 1 ? v[1] : ""; int a = 2; if (a < c && v[a][0] == '-' && atoi(v[a] + 1) > 0) { lvl = atoi(v[a++] + 1); if (lvl > 12) lvl = 12; }
  if (c - a != 2) die("use: fz unzip x.zip folder | fz zip [-6] x.zip folder | fz gunzip x.gz file | fz gzip [-6] file x.gz");
  if (!strcmp(m, "unzip")) return do_unzip(v[a], v[a + 1]); if (!strcmp(m, "zip")) return do_zip(v[a], v[a + 1]);
  if (!strcmp(m, "gunzip")) return do_gunzip(v[a], v[a + 1]); if (!strcmp(m, "gzip")) return do_gzip(v[a], v[a + 1]); die("unknown: %s", m); return 1;
}
