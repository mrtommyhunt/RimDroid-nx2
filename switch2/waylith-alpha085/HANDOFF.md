# Waylith Switch 2 handoff — Alpha085

## Goal and current state

Run a locally prepared Linux RimWorld 1.7.5028 rev893 installation with the Waylith engine on Switch 2 under Kaihen. The immediate hardware test is to dismiss the startup popup with touch and a controller. No playable colony, audio or sustained gameplay has been verified. Keep the Switch 2 host in this repository. Use [Colony-NX2](https://github.com/mrtommyhunt/Colony-NX2) as a controls reference and leave that fork unchanged.

The last confirmed visual milestone was Alpha083b. A tester saw the menu popup, with 8,040 accepted presents over about 502 seconds. Alpha084 regressed before the popup. The Alpha085 native build passed and the downloaded update archive passed SHA-256 verification. The Alpha085 hardware outcome is pending.

[Download Alpha085 NRO update](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/50899637659/artifacts/17481930862). The SHA-256 of Waylith-Alpha085.nro is `d09e350405b7a2104bac62ff3eb71c6b054ac04453e80f8b29065ae486172844`.

## Installation and rollback

Use a Mac with dotnet and FileZilla. Keep the original game and all game DLLs local. The device runs an ARM64 .NET 10 CoreCLR build with Mesa NVK, Vulkan 1.2 effective, and a 1280×720 swapchain. The Mac updater supports major runtime roll-forward.

* SD game root is `/switch/waylith-alpha030-game/`. Keep `Data/Core`, `Mods`, `UserData` and the managed DLLs there. Preserve saves.
* Keep `/switch/waylith-alpha022-runtime/` and `/switch/waylith-alpha080-fixtures/`. Log filenames and old stage labels can still contain 080.
* For the current Alpha084 installation add only `/switch/Waylith-Alpha085.nro` from the [native update run](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/50899637659). Launch that NRO explicitly. Leave the display diagnostic NRO alone. Do not rerun Prepare or earlier patches.
* Alpha084 on the Mac was staged from `~/Desktop/Alpha084-input` into `~/Desktop/Alpha084`. The latter contains the two patched assemblies and their matching manifest. Keep these folders separate. Updaters reject existing output folders.
* To return to the last visible popup, restore `Waylith.Windowing.dll`, `Assembly-CSharp.dll` and `assemblies.sha256` together from the original pre-084 input backup and launch the original Alpha080 NRO. This loses controller and touch support. Never mix a manifest with different DLLs.

## What changed

1. Alpha053c redirected unsupported memory-mapped asset access. Alpha055b deferred mod startup and switched profiler timing. Alpha057 added shader cache lookup. Runtime compilation with external Slang was unavailable. Later hosts reached rendered loading screens.
2. Alpha074 addressed XML mapping. Subsequent work addressed native publication, capacity and compression. Alpha080 provided cache handling. Alpha080d silenced audio in UnityStubs.dll because no backend was active. Alpha081 removed a discarded libc madvise call in Waylith.dll.
3. Alpha082 traced expansion selection. The definition database reported zero expansion defs for Core and Anomaly. Both last-installed and background selection appeared to return null. The Linux XML has six nodes. No byte-for-byte SD comparison has been confirmed. Alpha083b guarded fixed and random background selection in MainMenuDrawer.Init and the options label in Dialog_Options.DoUIOptions. Five ContentPath return sites were instrumented. This does not prove a particular runtime path was rewritten. The expansion registration issue remains open.
4. Alpha084 modified Waylith.Windowing.dll to call a native uint64 poll from Control84.Dispatch before PlatformBase.DrainInjected. It uses Waylith IInputInjector with the first window. Assembly-CSharp.dll draws a crosshair on Verse.Root.OnGUI repaint. The managed updater matched both assemblies on the Mac. Device logs showed Dispatch compiling, followed by `No game override for waylith_input84 / WaylithPoll84` and DllNotFoundException. HID polling was never confirmed.
5. Alpha085 keeps the 084 import name. The earlier Rd33Service filter excluded this pair before the 084 handler. The updated filter admits the exact library and symbol to the existing checks. The implementation still checks the assembly image and static UInt64() signature. A local C++ reproduction with mocked runtime state reproduced the previous failure and verified rejection of unrelated requests.

## Input and next test

Right stick moves the cursor, left stick moves slowly. A selects or drags, Y right-clicks, B or Plus sends Escape, Minus sends Space, ZL/ZR send Page Up/Down. A single touch acts as the left button. Start with no buttons or fingers held. Verify each device independently and release after dragging. Precision, calibration and full gameplay bindings still need hardware tests. No radial menu, remapping, multitouch or automatic popup dismissal.

Collect the last boot in `rimdroid-nx2-waylith.log`, `waylith-alpha080-report.log` and `waylith-alpha080-console.log`. Check these milestones in order.

* `Waylith alpha085` confirms the new host.
* `Alpha085 lookup owner=Waylith.Windowing.dll` should include signature `00000b`. If absent, check the NRO and the managed import before changing controls.
* `Alpha085 verified input binding` confirms selection of the native function.
* `Alpha085 HID poll online` confirms entry after pad and touch setup. The first 12 button transitions are logged as `Alpha085 input buttons=`. Coordinates in these lines are raw touch coordinates, not stick coordinates. Check movement on screen.
* If HID setup is suspected, create an empty `disable-input84.txt` in the game root, restart and look for `Alpha085 HID disabled by file`. Remove the file to enable input on the following boot. This diagnostic switch requires a successful binding.
* If input transitions are present but clicks fail, check logical viewport scaling, window focus, the active window, and pointer positions before modifying UI code. If the popup closes, test menus and a new save independently before claiming gameplay works.

## Build notes

Branch `switch2/waylith-alpha085`. Native build commit `7465e05230b76b4145f6245570178825b3563b4e`. The workflow stages the Alpha080 source tree, appends the Alpha085 adapter and links input84.inc into the native bridge. Preserve the existing SDK caches and input manifest checks. The Alpha084 managed code is under `switch2/waylith-alpha084/update`. Do not ship game assets in the repository.

## Optional fallback for missing imports

[Managed fallback build](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/50900130615/artifacts/17480637537). Use only if the new NRO still fails resolving the input library or entry point. This is independent of the native fix. Run from the Alpha084 **output**, which already contains the cursor and input patches.

```sh
dotnet "$HOME/Downloads/waylith-alpha085-optional-guard/Update85.dll" "$HOME/Desktop/Alpha084" "$HOME/Desktop/Alpha085Guard"
```

Use this only if the SD assemblies still match that Alpha084 output. Copy the resulting Waylith.Windowing.dll and assemblies.sha256 together to the game root. Leave the Alpha084 Assembly-CSharp.dll installed. Restore both files from Alpha084 to undo. For a missing library or symbol the guard returns neutral input for the rest of the run. The simulated tests observed one exception across ten polls for each missing-import case and zero for a successful binding. This cannot recover native faults, or make controls work when no binding exists.

## Suggested next message for another agent

Continue from Alpha085 on the existing Switch 2 branch. Read the latest hardware logs and ask what appeared on screen. Check for the new boot identifier, input binding, HID startup, press and release, and an actual popup response in that order. Treat each as a separate milestone. Do not assume a compilation trace proves a method completed. Prefer an NRO-only change when the managed ABI is unchanged. Keep the working Alpha083b menu guards, avoid replacing the game folder, and use the matching manifest with every DLL change.
