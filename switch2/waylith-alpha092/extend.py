
for p91 in [journal87,*host.glob('*.cpp')]:
    s91=p91.read_text()
    if 'Waylith alpha091' in s91:
        p91.write_text(s91.replace('Waylith alpha091','Waylith alpha092'))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
