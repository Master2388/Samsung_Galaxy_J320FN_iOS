import sys;exec(open('tools/_sb.py').read())
a,s,o=sec['__text'];t=d[o:o+s]
want={}
for nm in sys.argv[2:]:
    p=d.find(nm.encode()+b'\0')
    va=next(v+p-fo for v,sz,fo,fs in seg if fo<=p<fo+fs)
    for k in range(0,len(d)-4,4):
        if U(k)==va:
            r=next((v+k-fo for v,sz,fo,fs in seg if fo<=k<fo+fs),None)
            if r:want[r-8]=nm;want[r]=nm
D=Cs(CS_ARCH_ARM,CS_MODE_THUMB);D.skipdata=True;R={}
hits=[]
for i in range(0,s-4,2):
    h=struct.unpack_from('<H',t,i)[0]
    if h&0xff78==0x4478:   # add rd, pc
        rd=(h&7)|(h>>4&8);lo=hi=None
        for j in range(i-2,max(0,i-120),-2):
            w,x=struct.unpack_from('<2H',t,j)
            if x>>8&15!=rd or x&0x8000:continue
            im=(w&15)<<12|(w>>10&1)<<11|(x>>12&7)<<8|x&255
            if w&0xfbf0==0xf240 and lo is None:lo=im
            elif w&0xfbf0==0xf2c0 and hi is None:hi=im
            if lo is not None and hi is not None:break
        if lo is not None:
            v=(lo|(hi or 0)<<16)+a+i+4&0xffffffff
            if v in want:hits.append((a+i,want[v]))
print([(hex(x),n) for x,n in hits])
for x in sorted({x&~0x7f for x,_ in hits})[:4]:
    R={};print('==',hex(x-0x100))
    for i in D.disasm(d[off(x-0x100):off(x-0x100)+0x340],x-0x100):
        z=i.op_str.replace(',','').split();mn=i.mnemonic.replace('.w','')
        if mn=='movw':R[z[0]]=int(z[1][1:],0);continue
        if mn=='movt':R[z[0]]=R.get(z[0],0)&0xffff|int(z[1][1:],0)<<16;continue
        if mn=='add' and len(z)==2 and z[1]=='pc' and z[0] in R:
            v=(R.pop(z[0])+i.address+4)&0xffffffff;print('  %05x %s = %s'%(i.address&0xfffff,z[0],what(v) or hex(v)));continue
        if mn[0]=='b' and mn not in('bic','bfi','bl','blx') or mn.startswith(('cb','cmp','vcmp','vldr','vstr','strb','pop','push','vmov')) or '#' in i.op_str and mn in('movs','mov','movw'):print('  %05x %s %s'%(i.address&0xfffff,i.mnemonic,i.op_str))
