# Independent check: walk catalog+extents+attributes, rebuild the bitmap and compare; list files with hashes
import struct,sys,hashlib
def check(path):
    f=open(path,'rb');f.seek(1024);h=f.read(512);bs,tb,fb=struct.unpack_from('>3I',h,40)
    f.seek(0,2);size=f.tell();f.seek(size-1024);alt=f.read(512);assert size==tb*bs,(size,tb*bs)
    ex=lambda b,o,n=8:[e for e in(struct.unpack_from('>2I',b,o+8*k) for k in range(n)) if e[1]]
    rd=lambda e:b''.join((f.seek(s*bs),f.read(c*bs))[1] for s,c in e)
    own=bytearray(tb);dup=0
    def mark(e):
        nonlocal dup
        for s,c in e:
            assert s+c<=tb
            for i in range(s,s+c):dup+=own[i];own[i]=1
    for o in(112,192,272,352,432):mark(ex(h,o+16))
    own[0]=1;own[tb-1]=1
    def leaves(data):
        ns=struct.unpack_from('>H',data,14+18)[0];n=struct.unpack_from('>I',data,14+10)[0]
        while n:
            b=data[n*ns:n*ns+ns];nx=struct.unpack_from('>I',b)[0];cnt=struct.unpack_from('>H',b,10)[0]
            for i in range(cnt):
                o=struct.unpack_from('>H',b,ns-2-2*i)[0];kl=struct.unpack_from('>H',b,o)[0];yield b[o+2:o+2+kl],b[o+2+kl+(kl&1):]
            n=nx
    over={}
    for k,v in leaves(rd(ex(h,192+16))):
        ft,_,cid,st=struct.unpack_from('>BBII',k);e=ex(v,0);mark(e);over.setdefault((cid,ft),[]).extend(e)
    files={}
    for k,v in leaves(rd(ex(h,272+16))):
        if struct.unpack_from('>H',v)[0]==2:
            cid=struct.unpack_from('>I',v,8)[0]
            for ft,o in((0,88),(255,168)):
                e=ex(v,o+16);mark(e);e=e+over.get((cid,ft),[]);n=struct.unpack_from('>Q',v,o)[0]
                if n:files[(cid,ft)]=(n,hashlib.sha1(rd(e)[:n]).hexdigest())
    for k,v in leaves(rd(ex(h,352+16))):
        t=struct.unpack_from('>I',v)[0]
        if t==0x20:mark(ex(v,8+16))
        if t==0x30:mark(ex(v,8))
    bm=rd(ex(h,112+16));print("marked, no owner:",sum((bm[i>>3]>>(7-(i&7))&1)>own[i] for i in range(tb)),"owned, not marked:",sum((bm[i>>3]>>(7-(i&7))&1)<own[i] for i in range(tb)),"used",sum(own),"header used",tb-fb);bad=sum((bm[i>>3]>>(7-(i&7))&1)!=own[i] for i in range(tb));tail=sum(bm[i>>3]>>(7-(i&7))&1 for i in range(tb,len(bm)*8))
    print(path.split('/')[-1],'blocks',tb,'MiB',size>>20,'free MiB',fb*bs>>20,'| free count ok',tb-sum(own)==fb,'bitmap errors',bad,'shared blocks',dup,'tail',tail,'alt==main',alt==h,'files',len(files))
    return files
r=[check(p) for p in sys.argv[1:]]
if len(r)>1:print('all file contents identical:',r[0]==r[1])
