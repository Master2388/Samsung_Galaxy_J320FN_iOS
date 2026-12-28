"""Run CoreMotion's own gravity, roll and pitch sums (from the dyld cache, in an emulator) on a quaternion of motion_fuse.h's kind."""
import struct,math
from unicorn import *
from unicorn.arm_const import *
src=open('tools/cdobjc.py').read().split("rx=re")[0].replace("sys.argv[1]","'cache.bin'").replace("sys.argv[2]","'CoreMotion'")
exec(src)
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
base=0x25ac4000
u.mem_map(base,0x100000);o=v2o(0x25ac4a10)-0xa10
u.mem_write(base,bytes(d[o:o+0x100000]) if 'd' in globals() else open('cache.bin','rb').read()[o:o+0x100000])
u.mem_map(0x1000,0x4000);u.mem_map(0x8000,0x1000)
u.reg_write(UC_ARM_REG_C1_C0_2,0xf00000);u.reg_write(UC_ARM_REG_FPEXC,0x40000000)
P,R=math.radians(30),math.radians(-50)
q=(math.cos(P/2)*math.cos(R/2),math.sin(P/2)*math.cos(R/2),math.cos(P/2)*math.sin(R/2),math.sin(P/2)*math.sin(R/2))
u.mem_write(0x2000,struct.pack('<4d',*q))
def run(f,r0,r1):
    u.reg_write(UC_ARM_REG_SP,0x4800);u.reg_write(UC_ARM_REG_LR,0x8001);u.reg_write(UC_ARM_REG_R0,r0);u.reg_write(UC_ARM_REG_R1,r1)
    u.emu_start(f|1,0x8000,count=5000)
run(0x25b1baf0,0x1800,0x2000)
print('gravity',[round(x,5) for x in struct.unpack('<3f',u.mem_read(0x1800,12))],'want',[round(x,5) for x in (math.sin(R)*math.cos(P),-math.sin(P),-math.cos(R)*math.cos(P))])
# roll and pitch call atan2/asin through stubs outside: answer them here
names={}
def miss(uc,a,addr,size,v,x):
    return False
def code(uc,addr,size,x):
    if 0x25b80000<=addr<0x25b90000:
        g=lambda r:uc.reg_read(r)
        a=struct.unpack('<2d',struct.pack('<4I',g(UC_ARM_REG_R0),g(UC_ARM_REG_R1),g(UC_ARM_REG_R2),g(UC_ARM_REG_R3)))
        calls.append(a);v=struct.unpack('<2I',struct.pack('<d',kind(a)))
        uc.reg_write(UC_ARM_REG_R0,v[0]);uc.reg_write(UC_ARM_REG_R1,v[1]);uc.reg_write(UC_ARM_REG_PC,g(UC_ARM_REG_LR))
u.hook_add(UC_HOOK_CODE,code)
for n,f,want in(('roll',0x25b1bcb8,-50),('pitch',0x25b1bd14,30),('yaw',0x25b1bd40,0)):
    calls=[];kind=(lambda a:math.asin(max(-1,min(1,a[0])))) if n=='pitch' else (lambda a:math.atan2(a[0],a[1]))
    try:
        run(f,0x2000,0);r=struct.unpack('<d',struct.pack('<2I',u.reg_read(UC_ARM_REG_R0),u.reg_read(UC_ARM_REG_R1)))[0]
        print(n,round(math.degrees(r),3),'want',want,'calls',len(calls))
    except UcError as e: print(n,e,hex(u.reg_read(UC_ARM_REG_PC)))
