"""kdis.py segs | find TEXT | xref ADDR LO HI | ADDR LEN ...: read the iPhone's kernel (fw/kernelcache.n94.macho)."""
import struct,sys
from capstone import *
d=open('../../fw/kernelcache.n94.macho','rb').read()
segs=[];o=28
for _ in range(struct.unpack_from('<I',d,16)[0]):
    c,s=struct.unpack_from('<2I',d,o)
    if c==1:
        n=d[o+8:o+24].rstrip(b'\0').decode();va,vs,fo,fs=struct.unpack_from('<4I',d,o+24);segs.append((n,va,vs,fo,fs))
    o+=s
def off(v):
    for n,va,vs,fo,fs in segs:
        if va<=v<va+fs:return v-va+fo
D=Cs(CS_ARCH_ARM,CS_MODE_THUMB);D.skipdata=True
def dis(a,n):
    o=off(a);regs={}
    for i in D.disasm(d[o:o+n],a):
        t=''
        if i.mnemonic in('movw','movt'):
            r,v=i.op_str.split(', #');v=int(v,0);regs[r]=(regs.get(r,0)&0xffff|v<<16) if i.mnemonic=='movt' else v
        elif i.mnemonic=='add' and i.op_str.endswith(', pc'):
            r=i.op_str.split(',')[0]
            if r in regs:
                regs[r]=(regs[r]+i.address+4)&0xffffffff;q=off(regs[r]);t='= %#x'%regs[r]
                if q:
                    s=d[q:q+80].split(b'\0')[0]
                    if len(s)>3 and all(32<=c<127 or c==10 for c in s):t+=' "%s"'%s.decode()
        print('%x %s %s %s'%(i.address,i.mnemonic,i.op_str,t))
if __name__=='__main__':
    if sys.argv[1]=='segs':
        for s in segs:print(s[0],*map(hex,s[1:]))
    elif sys.argv[1]=='find':
        s=sys.argv[2].encode();p=-1
        while (p:=d.find(s,p+1))>=0:
            for n,va,vs,fo,fs in segs:
                if fo<=p<fo+fs:print(n,hex(p-fo+va),d[p:p+90].split(b'\0')[0])
    elif sys.argv[1]=='xref':
        w,lo,hi=(int(x,16) for x in sys.argv[2:5]);import io,contextlib
        f=io.StringIO()
        a=lo
        while a<hi:
            with contextlib.redirect_stdout(f):dis(a,min(0x4000,hi-a))
            a+=0x4000
        print('\n'.join(l for l in f.getvalue().split('\n') if '= %#x'%w in l or ' #%#x'%w in l))
    else:
        for k in range(1,len(sys.argv),2):print('==',sys.argv[k]);dis(int(sys.argv[k],16),int(sys.argv[k+1],0))
