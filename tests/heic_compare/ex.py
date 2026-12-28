# takes the HEIC pictures out of the tiles and prints the HEVC settings that a decoder needs
import struct,glob,collections,os
class R:
    def __init__(s,b):
        o=bytearray();z=0
        for x in b:
            if z>=2 and x==3: z=0;continue
            o.append(x);z=z+1 if x==0 else 0
        s.b=bytes(o);s.p=0
    def u(s,n):
        v=0
        for _ in range(n): v=v<<1|(s.b[s.p>>3]>>(7-(s.p&7))&1);s.p+=1
        return v
    def ue(s):
        z=0
        while not s.u(1): z+=1
        return (1<<z)-1+(s.u(z) if z else 0)
    def se(s): v=s.ue();return (v+1)//2 if v&1 else -(v//2)
def sps(b):
    r=R(b);r.u(16);r.u(4);m=r.u(3);r.u(1);d={};d['profile']=r.u(8)&31;r.u(32);r.u(48);d['level']=r.u(8)
    assert m==0;r.ue();d['chroma']=r.ue();d['w']=r.ue();d['h']=r.ue()
    d['crop']=[r.ue() for _ in range(4)] if r.u(1) else 0
    d['bits']=(8+r.ue(),8+r.ue());d['poc']=r.ue();r.u(1);r.ue();r.ue();r.ue()
    d['mincb']=r.ue()+3;d['ctb']=d['mincb']+r.ue();d['mintb']=r.ue()+2;d['maxtb']=d['mintb']+r.ue();d['tdinter'],d['tdintra']=r.ue(),r.ue()
    d['scaling']=r.u(1)
    if d['scaling']: d['sl_data']=r.u(1);assert not d['sl_data']
    d['amp'],d['sao'],d['pcm']=r.u(1),r.u(1),r.u(1);assert not d['pcm'];d['nrps']=r.ue();return d,r
def pps(b):
    r=R(b);r.u(16);r.ue();r.ue();d={};d['dep']=r.u(1);d['outflag']=r.u(1);d['extra']=r.u(3);d['signhide']=r.u(1);d['cabacinit']=r.u(1);r.ue();r.ue()
    d['qp']=26+r.se();d['cip']=r.u(1);d['tskip']=r.u(1);d['cuqpd']=r.u(1)
    if d['cuqpd']:d['qpdepth']=r.ue()
    d['cb'],d['cr']=r.se(),r.se();d['sliceqpc']=r.u(1);r.u(2);d['tqbypass']=r.u(1);d['tiles']=r.u(1);d['wpp']=r.u(1);assert not d['tiles']
    d['lfacross']=r.u(1);d['dbctl']=r.u(1)
    if d['dbctl']: d['dbover']=r.u(1);d['dboff']=r.u(1);d['beta']=0 if d['dboff'] else (r.se(),r.se())
    d['slist']=r.u(1);d['lmod']=r.u(1);r.ue();r.u(1);d['ext']=r.u(1);return d
C=collections.Counter();k=0;os.makedirs('tests/heic_compare/h',exist_ok=True)
for f in sorted(glob.glob('tests/heic_compare/t/*.c3m')):
    b=open(f,'rb').read();q=0x77;assert b[q]==1;L,n=struct.unpack('<II',b[q+1:q+9])
    for i in range(n):
        e=b[q+9+16*i:q+25+16*i];off,l1,l2=struct.unpack('<III',e[4:]);h=b[off:off+l1]
        open('tests/heic_compare/h/%s_%d.heic'%(os.path.basename(f)[:2],i),'wb').write(h)
        C['entry',e[:4].hex(),l1==l2,h[4:12],h[:4].hex()]+=1
        j=h.find(b'hvcC');c=h[j+4:];C['hvcC',c[0],c[21]&3]+=1
        na=c[22];p=23
        for _ in range(na):
            t=c[p]&63;cnt=struct.unpack('>H',c[p+1:p+3])[0];p+=3
            for _ in range(cnt):
                ln=struct.unpack('>H',c[p:p+2])[0];nal=c[p+2:p+2+ln];p+=2+ln
                if t==33:d,r=sps(nal);C['sps',str(d)]+=1
                if t==34:C['pps',str(pps(nal))]+=1
        C['boxes',tuple(h[x:x+4] for x in range(28,len(h[:700])-4) if h[x:x+4] in(b'meta',b'iloc',b'iprp',b'irot',b'imir',b'colr',b'auxC',b'dimg',b'grid',b'idat',b'mdat',b'thmb',b'Exif',b'cdsc'))]+=1
        m=h.find(b'mdat');C['mdat',m]+=0
        if k<3:
            x=m+4;ns=[]
            while x<len(h)-5:
                ln=struct.unpack('>I',h[x:x+4])[0];ns.append((ln,h[x+4]>>1&63));x+=4+ln
            print('nal units',ns[:6],len(h),'mdat at',m)
        k+=1
for a,b in C.most_common(): print(b,a)
