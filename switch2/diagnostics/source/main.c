// SPDX-License-Identifier: GPL-3.0-or-later
// v0.0.2: bounded diagnostics, no game execution or JIT.
#include <switch.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static char report[4096];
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

static void memory_probe(void) {
    u64 total = 0, used = 0;
    Result a = svcGetInfo(&total, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0);
    Result b = svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
    if (R_SUCCEEDED(a) && R_SUCCEEDED(b) && total >= used) {
        note("Process memory limit: %llu MiB\n", (unsigned long long)(total / 1048576));
        note("Process memory used:  %llu MiB\n", (unsigned long long)(used / 1048576));
        note("Process headroom:     %llu MiB (estimate)\n",
             (unsigned long long)((total - used) / 1048576));
    } else {
        note("Process memory unavailable: 0x%x / 0x%x\n", (unsigned)a, (unsigned)b);
    }

    const size_t bytes = 65536;
    volatile unsigned char *p = malloc(bytes);
    if (!p) { note("64 KiB allocation: FAIL\n"); return; }
    for (size_t i = 0; i < bytes; ++i) p[i] = (unsigned char)(i ^ 0xa5);
    bool ok = true;
    for (size_t i = 0; i < bytes; ++i)
        if (p[i] != (unsigned char)(i ^ 0xa5)) { ok = false; break; }
    free((void *)p);
    note("64 KiB allocation/readback: %s\n", ok ? "PASS" : "FAIL");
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
        snprintf(log_path, sizeof(log_path), "sdmc:/rimdroid-nx2-v002-%02d.txt", i);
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

static void show(void) {
    consoleClear();
    printf("%s\nA: save new SD log and verify readback\nY: run optional GPU color test\n+: exit\n", report);
    consoleUpdate(NULL);
}

static const char *gl_string(GLenum name) {
    const GLubyte *s = glGetString(name);
    return s ? (const char *)s : "(unavailable)";
}

// Console is released before this function; no simultaneous window ownership.
static bool gpu_probe(PadState *pad) {
    EGLDisplay d = EGL_NO_DISPLAY;
    EGLSurface s = EGL_NO_SURFACE;
    EGLContext c = EGL_NO_CONTEXT;
    bool initialized = false, current = false, ok = false;
    const char *step = "eglGetDisplay";
    d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d == EGL_NO_DISPLAY) goto cleanup;
    step = "eglInitialize";
    if (!eglInitialize(d, NULL, NULL)) goto cleanup;
    initialized = true;
    step = "eglBindAPI";
    if (!eglBindAPI(EGL_OPENGL_ES_API)) goto cleanup;
    const EGLint ca[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_NONE };
    EGLConfig cfg;
    EGLint count = 0;
    step = "eglChooseConfig";
    if (!eglChooseConfig(d, ca, &cfg, 1, &count) || !count) goto cleanup;
    step = "eglCreateWindowSurface";
    s = eglCreateWindowSurface(d, cfg, nwindowGetDefault(), NULL);
    if (s == EGL_NO_SURFACE) goto cleanup;
    const EGLint ctx[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE };
    step = "eglCreateContext";
    c = eglCreateContext(d, cfg, EGL_NO_CONTEXT, ctx);
    if (c == EGL_NO_CONTEXT) goto cleanup;
    step = "eglMakeCurrent";
    if (!eglMakeCurrent(d, s, s, c)) goto cleanup;
    current = true;
    note("GL vendor: %s\nGL renderer: %s\nGL version: %s\n",
         gl_string(GL_VENDOR), gl_string(GL_RENDERER), gl_string(GL_VERSION));
    EGLint width = 0, height = 0;
    step = "eglQuerySurface";
    if (!eglQuerySurface(d, s, EGL_WIDTH, &width) ||
        !eglQuerySurface(d, s, EGL_HEIGHT, &height) || width <= 0 || height <= 0)
        goto cleanup;
    glViewport(0, 0, width, height);
    note("EGL surface: %dx%d\n", width, height);

    // One deterministic clear + readback, then present. No shaders or stress test.
    glClearColor(0.f, 1.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    unsigned char pixel[4] = {0};
    glReadPixels(width / 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    GLenum err = glGetError();
    bool pixel_ok = err == GL_NO_ERROR && pixel[0] <= 4 &&
                    pixel[1] >= 251 && pixel[2] <= 4;
    note("GPU green pixel readback: %s (%u,%u,%u; GL 0x%x)\n",
         pixel_ok ? "PASS" : "FAIL", pixel[0], pixel[1], pixel[2], (unsigned)err);
    step = "eglSwapBuffers";
    if (!eglSwapBuffers(d, s)) goto cleanup;
    note("GPU first frame presented: PASS\n");
    ok = pixel_ok;
    bool blue = false;
    while (appletMainLoop()) {
        padUpdate(pad);
        u64 buttons = padGetButtonsDown(pad);
        if (buttons & (HidNpadButton_Plus | HidNpadButton_B)) break;
        if (buttons & HidNpadButton_A) blue = !blue;
        glClearColor(0.f, blue ? 0.f : 1.f, blue ? 1.f : 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!eglSwapBuffers(d, s)) { ok = false; goto cleanup; }
    }
    step = NULL;
cleanup:
    if (step) note("GPU test failed at %s (EGL 0x%x)\n", step, (unsigned)eglGetError());
    if (current) eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (c != EGL_NO_CONTEXT) eglDestroyContext(d, c);
    if (s != EGL_NO_SURFACE) eglDestroySurface(d, s);
    if (initialized) eglTerminate(d);
    note("GPU test result: %s\n", ok ? "PASS" : "FAIL");
    return ok;
}

int main(void) {
    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);
    note("RimDroid-NX2 v0.0.2 diagnostics\n\n");
    memory_probe();
    storage_probe();
    note("GPU test is optional; not yet run.\n");
    show();
    bool gpu_ran = false;
    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 buttons = padGetButtonsDown(&pad);
        if (buttons & HidNpadButton_Plus) break;
        if (buttons & HidNpadButton_A) { save_log(); show(); }
        if ((buttons & HidNpadButton_Y) && !gpu_ran) {
            gpu_ran = true;
            note("Starting GPU test. A toggles green/blue, B or + exits GPU.\n");
            show();
            consoleExit(NULL);
            gpu_probe(&pad);
            consoleInit(NULL);
            show();
        }
        consoleUpdate(NULL);
    }
    note("Diagnostics exit requested.\n");
    if (log_fd >= 0) {
        close(log_fd);
        fsdevCommitDevice("sdmc");
    }
    consoleExit(NULL);
    return 0;
}
