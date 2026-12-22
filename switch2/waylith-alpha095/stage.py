from pathlib import Path
base=Path(__file__).resolve().parent.parent/'waylith-alpha080'
def change(p,a,b):
 s=p.read_text()
 assert s.count(a)==1,a
 p.write_text(s.replace(a,b))
gui=base/'gui59.cpp'
vi=base/'vi68.inc'
change(vi,'static atomic_uint rate92, aim92;','''static atomic_uint rate92, aim92, menu95;
unsigned panel95(void){return atomic_load(&menu95);}''')
change(gui,'static unsigned target92()', 'static unsigned panel95(){return 33;}\nstatic unsigned target92()')
change(gui,'extern "C" unsigned target92();','extern "C" unsigned panel95();\nextern "C" unsigned target92();')
change(gui,'    unsigned t=target92();','''    unsigned panel=panel95();
    if(panel){
        unsigned idx=(panel&15)-1;
        const char* slots[]={"Architect","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","Cursor speed","Swap A and Y","Pacing"};
        const char* rates[]={"20","30","60","Open"};
        char label[100];
        snprintf(label,sizeof label,"%s  %s",slots[idx],idx==13?(panel&128?"On":"Off"):idx==14?rates[(panel>>8)&3]:"");
        if(idx==12)snprintf(label,sizeof label,"Cursor speed   %u / 4",(panel>>4)&7);
        box(435,292,410,136,IM_COL32(8,15,22,245));
        box(435,292,410,3,IM_COL32(116,235,212,255));
        d->AddText(point(455,312),IM_COL32_WHITE,"QUICK ACCESS");
        d->AddText(point(455,349),IM_COL32(116,235,212,255),label);
        d->AddText(point(455,387),IM_COL32_WHITE,"L/R: cycle    A: choose    B: close");
    }
    unsigned t=target92();''')
