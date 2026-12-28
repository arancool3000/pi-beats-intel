import sys
p=sys.argv[1]; s=open(p).read()
def rep(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
rep('#define MUL_BASE_DIGITS 80\n','#define MUL_BASE_DIGITS 6000\t/* was 80: the plain multiply is fast now */\n')
rep('/* Multiply utility routines */\n','#include "fastnum.h"\n\n/* Multiply utility routines */\n')
rep('''  *prod = bc_new_num (prodlen, 0);

  n1end =''','''  *prod = bc_new_num (prodlen, 0);

  if (n1len >= FN_MIN && n2len >= FN_MIN)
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
  if (fn_drop > 0 && len1 >= FN_MIN && len2 >= FN_MIN && len1 + len2 < 40000)
    _bc_simp_mul (n1, len1, n2, len2, &pval);
  else
    {
      fn_drop = 0;
      _bc_rec_mul (n1, len1, n2, len2, &pval);
    }
  fn_drop = 0;
''')
open(p,'w').write(s)
