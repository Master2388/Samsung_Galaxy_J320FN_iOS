# cdisa.py IMAGE hexaddr bytes [...]: annotated code of the shared cache at an address
import sys
A=sys.argv[:]
src=open('tools/cdis1.py').read().split("tx=[s for")[0].replace("sys.argv[1]","'cache.bin'").replace("sys.argv[2]","A[1]")
exec(src)
D=Cs(CS_ARCH_ARM,CS_MODE_THUMB)
for k in range(2,len(A),2):
    a,n=int(A[k],16),int(A[k+1],0);o=v2o(a);print('==',hex(a),syms.get(a,''))
    for i in D.disasm(m[o:o+n],a):
        t=syms.get(int(i.op_str[1:],16)&~1,'') if i.op_str.startswith('#0x') else ''
        if not i.mnemonic.startswith(('movw','movt','nop')): print(hex(i.address)[-4:],i.mnemonic,i.op_str,t)
