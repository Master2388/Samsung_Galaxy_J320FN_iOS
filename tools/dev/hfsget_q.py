import sys,re
img,out=sys.argv[1:3]
src=open('tools/hfscat.py').read().split("print('nodesize'")[0]
src=src.replace("struct.unpack('>Q',d[88:96])[0]))","struct.unpack('>Q',d[88:96])[0]));EX[i]=(struct.unpack('>Q',d[88:96])[0],[struct.unpack('>II',d[104+8*q:112+8*q]) for q in range(8)])")
EX={};exec(src)
eo=[struct.unpack('>II',v[192+16+8*i:192+24+8*i]) for i in range(8)]
xt=b''.join(m[s*bs:(s+c)*bs] for s,c in eo if c);h=struct.unpack('>HIIIIHHII',xt[14:44]);n=h[3];X={}
while n:
    b=xt[n*h[5]:(n+1)*h[5]];fl,bl,k,_,nr=struct.unpack('>IIbBH',b[:12])
    for i in range(nr):
        a=struct.unpack('>H',b[h[5]-2*(i+1):h[5]-2*i])[0];_,ft,_,fid,sb=struct.unpack('>HBBII',b[a:a+12])
        if ft==0:X.setdefault(fid,[]).append((sb,[struct.unpack('>II',b[a+12+8*q:a+20+8*q]) for q in range(8)]))
    n=fl
for i in EX:
    p=path(i)
    if re.search(r'/mobile/Library/Preferences/com.apple.springboard.plist|EffectiveUserSettings.plist',p,re.I):
        L,e=EX[i];e=list(e)
        for sb,z in sorted(X.get(i,[])):e+=z
        d=b''.join(m[s*bs:(s+c)*bs] for s,c in e if c)[:L];open(out+'/%d_%s'%(i,p.split('/')[-1]),'wb').write(d);print(i,L,len(d),T(kids[par[i][0]][0][3]),p)
