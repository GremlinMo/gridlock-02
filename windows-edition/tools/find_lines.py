# Collects everything anybody says in the game out of the source: who <tab> text.   python find_lines.py <source folder> <output of list_lines.exe> <result.tsv>
import re,sys,glob
src,fixed,out=sys.argv[1:4]; T={}
for p in sorted(glob.glob(src+'/gridlock*.?pp')): T[p]=open(p,encoding='utf-8').read()
LIT=re.compile(r'"((?:[^"\\\n]|\\.)*)"'); GLUE=re.compile(r'"((?:[^"\\\n]|\\.)*)"(?:\s*"((?:[^"\\\n]|\\.)*)")*')
def un(s): return s.replace('\\"','"').replace("\\'","'").replace('\\n','\n').replace('\\\\','\\')
def lits(s): return [un(''.join(LIT.findall(m.group(0)))) for m in GLUE.finditer(s)]
def body(t,i):                                             # from an opening bracket to the one that closes it
    o=t[i]; c={'(':')','{':'}'}[o]; d=0; q=False; j=i
    while j<len(t):
        ch=t[j]
        if q:
            if ch=='\\': j+=1
            elif ch=='"': q=False
        elif ch=='"': q=True
        elif ch==o: d+=1
        elif ch==c:
            d-=1
            if not d: return t[i+1:j]
        j+=1
    return ''
L=[]
def add(w,s):
    if re.search('[A-Za-z]{2}',s) and '%' not in s and (w,s) not in seen: seen.add((w,s)); L.append((w,s))
seen=set()
for l in open(fixed,encoding='utf-8'):
    a=l.rstrip('\r\n').split('\t')
    if len(a)==2: add(*a)
for p,t in T.items():
    for m in re.finditer(r'\bSAY\((L_\w+),',t): [add('street',s) for s in lits(body(t,m.start()+3))]
    for m in re.finditer(r'\{(C_[A-Z]+),\s*(?=")',t): [add(m.group(1)[2:].lower(),s) for s in lits(body(t,m.start()))[:1]]
    for m in re.finditer(r'\b(?:say|phone)\((C_[A-Z]+),',t): [add(m.group(1)[2:].lower(),s) for s in lits(body(t,m.start()+t[m.start():].index('(')))]
    for m in re.finditer(r'gDash\.talk\(\s*"([A-Z0-9 ]+)"\s*,',t):
        a=lits(body(t,m.start()+10)); [add(a[0].lower(),s) for s in a[1:] if len(s)>6]
    for m in re.finditer(r'(?:\.|->)say = ([^;]*);',t): [add('street',s) for s in lits(m.group(1))]
    for m in re.finditer(r'\btell\(',t) if 'gridlock_files' not in p else []: [add('clerk',s) for s in lits(body(t,m.end()-1))]
    for m in re.finditer(r'//\s*voice:\s*(\w+)[^\n]*\n[^=\n]*=\s*(?=\{)',t): [add(m.group(1),s) for s in lits(body(t,m.end()))]
# lists of sentences without a name in the source: something they contain, and whose they are
for who,mark in [('driver','This look like a ski lift'),('dispatch','All units, disturbance reported'),('murray','Never raced. It says so'),('vic','CUT! Beautiful fall'),('lorraine','You heard that? That was a man'),
                 ('fare','No, the OTHER scenic route'),('fare','That was a mailbox!'),('lorraine',"go to a good home, hon"),('street',"THAT'S IT! Come here!"),('street','Some of us are shopping.'),
                 ('street',"don't lick the merchandise"),('street',"You're gonna be fine."),('street',"Who's a good boy? You are."),('street','Do they gift-wrap these?')]:
    n=0
    for t in T.values():
        i=t.find(mark)
        if i<0: continue
        j=t.rfind('= {',0,i)+2; n+=1; [add(who,s) for s in lits(body(t,j)) if s!='A']
    if n!=1: print('look at',mark,n)
for s in ['Roadblock is up ahead of him.','Stop the car.']: add('dispatch',s)
add('rival',"Letters. Miss a trick, take one. Spell GRIND and you're done.")
L[:]=[(('you' if w=='dex' else 'street' if w=='clerk' else w),s) for w,s in L if s not in ('All units, resume patrol.',)]
q=set(); L[:]=[x for x in L if not (x in q or q.add(x))]
open(out,'w',encoding='utf-8',newline='\n').write(''.join(f'{w}\t{s}\n' for w,s in L))
from collections import Counter; print(len(L),Counter(w for w,_ in L))
