# RimDroid-NX2 — native Switch 2 bootstrap

**Experimental, non-game-running test homebrew.** This directory is independent of the upstream Android/Gradle build. The first objective is to compile a Switch 2 `.nro` using **ounce-devkit / libounce** and test basic Joy-Con input and text display under **kaiHEN**.

## Build

Follow the official [ounce-devkit installation](https://github.com/ouncebrew/ounce-devkit) (devkitPro + libounce, OunceVK, libkaihen), then run:

```sh
make -C switch2
```

Expected output: `switch2/rimdroid-nx2.nro`. A GitHub Actions workflow builds this target independently from Android. An uploaded artifact is a test build, **not** a playable release.

## Test carefully

1. Confirm your installed kaiHEN and devkit are mutually compatible.
2. Back up anything important. Experimental homebrew can crash and may carry console risk.
3. Copy the resulting `rimdroid-nx2.nro` to `sdmc:/switch/rimdroid-nx2/rimdroid-nx2.nro`.
4. Launch from the homebrew menu. Look for the text screen. Press A and B; confirm each appears in the console. Press + to exit.
5. Record the kaiHEN version, whether the app launched, controller response, exit behavior and any crash code in an issue.

This bootstrap makes **no intentional SD card writes, JIT allocations, game loads, graphics driver calls or privileged service calls**. It should not be confused with an assurance that experimental console homebrew is risk-free.

## Next steps (not yet implemented)

- Validate loading under real hardware.
- Investigate native Unity build portability and alternative Box64 path.
- Investigate asset loading, GPU, audio, filesystem and memory limits.
- Integrate actual RimWorld only after documenting required platform compatibility; do not redistribute copyrighted game data.

Upstream RimDroid: https://github.com/udarmolota/RimDroid
Devkit: https://github.com/ouncebrew/ounce-devkit
