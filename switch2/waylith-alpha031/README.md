# Alpha031 Switch 2 host

For an existing Alpha030 installation with VI adapter staged, copy Waylith-Alpha031.nro and waylith-alpha031-fixtures from the same build into /switch/. Keep waylith-alpha030-game and waylith-alpha022-runtime unchanged. Launch in full-memory mode and press X.

For fresh installs the full kit includes the Alpha030 preparation tool and framework. From the extracted kit run

    dotnet prepare/Prepare.dll "$HOME/Documents/rimworld linux 1.7/RimWorld" "$HOME/Desktop/Alpha031"

Copy the kit's switch directory contents and generated switch/waylith-alpha030-game into /switch/. Keep local game files private.

This build handles non-collectible unboxing and instantiating stubs on the registered game thread. A stub can contain up to 4096 bytes of code and literals. Up to 128 mappings remain live until process exit. Look for Alpha031 StubLinker in rimdroid-nx2-waylith.log. Alpha030 diagnostic strings remain for inherited components. No menu or graphics execution verified on hardware.
