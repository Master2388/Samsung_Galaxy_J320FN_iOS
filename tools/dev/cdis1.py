# cdis.py cache image 'regex of local symbol' : type encodings + annotated disassembly from the shared cache
import mmap,struct,sys,re,bisect
from capstone import *
from capstone.arm import *
f=open(sys.argv[1],'rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
def v2o(v):
    for a,s,o in maps:
        if a<=v<a+s:return v-a+o
def st(o):e=m.find(b'\0',o);return m[o:e].decode('latin1')
def sv(v):o=v2o(v);return st(o) if o is not None else '?'
lso,lss=struct.unpack_from('<QQ',m,72);ln,lnc,ls,lsz,le,lec=struct.unpack_from('<6I',m,lso)
img=None
for i in range(ic):
    a,po=struct.unpack_from('<Q',m,io+32*i)[0],U(io+32*i+24)
    if st(po).endswith('/'+sys.argv[2]):img=v2o(a);break
syms={}
for i in range(lec):
    d,s,n=struct.unpack_from('<3I',m,lso+le+12*i)
    if d==img:
        for k in range(s,s+n):
            q=lso+ln+12*k;v=U(q+8)
            syms[v&~1]=st(lso+ls+U(q))
q=img+28;sects=[]
for _ in range(U(img+16)):
    c,s=U(q),U(q+4)
    if c==1:
        for i in range(U(q+48)):
            z=q+56+68*i;sects.append((m[z:z+16].rstrip(b'\0').decode(),)+struct.unpack_from('<3I',m,z+32))
    if c==2:
        so,ns,sto,_=struct.unpack_from('<4I',m,q+8)
        for k in range(ns):
            z=so+12*k
            if U(z+8) and m[z+4]&0xe==0xe:syms.setdefault(U(z+8)&~1,st(sto+U(z)))
    q+=s
tx=[s for s in sects if s[0]=='__text'][0]
ad=sorted(a for a in syms if tx[1]<=a<tx[1]+tx[2])
rx=re.compile(sys.argv[3]);md=Cs(CS_ARCH_ARM,CS_MODE_THUMB);md.detail=True;md.skipdata=True
con=([s for s in sects if s[0]=='__objc_const'] or [('x',0,0,0)])[0]
def ty(imp):
    b=struct.pack('<I',imp|1)
    for s in sects:
        if s[0] in('__objc_const','__objc_data','__data'):
            o=v2o(s[1]);i=m.find(b,o,o+s[2])
            if i>0:return sv(U(i-4))
def an(v):
    if v&~1 in syms:return syms[v&~1]
    o=v2o(v)
    if o is None:return ''
    for s in sects:
        if s[1]<=v<s[1]+s[2]:
            if s[0]=='__objc_selrefs':return '@sel '+sv(U(o))
            if s[0]=='__cfstring':return '@"%s"'%sv(U(o+8))
            if s[0]=='__cstring':return '"%s"'%st(o)
            if s[0]=='__objc_classrefs':
                c=v2o(U(o));ro=v2o(U(c+16)&~3) if c else None;return 'class '+(sv(U(ro+16)) if ro else '?')
            return s[0]
    return ''
for a in ad:
    if not rx.search(syms[a]):continue
    i=bisect.bisect_right(ad,a);e=ad[i] if i<len(ad) else a+2000;R={}
    print('\n==',hex(a),syms[a],ty(a) if syms[a][0] in '+-' else '')
    if len(sys.argv)>4:continue
    for x in md.disasm(m[v2o(a):v2o(a)+min(e-a,6000)],a):
        n='';o=x.operands if x.id else []
        if x.mnemonic=='movw':R[o[0].reg]=o[1].imm
        elif x.mnemonic=='movt' and o[0].reg in R:R[o[0].reg]=R[o[0].reg]&0xffff|o[1].imm<<16
        elif x.mnemonic=='add' and len(o)==2 and o[1].type==ARM_OP_REG and o[1].reg==ARM_REG_PC and o[0].reg in R:
            R[o[0].reg]=(R[o[0].reg]+x.address+4)&0xffffffff;n=an(R[o[0].reg])
        elif x.mnemonic in('bl','blx','b.w') and o[0].type==ARM_OP_IMM:n=an(o[0].imm) or 'stub'
        if n or x.mnemonic[0]=='b' or x.mnemonic[:2]=='cb' or x.mnemonic[0]=='v' or 'cmp' in x.mnemonic:print('%x %-9s %-26s %s'%(x.address,x.mnemonic,x.op_str,n))
