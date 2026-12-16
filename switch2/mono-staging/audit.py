#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import pathlib,re,sys
root=pathlib.Path(sys.argv[1]) / "src/mono/mono"
regex=re.compile(r"MINI_(BEGIN|END)_CODEGEN_EX|mono_codeman_(enable|disable)_write(?:_ex)?\s*\(|nx_jit_flush_cache|mono_arch_patch_(callsite|jump_trampoline|code_new)|mono_arch_(set|clear)_breakpoint")
print("file,line,site")
for p in sorted(root.rglob("*")):
    if p.suffix not in (".c",".h"): continue
    for i,line in enumerate(p.read_text(errors="replace").splitlines(),1):
        if regex.search(line):
            print(f'{p.relative_to(root)},{i},"{line.strip().replace(chr(34),chr(34)*2)}"')
