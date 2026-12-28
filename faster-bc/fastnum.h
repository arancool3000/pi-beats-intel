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

/* N digits at S, first digit first, to limbs, lowest limb first. */
static void
fn_pack (const unsigned char *s, int n, uint32_t *l)
{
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
  while (n > 0)
    {
      uint32_t v = j < nl ? l[j] : 0;
      int i;
      j++;
      for (i = 0; i < 9 && n > 0; i++) { s[--n] = v % 10; v /= 10; }
    }
}

/* R (NA+NB limbs) = A * B, column by column. */
static void
fn_mul (const uint32_t *a, int na, const uint32_t *b, int nb, uint32_t *r)
{
  uint64_t carry = 0;		/* always below 2^64: at most NB products of 1e18, divided by 1e9 */
  int c;
  for (c = 0; c < na + nb - 1; c++)
    {
      int i = c < nb ? 0 : c - nb + 1, end = c < na ? c : na - 1;
      uint64_t lo = carry % FN_B, hi = carry / FN_B;
      while (i <= end)
	{
	  int stop = end - i > 15 ? i + 15 : end;
	  uint64_t acc = 0;	/* 16 products of (1e9-1)^2 fit in 64 bits */
	  for (; i <= stop; i++) acc += (uint64_t) a[i] * b[c - i];
	  lo += acc % FN_B;
	  hi += acc / FN_B;
	}
      hi += lo / FN_B;
      r[c] = lo % FN_B;
      carry = hi;
    }
  r[na + nb - 1] = carry;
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

/* The product of two digit strings, N1LEN+N2LEN+1 digits, to OUT. */
static void
fn_mul_digits (const unsigned char *n1, int n1len, const unsigned char *n2, int n2len, unsigned char *out)
{
  int na = FN_LIMBS (n1len), nb = FN_LIMBS (n2len);
  uint32_t *a = fn_alloc (2 * ((size_t) na + nb)), *b = a + na, *r = b + nb;
  fn_pack (n1, n1len, a);
  fn_pack (n2, n2len, b);
  fn_mul (a, na, b, nb, r);
  fn_unpack (r, na + nb, out, n1len + n2len + 1);
  free (a);
}

/* The whole-number quotient of N (NLEN digits) by D (DLEN digits, the first not zero, DLEN <= NLEN),
   NLEN-DLEN+1 digits, to OUT. */
static void
fn_div_digits (const unsigned char *n, int nlen, const unsigned char *d, int dlen, unsigned char *out)
{
  int nu = FN_LIMBS (nlen), nv = FN_LIMBS (dlen);
  uint32_t *u = fn_alloc (2 * (size_t) nu + 3), *v = u + nu + 1, *q = v + nv;
  fn_pack (n, nlen, u);
  fn_pack (d, dlen, v);
  fn_div (u, nu, v, nv, q);
  fn_unpack (q, nu - nv + 1, out, nlen - dlen + 1);
  free (u);
}
