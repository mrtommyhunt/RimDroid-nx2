
for target,name in [(host/'rd30dynamic.h','dynamic.h'),(vm/'rd31layout.h','layout.h'),(pal.parent/'rd31layout.h','layout.h')]:
    shutil.copyfile(here/name,target)
edit(bank,'Alpha030 dynamic resolver root limit','Alpha075 dynamic resolver root limit')
a='    fprintf(output,"Alpha030 dynamic resolver rooted %zu/%zu method=%p module=%p\\n",'
edit(bank,a,'''    const size_t used75=rd30.count;
    if(used75==1 || used75==257 || used75%256==0 || used75==Rd30Registry::limit-1){
        fprintf(output,"Alpha075 dynamic roots=%zu/%zu remaining=%zu\\n",used75,size_t(Rd30Registry::limit),Rd30Registry::limit-used75);
        fflush(output);
    }
    if(used75>8 && used75%256!=0)return;
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
