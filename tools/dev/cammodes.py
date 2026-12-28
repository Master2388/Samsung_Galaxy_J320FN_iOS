import sys,struct
sys.argv=[sys.argv[0],'dl/camera.sc8830.so'];import io,contextlib
src=open('../tools/camtab.py').read().split("for name,a in")[0];exec(src)
H=lambda o:struct.unpack_from('<H',d,o)[0]
for name,t,trim in(('s5k4h5yc',0x237288,0x4cd914),('s5k4h5yc_jsl',0x13998e4,0x1396600),('s5k5e3yx',0xb29a14,0x10610e4)):
    o=off(t);print('==',name)
    for i in range(9):
        p,n,w,h,clk,fmt=[U(o+24*i+4*j) for j in range(6)]
        if not p:continue
        q=off(p);R=[(H(q+4*k),H(q+4*k+2)) for k in range(min(n,400))];D=dict(R)
        g=lambda a:D.get(a)
        print(f'mode {i}: {w}x{h} clk {clk} fmt {fmt} regs {n}','out',g(0x034c),g(0x034e),'frame lines',g(0x340),'line len',g(0x342),'0x0100=',g(0x100),'0x0114=',g(0x114),'0x0112=',g(0x112),'first',[f'{a:04x}={v:04x}' for a,v in R[:5]],'last',[f'{a:04x}={v:04x}' for a,v in R[-3:]])
    o=off(trim)
    for i in range(6):
        w=[U(o+4*(8*i+j)) for j in range(8)]
        if any(w):print('  trim',w)
