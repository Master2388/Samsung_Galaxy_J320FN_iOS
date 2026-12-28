"""csel.py ADDR LEN [...]: code of the shared cache as a list of what it uses: selectors, ivars, classes, strings, calls, branches (Thumb, slide 0)."""
import mmap,struct,sys,re
from capstone import *
fh=open('cache.bin','rb');m=mmap.mmap(fh.fileno(),0,access=mmap.ACCESS_READ);U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc=struct.unpack_from('<2I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
def off(v):
    for a,s,o in maps:
        if a<=v<a+s:return v-a+o
def text(v):
    o=off(v)
    if o is None:return None
    e=m.find(b'\0',o,o+160);b=m[o:e] if e>0 else b''
    return b.decode() if b and all(32<=c<127 for c in b) else None
def what(v):
    t=text(v)
    if t and len(t)>2:return repr(t)
    o=off(v)
    if o is None:return
    p=U(o);t=text(p)
    if t and len(t)>2:return '&'+repr(t)
    q=off(p)
    if q is None:return 'ivar/num %#x'%p if p<4096 else None
    if q%4==0:
        t=text(U(q+8)) if off(U(q+8)) else None
        if t and len(t)>1:return 'cfstr '+repr(t)
        d=off(U(q+16)&~3) if q%4==0 else None
        if d is not None:
            t=text(U(d+16)) if off(U(d+16)) else None
            if t and len(t)>3:return 'class '+t
        t=text(U(q)) if off(U(q)) else None
        if t and len(t)>2:return '&&'+repr(t)
D=Cs(CS_ARCH_ARM,CS_MODE_THUMB);D.skipdata=True
for k in range(1,len(sys.argv),2):
    a,n=int(sys.argv[k],16),int(sys.argv[k+1],0);R={};print('==',hex(a))
    for i in D.disasm(m[off(a):off(a)+n],a):
        s=i.op_str.replace(',','').split();mn=i.mnemonic.replace('.w','')
        if mn=='movw':R[s[0]]=int(s[1][1:],0);continue
        if mn=='movt':R[s[0]]=R.get(s[0],0)&0xffff|int(s[1][1:],0)<<16;continue
        if mn=='add' and len(s)==2 and s[1]=='pc' and s[0] in R:
            v=(R.pop(s[0])+i.address+4)&0xffffffff;w=what(v);print('  %04x %s = %s'%(i.address&0xffff,s[0],w or hex(v)));continue
        if s and s[0] in R and not mn.startswith(('str','cmp')):R.pop(s[0])
        if mn[0]=='b' and mn not in('bic','bfi') or mn.startswith(('cb','cmp','tst','it','tb')) or mn in('movs','mov') and '#' in i.op_str or mn.startswith(('strb','ldrb')):print('  %04x %s %s'%(i.address&0xffff,i.mnemonic,i.op_str))
