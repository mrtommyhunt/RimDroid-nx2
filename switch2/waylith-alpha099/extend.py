
for p95 in [journal87,*host.glob('*.cpp')]:
    s95=p95.read_text()
    if 'Waylith alpha097' in s95:
        p95.write_text(s95.replace('Waylith alpha097','Waylith alpha099'))

# Use the existing journal sampler only for exact routine success records.
a98='        "CID: initial static dispatch cell verified RW and helper RX"'
edit(journal87,a98,a98+''',
        "InstantiatingStub",
        "Alpha030 registered dynamic method verified",
        "Alpha030 dynamic method published after RX and unwind checks"''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
