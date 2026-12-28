# csym.py RUNTIME_ADDR_OF_LIBSYSTEM addr... : image and nearest symbol of shared cache addresses
import mmap,struct,sys,bisect
f=open('cache.bin','rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
st=lambda o:m[o:m.find(b'\0',o)].decode('latin1')
v2o=lambda v:[v-a+o for a,s,o in maps if a<=v<a+s][0]
L=sorted((struct.unpack_from('<Q',m,io+32*i)[0],st(U(io+32*i+24))) for i in range(ic))
sl=int(sys.argv[1],16)-[a for a,p in L if p.endswith('/libSystem.B.dylib')][0];print('slide',hex(sl))
lso=struct.unpack_from('<Q',m,72)[0];ln,lnc,ls,lsz,le,lec=struct.unpack_from('<6I',m,lso)
def syms(base):
    img=v2o(base);S=[]
    for i in range(lec):
        d,s,n=struct.unpack_from('<3I',m,lso+le+12*i)
        if d==img: S+=[(U(lso+ln+12*k+8)&~1,st(lso+ls+U(lso+ln+12*k))) for k in range(s,s+n)]
    q=img+28
    for _ in range(U(img+16)):
        if U(q)==2:
            so,ns,sto=struct.unpack_from('<3I',m,q+8);S+=[(U(so+12*k+8)&~1,st(sto+U(so+12*k))) for k in range(ns) if m[so+12*k+4]&14==14]
        q+=U(q+4)
    return sorted(S)
C={}
for x in sys.argv[2:]:
    v=int(x,16)-sl
    if not any(a<=v<a+s for a,s,o in maps): print(x,'not in cache');continue
    i=bisect.bisect([a for a,_ in L],v)-1;b,p=L[i];s=C.setdefault(b,syms(b));j=bisect.bisect(s,(v&~1,'~'))-1
    print(x,p.split('/')[-1],s[j][1],hex((v&~1)-s[j][0]))
