# rilsym.py list REGEX | dis REGEX [MAXLEN]: Samsung's libsec-ril.so on the Mac, with names of called functions and strings
import struct,re,sys,capstone,bisect
d=open(__file__.rsplit('/tools/',1)[0]+'/cell/dl/libsec-ril.so','rb').read()
sh,=struct.unpack_from('<I',d,32);es,n,sx=struct.unpack_from('<3H',d,46)
S=[struct.unpack_from('<10I',d,sh+es*i) for i in range(n)]
nm=lambda b,o:d[b+o:d.find(b'\0',b+o)].decode()
sy=[];rel={}
for s in S:
    if s[1]==11:
        st=S[s[6]][4]
        for i in range(s[5]//16):sy.append((nm(st,struct.unpack_from('<I',d,s[4]+16*i)[0]),)+struct.unpack_from('<2I',d,s[4]+16*i+4))
adr={}
for k,a,z in sy:
    if a:adr.setdefault(a&~1,k)
if sys.argv[1]=='list':
    for k,a,z in sorted(sy):
        if a and re.search(sys.argv[2],k):print(hex(a&~1),z,k)
    sys.exit()
c=capstone.Cs(capstone.CS_ARCH_ARM,capstone.CS_MODE_THUMB);c.skipdata=True
for k,a,z in sorted(set(sy)):
    if a and z and re.search(sys.argv[2],k):
        a&=~1;print('==',k,z);lit={}
        for i in c.disasm(d[a:a+min(z,int(sys.argv[3]) if len(sys.argv)>3 else 400)],a):
            t='';m=re.match(r'#0x([0-9a-f]+)$',i.op_str)
            if m and i.mnemonic.startswith('bl'):t=adr.get(int(m[1],16),'')
            m=re.match(r'(r\d+|ip|lr), \[pc, #(0x\w+|\d+)\]',i.op_str)
            if m:q=(i.address+4&~3)+int(m[2],0);lit[m[1]]=struct.unpack_from('<I',d,q)[0]
            m=re.match(r'(r\d+), pc$',i.op_str)
            if m and m[1] in lit:
                q=i.address+4+lit[m[1]]&0xffffffff
                if q<len(d):
                    s=d[q:q+70].split(b'\0')[0]
                    if len(s)>3 and all(31<x<127 for x in s):t='"'+s.decode()+'"'
            print(f'{i.address:x} {i.mnemonic} {i.op_str}',('  ; '+t[:90]) if t else '')
