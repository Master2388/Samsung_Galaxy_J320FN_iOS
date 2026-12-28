"""symfind.py image regex: local and exported symbols of one library in the dyld cache (slide 0)."""
import struct,sys,re
d=open('cache.bin','rb').read();U=lambda o:struct.unpack_from('<I',d,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',d,16);maps=[struct.unpack_from('<3Q2I',d,mo+32*i) for i in range(mc)]
off=lambda v:next((v-a+f for a,s,f,_,_ in maps if a<=v<a+s),None)
cs=lambda o:d[o:d.index(b'\0',o)].decode('latin1')
lso,_=struct.unpack_from('<2Q',d,72);nl,nn,so,ss,eo,en=struct.unpack_from('<6I',d,lso)
for i in range(ic):
    a,_,_,p,_=struct.unpack_from('<3Q2I',d,io+32*i)
    if cs(p).split('/')[-1]!=sys.argv[1]:continue
    o=off(a);r=re.compile(sys.argv[2]);S={}
    for k in range(en):
        x,s,n=struct.unpack_from('<3I',d,lso+eo+12*k)
        if x==o:
            for z in range(s,s+n):
                q=lso+nl+12*z;S[cs(lso+so+U(q))]=U(q+8)
    for n,v in sorted(S.items(),key=lambda t:t[1]):
        if r.search(n):print(hex(v),n[:140])
