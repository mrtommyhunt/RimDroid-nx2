# Alpha067 for Kaihen

Transfer Waylith-Alpha067.nro and waylith-alpha067-fixtures to sd:/switch/. Keep the working Alpha060 game installation including Alpha057 managed cache update and Alpha055b entry assembly. Launch with X, without mods. Capture rimdroid-nx2-waylith.log and switch/waylith-alpha067-console.log.

The verified assembly catalog remains active. Alpha067 authorizes the observed shared Brutal.ImGui.dll MemAlloc token 0600129d signature 00010f0119. MemFree is host-tested only and has no new authorization. Alpha060 added the observed Brutal.ImGui.dll ImFontAtlas_SetFontLoader token 06001202 with exact signature 0002010f11816c0f1181a4. Alpha059 GetFontLoader remains supported. Look for Alpha067 UI stub, FreeType loader returned and font atlas loader installed. Desktop tests do not confirm console font rendering.

The UI binding contracts follow the public Lazzarov/Colony-NX port/platform/graphics/ui reference at 1723ccb8bb921f1dca72702fb5919a31738a7a5d. Dear ImGui 1.92.2 docking and FreeType 2.13.3 are built from source. Portions of this software are copyright © 2024 The FreeType Project (www.freetype.org). All rights reserved. See the included licenses. No games or shader caches bundled. The native host does not include Slang. Desktop tests do not verify Waylith ABI or Switch presentation.

Alpha067 adds VM call boundary traces for UnityStubs static constructors. Alpha061 reached graphics pipeline creation and last compiled 060001e2 before the reported system exit. Cause unknown. Preserve the full native and console logs. No new interop permissions.

Alpha062 observed TypeDef 0200004d returning, followed by a user-reported system exit. Alpha067 adds bounded JIT reference and publication span diagnostics plus a PAL exception entry marker. References show compile-time dependencies only. No game data changes.

Alpha065 reached compilation of Bootstrap.RegisterAudioMixerGroup after silent Waylith startup. It referenced AudioBackend.Current, CreateGroup and AddGroup. No fault address was recorded. Alpha067 X skips only the eligible void registration helper during silent startup. Audio groups may be missing and later consumers may still require them. Hold ZL while pressing X in a fresh launch for the original registration behavior. Keep data and settings identical. Capture both logs and describe visible output. Compilation markers alone do not prove execution, presentation or a menu.

Alpha066 skipped mixer groups and rejected SetCurrentContext. Alpha067 permits only the observed shared binding 060012d4 signature 0001010f1181ac. Check for readback PASS, NewFrame, render vertex count and actual presentation separately. No additional UI imports enabled.
