"""load.py DIR: chip load in the last start, one line for each 32 s."""
import re,sys
T=[]
for l in open(sys.argv[1]+'/2463_SpringBoard.log',errors='ignore'):
    if l.startswith('[J3F]') and 'look0 ticks,n' in l:
        w=[int(x,16) for x in l.split('look0 ticks,n')[1].split() if re.match(r'0x[0-9a-f]+$',x)]
        if len(w)>=27: T.append(w)
k=max([i for i in range(1,len(T)) if T[i][10]<T[i-1][10]] or [0]);T=T[k:]
for p,w in zip(T,T[1:]):
    d=lambda i:(w[i-1]-p[i-1])&0xffffffff
    print('jobs',d(11),'full',d(23),'%.1fms'%(d(24)/32.768/max(1,d(23))),'other',d(25),'%.2fms'%(d(26)/32.768/max(1,d(25))),'busy %.0f ms'%(d(16)/32.768),'shown',((w[9]>>16)-(p[9]>>16))&0xffff)
print('failed',T[-1][11],'jobs',T[-1][10])
