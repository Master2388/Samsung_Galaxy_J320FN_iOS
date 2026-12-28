# fieldw.py IMAGE OFFSET : thumb strb.w rX,[rY,#OFFSET] in one image, with the function they are in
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
    x,y=d[i],d[i+1]
    if x&0xfff0 in(0xf880,0xf890) and y&0xfff==off:
        k=bisect.bisect(A,ta+2*i)-1;n=S[k][1]
        if 'altitude' in n or 'karo' in n: print(hex(ta+2*i),'write' if x&0xfff0==0xf880 else 'read','r%d,[r%d]'%(y>>12,x&15),n[:140])
