#include "workers.h"
#include <cassert>
#include <thread>
int main(){
    Rd32Workers w;
    assert(!w.add(0)&&!w.has(0)&&!w.remove(0));
    for(unsigned i=1;i<=16;i++)assert(w.add(i)&&w.has(i)&&!w.add(i));
    assert(!w.add(17)&&!w.remove(17)&&w.count()==16);
    Rd32Writer writer;
    assert(writer.take(1)&&!writer.take(1)&&!writer.drop(2)&&writer.drop(1));
    unsigned counter=0;std::thread threads[8];
    for(unsigned i=1;i<=8;i++)threads[i-1]=std::thread([&,i]{
        for(unsigned j=0;j<10000;j++){
            while(!writer.take(i))std::this_thread::yield();
            assert(w.has(i)&&writer.mine(i));counter++;
            assert(writer.drop(i));
        }
    });
    for(auto& t:threads)t.join();
    assert(counter==80000);
    for(unsigned i=1;i<=16;i++)assert(w.remove(i)&&!w.has(i));
    assert(w.count()==0&&w.add(17));
}
