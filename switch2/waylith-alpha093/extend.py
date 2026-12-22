
for p91 in [journal87,*host.glob('*.cpp')]:
    s91=p91.read_text()
    if 'Waylith alpha092' in s91:
        p91.write_text(s91.replace('Waylith alpha092','Waylith alpha093'))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
