#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Audit the actual readelf/nm output, not a guess at trampoline completeness."""
import pathlib,re,sys,collections
root=pathlib.Path(sys.argv[1])
sym={}
for line in (root/'System.Private.CoreLib.dll.symbols.txt').read_text().splitlines():
    m=re.fullmatch(r'([0-9a-fA-F]+) ([TtRrDdBb]) (\S+)',line)
    if m:sym[m[3]]=(int(m[1],16),m[2])
for name in ("interp_to_native_trampoline","native_to_interp_trampoline","restore_context","call_filter","throw_exception","rethrow_exception","generic_trampoline_jit","gsharedvt_trampoline"):
    assert name in sym and sym[name][1].lower()=="t", name
    print(name,hex(sym[name][0]),"text symbol")
for name in ("specific_trampolines","static_rgctx_trampolines","imt_trampolines","gsharedvt_arg_trampolines","ftnptr_arg_trampolines","unbox_arbitrary_trampolines"):
    assert name in sym and name+"_e" in sym, name
    size=sym[name+"_e"][0]-sym[name][0]
    assert size>=0
    print(name,size,"bytes", "(empty; not proof of coverage)" if not size else "")
for f in sorted(root.glob("*.dll.relocations.txt")):
    counts=collections.Counter(re.findall(r'\bR_AARCH64_[A-Z0-9_]+\b',f.read_text()))
    print(f.name,dict(counts))
if (root/"final-program-headers.txt").exists():
    segments=[]
    for line in (root/"final-program-headers.txt").read_text().splitlines():
        m=re.match(r'\s*LOAD\s+0x\w+\s+(0x\w+)\s+0x\w+\s+0x\w+\s+(0x\w+)\s+([RWE ]+)\s+0x\w+',line)
        if m:
            base,size=int(m[1],16),int(m[2],16)
            flags=m[3].replace(" ","")
            assert not ("W" in flags and "E" in flags),line
            segments.append((base,base+size,flags))
    assert len(segments)>=3
    assert "TEXTREL" not in (root/"final-dynamic.txt").read_text()
    reloc=(root/"final-relocations.txt").read_text()
    # GNU readelf expands RELR locations, including bitmap continuation lines.
    count=0
    for line in reloc.splitlines():
        m=re.match(r'^\s*(?:\d{4,}:\s+[0-9a-f]{16}\s+)?([0-9a-f]{16})\s+\S+',line)
        if m:
            dest=int(m[1],16)
            assert any(lo<=dest and dest+8<=hi and "W" in flag and "E" not in flag for lo,hi,flag in segments),line
            count+=1
    declared=re.search(r"relocate (\d+) locations",reloc)
    assert declared and count==int(declared[1]),(count,declared)
    assert ".rela.dyn" not in reloc, "Unexpected additional relocation format: audit required"
    print("Final RELR destinations in non-executable writable segment:",count)
print("Static evidence only; runtime module load, GOT semantics and invocation remain device tests.")
