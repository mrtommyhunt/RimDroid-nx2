from pathlib import Path
base=Path(__file__).resolve().parent.parent/'waylith-alpha080'
def change(p,a,b):
 s=p.read_text()
 assert s.count(a)==1,a
 p.write_text(s.replace(a,b))
gui=base/'gui59.cpp'
s=gui.read_text()
a=s.index('    if(t==1 || t==2)')
b=s.index('\n}',a)
gui.write_text(s[:a]+'''    if(t>=1 && t<=4){
        float x=(t==2||t==4)?1119:160,y=t>2?629:90;
        // Open centre leaves the real game pointer visible.
        d->AddCircle(point(x,y),25*sy,IM_COL32(0,0,0,240),40,7*sy);
        d->AddCircle(point(x,y),25*sy,IM_COL32(255,211,40,255),40,3*sy);
        box(x-2,y-30,4,12,IM_COL32_WHITE);box(x-2,y+18,4,12,IM_COL32_WHITE);
        box(x-30,y-2,12,4,IM_COL32_WHITE);box(x+18,y-2,12,4,IM_COL32_WHITE);
        digit((int)x+36,t,IM_COL32_WHITE);
    }else if(t==5||t==6){
        box(7,27,56,5,t==5?IM_COL32(50,255,110,255):IM_COL32(255,60,60,255));
    }else if(t>=10 && t<=13){
        unsigned limit[]={20,30,60,0};
        box(65,7,24,18,IM_COL32(7,12,19,205));
        digit(69,limit[t-10]/10,IM_COL32_WHITE);digit(78,0,IM_COL32_WHITE);
    }'''+s[b:])
vi=base/'vi68.inc'
change(vi,'static void rd48Result(', '#include "grid93.h"\nstatic void rd48Result(')
change(vi,'static atomic_uint rate92, aim92;', 'static atomic_uint rate92, aim92;')
change(vi,'static uint64_t clock73(void){','''static atomic_uint mode93=1, events93, slept93, swaps93;
static uint64_t clock73(void){''')
change(vi,'    if(pause){','''    atomic_fetch_add(&swaps93,1);
    pause=wait93(atomic_load(&mode93),pause);
    if(pause){
        atomic_fetch_add(&slept93,(unsigned)(pause/1000));
        if(atomic_fetch_add(&events93,1)<3)''')
change(vi,'            char report91[120];','''            char report91[180];
            snprintf(report91,sizeof report91,"Alpha093 mode=%u swaps=%u sleeps=%u requested_us=%u",atomic_load(&mode93),
                atomic_exchange(&swaps93,0),atomic_exchange(&events93,0),atomic_exchange(&slept93,0));
            WaylithStartupTrace(report91);''')
