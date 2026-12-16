# RimDroid-NX2 development status

## Goal
Port RimDroid's RimWorld compatibility functionality to Nintendo Switch 2 homebrew under kaiHEN. The Android app is **not** itself a Switch 2 executable.

## Verified repository facts (December 2026)
- Upstream RimDroid is an Android/Gradle project using ARM64-native components and a Linux x86-64 compatibility path (Box64 is a Git submodule).
- Upstream documents a separate native Android Unity engine option for RimWorld 1.6; this does **not** imply a Switch 2 engine build is available.
- ounce-devkit supports Switch 2 NRO builds with libounce. libkaihen provides JIT integration, but Box64 integration remains unproven.

## Milestones
- [x] Fork upstream repository.
- [x] Add isolated `switch2/` bootstrap and GitHub Actions build recipe on a development branch.
- [x] Confirm GitHub Actions succeeds and produces an NRO artifact ([run 49907397551](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/49907397551)).
- [x] Test bootstrap on physical Switch 2 / kaiHEN (all four checks passed; tester report).
- [ ] Profile Switch 2 platform constraints, JIT and native runtime requirements.
- [ ] Determine which upstream rendering/runtime paths can actually be ported.
- [ ] Boot owned RimWorld game files (future research milestone).

## Scope & safeguards
- Keep Android builds untouched.
- The bootstrap does not use Box64 or run RimWorld.
- Never distribute proprietary RimWorld content or bundle users' game files.
- Prefer small hardware test programs before runtime or emulator work.
- Keep unverified performance and compatibility claims clearly marked.

## v0.0.1 hardware test record

Tester: repository owner, physical Nintendo Switch 2 running kaiHEN. Reported in the project conversation. Build commit `2ac6bc54e1049768b0926c1875efe5ce4dd6329f`, artifact `17048772692`. Exact kaiHEN and firmware versions not reported.

| Test | Result |
|---|---|
| NRO launches | PASS |
| Console text renders | PASS |
| A and B presses are identified correctly | PASS |
| + exits cleanly | PASS |

These are tester-reported results for one console, not independent certification or evidence of game compatibility. A duplicate CI run for the same commit failed; the successful push run produced the tested artifact. Preserve the original bootstrap as a fallback.
