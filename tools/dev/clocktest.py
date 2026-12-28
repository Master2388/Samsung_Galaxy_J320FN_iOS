# run the patched kernel's own clock code in an ARM emulator, against the exact answer
import struct,random
from unicorn import *
from unicorn.arm_const import *
k=open('out/xnu_flat.bin','rb').read();o=open('fw/kernelcache.n94.macho','rb').read()
def mk(img):
    u=Uc(UC_ARCH_ARM,UC_MODE_THUMB);u.mem_map(0x80000000,0x2000000);u.mem_write(0x80001000,img[:0x1ff0000]);u.mem_map(0x90000000,0x100000)
    u.reg_write(UC_ARM_REG_C1_C0_2,0xf<<20)
    # clock structure: 32768 Hz, 0 ticks per microsecond, as the kernel sets it up itself
    p=struct.unpack('<I',u.mem_read(0x803e60bc,4))[0];u.mem_write(p,struct.pack('<4I',32768,0,1953125,64));return u
def call(u,a,*r):
    for i,x in enumerate(r):u.reg_write(UC_ARM_REG_R0+i,x&0xffffffff)
    u.reg_write(UC_ARM_REG_SP,0x90080000);u.reg_write(UC_ARM_REG_LR,0x90090001);u.emu_start(a|1,0x90090000,count=100000);return u.reg_read(UC_ARM_REG_R0)
n=mk(k);old=mk(o);random.seed(1);bad=0
T=[0,1,32767,32768,32769,5*32768-1]+[random.randrange(1<<45) for _ in range(400)]
def usec(u,t):
    call(u,0x800cb698,t,t>>32,0x90001000,0x90001004);return struct.unpack('<2I',u.mem_read(0x90001000,8))
for t in T:
    if usec(n,t)!=((t//32768)&0xffffffff,t%32768*1000000//32768):bad+=1
print('microseconds: %d of %d wrong; before the fix, e.g. half a second gave'%(bad,len(T)),usec(old,16384),'now',usec(n,16384))
bad=0
for i in range(3000):
    a=random.getrandbits(random.randrange(1,33));b=random.getrandbits(random.randrange(1,33)) or 1
    if call(n,0x80392ff0,a,b)!=a//b:bad+=1
print('ordinary divisions wrong: %d of 3000; big number / 0 ='%bad,call(n,0x80392ff0,0x7fffffff,0))
n.mem_map(0xa0000000,0x1000)
u=n;u.mem_write(0x80456444,b'\1');u.mem_write(0x80457114,struct.pack('<I',0xa0000000));u.mem_write(0x90080000,struct.pack('<2I',0,0))
sp0=0x90080000;call(u,0x800cda90,123,0,456,0)
print('time copy for programs stays empty:',bytes(u.mem_read(0xa0000040,0x40))==bytes(0x40),'stack ok:',u.reg_read(UC_ARM_REG_SP)==sp0)
old.mem_map(0xa0000000,0x1000);old.mem_write(0x80456444,b'\1');old.mem_write(0x80457114,struct.pack('<I',0xa0000000));old.mem_write(0x90080000,struct.pack('<2I',0,0));call(old,0x800cda90,123,0,456,0)
print('(before: empty',bytes(old.mem_read(0xa0000040,0x40))==bytes(0x40),')')
