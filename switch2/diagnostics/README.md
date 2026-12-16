# RimDroid-NX2 v0.0.2 diagnostics

Experimental homebrew, not a game launcher yet. The validated v0.0.1 source and target remain unchanged in `switch2/`.

Build using [ounce-devkit](https://github.com/ouncebrew/ounce-devkit): `make -C switch2/diagnostics`. Output: `rimdroid-nx2-diagnostics.nro`.

## Hardware test
1. Back up data and keep the working v0.0.1 NRO. Copy the new NRO into its own directory, `switch/rimdroid-nx2-diagnostics/`.
2. Launch in the same kaiHEN homebrew environment. Photograph memory/SD results. Memory figures are process limit/usage/headroom, not physical system RAM or a guarantee of allocatable heap. A 64 KiB allocation pattern is verified without stress testing.
3. Press A to optionally save and verify a new log (root of SD, `rimdroid-nx2-v002-NN.txt`). Existing files are never intentionally overwritten; no write happens until A. Report failures as well as passes.
4. Press Y for the optional GLES test. Expect green; A toggles blue/green, B or + finishes the GPU test and returns to the diagnostic console. Report color visibility, GPU renderer, readback and presentation results. Press + at the text console to exit. The GPU test can only run once per launch.
5. Send the photo/log, exact kaiHEN version if known, and whether exit worked. If it crashes, stop testing and report the last result or error.

This program uses libounce's documented `svcGetInfo`, filesystem capacity queries and controller APIs, and the EGL/GLES3 window path in the ounce-devkit example. It does not use Vulkan directly, load game data, modify system settings, or allocate JIT memory. CI verifies compilation only; console tests remain required.
