
for p95 in [journal87,*host.glob('*.cpp')]:
    s95=p95.read_text()
    if 'Waylith alpha097' in s95:
        p95.write_text(s95.replace('Waylith alpha097','Waylith alpha098'))

# Use the existing journal sampler only for exact routine success records.
a98='        "CID: initial static dispatch cell verified RW and helper RX"'
edit(journal87,a98,a98+''',
        "InstantiatingStub",
        "Alpha030 registered dynamic method verified",
        "Alpha030 dynamic method published after RX and unwind checks"''')
# Prefer short compilation in setup paths, leaving simulation and drawing alone.
a98='!strncmp(type95,"LoadedModManager",16)'
edit(jit95,a98,'''!strncmp(type95,"PlayDataLoader",14) ||
               !strncmp(type95,"ModContentPack",14) ||
               !strncmp(type95,"XmlInheritance",14) ||
               !strncmp(type95,"DefOfHelper",11) ||
               !strncmp(type95,"StaticConstructorOnStartupUtility",33) ||
               !strncmp(type95,"CrossRefLoader",14) ||
               !strcmp(name95,"ResolveAllReferences") ||
               !strcmp(name95,"LoadAllActiveMods") ||
               !strcmp(name95,"LoadDefs") ||
               !strcmp(name95,"LoadAllLanguageData") ||
               '''+a98)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
