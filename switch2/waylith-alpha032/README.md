# Alpha032 managed worker test

Use the small update with the existing Alpha030 game and Alpha022 runtime. Transfer Waylith-Alpha032.nro and waylith-alpha032-fixtures together into /switch/. Use full-memory mode and press X. Keep prior versions separate.

Fresh installations can use the full kit. In its root run

    dotnet prepare/Prepare.dll "$HOME/Documents/rimworld linux 1.7/RimWorld" "$HOME/Desktop/Alpha032"

Transfer the generated switch/waylith-alpha030-game directory and all contents of the kit's switch folder into /switch/.

Only CoreCLR KickOffThread workers within the verified game window are eligible. Up to 16 workers share the startup core. JIT code and linker stubs use separate single-writer leases. Worker admission, retirement and publication messages include counts. GC counters observe the runtime's suspend and restart calls without replacing them. This is an experimental hardware test. GC correctness and game startup are unverified. Keep game files private. Older diagnostic labels remain for inherited code.
