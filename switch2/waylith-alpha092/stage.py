from pathlib import Path
here=Path(__file__).resolve().parent
base=here.parent/'waylith-alpha080'
def change(path,a,b):
 s=path.read_text()
 assert s.count(a)==1,a
 path.write_text(s.replace(a,b))
gui=base/'gui59.cpp'
change(gui,'namespace {',(here/'hud.inc').read_text()+'\nnamespace {')
change(gui,'ImGui::NewFrame();if(log)','ImGui::NewFrame();overlay92();if(log)')
change(gui,'->TotalVtxCount>=4','->TotalVtxCount>100')
vi=base/'vi68.inc'
change(vi,'static _Atomic(PFN_vkQueuePresentKHR) real48Present;', '''static atomic_uint rate92, aim92;
unsigned fps92(void){return atomic_load(&rate92);}
unsigned target92(void){return atomic_load(&aim92);}
static _Atomic(PFN_vkQueuePresentKHR) real48Present;''')
change(vi,'        if(last91 && stamp91>last91){','''        static _Atomic uint64_t start92;
        static atomic_uint first92;
        uint64_t start=atomic_load(&start92);
        if(stamp91 && (!start || stamp91-start>=1000000000ULL)){
            if(start && stamp91>start){
                uint64_t dt=stamp91-start;
                atomic_store(&rate92,(unsigned)(((frame-atomic_load(&first92))*1000000000ULL+dt/2)/dt));
            }
            atomic_store(&first92,frame);
            atomic_store(&start92,stamp91);
        }
        if(last91 && stamp91>last91){''')
