
vm=core/'vm'
pal=core/'pal/src/map/libnx/mapping.cpp'
pre=vm/'prestub.cpp'
edit(pal,'static rd31::Owned rd31Owned;', '''static rd31::Owned rd31Owned;
static size_t rd74Headers[rd31::limit]{};''')
edit(pal,'if(!rd31Owned.finish(base,true))poison();','''rd74Headers[rd31Owned.count]=header;
            if(!rd31Owned.finish(base,true))poison();''')
key='extern "C" void* Rd31Reserve(){'
edit(pal,key,'''extern "C" bool Rd74Header(const void* stub,size_t bytes){
    bool found=false;
    {
        Lock lock;
        for(size_t i=0;i<rd31Owned.count;i++){
            auto* base=static_cast<uint8_t*>(rd31Owned.entries[i]);
            if(bytes==rd74Headers[i] && bytes && bytes<=64 && stub==base+P-bytes){
                if(!query(base,P,Perm_Rw)||!query(base+P,P,Perm_Rx))poison();
                found=true;
                break;
            }
        }
    }
    if(found && WaylithStartupTrace)WaylithStartupTrace("Alpha074 duplicate stub verified writable header");
    return found;
}
'''+key)
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
a='                ExecutableWriterHolder<Stub> stubWriterHolder(pStub, sizeof(Stub));\n                stubWriterHolder.GetRW()->DecRef();'
edit(pre,a,guard+'''                if(Rd74Header(pStub,sizeof(Stub))){
                    pStub->DecRef();
                }else
#endif
                {
'''+a+'''
                }''')
pre.write_text(guard+'extern "C" bool Rd74Header(const void*,__SIZE_TYPE__);\n#endif\n'+pre.read_text())
subprocess.check_call(['git','-C',str(r),'diff','--check'])
