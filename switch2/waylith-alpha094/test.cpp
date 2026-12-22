#include <pthread.h>
#include <cassert>
#include <atomic>
struct Reader {unsigned ticket; std::atomic<unsigned> passed{0};};
static void require(bool ok,const char*){assert(ok);}
static unsigned calls;
static void *readOnly(void *p){
    auto r=static_cast<Reader*>(p);
    assert(r->ticket==++calls);
    r->passed.store(63);
    return calls%173==0?p:nullptr;
}
#include "reader94.inc"
int main(){
    for(unsigned i=1;i<=25000;i++){
        Reader r;r.ticket=i;
        assert(verify94(&r)==(i%173==0?&r:nullptr));
        assert(r.passed.load()==63);
    }
    check94(pthread_mutex_lock(&lock94));stop94=true;
    check94(pthread_cond_signal(&work94));check94(pthread_mutex_unlock(&lock94));
    check94(pthread_join(thread94,nullptr));assert(calls==25000);
}