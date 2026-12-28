# callers.py IMAGE ADDR... : direct thumb calls (bl/blx/b.w) to addresses inside one image of the shared cache, with the function they are in
import sys,struct,bisect
src=open('csym.py').read().split("C={}")[0].replace("sl=int(sys.argv[1],16)-[a for a,p in L if p.endswith('/libSystem.B.dylib')][0];print('slide',hex(sl))","");exec(src)
b=[a for a,p in L if p.endswith('/'+sys.argv[1])][0];S=syms(b);A=[a for a,_ in S];W={int(x,16)&~1 for x in sys.argv[2:]}
q=v2o(b)+28
for _ in range(U(v2o(b)+16)):
    if U(q)==1:
        for k in range(U(q+48)):
            s=q+56+68*k
            if m[s:s+16].rstrip(b'\0')==b'__text': ta,ts=struct.unpack_from('<2I',m,s+32)
    q+=U(q+4)
o=v2o(ta);d=struct.unpack_from('<%dH'%(ts//2),m,o)
for i in range(len(d)-1):
    x=d[i]
    if x&0xf800==0xf000 and d[i+1]&0x8000 and d[i+1]&0x5000 in(0x5000,0x1000,0x4000):
        y=d[i+1];s=x>>10&1;j1=y>>13&1;j2=y>>11&1;i1=1^j1^s;i2=1^j2^s
        off=(s<<24|i1<<23|i2<<22|(x&0x3ff)<<12|(y&0x7ff)<<1);off-=(1<<25) if s else 0
        pc=ta+2*i+4;t=(pc+off)&~1
        if y&0x5000==0x4000: t=((pc&~3)+off)&~3
        if t in W: k=bisect.bisect(A,ta+2*i)-1;print(hex(ta+2*i),'->',hex(t),S[k][1][:150])
