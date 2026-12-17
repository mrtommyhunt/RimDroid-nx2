# PROBE metadata report — Task 15

## Scope and evidence labels

- **Static (v0.0.9):** read from `mrtommyhunt/RimDroid-nx2`, branch `switch2/mono-v0.0.9`, HEAD `7d33aebf1ca439b2fb532e4ba941d56aefd79604`.
- **Executed locally (proxy only):** a `Probe.dll` built from the exact v0.0.9 `Probe.cs`/`Probe.csproj` source on the host, then parsed with a local ECMA-335 metadata parser.
- **Blocked / not executed:** download and inspection of the exact CI artifact `rimdroid-nx2-v009-mono-aot`, artifact ID `17126366702`.
- **User-reported hardware state (accepted, not re-executed here):** full Mono initialization reaches `mono_class_from_name(image, "RimDroidNX2", "Probe")`, which returns `NULL`; managed invocation is not reached.

No original RimWorld or Unity files were modified. No working NRO, CI artifact, branch, or game file was changed.

## 1. Source-of-truth strings in v0.0.9

### `switch2/mono-aot/managed/Probe.cs`

```csharp
namespace RimDroidNX2 { public static class Probe { public static int Answer() => 42; } }
```

### `switch2/mono-aot/host/Program.cs`

```csharp
int n=RimDroidNX2.Probe.Answer(); System.Console.WriteLine("Host managed Answer="+n); return n==42?0:1;
```

### `switch2/mono-aot/main.c`

```c
MonoAssembly *assembly=mono_domain_assembly_open(domain,"Probe.dll");
MonoImage *image=mono_assembly_get_image(assembly);
MonoClass *klass=image?mono_class_from_name(image,"RimDroidNX2","Probe"):NULL;
...
MonoMethod *m=mono_class_get_method_from_name(klass,"Answer",0);
```

The native lookup uses exactly `name_space = "RimDroidNX2"` and `name = "Probe"`; method lookup uses exactly `"Answer"` with zero parameters. There is no case mismatch, namespace typo, method-name typo, or arity mismatch in the source.

### `switch2/mono-aot/managed/Probe.csproj`

```xml
<Project Sdk="Microsoft.NET.Sdk"><PropertyGroup><OutputType>Library</OutputType><TargetFramework>net9.0</TargetFramework><AssemblyName>Probe</AssemblyName><ImplicitUsings>disable</ImplicitUsings><Nullable>enable</Nullable><Deterministic>true</Deterministic></PropertyGroup></Project>
```

The managed project is a deterministic `net9.0` library named `Probe`.

## 2. Local proxy build (executed locally; not the CI artifact)

Command form used:

```bash
dotnet build -c Release -o /tmp/probe_v009_build \
  /private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/RimDroid-nx2-v0.0.9/switch2/mono-aot/managed/Probe.csproj
```

Result:

| Property | Value |
|---|---|
| Path | `/tmp/probe_v009_build/Probe.dll` |
| Size | `4096` bytes |
| SHA-256 | `2c45fb11ab7a255919c19807bf4dddaef4808677c7b1ea1cfd661e637a782ebe` |
| Role | **Proxy only.** Built locally from source; not downloaded from CI and not run on Switch 2. |

### Parsed CLR metadata

The local proxy was parsed with `/tmp/parse_probe.py` (custom ECMA-335 table parser; used only to read metadata, not to execute code).

```text
FILE /tmp/probe_v009_build/Probe.dll size 4096 sha256 2c45fb11ab7a255919c19807bf4dddaef4808677c7b1ea1cfd661e637a782ebe
PE magic 0x10b CLR runtime 2 5 metadata 1112167234 1 1 'v4.0.30319'
STREAMS [(108, 364, '#~'), (472, 492, '#Strings'), (964, 4, '#US'), (968, 16, '#GUID'), (984, 244, '#Blob')]
HEAP SIZES 0x0 ROW COUNTS {0: 1, 1: 13, 2: 2, 6: 1, 10: 11, 12: 11, 32: 1, 35: 1}
MODULE[1] gen=0 name='Probe.dll' mvid=5c6ac03f-96bc-485a-a3f7-c632e2a5b098
...
TYPEDEF[1:0x020000001] flags=0x00000000 name='<Module>' namespace='' extends_code=0 fieldList=1 methodList=1
TYPEDEF[2:0x020000002] flags=0x00100181 name='Probe' namespace='RimDroidNX2' extends_code=53 fieldList=1 methodList=1
METHODDEF[1:0x060000001] rva=0x2050 impl=0x0 flags=0x96 name='Answer' sig_blob_idx=30 sig=000008 paramList=1
ASSEMBLY[1] name='Probe' version=(1, 0, 0, 0) flags=0x0 culture='' publicKeyBlob=0
```

Additional parsed assembly reference (from `/tmp/parse_refs.py`):

```text
ASSEMBLYREF 1 name 'System.Runtime' version (9, 0, 0, 0) flags 0x0 culture '' hash 0 pk 21
```

Interpretation:

- TypeDef row 2 has token `0x020000002`, namespace `RimDroidNX2`, name `Probe`, flags `0x00100181` (public class before field init / abstract+sealed static-class shape).
- MethodDef row 1 has token `0x060000001`, name `Answer`, flags `0x96` (`public | static | hidebysig`), RVA `0x2050`.
- Signature blob `00 00 08` means: default calling convention, zero parameters, return type `ELEMENT_TYPE_I4` (`System.Int32`).
- `extends_code=53` resolves through TypeRef 13 to `System.Object` in `System.Runtime`.

## 3. Match assessment

| Native lookup / host expectation | Local proxy metadata | Match |
|---|---|---|
| `"RimDroidNX2"` | TypeDef[2] namespace `'RimDroidNX2'` | Yes |
| `"Probe"` | TypeDef[2] name `'Probe'` | Yes |
| `"Answer"` | MethodDef[1] name `'Answer'` | Yes |
| zero parameters (`=0`) | signature param count `0` | Yes |
| `int` result / unbox `int` | signature return `0x08` / `I4` | Yes |
| assembly filename `"Probe.dll"` | Module name `'Probe.dll'`, Assembly name `'Probe'` | Yes |

**Conclusion:** for the source-built proxy, the native lookup strings and host expectations are exactly correct. The observed hardware `NULL` class result is **not explained by a source namespace/class/method mismatch**.

This conclusion is limited to the locally built proxy. It does not prove that the exact CI-packaged `Probe.dll` is byte-identical.

## 4. Exact CI artifact status — blocked

Target artifact:

- Run: `https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/50073846861`
- Artifact: `rimdroid-nx2-v009-mono-aot`
- Artifact ID: `17126366702`
- Supplied digest: `sha256:29dd90db86c36e3afcc5467bdb7afdf1bda2e472277ae754505302a457fd4a19`
- Supplied AOT-objects artifact digest: `sha256:351307f48c625356b82699cef6afd7cb3497dc40888bcc51cdbb7e707624465c`

Attempts in this session:

- `https://api.github.com/repos/mrtommyhunt/RimDroid-nx2/actions/artifacts/17126366702/zip` returned HTTP `401 {"message":"Requires authentication"}`.
- The browser artifact page required sign-in.
- `gh`, `monodis`, and `ilspycmd` were not available.

Therefore the exact CI `Probe.dll` was **not** downloaded, hashed, or parsed in this session. Do not claim byte identity between `/tmp/probe_v009_build/Probe.dll` and the CI artifact.

## 5. What must be verified when the artifact is available

Run these only on an isolated copy of the extracted artifact:

```bash
unzip -q rimdroid-nx2-v009-mono-aot.zip -d /tmp/v009-artifact
cd /tmp/v009-artifact
shasum -a 256 -c SHA256SUMS
cmp aot-input/Probe.dll rimdroid-nx2-v009/Probe.dll
python3 /tmp/parse_probe.py rimdroid-nx2-v009/Probe.dll
```

Acceptance checks:

1. `SHA256SUMS` verifies.
2. `aot-input/Probe.dll` and `rimdroid-nx2-v009/Probe.dll` are byte-identical; `package.sh` is designed to enforce this with `cmp`.
3. Parsed metadata contains TypeDef token `0x020000002`, namespace `RimDroidNX2`, name `Probe`.
4. MethodDef `Answer` has zero parameters and `I4` return.
5. If any of these fail, the failure is a build/package mismatch rather than an AOT name-cache issue.

## 6. Bottom line

- **Verified here:** source and local proxy metadata match the native lookup exactly.
- **Not verified here:** exact CI artifact bytes/metadata.
- **Not executed here:** any managed invocation on Switch 2.
- **Implication:** investigate the AOT `get_class_from_name` callback path and the loaded image/AOT-module association before changing managed source strings.
