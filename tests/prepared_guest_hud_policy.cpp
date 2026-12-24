#include "prepared_guest_hud_policy.hpp"
#include <iostream>
using namespace oxrmp::guest_hud;
#define CHECK(x) do{if(!(x)){std::cerr<<"prepared HUD policy "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    // Ordinary stock UI lifecycle is never inferred from transport/menu or a
    // null pointer; its owner decides lifecycle exactly as before.
    for(bool online:{false,true})for(bool ui:{false,true})
        CHECK(decide(false,online,ui)==Decision::stock);
    // Prepared guest role has NO installed Game/HUD/PDA and cannot join the
    // native frame scheduler. An old UI or online flag is not reusable.
    CHECK(decide(true,false,false)==Decision::keep_offline);
    CHECK(decide(true,false,true)==Decision::refused);
    CHECK(decide(true,true,false)==Decision::refused);
    CHECK(decide(true,true,true)==Decision::refused);
    std::cout<<"PREPARED_GUEST_HUD_POLICY_OK only explicit prepared offline-null role suppresses stock lifecycle\n";
    return 0;
}
