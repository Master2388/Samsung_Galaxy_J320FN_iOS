# picture formats inside cached C3M v3 tiles; prints counts, sizes and format names only (the header holds a position: never print it)
import mmap,sys,struct,collections,re
f=open(sys.argv[1],'rb');m=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
s=[x.start() for x in re.finditer(rb'C3M\x03\x07\x03\x00',m)];C=collections.Counter();D=collections.Counter();W=collections.Counter()
for a,i in enumerate(s):
    end=min(i+260000,s[a+1] if a+1<len(s) else i+260000);b=m[i:end];r=[]
    for name in(b'ftypheic',b'ftypmif1',b'ftyphevc',b'ftyp',b'hvcC',b'avcC',b'ispe',b'PVR\x03',b'PVR!',b'\x89PNG',b'RIFF',b'\xabKTX',b'\xff\xd8\xff'):
        c=b.count(name)
        if c:C[name]+=1
    for x in re.finditer(b'ftyp(....)',b,re.S): D[x[1]]+=1;W[x.start()-4 if x.start()<4096 else 'later']+=1
    for x in re.finditer(b'ispe\0\0\0\0(....)(....)',b,re.S): D['size %dx%d'%(struct.unpack('>I',x[1])[0],struct.unpack('>I',x[2])[0])]+=1
print('tiles',len(s),'with:',dict(C));print(dict(D));print('first position',W.most_common(8))
