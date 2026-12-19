# Alpha025 build modes

This iteration keeps Alpha024's game adapter and uses the existing Alpha022 fixtures and runtime plus the Alpha024 game directory. It does not fix the managed exception observed in Alpha024.

- **fast** builds and tests the desktop tool only. Keep your installed compatible NRO and SD files. This mode does not produce a new native executable.
- **incremental** rebuilds the native host with Docker SDK layers and ccache, then verifies the NRO and packages a small update and the complete runtime.
- **full** runs the same checks without restoring or saving Docker or compiler caches.

Pushes to switch2/waylith-alpha025 automatically choose fast for changes limited to the prepare directory or this README. Other changes use incremental. To force a clean build on push, use a commit message starting with [full]. Manual dispatch is available when this workflow is registered on the default branch.

Existing Alpha024 installation: copy Waylith-Alpha025.nro from the NRO update to /switch/ and press X in full-memory mode. Keep the old executable. No game restaging is required. Use the matching full archive for debugging symbols. Desktop tool archives unpack with prepare/Prepare.dll. Never upload commercial files.

Cache statistics are in the build logs. Cold builds include cache population. Cache eviction and toolchain changes can cause a cold rebuild.

For a read-only report on Vulkan loader writes, run the following from the extracted desktop tool folder. This does not copy or patch the game.

    dotnet prepare/Prepare.dll --inspect "/path/to/RimWorld"
