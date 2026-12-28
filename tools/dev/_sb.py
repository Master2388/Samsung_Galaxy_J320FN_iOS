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
