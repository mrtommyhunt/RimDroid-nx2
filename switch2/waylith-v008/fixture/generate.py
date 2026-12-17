#!/usr/bin/env python3
from pathlib import Path
import sys, struct
b=Path(sys.argv[1]).read_bytes()
assert 4096<len(b)<=16*1024*1024 and b[:2]==b"MZ"
off=struct.unpack_from("<I",b,0x3c)[0]
assert b[off:off+4]==b"PE\0\0"
h=14695981039346656037
for x in b: h=((h^x)*1099511628211)&0xffffffffffffffff
Path(sys.argv[2]).write_text(f"#pragma once\n#define WAYLITH_FIXTURE_SIZE {len(b)}u\n#define WAYLITH_FIXTURE_FNV UINT64_C(0x{h:016x})\n")
print(f"fixture bytes={len(b)} fnv1a64={h:016x}")
