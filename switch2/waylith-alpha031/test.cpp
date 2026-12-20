#include "layout.h"
#include <cassert>
int main(){
    using namespace rd31;
    assert(valid(16,8,16)&&valid(16,4096,4096));
    assert(!valid(0,4,4)&&!valid(16,6,8)&&!valid(16,8,7)&&!valid(16,8,4097));
    assert(!fits(1,size_t(-1),4096)&&!fits(4097,0,4096)&&fits(4088,8,4096));
    Owned o;int items[limit+1]{};
    assert(!o.begin(nullptr)&&o.begin(items)&&o.has(items)&&!o.begin(items+1));
    assert(!o.finish(items+1,true)&&o.finish(items,false)&&!o.has(items));
    for(size_t i=0;i<limit;i++){
        assert(o.begin(items+i)&&o.finish(items+i,true)&&o.has(items+i));
        assert(!o.begin(items+i)&&!o.finish(items+i,true));
    }
    assert(!o.begin(items+limit)&&o.count==limit);
}
