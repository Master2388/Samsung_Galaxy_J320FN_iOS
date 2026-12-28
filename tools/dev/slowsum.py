import re,sys,collections
f,lo,hi=sys.argv[1],sys.argv[2],sys.argv[3]
G=collections.defaultdict(list)
for l in open(f,errors='ignore'):
    m=re.match(r'\[(SLOW|QUICK)\] (\S+) (\d+) ms, submit (\d+) wait (\d+)(.*?) \| (\d+) jobs(.*)',l)
    if m and lo<=m[2]<=hi: G[m[1]].append((int(m[3]),int(m[4]),int(m[5]),m[6],int(m[7]),m[8]))
for k,R in G.items():
    n=len(R);S=lambda f:sum(map(f,R))/n
    big=lambda j:sum(1 for w,h in re.findall(r' (\d+)x(\d+)',j) if int(w)*int(h)>=700*1200)
    print(k,n,'| gap %.1f submit %.1f wait %.1f jobs %.1f full-screen %.1f loads %.1f'%(S(lambda r:r[0]),S(lambda r:r[1]),S(lambda r:r[2]),S(lambda r:r[4]),S(lambda r:big(r[5])),S(lambda r:len(re.findall('L@',r[5])))),end=' ')
    v=collections.Counter()
    for r in R:
        for a,b in re.findall(r'(draw|cpu|copied|in|free|copy|ready|over) (\d+)',r[3]):v[a]+=int(b)
        for b in re.findall(r'(\d+) draws',r[3]):v['draws']+=int(b)
    print(' '.join('%s %.1f'%(a,b/n) for a,b in v.items()))
