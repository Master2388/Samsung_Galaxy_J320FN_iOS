import re,sys,collections
f,lo,hi=sys.argv[1:4]
P=[]
for l in open(f,errors='ignore'):
    m=re.match(r'\[(SLOW|QUICK)\] (\S+) (\d+) ms, submit (\d+) wait (\d+), draw (\d+) cpu (\d+), (\d+) draws, copied (\d+) in (\d+) \| (\d+) jobs(.*)',l)
    if m and lo<=m[2]<=hi: P.append((m[1],m[2],[int(m[i]) for i in range(3,12)],re.findall(r' (\d+)x(\d+)(L?)@(\w+)\+(\d+),(\d+)(\S{1,2})',m[12])))
S=[p for p in P if p[0]=='SLOW'];n=len(S)
if not n: sys.exit('none')
c=collections.Counter();a=collections.Counter()
for p in S:
    for w,h,L,t,ms,part,why in p[3]:
        k=('FULL' if int(w)*int(h)>=840000 else 'big' if int(w)*int(h)>=200000 else 'small')+L+' '+why
        c[k]+=1;a[k]+=int(part)
mean=lambda i:sum(p[2][i] for p in S)/n
first=[int(p[3][0][4]) for p in S if p[3]]
print(n,'slow | gap %.0f first job after %.0f'%(mean(0),sum(first)/max(1,len(first))))
for k,v in c.most_common(12): print('   %-9s %.2f a picture, touches %d%%'%(k,v/n,a[k]/v))
g=[p for p in S if p[3]]
tot=[sum(int(w)*int(h)*int(pt)/100 for w,h,L,t,ms,pt,y in p[3])/921600 for p in g]
print('   whole screens of pixels in a picture: %.2f; first job later than 25 ms: %d of %d'%(sum(tot)/len(tot),sum(x>25 for x in first),n))
