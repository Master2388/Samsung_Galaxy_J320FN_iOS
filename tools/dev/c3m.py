# c3m.py IMAGE : finds C3M v3 tiles in a /var image and prints only counts: JPEG sizes inside, header bytes
import mmap,sys,struct,collections
f=open(sys.argv[1],'rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
i=0;C=collections.Counter();H=collections.Counter();n=0
while True:
    i=m.find(b'C3M\x03',i)
    if i<0: break
    n+=1;h=m[i:i+40];H[h[4:8].hex()]+=1
    j=i;js=[];end=i+400000
    k=m.find(b'C3M\x03',i+4,end)
    if k>0:end=k
    while len(js)<12:
        j=m.find(b'\xff\xd8\xff',j,end)
        if j<0:break
        p=j+2;sz=None;q=0
        while p<end and m[p]==0xff and q<40:
            t=m[p+1];L=struct.unpack('>H',m[p+2:p+4])[0]
            if t in(0xc0,0xc1,0xc2): sz=(hex(t),)+struct.unpack('>HH',m[p+5:p+9])[::-1]+(m[p+9],m[p+11] if m[p+9] else 0);break
            p+=2+L;q+=1
        if sz: js.append((j-i,sz))
        j+=3
    C[tuple(s for _,s in js)]+=1
    if n<=6: print('tile header',h.hex(' '),'jpeg at',[(hex(a),s) for a,s in js])
    i+=4
print('tiles',n,dict(H.most_common(8)))
for k,v in C.most_common(15):print(v,k)
