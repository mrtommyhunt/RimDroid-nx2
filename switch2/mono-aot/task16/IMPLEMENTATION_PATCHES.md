# Implementation patches (proposed, not applied)

These patches are **specifications for isolated source copies only**. None was applied to RimDroid-NX2 v0.0.9/v0.0.10 working trees, Unity Mono, RimWorld, Unity binaries, game data, branches, CI workflows, or NROs. Every executable-memory guard remains armed. A patch that makes a path pass by disabling a guard is rejected.

Line references are from the inspected Unity Mono pin `c11bc9adba5d9dcad976d64b295bca8424fa41cd` and v0.0.10 HEAD `4761869373e1bea8a74da4e51adc3e68975e9d8f`.

## P0 — Fix or fail-close the AOT class-name emitter

**File:** `unity-mono-c11bc9ad/mono/mini/aot-compiler.c`, `emit_class_name_table()` at `11028-11104`.

**Why:** v0.0.10 evidence proves row 2 of `Probe.dll` was silently omitted from the AOT cache after `mono_class_get_checked()` failed. Unity has the same silent `continue` at `11049-11052`.

### P0a — Minimum fail-closed gate

Replace silent skip with a build-stopping error. Adapt error formatting to the exact pinned Mono error API; the behavior is mandatory.

```diff
 	for (i = 0; i < acfg->image->tables [MONO_TABLE_TYPEDEF].rows; ++i) {
 		ERROR_DECL (error);
 		token = MONO_TOKEN_TYPE_DEF | (i + 1);
 		klass = mono_class_get_checked (acfg->image, token, error);
 		if (!klass) {
-			mono_error_cleanup (error);
-			continue;
+			const char *msg = is_ok (error) ? "" : mono_error_get_message (error);
+			g_error ("AOT class-name table incomplete: TypeDef 0x%08x could not be loaded: %s",
+			         (unsigned)token, msg);
 		}
 		full_name = mono_type_get_name_full (m_class_get_byval_arg (klass),
 		                                    MONO_TYPE_NAME_FORMAT_FULL_NAME);
```

Add a post-loop count assertion:

```diff
+	guint32 expected_rows = acfg->image->tables [MONO_TABLE_TYPEDEF].rows;
+	guint32 emitted_rows = 0;
 	for (i = 0; i < acfg->image->tables [MONO_TABLE_TYPEDEF].rows; ++i) {
 		...
+		emitted_rows++;
 	}
+	if (emitted_rows != expected_rows)
+		g_error ("AOT class-name table emitted %u of %u TypeDef rows", emitted_rows, expected_rows);
```

Acceptance: a deliberately unresolvable TypeDef fixture aborts AOT compilation with the token and error text. No partial object is emitted.

### P0b — Preferred metadata-only emission

Remove compile-time class loading from name-table construction. Use the same name format the runtime callback decodes:

```c
static char *
aot_class_name_from_typedef (MonoImage *image, guint32 row)
{
	MonoTableInfo *t = &image->tables [MONO_TABLE_TYPEDEF];
	guint32 cols [MONO_TYPEDEF_SIZE];
	const char *ns, *name;

	mono_metadata_decode_row (t, row - 1, cols, MONO_TYPEDEF_SIZE);
	ns = mono_metadata_string_heap (image, cols [MONO_TYPEDEF_NAMESPACE]);
	name = mono_metadata_string_heap (image, cols [MONO_TYPEDEF_NAME]);

	if (!ns || !*ns)
		return g_strdup (name ? name : "");
	if (!name)
		name = "";
	return g_strdup_printf ("%s.%s", ns, name);
}
```

In the emitter loop:

```diff
-		MonoClass *klass = mono_class_get_checked (acfg->image, token, error);
-		if (!klass) { mono_error_cleanup (error); continue; }
-		full_name = mono_type_get_name_full (m_class_get_byval_arg (klass),
-		                                    MONO_TYPE_NAME_FORMAT_FULL_NAME);
+		full_name = aot_class_name_from_typedef (acfg->image, i + 1);
+		if (!full_name || !*full_name)
+			g_error ("AOT class-name table: empty metadata name for token 0x%08x", (unsigned)token);
 		hash = mono_metadata_str_hash (full_name) % table_size;
 		g_free (full_name);
```

Keep `<Module>` row 1 to preserve existing row/table behavior. For nested types, `class.c` splits `Outer+Nested` before the AOT callback and asks the callback about the outer class; do not change the outer hash format. Add an audit that compares PE top-level TypeDef names with emitted entries.

## P1 — AOT callback diagnostics and zero-size safety

**File:** `unity-mono-c11bc9ad/mono/mini/aot-runtime.c`, `mono_aot_get_class_from_name()` at `2859-2955`.

Add a zero-size guard before the modulus:

```diff
 	table_size = amodule->class_name_table [0];
 	table = amodule->class_name_table + 1;
+	if (table_size == 0) {
+		amodule_unlock (amodule);
+		return FALSE;
+	}
 
 	if (name_space [0] == '\0')
 		full_name = g_strdup_printf ("%s", name);
```

`FALSE` means “no usable AOT cache answer”; ordinary metadata lookup can proceed. This is a defensive fix, not an executable-memory guard bypass.

In an isolated diagnostic build only, add trace points that mirror v0.0.10 `trace_aot.py`:

- log lookup `namespace.name`;
- log `table_size`, `hash % table_size`, `entry row`, `entry next`;
- log any nested `MonoError` from `mono_class_get_checked()`;
- log `AOT name-cache definite miss` before returning `TRUE` with `*klass = NULL`;
- make tracing thread-local and enabled only around the Probe lookup.

Do not make a production fallback that hides an incomplete table. The production fix is P0.

## P2 — Checked Probe resolution on Unity Mono

**File:** isolated copy of `unity-mono-c11bc9ad/mono/metadata/class.c`, appended diagnostic helper, analogous to v0.0.10 `probe_runtime.inc`.

Unity exposes the needed internal checked APIs:

- `mono_class_from_name_checked` — `class-internals.h:1368`;
- `mono_class_get_checked` — `class-internals.h:1362`;
- `mono_class_init_checked` — `class-internals.h:1564`;
- `mono_get_method_checked` — `metadata-internals.h:1223`;
- `mono_method_signature_checked` — `class-internals.h:881`;
- `mono_error_set_for_class_failure` / `mono_class_has_failure` — `class-internals.h:1395/1398`.

Resolution order must remain:

1. verify assembly name and image GUID/MVID;
2. decode TypeDef/MethodDef rows with `mono_metadata_decode_row()` and `mono_metadata_string_heap()`;
3. call `mono_class_from_name_checked()` with `MonoError` logging;
4. only after a **verified AOT miss with no error**, call `mono_class_get_checked()` with the decoded token;
5. verify class image, token, name, namespace, and deferred failure;
6. call `mono_class_init_checked()`;
7. verify method token, owner, flags, `iflags`, name;
8. verify signature: static, zero params, no generic params, `MONO_TYPE_I4`, not byref;
9. return the real `MonoMethod` for `mono_runtime_invoke()`.

Never hardcode the token as a production lookup. Never call managed `ToString()` while logging exceptions.

## P3 — Sized publication and code-manager guards

v0.0.10 writes through `mono-codeman-libnx.c`; Unity uses `mono/utils/mono-codeman.c` and the `MINI_END_CODEGEN` macro at `mono/mini/mini-runtime.h:642`.

### P3a — New libnx backend contract

Implement a Unity-specific code-manager backend with the v0.0.10 allocator semantics:

- `nx_jit_new`: reject size `0`, oversize, over-count, and over-budget requests; require `JitType_SetProcessMemoryPermission`; zero RW view; transition to RX; record owner thread/handle.
- publish: exact byte range only; alignment checks; owner-only; no overlap with previously published words; one-shot; reader lease must be absent; `kaihenJitPublishRanges()` or equivalent platform call.
- reader lease: pinned core, whole-range published check, owner exclusion, I-cache invalidation before return, release only by acquiring thread.
- close: owner-only; refuse while reader lease exists; abort on failed close.
- unsized flush: abort, as v0.0.10 `nx_jit_flush_cache()` does.

### P3b — Sized end-of-codegen path

Unity's `MINI_END_CODEGEN(buf,size,type,arg)` already carries a size. Add a libnx dispatch that publishes exactly `size` bytes before write is disabled:

```diff
-#define MINI_END_CODEGEN(buf,size,type,arg) do { \
-	mono_codeman_disable_write (); \
+#define MINI_END_CODEGEN(buf,size,type,arg) do { \
+	rd_nx_publish_code (buf, (size)); \
+	mono_codeman_disable_write (); \
```

`rd_nx_publish_code()` must abort on `size <= 0`, unknown address, overlap, wrong owner, or failed platform publication. Do not call any unsized cache-flush entry point.

### P3c — Fail-closed live-write guards

Apply guards at function entry, adapted to Unity signatures:

| Unity file and location | Guard |
|---|---|
| `mono/mini/tramp-arm64.c:33` `mono_arch_patch_callsite` | block live callsite patch |
| `mono/mini/tramp-arm64.c:41` `mono_arch_patch_jump_trampoline` | block live jump trampoline patch |
| `mono/mini/tramp-arm64.c:50` `mono_arch_patch_plt_entry` | block unaudited PLT slot patch |
| `mono/mini/mini-arm64.c:843` `emit_thunk` | block unaudited thunk emission in static-only mode |
| `mono/mini/mini-arm64.c:1008` `mono_arch_patch_code_new` | block ARM64 live code patch; note Unity has 5 args including `MonoDomain *` |
| `mono/mini/mini-arm64.c:5495` `mono_arch_set_breakpoint` | block breakpoint patch |
| `mono/mini/mini-arm64.c:5519` `mono_arch_clear_breakpoint` | block breakpoint clear |
| `mono/mini/mini.c:2331` patch loop | require audited static path before any `mono_arch_patch_code_new` |
| `mono/utils/mono-codeman.c:533` reserve | block executable reserve outside owned backend |
| new libnx mmap backend | block executable `mono_valloc`, `mono_valloc_aligned`, and `mono_mprotect` |

Every blocked path logs a stable `BLOCKED: ...` reason and aborts only in the isolated static-only experiment. Do not remove guards for convenience.

## P4 — Runtime startup and module registration

Use Unity APIs directly:

```c
mono_jit_set_aot_mode (MONO_AOT_MODE_INTERP);   /* driver.c:3053 */
mono_aot_register_module (sym);                 /* aot-runtime.c:2641 */
MonoDomain *domain = mono_jit_init_version ("rimdroid-unity", "v4.0.30319");
MonoAssembly *assembly = mono_domain_assembly_open (domain, "Probe.dll");
```

Register only symbols extracted from the actual Unity AOT objects. Verify the AOT module GUID against the loaded image before relying on the cache. Set AOT mode before `mono_jit_init*`, as in v0.0.10.

Add stage markers around the Unity equivalents of v0.0.10's init milestones, but re-derive anchors from the pinned source; do not reuse .NET 9 line offsets.

## P5 — il2mono ABI bridge and Horizon substitutions

`UNITY_ARM64_IMPORT_MATRIX.csv` maps each of the 90 `IL2MONO_MONO_FUNCS(X)` entries from v0.0.9 `il2mono/il2mono.h` to Unity Mono source evidence and loader substitution.

Implementation requirements:

- Resolve the Unity Mono library at runtime from a recorded path; do not hardcode the Android `libmonobdwgc-2.0.so` name on Switch 2.
- Verify symbol presence with `nm`/`readelf` before first use; log missing symbols by exact name.
- Keep `Il2CppClass* == MonoClass*` and `MethodInfo* == MonoMethod*` handle model only if the Unity Mono ABI is proven equivalent for every entry.
- Replace Android logging with the loader logger: `android/log.h` → Switch 2 stage log.
- Replace JNI entry points with the loader's JNI shim; route `UnityEngine.AndroidJNIModule.dll` calls through it.
- Replace bionic/thread assumptions with libpthread/libnx equivalents; verify affinity, TLS, signal, and finalizer behavior.
- Replace Android plugin loading with the rehost loader's `dlopen`/symbol/close fallback.
- Keep BepInEx behavior opt-in and isolated; do not use it to bypass ownership or code guards.

## P6 — Unity config and managed profile

Create a new config; do not copy v0.0.10 `config.ini` verbatim.

- Set assembly and config directories to the Unity profile used by the build.
- Record Unity corlib GUID from `configure.ac` and compare with loaded corlib.
- Use Unity profile BCL/facades only; no `lib_net9.0`/`framework_net9.0`, no `System.Private.CoreLib.dll`, no .NET 9 `System.Runtime.dll`.
- Use only ICU data generated/approved for this Unity Mono build; do not copy v0.0.10's `icudt77l.dat` by assumption.
- Set `default_assembly` only after the first Probe stage; do not auto-execute game assemblies during bring-up.

## P7 — Managed-risk handling

From `RIMWORLD_MANAGED_COMPATIBILITY.csv`:

- `Assembly-CSharp.dll` contains Reflection.Emit, `Activator.CreateInstance`, `AppDomain`, `GetTypes`, Burst compiler, and SteamAPI metadata references. Treat these as indicators, not proof of runtime use.
- `com.rlabrecque.steamworks.net.dll` has 941 P/Invokes into `steam_api` and `sdkencryptedappticket`; `libsteam_api.so` exists in the local PC Plugins folder. Provide an audited ABI layer or prove the path is uncalled; do not bypass licensing.
- `Unity.Burst.dll` and `RuntimeInitializeOnLoads.json` require Burst early-init; verify `lib_burst_generated.so` compatibility and interpreter/trampoline coverage.
- `System.Core.dll` imports `System.Native`; route through the loader's `dl` fallback or provide an audited equivalent.
- `System.IO.Compression.dll` imports Brotli through `__Internal`; map to runtime internal exports or prove uncalled.
- Win32/GDI/ODBC/X11 imports in BCL assemblies must be mapped or proven unreachable before startup.

## P8 — Acceptance commands

```bash
# Unity source identity
git -C "$SRC" rev-parse HEAD   # expect c11bc9ad...

# Host probe
"$HOST_MONO" --version
"$HOST_MONO" "$PROBE_DRIVER"   # host-only; must log checked lookup + genuine 42

# Cross AOT
"$CROSS_MONO" --aot=help
"$CROSS_MONO" --aot=interp,static,tool-prefix=aarch64-none-elf-,outfile="$OBJ" "$DLL"

# Artifact audit
aarch64-none-elf-readelf -hW "$OBJ"
aarch64-none-elf-readelf -SW "$OBJ"   # reject W+X
aarch64-none-elf-readelf -rW "$OBJ"
aarch64-none-elf-nm -g --defined-only "$OBJ"
shasum -a 256 "$DLL" "$OBJ"
```

Device acceptance requires the ordered stage log ending in `GENUINE MANAGED INVOCATION PASS`, no guard abort, no unexpected JIT backend, and no modified game/Unity file.

## Rejected changes

- Native code returning `42` or a precomputed fixture.
- Hardcoded class token without verified metadata identity.
- Disabling executable-memory, reader-lease, publication, licensing, or ownership guards.
- Reusing .NET 9 corlib/BCL/AOT/ICU artifacts as Unity artifacts.
- Patching game assemblies, data, or Unity binaries.
- Claiming host execution or static inspection is Switch 2 execution.
