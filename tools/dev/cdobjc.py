# cdobjc.py cache.bin IMAGE regex : ObjC methods of an image with addresses (class_ro method lists)
import mmap,struct,sys,re
f=open(sys.argv[1],'rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
def v2o(v):
    for a,s,o in maps:
        if a<=v<a+s:return v-a+o
def st(o):
    e=m.find(b'\0',o);return m[o:e].decode('latin1')
for i in range(ic):
    a=struct.unpack_from('<Q',m,io+32*i)[0]
    if st(U(io+32*i+24)).endswith('/'+sys.argv[2]):img=v2o(a);break
q=img+28;sec={}
for _ in range(U(img+16)):
    c,s=U(q),U(q+4)
    if c==1:
        for k in range(U(q+48)):
            z=q+56+68*k;sec[m[z:z+16].rstrip(b'\0').decode()]=struct.unpack_from('<2I',m,z+32)
    q+=s
print({k:(hex(v[0]),v[1]) for k,v in sec.items() if 'text' in k or 'objc_cl' in k})
rx=re.compile(sys.argv[3]);out=[]
a,n=sec['__objc_classlist']
for i in range(n//4):
    c=U(v2o(a)+4*i)
    for sign,cc in(('-',c),('+',U(v2o(c)))):
        ro=v2o(U(v2o(cc)+16)&~3);name=st(v2o(U(ro+16)));ml=U(ro+20)
        if not ml: continue
        o=v2o(ml);es=U(o)&~3
        for k in range(U(o+4)):
            s,t,imp=struct.unpack_from('<3I',m,o+8+es*k);w=f'{sign}[{name} {st(v2o(s))}]'
            if rx.search(w):out.append((imp&~1,w))
for x,w in sorted(out):print(hex(x),w)
