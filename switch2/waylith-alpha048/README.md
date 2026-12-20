# Alpha048 for Kaihen

Copy the NRO and fixtures to sd:/switch/. Keep the Alpha030 game and Alpha022 runtime. Press X. R + X keeps the alternative signal handling. Both modes target silent startup. No sound driver is included.

The runtime skips the verified void Waylith.InitializeAudio entry during compilation. A signature mismatch leaves it intact. Later code could still expect audio state. The startup log captures Vulkan creation and first presentation results for calls passing through the instrumented dispatch. Missing entries alone do not prove failure. Display and game startup remain unverified on hardware.

Review paths before sharing logs. See LICENSES/stb.txt.