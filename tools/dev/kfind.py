# kfind.py REGEX: kernel symbols by name; kfind.py -d NAME [LEN]: disassembly with names of called functions and literal values
import sys,re
A0=sys.argv[:];sys.argv=['x'];src=open('tools/ksym.py').read().split("\nif __name__=='__main__'")[0]
exec(src);sys.argv=A0
import capstone
U=lambda a:struct.unpack_from('<I',d,off(a))[0]
if sys.argv[1]!='-d':
    for a in A:
        if re.search(sys.argv[1],S[a]):print(hex(a),S[a])
    sys.exit()
B={v:k for k,v in S.items()};a=B[sys.argv[2]] if sys.argv[2] in B else int(sys.argv[2],16)
import bisect
i=bisect.bisect(A,a);n=int(sys.argv[3],0) if len(sys.argv)>3 else A[i]-a
c=capstone.Cs(capstone.CS_ARCH_ARM,capstone.CS_MODE_THUMB);c.skipdata=True;R={}
for x in c.disasm(d[off(a):off(a)+n],a):
    t='';m=re.match(r'#0x([0-9a-f]+)$',x.op_str)
    if m and x.mnemonic.startswith('bl'):t=name(int(m[1],16))
    m=re.match(r'(\w+), #(0x\w+|\d+)$',x.op_str)
    if m and x.mnemonic=='movw':R[m[1]]=int(m[2],0)
    if m and x.mnemonic=='movt':
        R[m[1]]=R.get(m[1],0)&0xffff|int(m[2],0)<<16;t=hex(R[m[1]])
    m=re.match(r'(\w+), pc$',x.op_str)
    if m and x.mnemonic=='add' and m[1] in R:
        v=R[m[1]]+x.address+4&0xffffffff;t=name(v) if v>=0x80000000 else hex(v);R[m[1]]=v
        try:t+=' -> '+name(U(v)) if v&3==0 and U(v)>=0x80001000 else ''
        except Exception:pass
    print(f'{x.address:x} {x.mnemonic} {x.op_str}',('  ; '+t) if t else '')
