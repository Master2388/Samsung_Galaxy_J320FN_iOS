"""seluse.py IMAGE selector ... : functions of one image of the shared cache that load a selector (Thumb movw/movt + add pc -> selref)."""
import sys,struct,re,bisect,subprocess
src=open('tools/symfind.py').read().split("for ")[0]
import mmap
fh=open('cache.bin','rb');m=mmap.mmap(fh.fileno(),0,access=mmap.ACCESS_READ);U=lambda o:struct.unpack_from('<I',m,o)[0]
mo,mc,io,ic=struct.unpack_from('<4I',m,16);maps=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
off=lambda v:next((v-a+o for a,s,o in maps if a<=v<a+s),None)
cs=lambda o:m[o:m.find(b'\0',o)].decode('latin1')
for i in range(ic):
    a=struct.unpack_from('<Q',m,io+32*i)[0]
    if cs(U(io+32*i+24)).split('/')[-1]==sys.argv[1]:break
b=off(a);q=b+28;S={}
for _ in range(U(b+16)):
    if U(q)==1:
        for k in range(U(q+48)):
            r=q+56+68*k;S[m[r:r+16].rstrip(b'\0').decode()]=(U(r+32),U(r+36))
    q+=U(q+4)
want={}
va,n=S['__objc_selrefs'];o=off(va)
for k in range(0,n,4):
    p=off(U(o+k))
    if p and cs(p) in sys.argv[2:]:want[va+k]=cs(p)
va,n=S['__text'];t=m[off(va):off(va)+n]
names=sorted((int(l.split()[0],16),l.split(None,1)[1].strip()) for l in subprocess.run([sys.executable,'-I','tools/symfind.py',sys.argv[1],'.'],capture_output=True,text=True).stdout.splitlines() if l.startswith('0x'))
A=[x for x,_ in names]
for i in range(0,n-4,2):
    h=t[i]|t[i+1]<<8
    if h&0xff78!=0x4478:continue
    rd=(h&7)|(h>>4&8);lo=hi=None
    for j in range(i-2,max(0,i-90),-2):
        w,x=struct.unpack_from('<2H',t,j)
        if x>>8&15!=rd or x&0x8000:continue
        im=(w&15)<<12|(w>>10&1)<<11|(x>>12&7)<<8|x&255
        if w&0xfbf0==0xf240 and lo is None:lo=im
        elif w&0xfbf0==0xf2c0 and hi is None:hi=im
        if lo is not None and hi is not None:break
    if lo is None or hi is None:continue
    v=(lo|hi<<16)+va+i+4&0xffffffff
    if v in want:print(hex(va+i),want[v],'in',names[bisect.bisect(A,va+i)-1][1][:120])
