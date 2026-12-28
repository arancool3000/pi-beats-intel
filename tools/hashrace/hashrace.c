/* hashrace.c - hashes 256 MiB of memory in separate pieces, best of N runs: the same shape as the published i9-9900K test.
   OpenSSL against our own routines for chips with ARMv8 SHA instructions. Every digest is compared with OpenSSL's.
   gcc -O3 -fno-schedule-insns -fno-schedule-insns2 -march=armv8-a+crypto -mtune=cortex-a76 -pthread hashrace.c -o hashrace -l:libcrypto.so.3 */
#include <arm_neon.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/mman.h>
typedef struct evp_md_st EVP_MD; const EVP_MD *EVP_sha1(void), *EVP_sha256(void);
int EVP_Digest(const void *, size_t, unsigned char *, unsigned *, const EVP_MD *, void *);
#define INL static inline __attribute__((always_inline))

static const uint32_t K256[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#include "cores.h"
typedef void (*core)(uint32_t (*)[8], const uint8_t **, size_t);
static const core C[2][4] = {{0, sha11, sha12, sha13}, {0, sha2561, sha2562, sha2563}};
static const uint32_t IV[2][8] = {{0x67452301,0xEFCDAB89,0x98BADCFE,0x10325476,0xC3D2E1F0}, {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}};
static uint8_t *buf; static size_t total = 256u << 20, piece, count; static uint8_t (*out)[32]; static atomic_size_t next; static int alg, way;
static pthread_barrier_t bar;
static size_t gap = 1;	/* pieces hashed together are GAP apart, so that each core reads a few long stretches */
static void take(size_t i, int n) {
  if (!way) { unsigned l; EVP_Digest(buf + i * piece, piece, out[i], &l, alg ? EVP_sha256() : EVP_sha1(), 0); return; }
  uint32_t st[4][8]; const uint8_t *p[4], *q[4]; uint8_t pad[64] = {0x80}; uint64_t bits = __builtin_bswap64((uint64_t)piece * 8); memcpy(pad + 56, &bits, 8);
  for (int k = 0; k < n; k++) { memcpy(st[k], IV[alg], 32); p[k] = buf + (i + k * gap) * piece; q[k] = pad; }
  C[alg][n](st, p, piece / 64); C[alg][n](st, q, 1);
  for (int k = 0; k < n; k++) for (int j = 0; j < (alg ? 8 : 5); j++) { uint32_t v = __builtin_bswap32(st[k][j]); memcpy(out[i + k * gap] + 4 * j, &v, 4); }
}
static void *work(void *x) { (void)x; pthread_barrier_wait(&bar); size_t s = way ? way : 1, run = s * gap, i;
  while ((i = atomic_fetch_add(&next, run)) < count) {
    if (i + run <= count) for (size_t j = 0; j < gap; j++) take(i + j, s);
    else for (; i < count; i++) take(i, 1); }
  pthread_barrier_wait(&bar); return 0; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static double run(int th) { pthread_t t[64]; next = 0; pthread_barrier_init(&bar, 0, th + 1); for (int i = 0; i < th; i++) pthread_create(t + i, 0, work, 0);
  pthread_barrier_wait(&bar); double a = now(); pthread_barrier_wait(&bar); a = now() - a; for (int i = 0; i < th; i++) pthread_join(t[i], 0); return total / a / 1e6; }
int main(int c, char **v) {
  int rounds = c > 1 ? atoi(v[1]) : 5; buf = mmap(0, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); madvise(buf, total, MADV_HUGEPAGE);
  uint64_t s = 88172645463325252u; for (size_t i = 0; i < total / 8; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; ((uint64_t *)buf)[i] = s; }
  static const char *W[] = {"OpenSSL", "ours, 1 piece at a time", "ours, 2 at a time", "ours, 3 at a time"}; int bad = 0;
  for (alg = 1; alg >= 0; alg--) { piece = alg ? 16384 : 2u << 20; count = total / piece; gap = alg ? (c > 2 ? atoi(v[2]) : 128) : 1; out = calloc(count, 32); uint8_t (*good)[32] = calloc(count, 32);
    printf("%s, %zu KB pieces, MB a second\n%-26s%10s%10s%10s\n", alg ? "SHA-256" : "SHA-1", piece >> 10, "", "1 core", "2 cores", "4 cores");
    for (way = 0; way < 4; way++) { printf("%-26s", W[way]); for (int th = 1; th <= 4; th *= 2) { double b = 0; for (int r = 0; r < rounds; r++) { memset(out, 0, count * 32); double x = run(th); if (x > b) b = x;
          if (!way) memcpy(good, out, count * 32); else if (memcmp(good, out, count * 32)) bad++; } printf("%10.0f", b); fflush(stdout); } puts(""); }
    free(out); free(good); }
  puts(bad ? "WRONG DIGESTS" : "every digest matches OpenSSL"); return bad != 0; }
