# ksym.py: names of the kernel functions behind the key store's import stubs; ksym.py ADDR...: nearest symbol
import struct,sys,re,bisect
exec(open('tools/kdis.py').read().split("if __name__=='__main__'")[0])
n=struct.unpack_from('<I',d,16)[0];q=28;S={}
for _ in range(n):
    c,z=struct.unpack_from('<II',d,q)
    if c==2:
        so,ns,sto,_=struct.unpack_from('<4I',d,q+8)
        for k in range(ns):
            x,t,_,_,v=struct.unpack_from('<IBBHI',d,so+12*k)
            if t&0xe==0xe and not t&0xe0:S[v&~1]=d[sto+x:d.find(b'\0',sto+x)].decode()
    q+=z
A=sorted(S)
def name(v):
    v&=~1;i=bisect.bisect(A,v)-1
    return S[A[i]]+('+%#x'%(v-A[i]) if v-A[i] else '') if i>=0 else hex(v)
def stub(a):
    h=struct.unpack_from('<4H',d,off(a))
    imm=(h[0]&15)<<12|(h[0]>>10&1)<<11|(h[1]>>12&7)<<8|h[1]&255
    p=a+8+4+imm;v=struct.unpack_from('<I',d,off(p))[0];return v
if __name__=='__main__':
    if len(sys.argv)>1:
        for x in sys.argv[1:]:print(x,name(int(x,16)))
    else:
        a=0x80fb66f4
        while a<0x80fb7000:
            try:v=stub(a);print(hex(a),hex(v),name(v))
            except Exception:pass
            a+=16
