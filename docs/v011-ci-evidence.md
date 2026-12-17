# v0.0.11 verified CI evidence (2026-12-17)
Hardware package build commit a7c8351200c8a5b67a04bb39d73009ab7e29f2ac, run 50095300453, job 154452276995: success.
- Host .NET 9 original Probe and all seven compatibility methods: passed (host only).
- AOT object artifact 17135553751: ZIP SHA256 98acbad46bd72b8e53579c1bbf64051ccad7853c84671001ecf39be8318666b0, four object checksums verified.
- Probe MVID bd8e86b7-e0d2-42f1-916c-e29b67bb51e5, originally only row 1, repaired rows 1 and 2, no token fallback.
- Stress MVID b3f9809c-081e-4ecb-80df-6e7b6bb8d6d6, original 1/8 top-level, repaired 8/8, three nested rows intentionally excluded. CoreLib 1718/1718 and System.Runtime 1/1 retained unchanged.
- Native source build archive artifact 17136886255; linked archive SHA256 808668040fc68b212c6cc6e1a8a5d7a483c63f3f3df94c17cfca3c13e3d52f0b.
- Final relocation audit: 14234 RELR locations, all in non-executable writable segments, no TEXTREL.
- Final NRO package artifact 17136940975: ZIP SHA256 dc0aaad12dbbaa9e55c6345e667deab94ba0caa86708ec0c23df5ebdfa5bdea8, 222/222 checksum entries verified after download. NRO size 9863224 bytes, SHA256 381d1f3b2f89e7cb52aa8072bab427d97f24849ee76c3efc068ce2586d5f9be0.
- Independent source AOT cross-compiler job 154452277333 failed during offsets generation because /usr/local/lib/libclang.so did not exist. Original compiler MonoError not yet recovered; hardware artifact used pinned SDK compiler plus verified metadata repair.
- CI-only follow-up b881c4aa81adca42584e7c4e48177e1a137ac288 locates installed libclang. Retry run 50095840974; does not change the NRO source. See live run for status.
- No v011 hardware execution yet. User-reported v010 genuine managed Answer 42 is preserved at switch2/mono-aot/V010_HARDWARE.md. No proprietary binaries.
