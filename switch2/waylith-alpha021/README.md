# Waylith Alpha021

This build tests a prerequisite for launching RimWorld 1.7.5028 rev893. It cannot display the game's menu. It uses an original managed graphics test, no game binaries or game assets. The Linux native dependencies, private WaylithCLR features, assembly resolution and Switch 2 window backend remain open.

## Hardware run

1. Leave existing game files in sdmc:/switch/waylith-game/. Older builds can stay installed.
2. Copy example/coreclr-host-probe.nro to sdmc:/switch/waylith-alpha021/. Place waylith-alpha021-runtime/ and waylith-alpha021-fixtures/ under sdmc:/switch/. Keep the ELF on the host.
3. Launch coreclr-host-probe.nro. Graphics is selected by default. Press Y. Watch for a moving cyan bar on navy. Press A to change to orange, then + to end or wait for 600 frames. The separate waylith-display.nro is the older three-band control only.
4. Relaunch, select Exceptions with Left/Right and press Y. The guard now logs the token, count and address bounds if a method is rejected. Other cases remain available individually.
5. Send the Alpha021 sections of sdmc:/rimdroid-nx2-waylith.log and note whether motion and colour changes were visible.

The native preflight reads the installed RimWorld.dll without executing it. It checks CLI assembly identity, the MethodDef token and declaring type, and lists direct assembly references with game-root presence. A missing root file may be supplied by the framework or elsewhere. Presence does not establish compatibility. The parser accepts a bounded subset of compressed CLI metadata and stops on unsupported input.

Graphics.dll controls frame position and colour through a single fixed native import. The native bridge owns one default window, one FIFO swapchain and one graphics queue, with a separate present semaphore per image. This is a diagnostic using clear rectangles, with no shader pipeline or engine. CI uses a Linux test callback to check the 600-frame loop. Only a hardware run can confirm integrated rendering.

Alpha020 hardware evidence is archived alongside the source. The user confirmed the three bands were visible. The Exceptions case passed the static shuffle selection and stopped at the method ledger check. No ledger or permission checks have been removed.
