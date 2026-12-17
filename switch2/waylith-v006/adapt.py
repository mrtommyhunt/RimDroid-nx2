#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Install v006 into the pinned source checkout; fail on unexpected anchors."""
from pathlib import Path
import sys, shutil, subprocess
r=Path(sys.argv[1])
here=Path(__file__).resolve().parent
assert subprocess.check_output(["git","-C",str(r),"rev-parse","HEAD"],text=True).strip()=="4a1e59e06fba330166a070eab784cc37a3232f6a"
def replace(path,old,new):
    p=r/path
    s=p.read_text()
    assert s.count(old)==1,(path,old)
    p.write_text(s.replace(old,new))
shutil.copyfile(here/"source/mapping.cpp",r/"src/coreclr/pal/src/map/libnx/mapping.cpp")
# No fsdevPread in pinned libounce. Reject offset reads; no seek/read race.
(r/"src/coreclr/pal/src/map/libnx/pread.c").write_text(
    "#include <unistd.h>\n#include <errno.h>\nssize_t pread(int fd, void* b, size_t n, off_t o) { (void)fd; (void)b; (void)n; (void)o; errno=ENOTSUP; return -1; }\n")
v=r/"src/coreclr/pal/src/map/libnx/virtual.cpp"
s=v.read_text()
start=s.index("        Result rc = svcSetMemoryPermission(")
end=s.index("\n    }\n    *oldProtect = old;",start)
s=s[:start]+"""        // v006: no foreign or executable permission changes.
        if (LibnxRuntimeDiagnostic) LibnxRuntimeDiagnostic("Waylith: unowned protection change blocked");
        SetLastError(ERROR_NOT_SUPPORTED);
        return FALSE;"""+s[end:]
v.write_text(s)
# Use installed, verified libounce rather than rebuilding the Switch 1 fork.
p=r/"eng/libnx/build.py"
s=p.read_text()
start=s.index("    libnx = git_source(lock['libnx']")
end=s.index("    icu = out / 'icu'",start)
s=s[:start]+'''    env = os.environ.copy()
    env.update(DEVKITPRO=str(original), DEVKITA64=str(original / 'devkitA64'))
    env['PATH'] = str(original / 'devkitA64/bin') + ':' + str(original / 'tools/bin') + ':' + env['PATH']
    overlay = out / 'devkitpro'
    overlay.mkdir(exist_ok=True)
    for path in original.iterdir():
        if path.name != 'libnx' and not (overlay / path.name).exists():
            (overlay / path.name).symlink_to(path, target_is_directory=path.is_dir())
    nx = overlay / 'libnx'
    shutil.copytree(original / 'libounce', nx, dirs_exist_ok=True)
    kai = original / 'portlibs/switch2/include'
    shutil.copy2(kai / 'kaihen.h', nx / 'include/kaihen.h')
    shutil.copytree(kai / 'kaihen', nx / 'include/kaihen', dirs_exist_ok=True)
    env.update(DEVKITPRO=str(overlay), DEVKITA64=str(original / 'devkitA64'), ROOTFS_DIR=str(overlay))
    env['CFLAGS'] = '-D__SWITCH2__ ' + env.get('CFLAGS', '')
    env['CXXFLAGS'] = '-D__SWITCH2__ ' + env.get('CXXFLAGS', '')
'''+s[end:]
s=s.replace("'libnx': lock['libnx']['revision']","'libnx': 'libounce-20261127'")
s=s.replace("arch + ' -g -O2","arch + ' -D__SWITCH2__ -g -O2")
p.write_text(s)
h="src/coreclr/pal/tests/libnx/host/build.py"
replace(h,"'-DHOST_MANAGED_DIR=", "'-D__SWITCH2__', '-DHOST_MANAGED_DIR=")
replace(h,"'-Wl,--export-dynamic-symbol=coreclr_initialize',","'-Wl,--undefined=coreclr_initialize', '-Wl,--export-dynamic-symbol=coreclr_initialize',")
replace(h,"'-lnx', '-o',","'-L' + str(devkitpro / 'portlibs/switch2/lib'), '-lkaihen', '-lnx', '-o',")
main="src/coreclr/pal/tests/libnx/host/main.cpp"
replace(main,"int main(int argc, char** argv)\n{","""extern "C" int WaylithPalSmoke(FILE*);
int main(int argc, char** argv)
{
    // Unconditional compile-time gate: actual runtime linked, never invoked.
    FILE* waylith = fopen("sdmc:/rimdroid-nx2-waylith.log", "a");
    if (!waylith) return 1;
    fprintf(waylith, "\\n----- Boot: Waylith v0.0.6 linked CoreCLR preflight -----\\n");
    int code = WaylithPalSmoke(waylith);
    fprintf(waylith, "PAL diagnostic result=%d; CORECLR BLOCKED: file mapping and JIT not implemented. No managed code executed.\\n", code);
    fflush(waylith); fclose(waylith); return code;
""")
# Retain upstream source and license in the build evidence. No changes to dependencies' audit checks.
subprocess.check_call(["git","-C",str(r),"diff","--check"])
print("Waylith PAL installed. Full runtime startup intentionally blocked.")
