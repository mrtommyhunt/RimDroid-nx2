
for p95 in [journal87,*host.glob('*.cpp')]:
    s95=p95.read_text()
    if 'Waylith alpha096' in s95:
        p95.write_text(s95.replace('Waylith alpha096','Waylith alpha097'))
