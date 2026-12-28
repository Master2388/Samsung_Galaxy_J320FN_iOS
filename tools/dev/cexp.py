# cexp.py IMAGE [REGEX]: exported symbols of a shared cache image (export trie), slide 0
import mmap,struct,sys,re
f=open('cache.bin','rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
mo,mc,io,ic=struct.unpack_from('<4I',m,16);M=[struct.unpack_from('<QQQ',m,mo+32*i) for i in range(mc)]
def v2o(a):
    for x,s,o in M:
        if x<=a<x+s:return a-x+o
def cs(o):return m[o:m.find(b'\0',o)].decode()
def uleb(o):
    r=s=0
    while 1:
        b=m[o];o+=1;r|=(b&127)<<s;s+=7
        if b<128:return r,o
def exports(name):
    for i in range(ic):
        a,_,_,p,_=struct.unpack_from('<QQQII',m,io+32*i)
        if cs(p).split('/')[-1]==name:
            h=v2o(a);n=struct.unpack_from('<I',m,h+16)[0];q=h+28;R={};E=None
            for _ in range(n):
                c,z=struct.unpack_from('<II',m,q)
                if c in(0x22,0x80000022):E=struct.unpack_from('<II',m,q+40)
                q+=z
            st=[(0,'')];s=E[0]
            while st:
                o,pre=st.pop();t,k=uleb(s+o)
                if t:
                    fl,k2=uleb(k)
                    if not fl&8:v,_=uleb(k2);R[a+v]=pre
                k+=t;c=m[k];k+=1
                for _ in range(c):
                    e=m.find(b'\0',k);w=m[k:e].decode();v,k=uleb(e+1);st.append((v,pre+w))
            return R
if __name__=='__main__':
    R=exports(sys.argv[1])
    for a in sorted(R):
        if len(sys.argv)<3 or re.search(sys.argv[2],R[a]):print(hex(a),R[a])
