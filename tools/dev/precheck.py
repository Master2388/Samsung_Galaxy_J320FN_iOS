import subprocess
a=open('out/rootfs-j3-run299.hfsx','rb');b=open('out/rootfs-j3.hfsx','rb');runs=[];i=0
while True:
    x=a.read(1<<22);y=b.read(1<<22)
    if not x:break
    if x!=y:
        for k in range(0,len(x),4096):
            if x[k:k+4096]!=y[k:k+4096]:
                q=i+k//4096
                if runs and runs[-1][1]==q-1:runs[-1][1]=q
                else:runs.append([q,q])
    i+=1024
for s,e in runs:
    n=e-s+1;a.seek(s*4096)
    d=subprocess.run(['adb','exec-out',f'dd if=/dev/block/platform/sdio_emmc/by-name/SYSTEM bs=4096 skip={s} count={n} 2>/dev/null'],stdin=subprocess.DEVNULL,capture_output=True).stdout
    if d!=a.read(n*4096):raise SystemExit(f'device SYSTEM differs from Run299 at blocks {s}..{e}; nothing written')
print('device SYSTEM = Run299 at all',len(runs),'runs')
