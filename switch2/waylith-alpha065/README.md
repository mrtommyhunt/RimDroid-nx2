# Alpha065 for Kaihen

Transfer Waylith-Alpha065.nro and waylith-alpha065-fixtures to sd:/switch/. Keep the working Alpha060 game installation including Alpha057 managed cache update and Alpha055b entry assembly. Launch with X, without mods. Capture rimdroid-nx2-waylith.log and switch/waylith-alpha065-console.log.

The verified assembly catalog remains active. Alpha065 authorizes the observed shared Brutal.ImGui.dll MemAlloc token 0600129d signature 00010f0119. MemFree is host-tested only and has no new authorization. Alpha060 added the observed Brutal.ImGui.dll ImFontAtlas_SetFontLoader token 06001202 with exact signature 0002010f11816c0f1181a4. Alpha059 GetFontLoader remains supported. Look for Alpha065 UI stub, FreeType loader returned and font atlas loader installed. Desktop tests do not confirm console font rendering.

The UI binding contracts follow the public Lazzarov/Colony-NX port/platform/graphics/ui reference at 1723ccb8bb921f1dca72702fb5919a31738a7a5d. Dear ImGui 1.92.2 docking and FreeType 2.13.3 are built from source. Portions of this software are copyright © 2024 The FreeType Project (www.freetype.org). All rights reserved. See the included licenses. No games or shader caches bundled. The native host does not include Slang. Desktop tests do not verify Waylith ABI or Switch presentation.

Alpha065 adds VM call boundary traces for UnityStubs static constructors. Alpha061 reached graphics pipeline creation and last compiled 060001e2 before the reported system exit. Cause unknown. Preserve the full native and console logs. No new interop permissions.

Alpha062 observed TypeDef 0200004d returning, followed by a user-reported system exit. Alpha065 adds bounded JIT reference and publication span diagnostics plus a PAL exception entry marker. References show compile-time dependencies only. No game data changes.

Alpha064 last logged dispatch after Scope.Dispose compilation. No fault PC or evidence that Dispose returned. Alpha065 keeps Register MinOpts and requests MinOpts on the catalogued Scope.Dispose, Bootstrap.GetAudioMixer and AudioMixer constructor. Lock ownership, release, GC and memory guards remain active. Look for targeted MinOpts, JIT references to Exit and subsequent compilation. These do not establish call completion. Compare with Alpha064 on the same files.
