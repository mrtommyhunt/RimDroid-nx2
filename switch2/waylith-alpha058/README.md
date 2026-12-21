# Alpha058 for Kaihen

Use the existing Alpha057 managed cache update and Alpha055b entry assembly. Transfer Waylith-Alpha058.nro and waylith-alpha058-fixtures into sd:/switch/. Keep waylith-alpha022-runtime and waylith-alpha030-game in place. Launch with X without mods.

The System.Native page query now reports 4096, matching the pinned libnx PAL and mapping layer. Look for Alpha058 SystemNative_SysConf followed by Alpha057 ImGui context created in rimdroid-nx2-waylith.log. The graphics bridge and allocator callbacks are unchanged. Presentation and gameplay require hardware verification.

The UI binding contracts follow the public Lazzarov/Colony-NX port/platform/graphics/ui reference at 1723ccb8bb921f1dca72702fb5919a31738a7a5d. Dear ImGui 1.92.2 docking and FreeType 2.13.3 are built from source. Portions of this software are copyright © 2024 The FreeType Project (www.freetype.org). All rights reserved. See the included licenses. No games or shader caches bundled. The native host does not include Slang. Desktop tests do not verify Waylith ABI or Switch presentation.
