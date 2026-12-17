# AOT class-name cache root cause

## Executive finding

The class-resolution failure seen in the v0.0.9 hardware experiment is root-caused at **AOT compile time**, not primarily at the runtime lookup callback:

- The exact CI `Probe.dll` has two TypeDef rows. Row 2 is `RimDroidNX2.Probe`.
- The AOT object's `class_name_table` has 11 buckets and only one emitted entry: `(row=1, next=0)`.
- `emit_class_name_table()` silently omits any TypeDef row for which `mono_class_get_checked()` returns `NULL`.
- Therefore row 2 was omitted because `mono_class_get_checked()` failed during AOT compilation; the compiler discarded the `MonoError` and continued.
- At runtime, `mono_aot_get_class_from_name()` reaches a cache miss and returns `TRUE` with `*klass = NULL`. Because the AOT callback runs before Mono's ordinary name cache and the public API swallows `MonoError`, `mono_class_from_name()` can return `NULL` even though the type exists in metadata.

This explanation is source-confirmed in both the rebuilt .NET 9 Mono and Unity Mono. The exact underlying reason why `mono_class_get_checked()` failed for row 2 is **not recovered** because the compiler cleans the error before continuing.

## Evidence labels

- **Verified static/binary inspection (assistant):** exact Probe PE/CLR audit and AOT ELF class-name cache audit in v0.0.10 `switch2/mono-aot/V009_PROBE_AUDIT.txt`.
- **Verified source inspection (assistant):** `dotnet_runtime` commit `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7` and Unity Mono commit `c11bc9adba5d9dcad976d64b295bca8424fa41cd`.
- **Executed locally (assistant):** metadata parsing with `System.Reflection.Metadata` and source text inspection. No Switch 2 execution by the assistant.
- **User-reported hardware:** v0.0.10 reports a genuine `Probe.Answer()` invocation returning boxed Int32 `42` with guards enabled. The assistant has not run this on hardware and has no captured hardware log file in the clone.
- **Not available:** exact nested `MonoError` text from the failed compile-time `mono_class_get_checked()` call; Unity ARM64 AOT artifacts; Switch 2 hardware/devkit access.

No original game or Unity files were modified.

## 1. Exact observed artifact evidence

From v0.0.10 `V009_PROBE_AUDIT.txt`:

```text
Probe SHA256 9b3ec6ac9db384eddb41c3cad6a4be8393e5175200cecd09796c05da11962de4 size 4096
MVID 6b9b950a-b1a1-4777-874f-9a397a17d9cd
TypeDef 0x02000001 .<Module> flags=0x0 extends=0 methodList=1
TypeDef 0x02000002 RimDroidNX2.Probe flags=0x100181 extends=53 methodList=1
MethodDef 0x06000001 Answer flags=0x96 impl=0 signature=000008

AOT class_name_table buckets 11 entries [(1, 0), (0, 0), (0, 0), (0, 0), (0, 0),
                                          (0, 0), (0, 0), (0, 0), (0, 0), (0, 0), (0, 0)]
AOT TypeDef rows present [1] Probe cache entry present False
AOT assembly_guid 6B9B950A-B1A1-4777-874F-9A397A17D9CD
```

Interpretation:

- The managed assembly really contains the target type: token `0x02000002`, namespace `RimDroidNX2`, name `Probe`.
- The AOT object was generated from the matching MVID/GUID.
- The AOT cache disagrees with the managed metadata: row 2 is absent.
- The method signature blob `00 00 08` is default convention, zero parameters, `ELEMENT_TYPE_I4` return.

## 2. Compiler-side cause

### .NET 9 runtime used by v0.0.9/v0.0.10

`dotnet_runtime/src/mono/mono/mini/aot-compiler.c:11727-11756`:

```c
static void
emit_class_name_table (MonoAotCompile *acfg)
{
    ...
    guint32 rows = table_info_get_rows (&acfg->image->tables [MONO_TABLE_TYPEDEF]);
    guint table_size = g_spaced_primes_closest (GFLOAT_TO_UINT (rows * 1.5));
    ...
    for (guint32 i = 0; i < rows; ++i) {
        ERROR_DECL (error);
        token = MONO_TOKEN_TYPE_DEF | (i + 1);
        klass = mono_class_get_checked (acfg->image, token, error);
        if (!klass) {
            mono_error_cleanup (error);
            continue;
        }
        hash = hash_for_class (klass) % table_size;
        ...
    }
```

This is the decisive code path:

1. The loop covers all TypeDef rows.
2. The only silent skip is `!klass`.
3. The error is cleaned, not logged in the emitted table.
4. The observed AOT table has only row 1 even though the PE has rows 1 and 2.

Therefore `mono_class_get_checked(acfg->image, 0x02000002, error)` failed at AOT compile time.

### Unity Mono has the same defect pattern

`unity-mono-c11bc9ad/mono/mini/aot-compiler.c:11028-11052`:

```c
static void
emit_class_name_table (MonoAotCompile *acfg)
{
    ...
    table_size = g_spaced_primes_closest ((int)(acfg->image->tables [MONO_TABLE_TYPEDEF].rows * 1.5));
    ...
    for (i = 0; i < acfg->image->tables [MONO_TABLE_TYPEDEF].rows; ++i) {
        ERROR_DECL (error);
        token = MONO_TOKEN_TYPE_DEF | (i + 1);
        klass = mono_class_get_checked (acfg->image, token, error);
        if (!klass) {
            mono_error_cleanup (error);
            continue;
        }
        full_name = mono_type_get_name_full (m_class_get_byval_arg (klass),
                                            MONO_TYPE_NAME_FORMAT_FULL_NAME);
        hash = mono_metadata_str_hash (full_name) % table_size;
        ...
    }
```

`emit_class_name_table(acfg)` is called unconditionally from Unity Mono `aot-compiler.c:14368`. The silent-skip pattern transfers directly to the real Unity target and is more dangerous with RimWorld's `Assembly-CSharp.dll` (16,149 TypeDef rows and 90,711 MethodDef rows) than with a two-row Probe assembly.

## 3. Runtime symptom chain

### 3.1 AOT callback precedes normal metadata lookup

Unity `mono/metadata/class.c:3284-3299`:

```c
if (get_class_from_name && image->tables [MONO_TABLE_EXPORTEDTYPE].rows == 0 && case_sensitive) {
    gboolean res = get_class_from_name (image, name_space, name, &klass);
    if (res) {
        if (!klass) {
            klass = search_modules (image, name_space, name, case_sensitive, error);
            if (!is_ok (error))
                return NULL;
        }
        if (nested)
            return klass ? return_nested_in (klass, nested, case_sensitive) : NULL;
        else
            return klass;
    }
}
mono_image_init_name_cache (image);
```

The equivalent .NET 9 code is at `dotnet_runtime/.../class.c:3411-3425`, and callback installation is at `mini-runtime.c:4749` / Unity `mini-runtime.c:4551`.

When the callback returns `TRUE`, the function returns before `mono_image_init_name_cache()` is reached. A cache miss must therefore not be reported as `TRUE` if the goal is to let ordinary metadata resolve the type.

### 3.2 Cache miss returns `TRUE` with `klass = NULL`

Unity `mono/mini/aot-runtime.c:2859-2909` computes the hash and checks the bucket. The chain loop at `2926-2952` compares the runtime-requested namespace/name against the TypeDef row decoded from image metadata. If no row matches, control exits the loop, unlocks, and returns `TRUE` with `*klass` still `NULL` (the equivalent .NET 9 return is `aot-runtime.c:2783`).

v0.0.10's `trace_aot.py` instruments this exact path and logs:

- `AOT name-cache lookup RimDroidNX2.Probe`
- bucket count, hash bucket, entry row, and next
- nested metadata error state
- `AOT name-cache definite miss`

The v0.0.10 probe uses these traces to permit direct checked token lookup only after a **verified** miss and no error. It is a diagnostic, not a production fallback.

### 3.3 Public API hides the error

Unity `mono/metadata/class.c:3443-3452`:

```c
klass = mono_class_from_name_checked (image, name_space, name, error);
mono_error_cleanup (error); /* FIXME Don't swallow the error */
return klass;
```

The public API cannot distinguish “not found” from “AOT cache answered miss” or “class-load error.”

## 4. Why v0.0.10 succeeded

v0.0.10 keeps the same compiler/runtime pin but adds strict identity and checked diagnostics:

- verifies exact `Probe.dll` MVID `6b9b950a-b1a1-4777-874f-9a397a17d9cd`;
- verifies TypeDef/MethodDef tokens, flags, and signature;
- calls `mono_class_from_name_checked()` and classifies nested AOT errors separately;
- only after a definite AOT cache miss with no error, calls `mono_class_get_checked(image, 0x02000002, ...)`;
- verifies the resolved class image/token/name/namespace and deferred failure state;
- verifies class initialization;
- verifies method token, owner, flags, and signature;
- invokes the real `MonoMethod` via `mono_runtime_invoke()`;
- requires no exception, a boxed `System.Int32`, and unboxed value `42`.

This is a genuine managed invocation when the hardware logs show the PASS lines; it is not a native substitute. The success does not mean the compiler emitter is fixed. The AOT table is still incomplete.

## 5. Required fix

### 5.1 Minimum production gate: fail the AOT compile on any skipped TypeDef

Add a local counter in `emit_class_name_table()`:

```c
guint32 emitted = 0;
...
if (!klass) {
    mono_error_set_generic_error (error, "MonoAotCompiler",
        "class_name_table_entry",
        "TypeDef token 0x%08x could not be resolved: %s",
        (unsigned)token, mono_error_get_message (error));
    mono_error_cleanup (error);
    g_error ("AOT class-name table incomplete: %u of %u TypeDef rows emitted",
             emitted + 1, rows);
}
...
emitted++;
```

The exact Mono error helper/format must be adapted to the pinned source revision. The behavior, not the literal patch text, is mandatory:

- never silently `continue`;
- include the token and the original `MonoError` text in the build log;
- abort AOT output generation if any TypeDef row is skipped;
- do not ship an AOT object whose class-name table disagrees with the PE metadata.

This gate is required before RimWorld-scale AOT compilation.

### 5.2 Correct production fix: emit the table from raw metadata

Replace the `mono_class_get_checked()` dependency in `emit_class_name_table()` with metadata-only emission:

1. Iterate every `MONO_TABLE_TYPEDEF` row.
2. Decode `MONO_TYPEDEF_NAMESPACE` and `MONO_TYPEDEF_NAME` with `mono_metadata_decode_row()` and `mono_metadata_string_heap()`.
3. Construct the same full name that the runtime callback hashes:
   - empty namespace: `name`;
   - otherwise: `namespace.name`.
4. Hash with `mono_metadata_str_hash()` and insert `mono_metadata_make_token(MONO_TABLE_TYPEDEF, row + 1)` into the chained table.
5. Preserve the existing bucket/index encoding and `emit_aot_data(..., MONO_AOT_TABLE_CLASS_NAME, ...)` format.
6. Preserve nested-type semantics: `class.c` splits `Outer+Nested` before invoking the AOT callback, so the callback is asked for the outer type. Nested rows must not change the outer class name hash. If nested rows are emitted, their metadata names must still match the callback's decode/check behavior.
7. Add a post-emission audit that every TypeDef row produced an entry or an intentionally documented nested-row exclusion.

This removes compile-time class loading from name-table generation. The runtime can still call `mono_class_get_checked()` when a name is found; that is a separate, reportable failure rather than a silent omission.

### 5.3 Diagnostic-only runtime safety

For isolated diagnosis, add a `table_size == 0` guard in Unity `mono_aot_get_class_from_name()` before `hash % table_size` and return `FALSE` so normal metadata lookup can proceed. Unity lacks the explicit zero-size guard observed in the .NET 9 callback.

Returning `FALSE` on a definite miss can also be A/B tested as a diagnostic, but it must not replace fixing the compiler emitter: it would hide stale/incomplete AOT tables and change the callback contract.

## 6. Regression tests and acceptance

1. **Unit fixture:** build a tiny deterministic assembly with a static type in a non-empty namespace. AOT-compile it with the fixed compiler. Parse the PE and AOT object and assert:
   - PE TypeDef tokens match expected rows;
   - AOT entries include every expected top-level TypeDef token;
   - `class_name_table` bucket count is nonzero;
   - no `W+X` section and no `TEXTREL` in the final ELF.
2. **Negative fixture:** force a class-load failure during AOT compilation and assert the compiler aborts with the token and `MonoError` text instead of emitting a partial table.
3. **Unity profile:** rebuild `Probe.dll` against the Unity profile; do not reuse the .NET 9 DLL. Re-run the audit and require the AOT GUID to match the Unity-built PE MVID.
4. **RimWorld scale:** for `Assembly-CSharp.dll`, assert emitted top-level TypeDef count equals PE top-level TypeDef count after documented nested exclusions. Do not accept “approximately all” or a silent skip.
5. **Runtime:** on device, keep checked lookup, definite-miss logging, and class identity checks. A direct token lookup is valid only as a checked diagnostic after a verified miss.
6. **Safety:** any guard abort, unexpected JIT backend, dynamic executable publication, or live patch is a stop condition. Do not lift a guard to make the table or invocation pass.

## 7. Scope limits

- This document does not claim that .NET 9 corlib, BCL assemblies, AOT objects, ICU data, or build flags are Unity-compatible.
- It does not claim the exact underlying `MonoError` for row 2 is known.
- It does not claim Unity ARM64 compatibility from source similarity alone; Unity artifacts must be built and audited.
- It does not modify or redistribute proprietary game or Unity binaries.
