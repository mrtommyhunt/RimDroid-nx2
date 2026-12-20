# Alpha055 managed update for Alpha054

Use your existing Alpha053c staged folder for Linux 1.7.5028 rev893. Run on the Mac from this extracted folder.

    dotnet Update.dll "$HOME/Desktop/Alpha053c/switch/waylith-alpha030-game" "$HOME/Desktop/Alpha055"

Back up the existing SD files. After successful staging, copy both DLLs then assemblies.sha256 into sd:/switch/waylith-alpha030-game/. Keep the Alpha054 NRO, fixtures, runtime and asset reader. Test without mods. Nonempty callbacks use the original mod code and may require unsupported WaylithClr features. No game content included.

Approach informed by Lazzarov/Colony-NX src/Patches/GamePatch.cs at 1723ccb8bb921f1dca72702fb5919a31738a7a5d. The updater checks method shapes on the local staged copy and preserves original method tokens. No Switch 1 binaries are used.
