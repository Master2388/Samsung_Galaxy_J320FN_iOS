"""sbsel.py MACHO REGEX [LEN] : ObjC methods of a 32-bit program whose name matches, with the selectors and strings they use (Thumb)."""
import struct,sys,re
from capstone import *
d=open(sys.argv[1],'rb').read()
if d[:4]==b'\xca\xfe\xba\xbe':
    n=struct.unpack('>I',d[4:8])[0]
    for i in range(n):
        c,s,o,z,_=struct.unpack('>5I',d[8+20*i:28+20*i])
        if c==12:d=d[o:o+z];break
U=lambda o:struct.unpack_from('<I',d,o)[0]
seg=[];sec={};q=28
for _ in range(U(16)):
    c,l=U(q),U(q+4)
    if c==1:
        seg.append((U(q+24),U(q+28),U(q+32),U(q+36)))
        for k in range(U(q+48)):
            r=q+56+68*k;sec[d[r:r+16].rstrip(b'\0').decode()]=(U(r+32),U(r+36),U(r+40))
    q+=l
def off(v):
    for a,s,o,fs in seg:
        if a<=v<a+fs:return v-a+o
def text(v):
    o=off(v)
    if o is None:return
    e=d.find(b'\0',o,o+200);b=d[o:e] if e>0 else b''
    return b.decode() if len(b)>1 and all(32<=c<127 for c in b) else None
def what(v):
    t=text(v)
    if t:return repr(t)
    o=off(v)
    if o is None:return
    p=U(o);t=text(p)
    if t:return '&'+repr(t)
    q=off(p)
    if q is None:return 'num %#x'%p
    if q+12<len(d) and off(U(q+8)):
        t=text(U(q+8))
        if t:return 'cfstr '+repr(t)
M={}
a,s,o=sec['__objc_classlist']
for i in range(0,s,4):
    c=off(U(o+i))
    for meta in(0,1):
        k=c if not meta else off(U(c))
        if k is None:continue
        ro=off(U(k+16)&~3)
        if ro is None:continue
        nm=text(U(ro+16));ml=off(U(ro+20))
        if not ml:continue
        for j in range(U(ml+4)):
            z=ml+8+12*j;M[U(z+8)&~1]=('+' if meta else '-')+'['+str(nm)+' '+str(text(U(z)))+']'
S=sorted(M);D=Cs(CS_ARCH_ARM,CS_MODE_THUMB);D.skipdata=True
for n,a in enumerate(S):
    if not re.search(sys.argv[2],M[a]):continue
    ln=min(int(sys.argv[3],0) if len(sys.argv)>3 else 0x400,(S[n+1]-a) if n+1<len(S) else 0x400);R={};print('==',hex(a),M[a])
    for i in D.disasm(d[off(a):off(a)+ln],a):
        s=i.op_str.replace(',','').split();mn=i.mnemonic.replace('.w','')
        if mn=='movw':R[s[0]]=int(s[1][1:],0);continue
        if mn=='movt':R[s[0]]=R.get(s[0],0)&0xffff|int(s[1][1:],0)<<16;continue
        if mn=='add' and len(s)==2 and s[1]=='pc' and s[0] in R:
            v=(R.pop(s[0])+i.address+4)&0xffffffff;print('  %05x %s = %s'%(i.address&0xfffff,s[0],what(v) or hex(v)));continue
        if s and s[0] in R and not mn.startswith(('str','cmp')):R.pop(s[0])
        if mn[0]=='b' and mn not in('bic','bfi','bl','blx') or mn.startswith(('cb','cmp','tst','vcmp','vldr','vmov')) or mn in('movs','mov') and '#' in i.op_str:print('  %05x %s %s'%(i.address&0xfffff,i.mnemonic,i.op_str))
