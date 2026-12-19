# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess,sys
here=Path(__file__).resolve().parent
runtime=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha024/adapt.py'),str(runtime)])
host=runtime/'src/coreclr/pal/tests/libnx/host'
for name in ('main.cpp','alpha_journal.h','bank.h'):
    path=host/name
    path.write_text(path.read_text().replace('Waylith alpha024','Waylith alpha025')
        .replace('Alpha024 X:', 'Alpha025 X:').replace('Alpha024 game unavailable','Alpha025 game unavailable')
        .replace('Alpha024 BRANCH26','Alpha025 BRANCH26').replace('Alpha024 methods=','Alpha025 methods='))
subprocess.check_call(['git','-C',str(runtime),'diff','--check'])
