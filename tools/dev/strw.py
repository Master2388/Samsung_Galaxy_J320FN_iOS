# strw.py IMAGE OFFSET : thumb-2 str.w rX,[rY,#OFFSET] (Y not sp) in one image, with the function they are in
import sys,struct,bisect
src=open('csym.py').read().split("C={}")[0].replace("sl=int(sys.argv[1],16)-[a for a,p in L if p.endswith('/libSystem.B.dylib')][0];print('slide',hex(sl))","");exec(src)
b=[a for a,p in L if p.endswith('/'+sys.argv[1])][0];S=syms(b);A=[a for a,_ in S];off=int(sys.argv[2],0)
q=v2o(b)+28
for _ in range(U(v2o(b)+16)):
    if U(q)==1:
        for k in range(U(q+48)):
            s=q+56+68*k
            if m[s:s+16].rstrip(b'\0')==b'__text': ta,ts=struct.unpack_from('<2I',m,s+32)
    q+=U(q+4)
o=v2o(ta);d=struct.unpack_from('<%dH'%(ts//2),m,o)
for i in range(len(d)-1):
    h=d[i]
    if (h&0xfff0)in(0xf8c0,0xf8d0) and h&15!=13 and d[i+1]&0xfff==off:
        a=ta+2*i;j=bisect.bisect_right(A,a)-1;n=S[j][1]
        if 'altitude' in n: print('st' if h&0x10==0 else 'ld',hex(a),n[:150])
