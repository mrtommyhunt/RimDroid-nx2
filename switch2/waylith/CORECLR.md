# CoreCLR integration
Target source: https://github.com/pixelomer/dotnet-runtime at 4a1e59e06fba330166a070eab784cc37a3232f6a (MIT, retain notices).
Switch 2 reference: https://github.com/asuasu/dotnet-runtime-ounce at 0dfb31460864ebe01dcb3bf4d242aa5153a818ee (MIT).
The .NET 10 Horizon PAL uses process code mappings. The Switch 2 fork changes executable allocator publication semantics. A safe port must audit mapping ownership, writable views, reader synchronization and reclamation before enabling JIT. CoreLib and framework must match the runtime build. The NRO in this revision remains a native Vulkan diagnostic. No CoreCLR runtime is linked or executed.
Existing managed/ probe runs on the CI host. The next integration step is building the pinned .NET 10 runtime and its matching framework in a separate build tree, then adapting the PAL to libounce/kaiHEN and validating on device. No proprietary files included.
