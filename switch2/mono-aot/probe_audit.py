#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Read the tiny original Probe PE/CLR metadata and actual ELF class-name cache.
Deliberately limited to the known synthetic assembly layout; fail closed otherwise.
"""
import hashlib,pathlib,struct,sys,uuid
p=pathlib.Path(sys.argv[1]); obj=pathlib.Path(sys.argv[2])
b=p.read_bytes()
def u16(b,o):return struct.unpack_from('<H',b,o)[0]
def u32(b,o):return struct.unpack_from('<I',b,o)[0]
def u64(b,o):return struct.unpack_from('<Q',b,o)[0]
pe=u32(b,0x3c); assert b[pe:pe+4]==b'PE\0\0'
opt=pe+24; magic=u16(b,opt); assert magic in (0x10b,0x20b)
sections=opt+u16(b,pe+20)
def rva(x):
    for i in range(u16(b,pe+6)):
        o=sections+40*i; v=u32(b,o+12); n=u32(b,o+16)
        if v<=x<v+n:return u32(b,o+20)+x-v
    raise ValueError('RVA outside raw data')
cli=rva(u32(b,opt+(96 if magic==0x10b else 112)+14*8))
md=rva(u32(b,cli+8)); assert b[md:md+4]==b'BSJB'
cur=md+16+u32(b,md+12); cur=(cur+3)&~3
n=u16(b,cur+2); cur+=4; streams={}
for i in range(n):
    o,size=struct.unpack_from('<II',b,cur); end=b.index(0,cur+8)
    name=b[cur+8:end].decode(); streams[name]=b[md+o:md+o+size];cur=(end+4)&~3
t=streams['#~'];strings=streams['#Strings'];blobs=streams['#Blob'];guid=streams['#GUID']
assert t[6]==0, 'Only small heaps supported'
valid=u64(t,8); cur=24; rows={}
for i in range(64):
    if valid>>i&1:rows[i]=u32(t,cur);cur+=4
assert set(rows)<= {0,1,2,6,10,12,32,35},rows
assert max(rows.values())<1000
width={0:10,1:6,2:14,6:14,10:6,12:6,32:22,35:20}
tab={}
for k,n in rows.items():
    tab[k]=[t[cur+i*width[k]:cur+(i+1)*width[k]] for i in range(n)]
    cur+=width[k]*n
def st(i):return strings[i:strings.index(0,i)].decode()
def blob(i):
    n=blobs[i];assert n<128;return blobs[i+1:i+1+n]
m=tab[0][0];mvid=str(uuid.UUID(bytes_le=guid[(u16(m,4)-1)*16:u16(m,4)*16]))
print('Probe SHA256',hashlib.sha256(b).hexdigest(),'size',len(b),'MVID',mvid)
print('Tables',rows)
for i,r in enumerate(tab[2],1):
    flags,name,ns,ext,fields,methods=struct.unpack('<IHHHHH',r)
    print(f'TypeDef 0x{0x02000000+i:08x} {st(ns)}.{st(name)} flags=0x{flags:x} extends={ext} methodList={methods}')
    if i==2:assert (st(ns),st(name),flags,methods)==('RimDroidNX2','Probe',0x100181,1)
assert len(tab[2])==2 and len(tab[6])==1
r=tab[6][0]; addr,impl,flags,name,sig,params=struct.unpack('<IHHHHH',r)
print(f'MethodDef 0x06000001 {st(name)} flags=0x{flags:x} impl={impl} signature={blob(sig).hex()}')
assert st(name)=='Answer' and flags==0x96 and impl==0 and blob(sig)==bytes.fromhex('000008')
off=rva(addr); assert b[off:off+4]==bytes.fromhex('0e1f2a2a'),b[off:off+8].hex()
print('IL tiny method ldci4.s 42; ret verified')
a=tab[32][0];print('Assembly',st(u16(a,18)),struct.unpack_from('<4H',a,4))
assert st(u16(a,18))=='Probe'
for a in tab[35]:print('AssemblyRef',st(u16(a,14)),struct.unpack_from('<4H',a))
# ELF64 LE ET_REL, named symbol values in .rodata
e=obj.read_bytes(); assert e[:6]==b'\x7fELF\x02\x01' and u16(e,16)==1 and u16(e,18)==183
shoff=u64(e,40); shent=u16(e,58); shnum=u16(e,60)
sh=[struct.unpack_from('<IIQQQQIIQQ',e,shoff+i*shent) for i in range(shnum)]
def sec(i):return e[sh[i][4]:sh[i][4]+sh[i][5]]
ns=sec(u16(e,62))
def cstr(b,i):return b[i:b.index(0,i)].decode()
si=next(i for i,s in enumerate(sh) if cstr(ns,s[0])=='.symtab')
ss=sec(sh[si][6]);syms={}
for o in range(0,len(sec(si)),24):
    name,info,other,idx,val,size=struct.unpack_from('<IBBHQQ',sec(si),o)
    if name:syms[cstr(ss,name)]=(idx,val,size)
idx,off,_=syms['class_name_table'];ro=sec(idx)
n=u16(ro,off); entries=[struct.unpack_from('<HH',ro,off+2+4*i) for i in range(n)]
print('AOT class_name_table buckets',n,'entries',entries)
# Probe has two rows; no chained entries may be presumed absent unless chain values zero.
assert all(nextidx==0 for _,nextidx in entries),'Unexpected chain; extend audit'
tokens=[r for r,_ in entries if r]
print('AOT TypeDef rows present',tokens,'Probe cache entry present',2 in tokens)
idx,off,_=syms['assembly_guid'];aot_mvid=cstr(sec(idx),off)
print('AOT assembly_guid',aot_mvid); assert aot_mvid.lower()==mvid.lower()

assert 2 in tokens, 'Probe missing after metadata repair'
if len(sys.argv)>3:
    pathlib.Path(sys.argv[3]).write_text('#define RD_PROBE_MVID "'+mvid+'"\n')
