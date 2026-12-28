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
		     (unsigned char *) (*prod)->n_value);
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
open(p,'w').write(s)
