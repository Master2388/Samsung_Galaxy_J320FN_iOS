# which kernel functions use the memory sizes from boot-args and the variables derived from them
import sys,re,subprocess
sys.argv=['x','^$']
exec(open('tools/ksym.py').read().split("\nif __name__=='__main__'")[0])
import capstone
c=capstone.Cs(capstone.CS_ARCH_ARM,capstone.CS_MODE_THUMB);c.skipdata=True
want={0x80412104:'mem_size',0x80412108:'max_mem'}
lo,hi=0x80001000,0x803a0000;R={}
for x in c.disasm(d[off(lo):off(lo)+hi-lo],lo):
    m=re.match(r'(\w+), #(0x\w+|\d+)$',x.op_str)
    if m and x.mnemonic=='movw':R[m[1]]=int(m[2],0)
    elif m and x.mnemonic=='movt':R[m[1]]=R.get(m[1],0)&0xffff|int(m[2],0)<<16
    else:
        m=re.match(r'(\w+), pc$',x.op_str)
        if m and x.mnemonic=='add' and m[1] in R:R[m[1]]=R[m[1]]+x.address+4&0xffffffff
        else:continue
    m1=x.op_str.split(',')[0]
    if R.get(m1) in want:print(hex(x.address),want[R[m1]],m1,'near',name(x.address))
