#include "managed_clock_change_native.hpp"
#include <iostream>
namespace clock_change=oxrmp::managed_clock_change;
using oxrmp::lifetime::Owner;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed clock change line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    clock_change::Fence fence;int scene{},server{},other_scene{},other_server{};Owner role;
    CHECK(!fence.stock_changed(&scene,&server,3600,3600000,100,3600100)&&!fence.blocked());
    CHECK(!fence.watch(nullptr,&server,role.mark())&&fence.watch(&scene,&server,role.mark()));
    CHECK(fence.watch(&scene,&server,role.mark())&&!fence.watch(&other_scene,&server,role.mark()));
    CHECK(!fence.stock_changed(&other_scene,&server,3600,3600000,100,3600100));
    CHECK(!fence.stock_changed(&scene,&other_server,3600,3600000,100,3600100));
    CHECK(!fence.stock_changed(&scene,&server,0,0,100,101)); // no explicit jump
    CHECK(!fence.stock_changed(&scene,&server,1,1000,100,1100)); // bounded actual forward interval
    CHECK(!fence.stock_changed(&scene,&server,5,5000,100,5100));
    CHECK(fence.stock_changed(&scene,&server,60,60000,100,60100)&&fence.blocked());
    role.retire();Owner newer;
    CHECK(fence.blocked()&&!fence.watch(&scene,&server,newer.mark()));
    CHECK(!fence.stock_changed(&scene,&server,60,60000,100,60100));
    fence.reset();CHECK(!fence.blocked()&&!fence.stock_changed(&scene,&server,60,60000,100,60100));
    CHECK(fence.watch(&scene,&server,newer.mark()));newer.retire();
    CHECK(!fence.stock_changed(&scene,&server,60,60000,100,60100)); // actual role retired normally
    Owner wrapped;CHECK(fence.watch(&scene,&server,wrapped.mark()));
    CHECK(fence.stock_changed(&scene,&server,536870912,0,100,100)&&fence.blocked()); // stock u32 wrapped ms, actual environment request
    fence.reset();Owner rewound;CHECK(fence.watch(&scene,&server,rewound.mark()));
    CHECK(fence.stock_changed(&scene,&server,1,1000,5000,4000)&&fence.blocked());
    fence.reset();Owner uncertain;CHECK(fence.watch(&scene,&server,uncertain.mark()));
    CHECK(fence.stock_changed(&scene,&server,1,1000,5000,5000)&&fence.blocked());
    CHECK(clock_change::current_step(7,10000,7,10000));
    CHECK(clock_change::current_step(7,10000,7,15000));
    CHECK(!clock_change::current_step(7,10000,7,15001));
    CHECK(!clock_change::current_step(7,10000,7,9999));
    CHECK(!clock_change::current_step(7,10000,8,10001));
}
