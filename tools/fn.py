"""A function with what its TOC cells hold: python tools/fn.py HEX...    who uses a value: fn.py -x LO HI   (addresses reached through a cell or a file's own table)   who calls: fn.py -c HEX.."""
import struct,sys,json,bisect
from capstone import *
d=open('exe/game/EBOOT.elf','rb').read(); TOC=0x104EB98
off=lambda v: v-0x10000
def w(v):
    return struct.unpack_from('>I',d,off(v))[0] if 0x10000<=v<0x115715C-4 and off(v)+4<=len(d) else 0
N=(0xDB5D04-0x10200)//4; code=struct.unpack_from(f'>{N}I',d,0x200)
starts=sorted({0x10200+4*i for i in range(N) if (code[i]&0xFFFF0003)==0xF8210001 and (code[i]&0x8000)} )
import re
def s16(x): return x-65536 if x>32767 else x
def tell(v):
    if not 0x10000<=v<0x1157000: return f'{v:X}'
    b=d[off(v):off(v)+60].split(b'\0')[0]
    if len(b)>3 and all(31<c<127 or c==10 for c in b): return f'{v:X} "{b.decode()}"'
    f=struct.unpack_from('>f',d,off(v))[0]; e=f' [{w(v):X}'+(f' f{f:.6g}' if 1e-6<abs(f)<1e7 else '')+']'
    return f'{v:X}{e}'
def walk(a,b):
    held={}; S=set(starts)      # a value read back from the stack belongs to a way out in the middle: the table's register stays
    for p in range(a,b,4):
        if p in S: held={}
        x=code[(p-0x10200)//4]; op=x>>26; rt=x>>21&31; ra=x>>16&31; im=s16(x&0xFFFF); n=None
        if op==32 and ra==2: v=w(TOC+im); held[rt]=v; n=v
        elif ra in held and op in(32,48,50,14,36,52,34,58,40):
            c=held[ra]+(im&~3 if op==58 else im); n=c if op!=32 else w(c); n=(c,n)
            if op==32: held[rt]=w(c)
            elif op==14: held[rt]=c
            elif op in(34,58,40): held.pop(rt,None)
        elif op==58 and ra==1: pass
        elif op in(32,14,15,34,40,58) : held.pop(rt,None)
        elif op==31 and ra in held and (x>>1&0x3FF) in(444,28,266,40): held.pop(ra,None)
        yield p,x,n
def end(a):
    i=bisect.bisect_right(starts,a); e=starts[i] if i<len(starts) else 0xDB5D04
    while e>a+4 and code[(e-0x10200)//4-1] not in(0x4E800020,0x60000000,0) and code[(e-0x10200)//4-1]>>26!=18: e-=4
    return e
if __name__=='__main__':
    if sys.argv[1]=='-x':
        lo,hi=int(sys.argv[2],16),int(sys.argv[3],16)
        for p,x,n in walk(0x10200,0xDB5D00):
            if n is None: continue
            for v in (n if isinstance(n,tuple) else (n,)):
                if lo<=v<hi:
                    i=bisect.bisect_right(starts,p)-1; print(f'{p:X} in {starts[i]:X}: op {x>>26} {tell(v)}'); break
    elif sys.argv[1]=='-c':
        for q in sys.argv[2:]:
            q=int(q,16); r=[]
            for i,x in enumerate(code):
                if x>>26==18 and not x&2:
                    t=x&0x3FFFFFC; t-=0x4000000 if t&0x2000000 else 0
                    if 0x10200+4*i+t==q: p=0x10200+4*i; r.append(f'{p:X} in {starts[bisect.bisect_right(starts,p)-1]:X}')
            print(f'{q:X}:',r)
    else:
        md=Cs(CS_ARCH_PPC,CS_MODE_64|CS_MODE_BIG_ENDIAN); md.skipdata=True
        for q in sys.argv[1:]:
            a,_,n=q.partition(':'); a=int(a,16); 
            if not n: i=bisect.bisect_right(starts,a)-1; a=starts[i]-(0 if starts[i]==a else 0); e=end(a)
            else: e=a+4*int(n)
            ann={p:n for p,x,n in walk(max(starts[bisect.bisect_right(starts,a)-1],a-0x4000),e)}; print(f'== {a:X}..{e:X}')
            for i in md.disasm(d[off(a):off(e)],a):
                n=ann.get(i.address); t='' if n is None else ' ; '+(' -> '.join(tell(v) for v in n) if isinstance(n,tuple) else tell(n))
                print(f'{i.address:X} {i.mnemonic} {i.op_str}{t}')
