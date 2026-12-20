# Waylith Alpha051 for Switch 2 Kaihen

Transfer Waylith-Alpha051.nro and waylith-alpha051-fixtures to sd:/switch/ in binary mode. Keep the existing waylith-alpha022-runtime and waylith-alpha030-game directories. Launch Alpha051 and press X once. Save the host log and Player.log before retrying.

Check Alpha051 calli lines for initial Vulkan stub compilation. The target check applies at stub generation only. CoreCLR can reuse generated code for subsequent calls with the same signature. This diagnostic host links Vulkan Memory Allocator 3.3.0. Check Alpha050 VMA messages for allocator, buffer and image results. A zero result means that operation succeeded. Desktop software Vulkan tests cannot verify NVK presentation or the game menu. Alpha049 audio limitations and the optional profiler shutdown failure remain. No game files included.
