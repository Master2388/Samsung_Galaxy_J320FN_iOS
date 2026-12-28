"""tl.py DIR FROM_MS TO_MS: both programs' timelines merged.  tl.py DIR stat [FROM TO]: numbers."""
import re,sys,collections
D=sys.argv[1]
def rd(f,who):
    o=[]
    for l in open(f'{D}/{f}',errors='ignore'):
        if not l.startswith('[TL] '):continue
        p=l.split();t0=int(p[1])
        for x in p[2:]:
            m=re.match(r'(.)([0-9a-f]*)\+(-?\d+)$',x)
            if m:o.append((t0+int(m[3]),who,m[1],m[2]))
    return o
M=rd('8900_j3gl.log','M');B=rd('2464_backboardd.log','B')
if sys.argv[2]!='stat':
    a,b=map(int,sys.argv[2:4])
    for t,w,c,v in sorted((e for e in M+B if a<=e[0]<=b),key=lambda e:e[0]):print(t-a,('          ' if w=='B' else '')+w,c+v)
    sys.exit()
q=lambda l:(lambda s:f'n {len(s)} median {s[len(s)//2]} 90% {s[len(s)*9//10]}' if s else '-')(sorted(l))
r=[int(x) for x in sys.argv[3:5]] or [0,1<<40]
M=[e for e in M if r[0]<=e[0]<=r[1]];B=[e for e in B if r[0]<=e[0]<=r[1]]
H=[(t,v) for t,_,c,v in M if c=='H'];T=[(t,v) for t,_,c,v in B if c=='T'];V=[t for t,_,c,_ in B if c=='V']
print('H to H',q([b[0]-a[0] for a,b in zip(H,H[1:]) if b[0]-a[0]<250]))
P=0;fg=[];ph=[];hf=[];last=None
for t,_,c,v in M:
    if c=='F':f=t; hf+= [t-last] if last and t-last<250 else []
    if c=='G':fg.append(t-f)
    if c=='H':last=t
print('H to next F (Maps not drawing)',q(hf));print('F to G (free picture)',q(fg))
import bisect
ht=[];nt=0;tv=[]
for i,(t,v) in enumerate(H):
    e=H[i+1][0] if i+1<len(H) else t+250
    x=[u for u,w in T if w==v and t<=u<=t+250]
    if x: ht.append(x[0]-t);k=bisect.bisect(V,x[0]);tv+= [V[k]-x[0]] if k<len(V) else []
    else: nt+=1
print('H to taken by the screen',q(ht),'never taken',nt);print('taken to on the panel',q(tv))
print('V to V',q([b-a for a,b in zip(V,V[1:]) if b-a<250]))
st=collections.Counter();
for S,n in((M,'Maps'),(B,'screen')):
    st=collections.Counter();s=[(t,v) for t,_,c,v in S if c=='s']
    for (a,v),(b,_) in zip(s,s[1:]):
        if b-a<250:st[v or '0']+=b-a
    z=sum(st.values()) or 1;print(n,' '.join(f'{k}:{x*100//z}%' for k,x in st.most_common(9)))
