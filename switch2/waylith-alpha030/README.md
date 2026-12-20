# Alpha030 Switch 2 integration

Use the install kit, which includes the Mac preparation tool with matching target libraries and a switch directory with the NRO, runtime and fixture. The standalone prepare artifact is a tool-only update and requires the kit's prepare/framework directory for staging.

From the extracted kit, use a fresh local destination on your Mac.

    dotnet prepare/Prepare.dll "$HOME/Documents/rimworld linux 1.7/RimWorld" "$HOME/Desktop/Alpha030"

Read the status and compatibility.txt. A VI rejection leaves the architecture-converted images available for loader testing. Transfer the generated switch/waylith-alpha030-game folder, the kit's switch/waylith-alpha030-fixtures and switch/Waylith-Alpha030.nro into /switch/ in binary mode. The included waylith-alpha022-runtime is for fresh installations. Existing Alpha026 users can keep theirs. Do not mix the NRO and fixture from different runs. Keep the game files private.

Launch in full-memory mode and press X. Capture the last boot block from rimdroid-nx2-waylith.log, especially verified image names, LoadAssembly HRESULT, Game arguments, Game ExecuteMainMethod and any unresolved imports. A JIT request alone does not establish main menu execution.

The kit is specific to RimDroid-NX2, not compatible with Colony-NX installer templates. Graphics adaptation is guarded. Audio, Steam, shader compiler, texture and other native dependencies are incomplete. Game startup remains unverified on hardware.

Dynamic methods created on the registered game thread use the shared loader code heap after descriptor and module checks. The host retains up to 256 managed resolver roots for the process lifetime. No recycling of these code addresses is supported. Collectible methods and unknown descriptors are excluded. Test on hardware and look for “Alpha030 dynamic method published” after the registration messages.
