#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check real linked cookie page isolation and NRO data bounds (no device claims)."""
import struct,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
assert b[:6]==b"\x7fELF\x02\x01"
assert struct.unpack_from("<H",b,18)[0]==183
phoff,shoff=struct.unpack_from("<QQ",b,32)
phents,phnum,shents,shnum=struct.unpack_from("<HHHH",b,54)
assert phents==56 and shents==64
ph=[struct.unpack_from("<IIQQQQQQ",b,phoff+i*phents) for i in range(phnum)]
sh=[struct.unpack_from("<IIQQQQIIQQ",b,shoff+i*shents) for i in range(shnum)]
symbols=[]
for tab in sh:
    if tab[1]!=2:continue # SHT_SYMTAB
    assert tab[9]==24
    strtab=sh[tab[6]]
    strings=b[strtab[4]:strtab[4]+strtab[5]]
    for off in range(tab[4],tab[4]+tab[5],24):
        name,info,other,idx,value,size=struct.unpack_from("<IBBHQQ",b,off)
        name=strings[name:strings.index(b"\0",name)].decode(errors="replace")
        symbols.append((name,info,idx,value,size))
cookie=[s for s in symbols if s[0]=="s_gsCookie" and s[2]!=0]
assert len(cookie)==1,cookie
name,info,idx,addr,size=cookie[0]
assert info&15==1 and 0<idx<len(sh)
seg=[p for p in ph if p[0]==1 and p[3]<=addr and addr+size<=p[3]+p[6]]
assert len(seg)==1
seg=seg[0]
if len(sys.argv)>2 and sys.argv[2]=="--prior":
    assert addr==0x919238 and size==8 and seg[1]==4
    print(f"Alpha006 hardware target 0x8919238 minus load bias 0x8000000 -> {name} at {addr:#x}; {size} bytes in R-only PT_LOAD")
    sys.exit(0)
assert size==4096 and addr%4096==0,(addr,size)
assert seg[1]==6,"cookie must be in non-executable RW PT_LOAD"
section=sh[idx]
assert section[2]&7==3,"cookie section must be alloc+write, not executable"
assert section[3]<=addr and addr+size<=section[3]+section[5]
assert section[1]==1 and addr+size<=seg[3]+seg[5],"page must have file-backed zero data"
assert b[seg[2]+addr-seg[3]:seg[2]+addr-seg[3]+size]==bytes(size)
for n,i,j,v,z in symbols:
    if n!=name and i&15==1 and j!=0 and z:
        assert v+z<=addr or v>=addr+size, (n,v,z)
nro=Path(sys.argv[2]).read_bytes()
assert nro[16:20]==b"NRO0"
data_offset,data_size=struct.unpack_from("<II",nro,0x30)
assert data_offset<=addr and addr+size<=data_offset+data_size
assert nro[addr:addr+size]==bytes(size)
print(f"Cookie page {addr:#x}..{addr+size:#x}: isolated symbol, aligned, zero-initialized, non-executable data in ELF and NRO.")
print("Hardware must still verify RW->R and random initialization; no secret printed.")
