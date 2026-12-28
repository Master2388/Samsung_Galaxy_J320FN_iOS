# sbstack.py LOG [N]: names for the last N stuck stacks of SpringBoard's threads ([J3S] lines); slide from the log's task_threads
import sys,struct,mmap,re
sys.argv=[sys.argv[0]]+sys.argv[1:]
f=open('cache.bin','rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
off=lambda v:next(v-a+o for a,s,o in maps if a<=v<a+s);z=lambda o:m[o:m.find(b'\0',o)].decode('latin1')
imgs=[]
for i in range(ic):
    a=struct.unpack_from('<Q',m,io+32*i)[0];q=off(a)+28;t=sy=None
    for _ in range(U(off(a)+16)):
        c,s=struct.unpack_from('<2I',m,q)
        if c==1 and m[q+8:q+15]==b'__TEXT\0':t=struct.unpack_from('<2I',m,q+24)
        if c==2:sy=struct.unpack_from('<4I',m,q+8)
        q+=s
    imgs.append((t[0],t[0]+t[1],z(U(io+32*i+24)).split('/')[-1],sy,off(a)))
lo=struct.unpack_from('<Q',m,72)[0];no,nc,so,ss,eo,ec=struct.unpack_from('<6I',m,lo);C={}
def syms(im):
    if im[2] in C:return C[im[2]]
    S=[]
    def scan(b,n,st):
        for i in range(n):
            x,t,_,_,a=struct.unpack_from('<IBBHI',m,b+12*i)
            if t&0xe==0xe and not t&0xe0:
                k=z(st+x)
                if k!='<redacted>':S.append((a&~1,k))
    scan(im[3][0],im[3][1],im[3][2])
    for i in range(ec):
        a,s,c=struct.unpack_from('<3I',m,lo+eo+12*i)
        if a==im[4]:scan(lo+no+12*s,c,lo+so)
    C[im[2]]=sorted(S);return C[im[2]]
k=next(i for i in imgs if i[2]=='libsystem_kernel.dylib');tt=next(a for a,n in syms(k) if n=='_task_threads')
L=open(sys.argv[1],errors='replace').read().split('\n')
sl=(int(next(re.search(r'task_threads=(0x\w+)',l)[1] for l in L if 'task_threads=' in l),16)&~1)-tt;print('slide',hex(sl))
for l in [x for x in L if x.startswith('[J3S] th=')][-int(sys.argv[2]) if len(sys.argv)>2 else -1:]:
    print(l[:14])
    for w in re.findall(r'0x[0-9a-f]{8}',l):
        v=(int(w,16)&~1)-sl;i=next((x for x in imgs if x[0]<=v<x[1]),None)
        if i:
            b=[s for s in syms(i) if s[0]<=v];print('  ',w,i[2],b[-1][1][:110] if b else '?','+%x'%(v-b[-1][0]) if b else '')
        else:print('  ',w,'SpringBoard itself or other')
