import sys,subprocess,re
# mainthr.py FILE SLIDE : the main thread of each Maps sample, in names
L=open(sys.argv[1],errors='replace').read().split('\n');seen={}
for i,l in enumerate(L):
    if l.startswith('time 0x'):tm=int(l.split()[1],16)
    if l.startswith('thread 0x00000000'):
        ad=[hex(int(x,16)) for x in l.split()[4:] if re.fullmatch('0x[0-9a-f]{8}',x)][2:9]
        k=tuple(ad)
        if k not in seen:
            o=subprocess.run(['python3','tools/csl.py',sys.argv[2]]+ad,capture_output=True,text=True).stdout.split('\n')[1:]
            seen[k]=' < '.join((x.split()[2] if len(x.split())>3 else '?')[:46] for x in o if x)
        print(tm,'use',int(l.split()[3],16),seen[k])
