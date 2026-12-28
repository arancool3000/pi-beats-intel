/* fastnum.h - faster multiply and divide for GNU bc 1.07.1's lib/number.c.
   bc keeps one decimal digit in each byte and works on them one at a time. These routines pack nine digits
   into one 32-bit "limb" (base 1,000,000,000), do the work there and unpack again. Every digit of every
   answer is the same as before.
   Copyright (C) 2026 arancool3000. Free software under the GNU General Public License, version 3 or later,
   like bc itself; there is NO WARRANTY. */
#include <stdint.h>
#define FN_B 1000000000u
#define FN_LIMBS(n) (((n) + 8) / 9)
#define FN_MIN 24		/* shorter numbers stay with the old code */

static void *
fn_alloc (size_t limbs)
{
  void *p = malloc (limbs * sizeof (uint32_t));
  if (p == NULL) bc_out_of_memory ();
  return p;
}

/* Eight digits at a time, inside one 64-bit register (little-endian machines). */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define FN_FAST8 1
static inline uint64_t fn_get8 (const void *p) { uint64_t x; memcpy (&x, p, 8); return x; }
static inline void fn_put8 (void *p, uint64_t x) { memcpy (p, &x, 8); }
static inline uint32_t
fn_parse8 (const unsigned char *s)
{
  uint64_t x = fn_get8 (s);
  x = (x & 0x000F000F000F000Full) * 10 + ((x >> 8) & 0x000F000F000F000Full);
  x = (x & 0x0000FFFF0000FFFFull) * 100 + ((x >> 16) & 0x0000FFFF0000FFFFull);
  return (x & 0xFFFFFFFFull) * 10000 + (x >> 32);
}
static inline void
fn_print8 (uint32_t v, unsigned char *s)
{
  uint64_t x = v / 10000 | (uint64_t) (v % 10000) << 32, q;
  q = ((x * 10486) >> 20) & 0x0000007F0000007Full;
  x = q | (x - q * 100) << 16;
  q = ((x * 103) >> 10) & 0x000F000F000F000Full;
  fn_put8 (s, q | (x - q * 10) << 8);
}
#endif

/* How many zeros a string of N digits starts with. */
static int
fn_zeros (const unsigned char *s, int n)
{
  int i = 0;
#ifdef FN_FAST8
  while (i + 8 <= n && fn_get8 (s + i) == 0) i += 8;
#endif
  while (i < n && s[i] == 0) i++;
  return i;
}

/* N digits at S, first digit first, to limbs, lowest limb first. */
static void
fn_pack (const unsigned char *s, int n, uint32_t *l)
{
#ifdef FN_FAST8
  while (n >= 9) { n -= 9; *l++ = s[n] * 100000000u + fn_parse8 (s + n + 1); }
#endif
  while (n > 0)
    {
      int k = n < 9 ? n : 9, i;
      uint32_t v = 0;
      n -= k;
      for (i = 0; i < k; i++) v = v * 10 + s[n + i];
      *l++ = v;
    }
}

/* The lowest N digits of NL limbs to S; missing limbs count as zero. */
static void
fn_unpack (const uint32_t *l, int nl, unsigned char *s, int n)
{
  int j = 0;
#ifdef FN_FAST8
  while (n >= 9 && j < nl) { uint32_t v = l[j++]; n -= 9; s[n] = v / 100000000u; fn_print8 (v % 100000000u, s + n + 1); }
#endif
  while (n > 0)
    {
      uint32_t v = j < nl ? l[j] : 0;
      int i;
      if (j >= nl) { memset (s, 0, n); return; }
      j++;
      for (i = 0; i < 9 && n > 0; i++) { s[--n] = v % 10; v /= 10; }
    }
}

/* LO + HI * 1e9 = CARRY + the sum of X[i] * Y[i], N limbs each. LO is below 1e9. */
#ifdef __aarch64__
#include <arm_neon.h>
#endif
static inline void
fn_dot (const uint32_t *x, const uint32_t *y, int n, uint64_t carry, uint64_t *lo, uint64_t *hi)
{
  uint64_t l = carry % FN_B, h = carry / FN_B;
#ifdef __aarch64__
  if (n >= 8)
    {
      const uint64x2_t low32 = vdupq_n_u64 (0xFFFFFFFFull);
      uint64x2_t sl = vdupq_n_u64 (0), sh = sl;
      uint64_t a, b;
      do
	{
	  int k = n >= 64 ? 8 : n / 8;	/* at most 16 products of (1e9-1)^2 in one 64-bit lane */
	  uint64x2_t p = vdupq_n_u64 (0), q = p;
	  n -= 8 * k;
	  for (; k > 0; k--, x += 8, y += 8)
	    {
	      uint32x4_t x0 = vld1q_u32 (x), y0 = vld1q_u32 (y), x1 = vld1q_u32 (x + 4), y1 = vld1q_u32 (y + 4);
	      p = vmlal_u32 (p, vget_low_u32 (x0), vget_low_u32 (y0));
	      q = vmlal_u32 (q, vget_low_u32 (x1), vget_low_u32 (y1));
	      p = vmlal_high_u32 (p, x0, y0);
	      q = vmlal_high_u32 (q, x1, y1);
	    }
	  sl = vaddq_u64 (sl, vaddq_u64 (vandq_u64 (p, low32), vandq_u64 (q, low32)));
	  sh = vsraq_n_u64 (vsraq_n_u64 (sh, p, 32), q, 32);
	}
      while (n >= 8);
      a = vaddvq_u64 (sl); b = vaddvq_u64 (sh);	/* the sum is A + B * 2^32 */
      h += (b / FN_B) << 32;
      a += (b % FN_B) << 32;
      l += a % FN_B; h += a / FN_B;
    }
#endif
  while (n > 0)
    {
      int k = n < 16 ? n : 16;	/* 16 products of (1e9-1)^2 fit in 64 bits */
      uint64_t acc = 0;
      n -= k;
      for (; k > 0; k--) acc += (uint64_t) *x++ * *y++;
      l += acc % FN_B; h += acc / FN_B;
    }
  *hi = h + l / FN_B;
  *lo = l % FN_B;
}

/* Columns FIRST and up of A * B, to R (NA+NB limbs). */
static void
fn_columns (const uint32_t *a, int na, const uint32_t *b, int nb, uint32_t *r, int first)
{
  uint64_t carry = 0, lo;
  uint32_t *back;
  int c;
  if (na < nb) { const uint32_t *t = a; a = b; b = t; c = na; na = nb; nb = c; }
  if (nb == 1)
    {
      for (c = first; c < na; c++) { carry += (uint64_t) a[c] * b[0]; r[c] = carry % FN_B; carry /= FN_B; }
      r[na] = carry;
      return;
    }
  back = fn_alloc (nb);		/* B backwards, so that both are read forwards */
  for (c = 0; c < nb; c++) back[c] = b[nb - 1 - c];
  for (c = first; c < na + nb - 1; c++)
    {
      int i = c < nb ? 0 : c - nb + 1, end = c < na ? c : na - 1;
      fn_dot (a + i, back + (nb - 1 - c + i), end - i + 1, carry, &lo, &carry);
      r[c] = lo;
    }
  r[na + nb - 1] = carry;
  free (back);
}

/* U (NU limbs, one spare limb above) divided by V (NV limbs, top limb not zero), NU >= NV; quotient, NU-NV+1
   limbs, to Q. Knuth's algorithm D. U and V are changed. */
static void
fn_div (uint32_t *u, int nu, uint32_t *v, int nv, uint32_t *q)
{
  uint32_t d;
  int i, j;
  if (nv == 1)
    {
      uint64_t rem = 0;
#ifdef __SIZEOF_INT128__
      const uint64_t w = v[0], m = ~(uint64_t) 0 / w;	/* times M, top half: the quotient or one less */
      for (j = nu - 1; j >= 0; j--)
	{
	  uint64_t x = rem * FN_B + u[j], g = (unsigned __int128) x * m >> 64;
	  rem = x - g * w;
	  if (rem >= w) { rem -= w; g++; }
	  q[j] = g;
	}
      return;
#endif
      for (j = nu - 1; j >= 0; j--)
	{ rem = rem * FN_B + u[j]; q[j] = rem / v[0]; rem %= v[0]; }
      return;
    }
  d = FN_B / (v[nv - 1] + 1);
  u[nu] = 0;
  if (d != 1)
    {
      uint64_t c = 0;
      for (i = 0; i < nu; i++) { c += (uint64_t) u[i] * d; u[i] = c % FN_B; c /= FN_B; }
      u[nu] = c;
      for (c = 0, i = 0; i < nv; i++) { c += (uint64_t) v[i] * d; v[i] = c % FN_B; c /= FN_B; }
    }
  for (j = nu - nv; j >= 0; j--)
    {
      uint64_t top = (uint64_t) u[j + nv] * FN_B + u[j + nv - 1], g = top / v[nv - 1], r = top % v[nv - 1], c = 0;
      while (g >= FN_B || g * v[nv - 2] > r * FN_B + u[j + nv - 2])
	{ g--; r += v[nv - 1]; if (r >= FN_B) break; }
      for (i = 0; i <= nv; i++)
	{
	  uint32_t low;
	  c += i < nv ? g * v[i] : 0;
	  low = c % FN_B; c /= FN_B;
	  if (u[i + j] < low) { u[i + j] += FN_B - low; c++; } else u[i + j] -= low;
	}
      if (c)			/* one too many: put one V back */
	{
	  uint32_t k = 0;
	  g--;
	  for (i = 0; i < nv; i++)
	    { uint32_t s = u[i + j] + v[i] + k; k = s >= FN_B; u[i + j] = k ? s - FN_B : s; }
	  u[j + nv] = (u[j + nv] + k) % FN_B;
	}
      q[j] = g;
    }
}

/* Only the limbs of A * B from limb FROM up, worked out from the columns near there. R[FROM-1] and below are
   not the true limbs. Returns 0 if the columns left out could change a kept limb: then the caller does it in full. */
static int
fn_mul_high (const uint32_t *a, int na, const uint32_t *b, int nb, uint32_t *r, int from)
{
  int first = from - 3;		/* two guard limbs below the first kept one, and one to start in */
  if (first <= 0) { fn_columns (a, na, b, nb, r, 0); return 1; }
  fn_columns (a, na, b, nb, r, first);
  /* What was left out is less than FIRST * B^(FIRST+1) + ..., under (FIRST+2) units of limb FIRST+1. It can only reach
     limb FROM if limbs FIRST+1 and FIRST+2 are within that of all nines. */
  return (uint64_t) r[first + 2] * FN_B + r[first + 1] + (uint64_t) first + 2 < (uint64_t) FN_B * FN_B;
}

/* The product of two digit strings, N1LEN+N2LEN+1 digits, to OUT. The caller throws the last DROP digits away, so they
   need not be right. */
static void
fn_mul_digits (const unsigned char *n1, int n1len, const unsigned char *n2, int n2len, unsigned char *out, int drop)
{
  int full = n1len + n2len + 1, na, nb, from;
  uint32_t *a, *b, *r;
  na = fn_zeros (n1, n1len); n1 += na; n1len -= na;	/* 0.000...: nothing to multiply there */
  nb = fn_zeros (n2, n2len); n2 += nb; n2len -= nb;
  if (n1len == 0 || n2len == 0) { memset (out, 0, full); return; }
  na = FN_LIMBS (n1len); nb = FN_LIMBS (n2len);
  a = fn_alloc (2 * ((size_t) na + nb)); b = a + na; r = b + nb;
  fn_pack (n1, n1len, a);
  fn_pack (n2, n2len, b);
  from = drop / 9;
  if (from >= na + nb) memset (r, 0, (na + nb) * sizeof (uint32_t));
  else
    {
      if (!fn_mul_high (a, na, b, nb, r, from)) fn_columns (a, na, b, nb, r, 0);
      memset (r, 0, from * sizeof (uint32_t));
    }
  fn_unpack (r, na + nb, out, full);
  free (a);
}

/* The whole-number quotient of N (NLEN digits) by D (DLEN digits, the first not zero, DLEN <= NLEN),
   NLEN-DLEN+1 digits, to OUT. */
static void
fn_div_digits (const unsigned char *n, int nlen, const unsigned char *d, int dlen, unsigned char *out)
{
  int nu, nv, zeros;
  uint32_t *u, *v, *q;
  zeros = fn_zeros (n, nlen - dlen);
  memset (out, 0, zeros);
  n += zeros; nlen -= zeros; out += zeros;
  nu = FN_LIMBS (nlen); nv = FN_LIMBS (dlen);
  u = fn_alloc (2 * (size_t) nu + 3); v = u + nu + 1; q = v + nv;
  fn_pack (n, nlen, u);
  fn_pack (d, dlen, v);
  fn_div (u, nu, v, nv, q);
  fn_unpack (q, nu - nv + 1, out, nlen - dlen + 1);
  free (u);
}

#ifdef FN_FAST8
/* Adds (SUB 0) or takes away (SUB 1) runs of eight digits. The pointers are at the last digits and move to the front.
   Returns how many digits were done; CARRY is updated. In a 64-bit number whose bytes are digits, adding 246 to every
   byte makes a byte overflow exactly when its digit passes 9. */
static int
fn_addsub8 (char **n1, char **n2, char **out, int n, int *carry, int sub)
{
  int done = 0;
  char *p = *n1 - 7, *q = *n2 - 7, *o = *out - 7;
  uint64_t c = *carry;
  for (; done + 8 <= n; done += 8, p -= 8, q -= 8, o -= 8)
    {
      uint64_t x = __builtin_bswap64 (fn_get8 (p)), y = __builtin_bswap64 (fn_get8 (q)), t, s;
      int c1, c2;
      if (sub) { c1 = __builtin_sub_overflow (x, y, &t); c2 = __builtin_sub_overflow (t, c, &s); }
      else { c1 = __builtin_add_overflow (x, y + 0xF6F6F6F6F6F6F6F6ull, &t); c2 = __builtin_add_overflow (t, c, &s); }
      c = c1 | c2;
      s -= ((s >> 7) & 0x0101010101010101ull) * 0xF6;
      fn_put8 (o, __builtin_bswap64 (s));
    }
  *n1 = p + 7; *n2 = q + 7; *out = o + 7; *carry = c;
  return done;
}
#endif
