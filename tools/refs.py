"""Who names an address: python tools/refs.py HEX...   words in the data, cells of the TOC 104EB98, lis+addi/ori, and addis r2"""
import struct,sys
d=open('exe/game/EBOOT.elf','rb').read(); TOC=0x104EB98
ph=[struct.unpack_from('>IIQQQQQQ',d,0x40+56*i) for i in range(struct.unpack_from('>H',d,0x38)[0])]
seg=[(v,o,s) for t,f,o,v,p,s,m,a in ph if t==1 and s]
code=struct.unpack_from(f'>{(0xDB5D04-0x10200)//4}I',d,0x200)
for a in sys.argv[1:]:
    a=int(a,16); cells=[v+i for v,o,s in seg for i in range(0,s-3,4) if d[o+i:o+i+4]==struct.pack('>I',a)] if a>0xFFFF else []
    print(f'{a:X}: words at',[f'{c:X}' for c in cells])
    want={(c-TOC)&0xFFFF:c for c in cells if -0x8000<=c-TOC<0x8000}
    hi=((a+0x8000)>>16)&0xFFFF; last={}
    for i,w in enumerate(code):
        p=0x10200+4*i; op=w>>26; rt=w>>21&31; ra=w>>16&31; im=w&0xFFFF
        if op==32 and ra==2 and im in want: print(f'  cell {want[im]:X} read at {p:X}')
        if op==14 and ra==2 and TOC+(im-65536 if im>32767 else im)==a: print(f'  addi from the TOC at {p:X}')
        if op==15 and ra==0: last[rt]=(im,i)
        if op in(14,24):
            src=ra if op==14 else rt
            if src in last and i-last[src][1]<12:
                h=last[src][0]; v=(h<<16)+(im-65536 if op==14 and im>32767 else im)
                if v==a: print(f'  lis/addi at {p:X}')
    # addis rX,r2,H then a load, store or addi with rX
    for c in set(cells+[a]):
        off=c-TOC; lo=off&0xFFFF; h=((off+0x8000)>>16)&0xFFFF; held={}
        for i,w in enumerate(code):
            op=w>>26; rt=w>>21&31; ra=w>>16&31
            if op==15 and ra==2 and (w&0xFFFF)==h: held[rt]=i
            elif ra in held and i-held[ra]<200 and (w&0xFFFF)==lo and op in(14,32,36,48,34,40): print(f'  far cell {c:X} used at {0x10200+4*i:X}')
