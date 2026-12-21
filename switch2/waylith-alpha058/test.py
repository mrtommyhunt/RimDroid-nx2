# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess,sys,tempfile
src=Path(sys.argv[1]).read_text()
start=src.index('int64_t SystemNative_SysConf(int32_t name)')
end=src.index('\n}',start)+2
code='''
#include <stdint.h>
#include <unistd.h>
#include <errno.h>
#include <assert.h>
#define assert_msg(...) ((void)0)
enum { PAL_SC_CLK_TCK=1, PAL_SC_PAGESIZE=2 };
static int calls;
void Rd58PageQuery(void){++calls;errno=EIO;}
'''+src[start:end]+'''
int main(void){
    errno=EBUSY;
#ifdef TARGET_LIBNX
    assert(SystemNative_SysConf(PAL_SC_PAGESIZE)==4096 && errno==EBUSY);
    assert(SystemNative_SysConf(PAL_SC_PAGESIZE)==4096 && calls==2);
    assert(SystemNative_SysConf(PAL_SC_CLK_TCK)==-1 && errno==EINVAL);
#else
    assert(SystemNative_SysConf(PAL_SC_PAGESIZE)==sysconf(_SC_PAGESIZE));
    assert(SystemNative_SysConf(PAL_SC_CLK_TCK)==sysconf(_SC_CLK_TCK));
    assert(calls==0);
#endif
    errno=0;assert(SystemNative_SysConf(999)==-1 && errno==EINVAL);
}
'''
with tempfile.TemporaryDirectory() as d:
    for flags in [[],['-DTARGET_LIBNX']]:
        exe=str(Path(d)/'query')
        subprocess.run(['/usr/bin/gcc','-std=c11','-Wall','-Werror',*flags,'-x','c','-','-o',exe],input=code,text=True,check=True)
        subprocess.check_call([exe])
print('Alpha058 SysConf native and desktop paths PASS')
