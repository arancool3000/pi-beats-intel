import sys
p=sys.argv[1]; s=open(p).read()
def rep(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
rep('#define MUL_BASE_DIGITS 80\n','#define MUL_BASE_DIGITS 6000\t/* was 80: the plain multiply is fast now */\n')
i=s.rindex('\n\n',0,s.index('\nbc_is_zero (bc_num num)'))	# before the first function that uses it
s=s[:i]+'\n\n#include "fastnum.h"'+s[i:]
i=s.index('\nbc_is_zero (bc_num num)'); j=s.index('  /* The check */\n',i)+len('  /* The check */\n')	# there is a bc_is_near_zero too
s=s[:j]+'''#ifdef FN_FAST8
  while (count >= 8 && fn_get8 (nptr) == 0) { nptr += 8; count -= 8; }
#endif
'''+s[j:]
rep('''  carry = 0;
  while ((n1bytes > 0) && (n2bytes > 0))
''','''  carry = 0;
#ifdef FN_FAST8
  count = fn_addsub8 (&n1ptr, &n2ptr, &sumptr, MIN (n1bytes, n2bytes), &carry, 0);
  n1bytes -= count;
  n2bytes -= count;
#endif
  while ((n1bytes > 0) && (n2bytes > 0))
''')
rep('''  for (count = 0; count < min_len + min_scale; count++)
    {
      val = *n1ptr-- - *n2ptr-- - borrow;''','''  count = 0;
#ifdef FN_FAST8
  count = fn_addsub8 (&n1ptr, &n2ptr, &diffptr, min_len + min_scale, &borrow, 1);
#endif
  for (; count < min_len + min_scale; count++)
    {
      val = *n1ptr-- - *n2ptr-- - borrow;''')
rep('''  *prod = bc_new_num (prodlen, 0);

  n1end =''','''  *prod = bc_new_num (prodlen, 0);

  if (n1len + n2len >= FN_MIN)
    {
      fn_mul_digits ((unsigned char *) n1->n_value, n1len, (unsigned char *) n2->n_value, n2len,
		     (unsigned char *) (*prod)->n_value, fn_drop);
      return;
    }

  n1end =''')
rep('''  /* Now for the full divide algorithm. */
  if (!zero)
    {''','''  /* Now for the full divide algorithm. */
  if (!zero && len1+scale >= FN_MIN)
    fn_div_digits (num1+1, len1+scale, n2ptr, len2,
		   (unsigned char *) qval->n_value + (len2 > len1 ? len2-len1 : 0));
  else if (!zero)
    {''')
rep('''#include "fastnum.h"\n''','''#include "fastnum.h"\nstatic int fn_drop;\t\t/* digits at the end of the next product that nobody will read */\n''')
rep('''  /* Do the multiply */
  _bc_rec_mul (n1, len1, n2, len2, &pval);
''','''  /* Do the multiply. The digits after PROD_SCALE are cut off below. */
  fn_drop = full_scale - prod_scale;
  if (fn_drop > 0 && len1 + len2 >= FN_MIN && len1 + len2 < 40000)
    _bc_simp_mul (n1, len1, n2, len2, &pval);
  else
    {
      fn_drop = 0;
      _bc_rec_mul (n1, len1, n2, len2, &pval);
    }
  fn_drop = 0;
''')
open(p,'w').write(s)
