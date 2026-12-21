#include "queue77.h"
#include <cassert>
#include <thread>
#include <vector>
int main(){
 Queue77 q;
 unsigned count=0;
 std::vector<std::thread> v;
 for(int i=0;i<8;i++)v.emplace_back([&]{
   for(int n=0;n<1000;n++){
     auto ticket=q.join();
     while(q.current()!=ticket)std::this_thread::yield();
     assert(count==ticket);++count;
     q.advance();
   }
 });
 for(auto& t:v)t.join();
 assert(count==8000);
 q.next.store(UINT32_MAX);q.serving.store(UINT32_MAX);
 assert(q.join()==UINT32_MAX);q.advance();assert(q.current()==0&&q.join()==0);
 Watch77 w{1,100};
 assert(!w.stalled(1,30099)&&!w.stalled(2,30100));
 assert(!w.stalled(2,60099)&&w.stalled(2,60100));
 Watch77 fallback{0,0};for(unsigned i=1;i<300000;i++)assert(!fallback.stalled(0,0));
 assert(fallback.stalled(0,0));
}