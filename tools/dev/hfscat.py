import sys,struct,mmap,datetime
from collections import defaultdict,Counter
f=open(sys.argv[1],'rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
v=m[1024:1536];bs=struct.unpack('>I',v[40:44])[0];nxt=struct.unpack('>I',v[64:68])[0]
ext=[struct.unpack('>II',v[272+16+8*i:272+24+8*i]) for i in range(8)]
cat=b''.join(m[s*bs:(s+c)*bs] for s,c in ext if c)
hd=struct.unpack('>HIIIIHHII',cat[14:14+30]);depth,root,leafs,first,last,ns,kl,tn,fn=hd
T=lambda x:(datetime.datetime(1904,1,1)+datetime.timedelta(seconds=x)).strftime('%m-%d %H:%M:%S')
par={};kids=defaultdict(list);thr={};n=first;cnt=0;prevk=None;bad=0;seen=set()
while n and n not in seen:
    seen.add(n);b=cat[n*ns:(n+1)*ns];fl,bl,kind,h,nr=struct.unpack('>IIbBH',b[:12])
    if kind!=-1:print('BAD node',n,kind);break
    off=[struct.unpack('>H',b[ns-2*(i+1):ns-2*i])[0] for i in range(nr+1)]
    for a,e in zip(off,off[1:]):
        r=b[a:e];k=struct.unpack('>H',r[:2])[0];p,nl=struct.unpack('>IH',r[2:8]);nm=r[8:8+2*nl].decode('utf-16-be','replace');d=r[2+k+(k&1):];ty=struct.unpack('>H',d[:2])[0];cnt+=1
        kk=(p,nm.encode('utf-16-be') if True else 0)
        if prevk and (p<prevk[0]):bad+=1
        prevk=kk
        if ty==1:i=struct.unpack('>I',d[8:12])[0];kids[p].append(('d',nm,i,struct.unpack('>I',d[12:16])[0],0));par[i]=(p,nm)
        elif ty==2:i=struct.unpack('>I',d[8:12])[0];kids[p].append(('f',nm,i,struct.unpack('>I',d[12:16])[0],struct.unpack('>Q',d[88:96])[0]));par[i]=(p,nm)
        elif ty in(3,4):thr[p]=(struct.unpack('>I',d[4:8])[0],d[10:10+2*struct.unpack('>H',d[8:10])[0]].decode('utf-16-be','replace'))
    n=fl
def path(i):
    s=[]
    while i in par and i!=2:s.append(par[i][1]);i=par[i][0]
    return '/'+'/'.join(reversed(s))
print('nodesize',ns,'leafrecs',leafs,cnt,'order errs',bad,'nextCNID',nxt,'max id',max(par),'max thread',max(thr))
print('threads without file',[(i,thr[i]) for i in thr if i not in par and i>15][:20]);print('files without thread',[(i,path(i)) for i in par if i not in thr and i>15][:20])
print('newest');[print(T(x[3]),x[2],x[4],path(x[2])) for x in sorted((c for k in kids.values() for c in k),key=lambda c:-c[2])[:40]]
print('dirs holding cpbitmap')
for d,k in kids.items():
    z=[c for c in k if 'cpbitmap' in c[1]]
    if z:
        print('##',path(d),len(k),'entries');[print('  ',T(c[3]),c[2],c[4],repr(c[1])) for c in sorted(z,key=lambda c:c[2])[-24:]]
