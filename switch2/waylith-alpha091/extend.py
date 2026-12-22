
for p91 in [journal87,*host.glob('*.cpp')]:
    s91=p91.read_text()
    if 'Waylith alpha090' in s91:
        p91.write_text(s91.replace('Waylith alpha090','Waylith alpha091'))
edit(journal87,'if(n>8 && n%256!=0 && !(i==0 && n>=17000))return true;','if(n>8 && n%256!=0)return true;')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
