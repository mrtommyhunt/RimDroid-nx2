# Alpha033 interop hardware test

Copy Waylith-Alpha033.nro and waylith-alpha033-fixtures together into /switch/. Keep waylith-alpha030-game and waylith-alpha022-runtime. Launch with full memory and press X.

For a fresh install use the full package. Run the following from the extracted directory and copy the resulting game directory alongside the package's switch contents.

    dotnet prepare/Prepare.dll "$HOME/Documents/rimworld linux 1.7/RimWorld" "$HOME/Desktop/Alpha033"

Look for Alpha033 interop owner, Steam request and verified interop stub published in the latest boot block. This test reports Steam client unavailability. It does not supply Steam services. The local catalog checks consistency and is not a signature. Use only your own trusted game files. Hardware execution, graphics and menu startup remain unverified.
