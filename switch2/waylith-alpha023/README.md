# Waylith Alpha023

Use the existing Alpha022 runtime, fixtures and prepared game directories unchanged. Copy example/coreclr-host-probe.nro as /switch/Waylith-Alpha023.nro. Keep the old executable for rollback. Boot in full-memory mode. Test the Exceptions fixture with Y on a fresh launch, then restart and press X for the prepared game. Save both boot blocks from rimdroid-nx2-waylith.log.

The ledger accepts a nil MethodDef only after the first verified method and only for a system-module dynamic IL stub identified by CoreCLR. It preserves the actual token and classification. All existing module, mapping, entry, unwind, publication and memory checks still apply. Look for Alpha023 nil MethodDef and the three classification flags. Hardware confirmation is pending. A Main compilation request does not establish execution.

## Read-only Vulkan inspection

From the extracted artifact on the desktop, run the following against the original Linux game folder. No restaging is needed.

    dotnet prepare/Prepare.dll --inspect "/path/to/RimWorld"

This reports the lookup signature and exception handler count without loading the game into the runtime. The Alpha022 graphics adapter remains unchanged until the actual ABI is confirmed.
