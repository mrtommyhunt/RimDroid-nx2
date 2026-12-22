
for p91 in [journal87,*host.glob('*.cpp')]:
    s91=p91.read_text()
    if 'Waylith alpha093' in s91:
        p91.write_text(s91.replace('Waylith alpha093','Waylith alpha094'))

# Run the existing full per-core readback on a single parked native worker.
s94=bank.read_text()
a94=s94.index('static void* readOnly(void* arg)')
b94=s94.index('\n}',a94)+2
s94=s94[:b94]+'\n'+(here.parent/'waylith-alpha094/reader94.inc').read_text()+s94[b94:]
i94=s94.index('    Reader reader;',b94)
j94=s94.index('    u64 passed=reader.passed.load',i94)
old94=s94[i94:j94]
assert 'pthread_create(&t,nullptr,readOnly,&reader)' in old94 and 'pthread_join(t,&status)' in old94 and 'phase.store(7' in old94,old94
s94=s94[:i94]+'''    Reader reader;
    phase.store(7,std::memory_order_release);
    const u64 begin94=armGetSystemTick();
    void* status=verify94(&reader);
    static u64 total94=0,peak94=0;
    static unsigned count94=0;
    u64 elapsed94=armTicksToNs(armGetSystemTick()-begin94);
    total94+=elapsed94;
    if(elapsed94>peak94)peak94=elapsed94;
    if(++count94%512==0){
        char msg94[160];
        snprintf(msg94,sizeof msg94,"Alpha094 checks=%u last512_ms=%llu max_us=%llu uptime_ms=%llu",count94,
          (unsigned long long)(total94/1000000),(unsigned long long)(peak94/1000),
          (unsigned long long)(armTicksToNs(armGetSystemTick())/1000000));
        WaylithStartupTrace(msg94);total94=peak94=0;
    }
'''+s94[j94:]
bank.write_text(s94)
edit(bank,'if(workers.count() && (threadGetCurHandle()!=startup || !(ledger.count%32)))','if(workers.count() && (ledger.count<=8 || !(ledger.count%256)))')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
