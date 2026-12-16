// SPDX-License-Identifier: GPL-3.0-or-later
// v0.0.3: bounded, opt-in original synthetic runtime diagnostics.
#include <switch.h>
#include <switch/kernel/jit.h>
#include <switch/runtime/env.h>
#include "fixture.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static char report[8192];
static size_t report_len;
static int log_fd = -1;
static char log_path[96];

static bool write_all(int fd, const char *p, size_t len) {
    while (len) {
        ssize_t n = write(fd, p, len);
        if (n <= 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

static void note(const char *fmt, ...) {
    char line[512];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    if (n < 0) return;
    size_t len = strnlen(line, sizeof(line));
    if (len < sizeof(report) - report_len) {
        memcpy(report + report_len, line, len);
        report_len += len;
        report[report_len] = '\0';
    }
    if (log_fd >= 0 && !write_all(log_fd, line, len)) {
        close(log_fd);
        log_fd = -1;
    }
}

static void memory_snapshot(void) {
    u64 total = 0, used = 0;
    Result a = svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    Result b = svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    note("Kernel total: %llu B (rc 0x%x)\nKernel charged: %llu B (rc 0x%x)\n",
         (unsigned long long)total,(unsigned)a,(unsigned long long)used,(unsigned)b);
    if (R_SUCCEEDED(a) && R_SUCCEEDED(b) && total >= used)
        note("Uncharged: %llu B (NOT malloc headroom)\n", (unsigned long long)(total-used));
    if (envHasHeapOverride())
        note("Loader heap reservation: %llu B\n",(unsigned long long)envGetHeapOverrideSize());
    else note("No loader heap override reported.\n");
}
static void heap_probe(void) {
    const size_t sizes[] = {65536, 1<<20, 4<<20, 16<<20, 64<<20};
    memory_snapshot();
    for (size_t j=0; j<sizeof(sizes)/sizeof(sizes[0]); ++j) {
        size_t n=sizes[j];
        volatile unsigned char *p=malloc(n);
        if (!p) { note("malloc %zu KiB: FAIL; stopping\n",n/1024); break; }
        for (size_t i=0;i<n;i+=4096) p[i]=(unsigned char)((i/4096)^0xa5);
        p[n-1]=0x5a;
        bool ok=p[n-1]==0x5a;
        for (size_t i=0;i<n;i+=4096) if (p[i]!=(unsigned char)((i/4096)^0xa5)) {ok=false;break;}
        free((void *)p);
        note("Heap %zu KiB page touch/readback/free: %s\n",n/1024,ok?"PASS":"FAIL");
        if (!ok) break;
    }
    memory_snapshot();
    note("Only tested sizes; no maximum heap estimate.\n");
}

static void storage_probe(void) {
    FsFileSystem *sd = fsdevGetDeviceFileSystem("sdmc");
    if (!sd) { note("SD card: not mounted\n"); return; }
    s64 total = 0, avail = 0;
    Result a = fsFsGetTotalSpace(sd, "/", &total);
    Result b = fsFsGetFreeSpace(sd, "/", &avail);
    if (R_SUCCEEDED(a) && R_SUCCEEDED(b) && total >= avail && avail >= 0) {
        note("SD capacity: %llu MiB\n", (unsigned long long)(total / 1048576));
        note("SD free:     %llu MiB\n", (unsigned long long)(avail / 1048576));
    } else {
        note("SD space query unavailable: 0x%x / 0x%x\n", (unsigned)a, (unsigned)b);
    }
}

static void save_log(void) {
    if (log_fd >= 0) return;
    // Never truncate existing files. Only create a small diagnostics log on request.
    for (int i = 0; i < 100; ++i) {
        snprintf(log_path, sizeof(log_path), "sdmc:/rimdroid-nx2-v003-%02d.txt", i);
        log_fd = open(log_path, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (log_fd >= 0) break;
        if (errno != EEXIST) break;
    }
    if (log_fd < 0) {
        note("SD log creation: FAIL (errno %d)\n", errno);
        return;
    }
    size_t len = report_len;
    char verify[sizeof(report)];
    bool ok = write_all(log_fd, report, len) && lseek(log_fd, 0, SEEK_SET) == 0;
    size_t done = 0;
    while (ok && done < len) {
        ssize_t n = read(log_fd, verify + done, len - done);
        if (n <= 0) { ok = false; break; }
        done += (size_t)n;
    }
    ok = ok && done == len && memcmp(verify, report, len) == 0;
    if (lseek(log_fd, 0, SEEK_END) < 0) ok = false;
    note("SD log write/readback: %s\n", ok ? "PASS" : "FAIL");
    note("Log: %s\n", log_path);
}


static bool runtime_blocked;
static void checkpoint(void) {
    if (log_fd >= 0) {
        if (fsync(log_fd) != 0) note("Log fsync failed: %d\n",errno);
        Result rc=fsdevCommitDevice("sdmc");
        if (R_FAILED(rc)) note("SD commit failed: 0x%x\n",(unsigned)rc);
    }
}
static void show(void) {
    consoleClear();
    // Keep latest 16 lines on the display, retaining the complete SD log.
    const char *tail=report+report_len;
    unsigned lines=0;
    while(tail>report) { --tail; if(*tail=='\n' && ++lines>16) {++tail;break;} }
    printf("%s\nA: save log   X: bounded heap\nY: JIT (42, 43)   B: synthetic ELF (+7)\n+: exit\n",tail);
    consoleUpdate(NULL);
}
static bool execute_probe(const unsigned char *code, size_t bytes, bool republish) {
    if (runtime_blocked) { note("Runtime tests blocked after previous SDK error.\n"); return false; }
    Jit j={0};
    Result rc=jitCreate(&j,0x1000);
    note("jitCreate(4096): 0x%x\n",(unsigned)rc);
    if (R_FAILED(rc)) { runtime_blocked=true; return false; }
    bool ok=false;
    rc=jitTransitionToWritable(&j);
    note("Writable transition: 0x%x\n",(unsigned)rc);
    if (R_FAILED(rc) || !jitGetRwAddr(&j) || !jitGetRxAddr(&j)) goto out;
    memset(jitGetRwAddr(&j),0,0x1000);
    memcpy(jitGetRwAddr(&j),code,bytes);
    rc=jitTransitionToExecutable(&j);
    note("Publish RX: 0x%x\n",(unsigned)rc);
    if (R_FAILED(rc)) goto out;
    note("About to call known synthetic ARM64 RX code.\n"); checkpoint(); show();
    int (*fn)(int)=(int (*)(int))jitGetRxAddr(&j);
    int actual=fn(35);
    note("RX returned %d (expected 42)\n",actual);
    if (actual!=42) goto out;
    if (republish) {
        rc=jitTransitionToWritable(&j);
        note("Republish writable: 0x%x\n",(unsigned)rc);
        if (R_FAILED(rc)) goto out;
        const uint32_t mov43=0x52800560;
        memcpy(jitGetRwAddr(&j),&mov43,4);
        rc=jitTransitionToExecutable(&j);
        note("Republish RX: 0x%x\n",(unsigned)rc);
        if (R_FAILED(rc)) goto out;
        note("About to call republished RX.\n"); checkpoint(); show();
        actual=fn(35);
        note("Republished RX returned %d (expected 43)\n",actual);
        if (actual!=43) goto out;
    }
    ok=true;
out:
    rc=jitClose(&j);
    note("jitClose: 0x%x\n",(unsigned)rc);
    if (R_FAILED(rc)||!ok) runtime_blocked=true;
    return ok && R_SUCCEEDED(rc);
}
static void jit_probe(void) {
    const uint32_t code[]={0x52800540,0xd65f03c0}; // mov w0,#42; ret
    note("JIT probe starting.\n"); checkpoint(); show();
    bool ok=execute_probe((const unsigned char *)code,sizeof(code),true);
    note("Synthetic executable memory: %s\n",ok?"PASS":"FAIL");
}
static void library_probe(void) {
    const char *path="sdmc:/rimdroid-nx2-v003-probe.so";
    unsigned char image[sizeof(expected_fixture)+1];
    note("Reading fixed fixture: %s\n",path);
    FILE *fp=fopen(path,"rb");
    if (!fp) {note("Fixture open: FAIL (errno %d)\n",errno);return;}
    size_t n=fread(image,1,sizeof(image),fp);
    bool read_ok=!ferror(fp);
    fclose(fp);
    size_t offset=0;
    if (!read_ok || !fixture_resolve(image,n,&offset)) {
        note("ELF fixture rejected: wrong size/content/format. No execution.\n");return;
    }
    note("ELF64 AArch64 ET_DYN RX segment + probe_add: PASS\n");
    checkpoint(); show();
    bool ok=execute_probe(image+offset,8,false);
    note("Synthetic library load/call/close: %s\n",ok?"PASS":"FAIL");
}
int main(void) {
    consoleInit(NULL);
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    PadState pad; padInitializeDefault(&pad);
    note("RimDroid-NX2 v0.0.3 runtime diagnostics\n");
    memory_snapshot(); storage_probe();
    note("Save SD log before running optional probes.\n");
    show();
    bool heap_ran=false,jit_ran=false,library_ran=false;
    while(appletMainLoop()) {
        padUpdate(&pad);
        u64 buttons=padGetButtonsDown(&pad);
        if(buttons&HidNpadButton_Plus) break;
        if(buttons&HidNpadButton_A) save_log();
        else if(buttons&(HidNpadButton_X|HidNpadButton_Y|HidNpadButton_B)) {
            if(log_fd<0) note("Press A to create the SD log first.\n");
            else if((buttons&HidNpadButton_X)&&!heap_ran) {heap_ran=true;heap_probe();}
            else if((buttons&HidNpadButton_Y)&&!jit_ran) {jit_ran=true;jit_probe();}
            else if((buttons&HidNpadButton_B)&&!library_ran) {library_ran=true;library_probe();}
        }
        if(buttons) {checkpoint();show();}
        consoleUpdate(NULL);
    }
    note("Diagnostics exit requested.\n"); checkpoint();
    if(log_fd>=0) close(log_fd);
    consoleExit(NULL);
    return 0;
}
