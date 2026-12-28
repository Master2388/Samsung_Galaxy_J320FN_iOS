# Reads the sensor descriptions out of Samsung's camera library (stays on the Mac).
import struct,sys
d=open(sys.argv[1],'rb').read()
U=lambda o:struct.unpack_from('<I',d,o)[0]
pho,=struct.unpack_from('<I',d,28);pe,pn=struct.unpack_from('<2H',d,42)
L=[struct.unpack_from('<8I',d,pho+pe*i) for i in range(pn)];L=[p for p in L if p[0]==1]
def off(v):
    for p in L:
        if p[2]<=v<p[2]+p[4]:return p[1]+v-p[2]
def txt(v):
    o=off(v)
    if o is None:return None
    s=d[o:o+24].split(b'\0')[0]
    return s.decode() if len(s)>3 and all(32<=c<127 for c in s) else None
for name,a in(('s5k4h5yc',0x585798),('s5k4h5yc_jsl',0x135300c),('s5k5e3yx',0x1118ff0)):
    print('==',name);o=off(a);w=[U(o+4*i) for i in range(35)]
    for i,x in enumerate(w):
        q=off(x) if x>0x1000 else None
        print(f'{4*i:02x} {x:08x}',(txt(x) or ' '.join('%08x'%U(q+4*j) for j in range(8))) if q else '')
