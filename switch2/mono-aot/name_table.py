#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Deterministic metadata-only repair for pinned Mono AArch64 ET_REL AOT objects.
No executable sections, code relocations or runtime guards are changed."""
import pathlib, struct as s, sys, uuid, hashlib
def u16(b,o): return s.unpack_from('<H',b,o)[0]
def u32(b,o): return s.unpack_from('<I',b,o)[0]
def u64(b,o): return s.unpack_from('<Q',b,o)[0]
def cstr(b,o): return b[o:b.index(0,o)]
def metadata(b):
    pe=u32(b,60); assert b[pe:pe+4]==b'PE\0\0'
    opt=pe+24; magic=u16(b,opt); assert magic in (0x10b,0x20b)
    sec=opt+u16(b,pe+20)
    def rva(x):
        for i in range(u16(b,pe+6)):
            o=sec+40*i; v=u32(b,o+12)
            if v<=x<v+u32(b,o+16): return u32(b,o+20)+x-v
        raise ValueError('RVA out of file')
    cli=rva(u32(b,opt+(96 if magic==0x10b else 112)+14*8))
    md=rva(u32(b,cli+8)); assert b[md:md+4]==b'BSJB'
    cur=(md+16+u32(b,md+12)+3)&~3; n=u16(b,cur+2); cur+=4; streams={}
    for _ in range(n):
        off,size=s.unpack_from('<II',b,cur); end=b.index(0,cur+8)
        streams[b[cur+8:end]]=b[md+off:md+off+size]; cur=(end+4)&~3
    t=streams[b'#~']; strings=streams[b'#Strings']; guid=streams[b'#GUID']
    valid=u64(t,8); cur=24; rows={}
    for i in range(64):
        if valid>>i&1: rows[i]=u32(t,cur); cur+=4
    def width(tables,bits=0): return 4 if max(rows.get(i,0) for i in tables)>=1<<(16-bits) else 2
    def ix(data,o,w): return u16(data,o) if w==2 else u32(data,o)
    st=4 if t[6]&1 else 2; g=4 if t[6]&2 else 2
    assert rows[0]==1
    mvid_idx=ix(t,cur+2+st,g); assert mvid_idx>0
    mvid=str(uuid.UUID(bytes_le=guid[(mvid_idx-1)*16:mvid_idx*16]))
    cur+=2+st+3*g+rows.get(1,0)*(width([0,26,35,1],2)+2*st)
    stride=4+2*st+width([2,1,27],2)+width([4])+width([6])
    out={}; nested=0
    assert 0<rows[2]<65536 and 3 not in rows and 5 not in rows
    for i in range(1,rows[2]+1):
        flags=u32(t,cur); name=cstr(strings,ix(t,cur+4,st)); ns=cstr(strings,ix(t,cur+4+st,st)); cur+=stride
        if flags&7>=2: nested+=1; continue
        assert name and (ns,name) not in out.values()
        out[i]=(ns,name)
    return mvid,out,nested
def hash_name(ns,name):
    h=0
    for c in (ns+b'.' if ns else b'')+name: h=(h*31+c)&0xffffffff
    return h
def make_table(rows,buckets):
    assert 0<buckets<65536
    a=[[0,0] for _ in range(buckets)]
    for row,n in rows.items():
        i=hash_name(*n)%buckets
        while a[i][0]:
            if not a[i][1]:
                assert len(a)<65536
                a[i][1]=len(a); a.append([0,0])
            i=a[i][1]
        a[i][0]=row
    return s.pack('<H',buckets)+b''.join(s.pack('<HH',*x) for x in a)
def audit(table,rows):
    buckets=u16(table,0); assert buckets and (len(table)-2)%4==0
    a=list(s.iter_unpack('<HH',table[2:])); assert buckets<=len(a)
    seen=set(); used=set()
    for i in range(buckets):
        j=i
        while True:
            assert j<len(a) and j not in used
            row,nxt=a[j]; used.add(j)
            if row:
                assert row in rows and row not in seen and hash_name(*rows[row])%buckets==i
                seen.add(row)
            else: assert j==i and not nxt
            if not nxt: break
            assert nxt>=buckets
            j=nxt
    assert seen==set(rows) and len(used)==len(a)
def repair(dll,obj):
    mvid,rows,nested=metadata(dll.read_bytes()); e=bytearray(obj.read_bytes()); oldsha=hashlib.sha256(e).hexdigest()
    assert e[:6]==b'\x7fELF\x02\x01' and u16(e,16)==1 and u16(e,18)==183 and u16(e,56)==0
    off=u64(e,40); step=u16(e,58); n=u16(e,60); assert step==64
    sh=[s.unpack_from('<IIQQQQIIQQ',e,off+i*step) for i in range(n)]
    def sec(i): return bytes(e[sh[i][4]:sh[i][4]+sh[i][5]])
    names=sec(u16(e,62)); sn=[cstr(names,h[0]) for h in sh]
    si=sn.index(b'.symtab'); ss=sec(sh[si][6]); syms=list(s.iter_unpack('<IBBHQQ',sec(si)))
    def sym(name):
        hits=[(i,x) for i,x in enumerate(syms) if cstr(ss,x[0])==name]; assert len(hits)==1; return hits[0]
    idx,t=sym(b'class_name_table'); ri=t[3]; old=t[4]
    _,g=sym(b'assembly_guid'); assert cstr(sec(g[3]),g[4]).decode().lower()==mvid
    _,info=sym(b'mono_aot_file_info'); assert sn[ri]==b'.rodata' and sh[ri][2]==2 and sn[info[3]]==b'.data'
    original=sec(ri); buckets=u16(original,old); assert buckets
    # Audit original reachable entries (including collision chains).
    oldrows=set(); correctly_hashed=set()
    for i in range(buckets):
        j=i; visited=set()
        while True:
            assert j not in visited; visited.add(j)
            row,nxt=s.unpack_from('<HH',original,old+2+4*j)
            if row:
                oldrows.add(row)
                if row in rows and hash_name(*rows[row])%buckets==i: correctly_hashed.add(row)
            if not nxt: break
            j=nxt
    if correctly_hashed==set(rows):
        print(f'{dll.name}: MVID={mvid} original reachable rows={len(oldrows)} complete top-level={len(rows)} nested metadata={nested}; original object retained SHA256={oldsha}')
        return mvid
    table=make_table(rows,buckets); audit(table,rows)
    newoff=(len(original)+15)&~15
    changes=[]
    for i,h in enumerate(sh):
        if h[1]!=4: continue
        assert h[6]==si and h[9]==24
        for j,(dest,rel,add) in enumerate(s.iter_unpack('<QQq',sec(i))):
            target=syms[rel>>32]
            if target[3]==ri and target[4]+add==old:
                assert h[7]==info[3] and dest==info[4]+0x60 and rel&0xffffffff==257 and target[4]==0 and target[1]&15==3
                changes.append(h[4]+24*j+16)
    assert len(changes)==1,changes
    for p in changes: s.pack_into('<q',e,p,newoff)
    s.pack_into('<Q',e,sh[si][4]+idx*24+8,newoff)
    pos=(len(e)+max(16,sh[ri][8])-1)&~(max(16,sh[ri][8])-1)
    e.extend(bytes(pos-len(e))); e.extend(original); e.extend(bytes(newoff-len(original))); e.extend(table)
    s.pack_into('<QQ',e,off+ri*step+24,pos,newoff+len(table))
    # Verify every other section is byte identical except exact symbol and relocation edits.
    before=obj.read_bytes()
    allowed=set(range(changes[0],changes[0]+8))|set(range(sh[si][4]+idx*24+8,sh[si][4]+idx*24+16))|set(range(off+ri*step+24,off+ri*step+40))
    assert all(a==b or i in allowed for i,(a,b) in enumerate(zip(before,e)))
    assert bytes(e[pos:pos+len(original)])==original
    audit(bytes(e[pos+newoff:]),rows)
    obj.write_bytes(e)
    print(f'{dll.name}: MVID={mvid} original rows={len(oldrows)} complete top-level={len(rows)} nested excluded={nested} missing={len(set(rows)-oldrows)} buckets={buckets} bytes={len(table)} old SHA256={oldsha} new SHA256={hashlib.sha256(e).hexdigest()}')
    return mvid
def selftest():
    # Empty namespace, Unicode, generics, duplicate simple names, forced collisions.
    rows={1:(b'',b'<Module>'),2:(b'A',b'X'),3:(b'B',b'X'),4:(b'A',b'G`1'),5:('Å'.encode(),b'X')}
    t=make_table(rows,1); audit(t,rows); assert len(t)==22
    bad=bytearray(t); s.pack_into('<H',bad,4,65535)
    try: audit(bad,rows)
    except AssertionError: pass
    else: raise AssertionError('bad chain accepted')
    try: audit(make_table({1:rows[1]},11),rows)
    except AssertionError: pass
    else: raise AssertionError('omission accepted')
    print('Name-table regression: PASS')
if __name__=='__main__':
    selftest()
    if len(sys.argv)>1:
        mvid=repair(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]))
        if len(sys.argv)>3: pathlib.Path(sys.argv[3]).write_text('#define RD_STRESS_MVID "'+mvid+'"\n')
