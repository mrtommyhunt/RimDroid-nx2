# TASK 15 — Recommended diagnostic and invocation patches (static proposal)

## Evidence label and constraints

- **Static proposal only. Not applied to any working branch, NRO, CI workflow, or game file.**
- Apply, if at all, only to an isolated copy of `switch2/mono-v0.0.9`.
- Keep `allocator.c`, `source_rebuild.sh`, executable-memory guards, reader leases, and publication checks unchanged.
- Do not enable JIT/tiering/debugger paths to force execution.
- Do not call managed `ToString()` on an exception during first bring-up: that would be another managed invocation and could require additional trampolines.

The patch below has two purposes:

1. Determine whether the `NULL` class result is an AOT name-cache short-circuit, a metadata error, or a wrong/stale DLL.
2. If class resolution succeeds, perform a genuine `mono_runtime_invoke()` of the real `RimDroidNX2.Probe.Answer()` and report the unboxed `Int32`.

## A. Exact patch to `switch2/mono-aot/main.c`

### A1. Add includes and two small helpers

Apply to the include block near the top of the isolated copy:

```diff
 #include <string.h>
 #include "mono-codeman-libnx.h"
+#include <mono/metadata/appdomain.h>
+#include <mono/metadata/assembly.h>
+#include <mono/metadata/blob.h>
+#include <mono/metadata/class.h>
+#include <mono/metadata/image.h>
+#include <mono/metadata/loader.h>
+#include <mono/metadata/metadata.h>
+#include <mono/metadata/object.h>
+#include <mono/metadata/row-indexes.h>
+#include <mono/metadata/tokentype.h>
+#include <mono/utils/mono-error.h>
+/*
+ * Diagnostic only: mono_class_from_name_checked() is not a public embedding API.
+ * Build against the source-rebuilt dotnet_runtime 289cdaa tree, whose include
+ * path contains mono/metadata/class-internals.h. If that header is unavailable,
+ * omit the checked-API call and keep the direct-token path below.
+ */
+#include <mono/metadata/class-internals.h>
 extern int rd_nx_jit_publish_new(void*,size_t);
```

Add helpers after `required()` and before `register_aot_modules()`:

```c
static const char *nz (const char *s) { return s ? s : ""; }

/*
 * Decode real TypeDef metadata. This does not execute managed code.
 * It also gives a token that bypasses get_class_from_name if needed.
 */
static uint32_t find_probe_typedef_token (MonoImage *image,
                                          const char *want_ns,
                                          const char *want_name)
{
    int rows = mono_image_get_table_rows (image, MONO_TABLE_TYPEDEF);
    const MonoTableInfo *t = mono_image_get_table_info (image, MONO_TABLE_TYPEDEF);
    report("TypeDef rows=%d\n", rows);
    if (!t || rows <= 0)
        return 0;

    for (int i = 0; i < rows; i++) {
        uint32_t cols[MONO_TYPEDEF_SIZE];
        mono_metadata_decode_row (t, i, cols, MONO_TYPEDEF_SIZE);
        const char *ns = mono_metadata_string_heap (image, cols[MONO_TYPEDEF_NAMESPACE]);
        const char *name = mono_metadata_string_heap (image, cols[MONO_TYPEDEF_NAME]);
        uint32_t token = MONO_TOKEN_TYPE_DEF | (uint32_t)(i + 1);

        report("TypeDef[%u] token=0x%08x ns='%s' name='%s' flags=0x%04x\n",
               (unsigned)(i + 1), (unsigned)token, nz(ns), nz(name),
               (unsigned)cols[MONO_TYPEDEF_FLAGS]);

        if (ns && name && !strcmp (ns, want_ns) && !strcmp (name, want_name))
            return token;
    }
    return 0;
}
```

### A2. Replace the assembly-open/class-resolution block

Replace current `main.c:149-155`:

```c
    report("Stage: opening original Probe.dll.\n");
    MonoAssembly *assembly=mono_domain_assembly_open(domain,"Probe.dll");
    if(!assembly){report("Assembly load FAIL\n");goto cleanup;}
    MonoImage *image=mono_assembly_get_image(assembly);
    MonoClass *klass=image?mono_class_from_name(image,"RimDroidNX2","Probe"):NULL;
    if(!klass){report("Class resolution FAIL\n");goto cleanup;}
    report("Original managed assembly/class load PASS\n");
```

with:

```c
    report("Stage: opening original Probe.dll.\n");
    MonoAssembly *assembly = mono_domain_assembly_open (domain, "Probe.dll");
    if (!assembly) { report("Assembly load FAIL\n"); goto cleanup; }

    MonoImage *image = mono_assembly_get_image (assembly);
    if (!image) { report("Assembly image FAIL\n"); goto cleanup; }

    MonoAssemblyName *aname = mono_assembly_get_name (assembly);
    report("Loaded image: name='%s' filename='%s' assembly='%s'\n",
           nz(mono_image_get_name(image)),
           nz(mono_image_get_filename(image)),
           aname ? nz(mono_assembly_name_get_name(aname)) : "");

    uint32_t probe_token = find_probe_typedef_token (image, "RimDroidNX2", "Probe");
    report("Expected proxy token=0x020000002; decoded token=0x%08x\n",
           (unsigned)probe_token);
    if (!probe_token) {
        report("Class resolution FAIL: no RimDroidNX2.Probe TypeDef in loaded image\n");
        goto cleanup;
    }

    /*
     * The public API swallows MonoError. Use the checked API for diagnosis,
     * while keeping the original public result for comparison.
     */
    MonoError class_error;
    mono_error_init (&class_error);
    MonoClass *klass_checked = mono_class_from_name_checked (
        image, "RimDroidNX2", "Probe", &class_error);
    report("Checked lookup: class=%p ok=%d code=%u msg='%s'\n",
           (void*)klass_checked,
           mono_error_ok(&class_error) ? 1 : 0,
           (unsigned)mono_error_get_error_code(&class_error),
           nz(mono_error_get_message(&class_error)));
    mono_error_cleanup (&class_error);

    MonoClass *klass = mono_class_from_name (image, "RimDroidNX2", "Probe");
    report("Public lookup: class=%p\n", (void*)klass);

    /*
     * Diagnostic token path. This resolves a real MonoClass from real metadata;
     * it is not a mock, fixture, native stub, or safety-guard bypass.
     * Use it only to distinguish an AOT name-cache miss from a metadata failure.
     */
    if (!klass) {
        klass = mono_class_get (image, probe_token);
        report("Direct token lookup 0x%08x: class=%p\n",
               (unsigned)probe_token, (void*)klass);
        if (klass) {
            const char *ns = mono_class_get_namespace (klass);
            const char *name = mono_class_get_name (klass);
            report("Direct class: ns='%s' name='%s'\n", nz(ns), nz(name));
            if (!ns || strcmp(ns, "RimDroidNX2") ||
                !name || strcmp(name, "Probe"))
                klass = NULL;
        }
    }

    if (!klass) { report("Class resolution FAIL\n"); goto cleanup; }
    report("Original managed assembly/class load PASS\n");
```

### A3. Replace the invocation block

Replace current `main.c:156-169` with:

```c
    MonoMethod *m = mono_class_get_method_from_name (klass, "Answer", 0);
    if (!m) { report("Method resolution FAIL\n"); goto cleanup; }

    uint32_t iflags = 0;
    uint32_t mflags = mono_method_get_flags (m, &iflags);
    MonoMethodSignature *sig = mono_method_signature (m);
    MonoType *ret = sig ? mono_signature_get_return_type (sig) : NULL;
    report("Method: token=0x%08x flags=0x%x iflags=0x%x ret_type=%d params=%u instance=%d\n",
           (unsigned)mono_method_get_token(m),
           (unsigned)mflags,
           (unsigned)iflags,
           ret ? mono_type_get_type(ret) : -1,
           sig ? (unsigned)mono_signature_get_param_count(sig) : 0U,
           sig ? (mono_signature_is_instance(sig) ? 1 : 0) : -1);

    if (!sig || !ret ||
        mono_signature_get_param_count(sig) != 0 ||
        mono_signature_is_instance(sig) ||
        mono_type_get_type(ret) != MONO_TYPE_I4) {
        report("Method signature FAIL: expected static Int32 Answer()\n");
        goto cleanup;
    }

    MonoObject *exc = NULL;
    report("Invoking managed Answer via mono_runtime_invoke\n");
    MonoObject *value = mono_runtime_invoke (m, NULL, NULL, &exc);

    if (exc) {
        MonoClass *ec = mono_get_object_class (exc);
        report("Managed exception: %s.%s\n",
               ec ? nz(mono_class_get_namespace(ec)) : "",
               ec ? nz(mono_class_get_name(ec)) : "");
        /* Do not call mono_object_to_string(): that would be a second managed call. */
    }
    if (!value || exc) {
        report("Managed Answer FAIL (missing result or exception)\n");
        goto cleanup;
    }

    void *unboxed = mono_object_unbox (value);
    if (!unboxed) { report("Managed unbox FAIL\n"); goto cleanup; }

    int actual = *(int*)unboxed;
    report("Managed Answer: %s (%d, expected 42)\n",
           actual == 42 ? "PASS" : "FAIL", actual);
    if (actual != 42) goto cleanup;

    report("GENUINE MANAGED INVOCATION PASS\n");
```

### A4. Optional isolated A/B: interpreter-forced invoke path

In dotnet runtime 289cdaa, `MONO_AOT_MODE_INTERP` sets `mono_aot_only` and `mono_use_interpreter`, while `MONO_AOT_MODE_INTERP_ONLY` additionally sets `mono_ee_features.force_use_interpreter`. For `mono_jit_runtime_invoke()`, the forced path goes directly to `mini_get_interp_callbacks()->runtime_invoke()` and avoids creating a JIT runtime-invoke wrapper.

This is an optional diagnostic in a separate copy only:

```diff
-    mono_jit_set_aot_mode(MONO_AOT_MODE_INTERP);
+    mono_jit_set_aot_mode(MONO_AOT_MODE_INTERP_ONLY);
```

Do not fold this into the working v0.0.9 build without separate AOT-trampoline evidence. It is not a guard bypass, but it does change which runtime path is exercised. Record the AOT class-name lookup result separately for both modes.

## B. What this patch proves and what it does not

### It proves genuine managed execution only if all of the following log lines occur, in order

```text
Original managed assembly/class load PASS
Method: token=... flags=... iflags=... ret_type=8 params=0 instance=0
Invoking managed Answer via mono_runtime_invoke
Managed Answer: PASS (42, expected 42)
GENUINE MANAGED INVOCATION PASS
```

Requirements:

- the class came from the loaded `Probe.dll` image (or its real decoded token);
- method signature check passed (`I4`, zero params, static);
- `exc == NULL`;
- `mono_object_unbox()` returned non-`NULL`;
- unboxed value equals `42`;
- no executable-memory guard abort occurred.

### It does not count as managed execution

- host `dotnet build`/`dotnet run` of `host/Program.cs`;
- CI linking or ELF symbol checks;
- static AOT registration or AOT attachment;
- Mono runtime init/cleanup milestones;
- a native C function returning `42`;
- a precomputed/fixture result;
- `mono_class_from_name()` returning non-`NULL` without invocation.

### Interpretation of the token fallback

- If `mono_class_from_name_checked()` fails but direct `mono_class_get(image, 0x020000002)` succeeds, the AOT name-cache short-circuit is confirmed. A genuine invocation via that class is valid as a diagnostic.
- The root cause still must be fixed before any broader port: verify the exact AOT object/module mapping and class-name table for `Probe.dll`.
- Do not permanently replace name lookup with a hardcoded RID in production code. The token is discovered from decoded metadata at runtime in this patch.

## C. Exact artifact-verification commands

When the CI artifact is available, verify on an isolated copy before trusting any conclusion about CI bytes:

```bash
unzip -q rimdroid-nx2-v009-mono-aot.zip -d /tmp/v009-artifact
cd /tmp/v009-artifact

# Package manifest generated by package.sh.
shasum -a 256 -c SHA256SUMS

# package.sh intends these to be byte-identical.
cmp aot-input/Probe.dll rimdroid-nx2-v009/Probe.dll

# Re-run the local metadata parser against the exact packaged DLL.
python3 /tmp/parse_probe.py rimdroid-nx2-v009/Probe.dll
```

Expected metadata lines:

```text
TYPEDEF[2:0x020000002] flags=0x00100181 name='Probe' namespace='RimDroidNX2'
METHODDEF[1:0x060000001] rva=0x2050 impl=0x0 flags=0x96 name='Answer' sig_blob_idx=30 sig=000008 paramList=1
ASSEMBLY[1] name='Probe' version=(1, 0, 0, 0) flags=0x0 culture='' publicKeyBlob=0
```

If `cmp` or these metadata expectations fail, stop and fix build/package identity before interpreting runtime logs.

## D. CI checks to add in an isolated branch (not done here)

1. After building `managed/bin/Release/net9.0/Probe.dll`, parse metadata and assert:
   - assembly name `Probe`;
   - TypeDef `0x020000002` = `RimDroidNX2.Probe`;
   - MethodDef `0x060000001` = `Answer`, `public static`, zero params, `I4` return.
2. Record SHA-256 of:
   - `managed/bin/Release/net9.0/Probe.dll`;
   - `aot-input/Probe.dll`;
   - packaged `rimdroid-nx2-v009/Probe.dll`.
   All three must match.
3. Record the `mono_aot_module_*_info` symbol extracted from `Probe.dll.o` and assert it appears in `final.symbols`.
4. Keep the existing `W+X`, `TEXTREL`, and trampoline-symbol audits. Do not weaken them.
5. Keep the host C# test labeled as host-only; never mark it as Switch 2 managed execution.

## E. Fail-closed reminders

- Do not change `rd_nx_managed_ready()` except through the existing deliberate staged bring-up design.
- Do not remove `rd_nx_static_only()` checks.
- Do not replace sized publication with unsized/blanket publication.
- Do not patch AOT PLT/GOT paths to write executable pages.
- If a guard reports a blocked dynamic code path, stop and record it; do not “fix” it by allowing execution.
- Use a fresh homebrew process after every runtime init attempt; do not relaunch in the same process.
