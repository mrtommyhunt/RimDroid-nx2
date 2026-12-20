# Alpha034 Switch 2 test

For an existing Alpha030 game installation, copy Waylith-Alpha034.nro and waylith-alpha034-fixtures from the same build into /switch/. Leave waylith-alpha030-game and waylith-alpha022-runtime in place. Use full memory and press X. Keep the preceding NRO and fixture as a rollback.

For a fresh installation extract the full kit and from its root run

    dotnet prepare/Prepare.dll "$HOME/Documents/rimworld linux 1.7/RimWorld" "$HOME/Desktop/Alpha034"

Copy the kit's switch contents and the generated switch/waylith-alpha030-game to /switch/. Keep game files private.

The host allocates up to four separate JIT heaps on demand. Each reserves 4 MiB for code and 2 MiB for branch helpers. Mappings stay live until process exit. The shared publication table holds 32,768 methods. Alpha034 JIT request, jitCreate and heap lines report actual allocations and usage. RunMain messages show entry into the runtime wrapper, exception propagation or return. They do not prove menu rendering. Earlier labels remain on inherited components.

Send the latest boot section of rimdroid-nx2-waylith.log after testing. Hardware startup and graphics remain unverified.
