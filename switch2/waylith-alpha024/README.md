# Waylith Alpha024

Keep the Alpha022 runtime and fixtures. Copy example/coreclr-host-probe.nro as /switch/Waylith-Alpha024.nro. Use the included Prepare tool on the original Linux game, with a fresh local output directory.

    dotnet prepare/Prepare.dll "/path/to/RimWorld" "$HOME/Desktop/Alpha024"

Look for "VI adapter staged". An adapter mismatch leaves the original assemblies in place and still allows startup tracing. Transfer the entire switch/waylith-alpha024-game directory into /switch/ in binary mode. Keep the Alpha022 game directory for rollback. Launch in full-memory mode and press X. Capture the latest boot block in rimdroid-nx2-waylith.log and compatibility.txt. Do not upload game files.

The global branch pool now has 16,384 slots, with 1,024 per method and 2,048 method records. The host logs capacity and distinguishes rejected relocations from exhaustion. The desktop adapter accepts the observed VkInstance and byte-pointer lookup signature and reopens the staged module to verify the bridge. Neither game execution nor graphics is hardware verified for this build.
