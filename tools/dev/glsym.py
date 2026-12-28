"""glsym.py addr... : functions of our graphics driver for addresses from a crash note (finds the load address by itself; first two after pc must be return addresses)."""
import struct,sys,subprocess,bisect
from capstone import *
p='../ios-gl/bundle.unstripped';d=open(p,'rb').read();U=lambda o:struct.unpack_from('<I',d,o)[0]
q=28;tx=None
for _ in range(U(16)):
    if U(q)==1:
        for k in range(U(q+48)):
            a=q+56+68*k
            if d[a:a+16].rstrip(b'\0')==b'__text':tx=(U(a+32),U(a+36),U(a+40))
    q+=U(q+4)
va,sz,off=tx
nm=subprocess.run(['nm','-n',p],capture_output=True,text=True).stdout.split('\n')
S=[];N=[]
for l in nm:
    w=l.split()
    if len(w)==3 and w[1] in 'tT':S.append(int(w[0],16)&~1);N.append(w[2])
A=[int(x,16) for x in sys.argv[1:]]
def call(v):   # Thumb BL/BLX right before v?
    o=off+v-va
    if not off+4<=o<=off+sz:return None
    h,l=struct.unpack_from('<2H',d,o-4)
    if h>>11!=0x1e or l&0xc000!=0xc000:
        g=struct.unpack_from('<H',d,o-2)[0]
        return 'reg' if g&0xff87==0x4780 else None
    s=h>>10&1;j1=~((l>>13&1)^s)&1;j2=~((l>>11&1)^s)&1
    m=(s<<24|j1<<23|j2<<22|(h&0x3ff)<<12|(l&0x7ff)<<1);m-=(1<<25) if s else 0
    t=v+m
    if not l>>12&1:t&=~3
    return t
def fn(v):
    i=bisect.bisect_right(S,v)-1;return i
R=[]
for B in range((A[0]-sz-0x100000)&~0xfff,A[0]&~0xfff,0x1000):
    pc=A[0]-B;lr=(A[1]&~1)-B
    if not va<=pc<va+sz:continue
    c1=call(lr)
    if c1 is None:continue
    ups=[(x&~1)-B for x in A[2:]];sc=1
    prev=lr
    for u in ups:
        if not va<=u<va+sz:break
        c=call(u)
        if c is None:sc=-1;break
        if c!='reg' and fn(c)==fn(prev):sc+=3
        prev=u
    if c1!='reg' and fn(c1)==fn(pc):sc+=3
    if sc>0:R.append((sc,B))
R.sort(reverse=True)
for sc,B in R[:3]:
    print('base',hex(B),'score',sc)
    for x in A:
        v=(x&~1)-B
        if va<=v<va+sz:i=fn(v);print('  ',hex(x),N[i],'+%#x'%(v-S[i]))
B=R[0][1];v=A[0]-B
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB);i=fn(v);md.skipdata=True
for z in md.disasm(d[off+S[i]-va:off+S[i]-va+min(v-S[i]+0x20,0x4000)],S[i]):
    if z.address>v-0x40:print('>' if z.address==v else ' ',hex(z.address),z.mnemonic,z.op_str)
