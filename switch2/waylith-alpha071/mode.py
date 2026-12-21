# SPDX-License-Identifier: GPL-3.0-or-later
import os, subprocess

def select(request,paths):
    if request in ('fast','incremental','full'):
        return request
    # Unavailable history and changes to workflow/native inputs require a native build.
    if paths and all(p.startswith((b'switch2/waylith-alpha071/prepare/',b'switch2/waylith-alpha071/maps/',b'switch2/waylith-alpha071/sample/')) or
                     p in (b'switch2/waylith-alpha071/README.md',b'switch2/waylith-alpha071/mode.py') for p in paths):
        return 'fast'
    return 'incremental'

if __name__=='__main__':
    before=os.environ.get('BEFORE','')
    paths=[]
    if before and before.strip('0'):
        result=subprocess.run(['git','diff','--name-only','--no-renames','-z',before,'HEAD'],capture_output=True)
        if result.returncode==0:
            paths=result.stdout.rstrip(b'\0').split(b'\0')
    print(select(os.environ.get('REQUEST',''),paths))

