# Alpha095: favour short compilation for game loading and XML code. Keep the
# existing optimized paths for rendering, general runtime and simulation ticks.
for p95 in [journal87,*host.glob('*.cpp')]:
    s95=p95.read_text()
    if 'Waylith alpha094' in s95:
        p95.write_text(s95.replace('Waylith alpha094','Waylith alpha095'))
jit95=core/'vm/jitinterface.cpp'
anchor95='    // Set optimization flags\n    if (!flags.IsSet(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT))'
edit(jit95,anchor95,'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    if (!ftn->IsNoMetadata() && !ftn->IsDynamicMethod()) {
        auto* file95=ftn->GetModule()->GetPEAssembly();
        const char* module95=file95 ? file95->GetSimpleName() : nullptr;
        if(module95 && (!strcmp(module95,"Assembly-CSharp") || !strcmp(module95,"System.Private.Xml"))){
            LPCUTF8 ns95=nullptr;
            const char* type95=ftn->GetMethodTable()->GetFullyQualifiedNameInfo(&ns95);
            const char* name95=ftn->GetName();
            if(type95 && name95 && (!strcmp(module95,"System.Private.Xml") ||
               !strncmp(type95,"Scribe",6) || !strncmp(type95,"DirectXml",9) ||
               !strncmp(type95,"GenStep",7) || !strncmp(type95,"DefDatabase",11) ||
               !strncmp(type95,"LoadedModManager",16) || !strncmp(type95,"WorldGen",8) ||
               !strcmp(name95,"ExposeData") || !strcmp(name95,"PostLoadInit") ||
               !strcmp(name95,"ResolveReferences") || !strcmp(name95,"LoadGame") ||
               !strcmp(name95,".cctor") || !strncmp(name95,"LoadFrom",8)))
                flags.Set(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT);
        }
    }
#endif
'''+anchor95)
# Profile real host publication cost separately from the verification worker.
a95='    require(R_SUCCEEDED(jitTransitionToWritable(&code)),"BLOCKED: JIT staging");'
edit(bank,a95,'    const u64 start95=armGetSystemTick();\n'+a95)
a95='    window.end=to-window.base+n;'
edit(bank,a95,a95+'''
    static unsigned batches95=0;
    static u64 ns95=0, peak95=0;
    const u64 took95=armTicksToNs(armGetSystemTick()-start95);
    ns95+=took95;
    if(took95>peak95)peak95=took95;
    if(++batches95%512==0){
        char line95[144];
        snprintf(line95,sizeof line95,"Alpha095 publishes=%u last512_ms=%llu max_us=%llu",batches95,
          (unsigned long long)(ns95/1000000),(unsigned long long)(peak95/1000));
        WaylithStartupTrace(line95);
        ns95=peak95=0;
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
