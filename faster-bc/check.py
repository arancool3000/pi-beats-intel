# check.py NEW OLD SEED SECONDS : random sums through both programs, answers must be the same to the last digit
import random,subprocess,sys,time
new,old,seed,secs=sys.argv[1],sys.argv[2],int(sys.argv[3]),float(sys.argv[4])
R=random.Random(seed); end=time.time()+secs; n=0; bad=0; env={'BC_LINE_LENGTH':'0','PATH':'/usr/bin'}
def num(m):
    k=R.choice([1,2,8,9,10,17,18,19,23,24,25,26,27,28,36,45,54,R.randint(1,m),R.randint(1,m)])
    f=R.randrange(7)
    if f==0: s='9'*k
    elif f==1: s='1'+'0'*(k-1)
    elif f==2: s=''.join(R.choice(['000000000','999999999','000000001','999999998','500000000','499999999']) for _ in range(k//9+1))
    elif f==3: s=R.choice('123456789')+'0'*R.randint(0,k)+''.join(R.choice('0123456789') for _ in range(R.randint(1,k)))
    else: s=''.join(R.choice('0123456789') for _ in range(k))
    c=R.randrange(4)
    if c==0: p=R.randint(0,len(s)); s=s[:p]+'.'+s[p:]
    elif c==1: s='.'+'0'*R.randint(0,30)+s
    return ('-' if R.random()<.2 else '')+s
while time.time()<end:
    L=[]; m=R.choice([30,60,200,700]) if n%40 else 7000
    for _ in range(300 if m<7000 else 3):
        a,b=num(m),num(m); sc=R.choice([0,1,5,9,18,20,27,50,R.randint(0,m)])
        if R.random()<.25:	# products that end up a hair under or over a round number: a wrong carry would show here
            j,K=R.randint(24,300),R.randint(60,700); d=R.randrange(10**(j-1),10**j); c=10**K//d+R.choice([0,0,1,2,-1])
            if c>10**24: a,b='.'+'0'*R.randint(0,9)+str(c),'.'+str(d); L.append(f'scale={R.randint(0,len(a))}'); L.append(f'({a})*({b})'); continue
        o=R.choice(['*','*','/','/','%','q','^','s'])
        L.append(f'scale={sc}')
        if o=='q' : L.append(f'a={a};b={b};if(b!=0){{q=a/b;q;a-q*b}}')
        elif o=='^': L.append(f'({a[:40].rstrip("-.") or 1})^{R.randint(0,25)}')
        elif o=='s': L.append(f'sqrt({a.lstrip("-")[:300]})')
        elif o=='*': L.append(f'({a})*({b})')
        else: L.append(f'b={b};if(b!=0)({a}){o}b')
    if m<700: L+=[f'scale={R.randint(1,90)}',f'e({R.uniform(-9,9):.6f})',f'l({R.uniform(.01,99):.6f})',f's({R.uniform(-9,9):.6f})',f'a({R.uniform(-9,9):.6f})',f'j({R.randint(0,5)},{R.uniform(0,9):.4f})']
    t='\n'.join(L)+'\nquit\n'
    r=[subprocess.run([x,'-lq'],input=t,capture_output=True,text=True,env=env) for x in (new,old)]
    n+=1
    if (r[0].stdout,r[0].stderr.replace(new,''),r[0].returncode)!=(r[1].stdout,r[1].stderr.replace(old,''),r[1].returncode):
        bad+=1; open(f'bad{seed}.txt','w').write(t); print('DIFFERENT',seed,n,r[0].stderr[:600]); break
print(f'seed {seed}: {n} programs, about {n*300} sums, {bad} different, {len(r[0].stdout)} bytes in the last')
