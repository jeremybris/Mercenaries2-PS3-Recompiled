import struct,sys
from capstone import *
d=open('exe/game/EBOOT.elf','rb').read(); md=Cs(CS_ARCH_PPC,CS_MODE_64|CS_MODE_BIG_ENDIAN); md.skipdata=True
toc=0x104EB98
def off(v): return v-0x10000 if v<0xF45248 else (v-0xF50000+0xF40000)
for q in sys.argv[1:]:
    a,n=q.split(':'); a=int(a,16)
    for i in md.disasm(d[off(a):off(a)+4*int(n)],a):
        e=''
        if '(r2)' in i.op_str:
            c=toc+int(i.op_str.split(',')[1].split('(')[0],0)
            try:
                v=struct.unpack_from('>I',d,off(c))[0]; e=f' ; [{c:X}]={v:X}'
            except Exception: pass
        print(f'{i.address:X} {i.mnemonic} {i.op_str}{e}')
    print()
