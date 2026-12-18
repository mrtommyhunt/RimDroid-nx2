#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess,sys
elf=sys.argv[1]
print(subprocess.check_output(["aarch64-linux-gnu-readelf","-h","-lW",elf],text=True))
frames=[0x8005738,0x81b5384,0x80ad120,0x819cf98,0x819dbbc,0x819dddc,0x801a6a4,0x8005d3c,0x80033cc,0x8005740,0x8005790,0x88af738,0x800573c]
# Return address points after call. Retain both raw and candidate rebased
# interpretation; use ELF PT_LOAD ranges to choose, not guessed labels.
for base in (0,0x8000000):
    print(f"\nCandidate address bias {base:#x}; call-site addresses (return - 4)")
    addresses=[hex(a-base-4) for a in frames]
    print(subprocess.check_output(["aarch64-linux-gnu-addr2line","-a","-f","-C","-i","-e",elf,*addresses],text=True))
