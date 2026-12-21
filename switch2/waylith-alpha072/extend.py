
shutil.copyfile(here/'root72.h',io.parent/'root72.h')
io.write_text('#include "root72.h"\n'+io.read_text())
for fn,fail in [('OpenDir','NULL'),('Open','-1'),('Stat','-1'),('LStat','-1')]:
    s=io.read_text()
    start=s.index('SystemNative_'+fn+'(')
    end=s.index('{',start)+1
    if 'const char* path' not in s[start:end]:raise ValueError(s[start:end])
    io.write_text(s[:end]+'''
    char mapped72[4096];
    if(path){
        path=root72(path,mapped72,sizeof mapped72);
        if(!path)return '''+fail+''';
    }
'''+s[end:])
edit(main,'rd71Scan(staged,waylith);','''fprintf(waylith,"Alpha072 Data and Mods routed to game folder\\n");
                rd71Scan(staged,waylith);''')
s=bank.read_text()
i=s.index('void Rd52Chance(unsigned depth')
j=s.index('if(count.fetch_add(1)>=128)return;',i)
bank.write_text(s[:j]+'''unsigned seq72=count.fetch_add(1);
    if(seq72>=1024)return;
    if(seq72==1023)WaylithStartupTrace("Alpha072 first chance limit reached");
    '''+s[s.index('char line[560]',j):].replace('Alpha052 first chance thread=', 'Alpha072 first chance thread=',1))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
