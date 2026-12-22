#include "grid93.h"
#include <assert.h>
int main(void){
    const unsigned fps[]={20,30,60,120};
    for(unsigned m=0;m<4;m++){
        unsigned period=(1000000000u+fps[m]-1)/fps[m];
        assert(wait93(m,50000000)==period);
        assert(wait93(m,50000001-period)==1);
        assert(wait93(m,50000000-period)==0);
        assert(wait93(m,0)==0);
    }
}
