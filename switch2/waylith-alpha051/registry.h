// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
static atomic_flag rd51Lock=ATOMIC_FLAG_INIT;
static struct { uintptr_t pc; char name[128]; } rd51List[1024];
static unsigned rd51Count;
static const char* rd51Find(uintptr_t pc,const char* name){
    if(!pc)return NULL;
    while(atomic_flag_test_and_set(&rd51Lock)){}
    unsigned i=0;
    while(i<rd51Count && rd51List[i].pc!=pc)i++;
    if(i==rd51Count && i<1024 && name && name[0]=='v' && name[1]=='k' && strlen(name)<128){
        rd51List[i].pc=pc;
        strcpy(rd51List[i].name,name);
        rd51Count++;
    }
    const char* hit=i<rd51Count?rd51List[i].name:NULL;
    atomic_flag_clear(&rd51Lock);
    return hit;
}
const char* Rd51Lookup(uintptr_t pc){return rd51Find(pc,NULL);}
