"""Inserts comments in src/<prog>/<prog>.c from a text file: python3 -I tools/add_comments.py SPEC.txt ...

    @main f_UpdateTombaJumpAction
    ^Comment above the function (skipped when it has one).
    case 1: => goes after the label; case labels are looked for at indent level 1 of the function
    3|case 0: => the same at level 3
    if (tomba->x) => goes on its own line above the first line that starts with this text

The anchors of a function are looked for in order, each after the one before. Nothing is written if one is missing.
"""
import os
import re
import sys
import textwrap

os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
def wrap(t,ind=''):
    one=f'{ind}/* {t} */'
    if len(one)<=112: return one
    ls=textwrap.wrap(t,112-len(ind)-3)
    if len(ind)+3+len(ls[-1])+3>112: ls=textwrap.wrap(t,112-len(ind)-6)
    return '\n'.join([f'{ind}/* {ls[0]}']+[f'{ind} * {l}' for l in ls[1:]])+' */'
S={};bad=0;ntop=nin=0
def cur(p):
    if p not in S: S[p]=open(f'src/{p}/{p}.c').read()
    return S[p]
for sp in sys.argv[1:]:
    secs=re.split(r'(?m)^@',open(sp).read())[1:]
    for sec in secs:
        L=[l for l in sec.split('\n') if l.strip()]
        p,n=L[0].split()
        s=cur(p)
        m=re.search(r'(?m)^(?!extern|return|typedef)[A-Za-z_][\w \*]*[ \*]%s\([^;{}]*\)\s*\{\n[\s\S]*?^\}'%n,s)
        if not m: print('NOFUNC',n);bad+=1;continue
        body=m[0].split('\n'); pos=0; top=''
        for l in L[1:]:
            if l[0]=='^':
                prev=s[:m.start()].rstrip('\n')
                if prev.endswith('*/') and s[len(prev):m.start()]=='\n': print('HASTOP',n)
                else: top=wrap(l[1:].strip())+'\n'; ntop+=1
                continue
            a,_,c=l.partition(' => ')
            if not c: print('BADLINE',n,l);bad+=1;continue
            mm=re.match(r'(\d)\|(.*)',a); lev=None
            if mm: lev=int(mm[1]);a=mm[2]
            elif re.match(r'(case |default)',a): lev=1
            for i in range(pos,len(body)):
                b=body[i]; st=b.strip()
                if st.startswith(a) and (lev is None or len(b)-len(b.lstrip())==lev*4): break
            else: print('NOANCHOR',n,'|',a);bad+=1;continue
            ind=body[i][:len(body[i])-len(body[i].lstrip())]
            t=body[i]+f' /* {c} */'
            if re.match(r'(case |default)',a) and body[i].rstrip().endswith(':') and len(t)<=112: body[i]=t;pos=i+1
            elif st.startswith('}'):
                w=wrap(c,ind+'    ').split('\n'); body[i+1:i+1]=w; pos=i+1+len(w)
            else:
                body[i:i]=wrap(c,ind).split('\n'); pos=i+len(wrap(c,ind).split('\n'))+1
            nin+=1
        S[p]=s[:m.start()]+top+'\n'.join(body)+s[m.end():]
if bad: print('bad',bad,'NOT WRITTEN');sys.exit(1)
for p,s in S.items(): open(f'src/{p}/{p}.c','w').write(s)
print('top',ntop,'inner',nin)
