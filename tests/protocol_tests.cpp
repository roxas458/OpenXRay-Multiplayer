#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
int main() {
    Profile p{Game::call_of_pripyat,"openxray16","test",1};
    auto b=encode({Kind::hello,0,p});
    auto m=decode(b.data(),b.size());
    if(!m || m->profile.adapter!=p.adapter || m->profile.manifest!=p.manifest || m->profile.game!=p.game) return 1;
    for(std::size_t i=0;i<b.size();++i) if(decode(b.data(),i)) return 2;
    b.push_back(0); if(decode(b.data(),b.size())) return 3;
    b=encode({Kind::ready,0x1020304050607080ULL});
    m=decode(b.data(),b.size()); if(!m || m->id!=0x1020304050607080ULL) return 4;
    b[2]=0; if(decode(b.data(),b.size())) return 5;
    p.adapter=std::string(129,'x'); if(!encode({Kind::hello,0,p}).empty()) return 6;
    if(!encode({Kind::ready,0}).empty()) return 7;
    Message pose{Kind::pose,42}; pose.pose={9,{-100,200,-300},{0,0,1000},1,-17950,Motion::crouch_walk,Direction::left};
    pose.pose.appearance=0x123456789abcdef0ull;
    pose.pose.equipment={12,0,34,567}; pose.pose.health=450;
    b=encode(pose); m=decode(b.data(),b.size());
    if(!m || m->pose.position!=pose.pose.position || m->pose.sequence!=9 || m->id!=42) return 8;
    for(std::size_t i=0;i<b.size();++i) if(decode(b.data(),i)) return 9;
    if(b.size()!=87 || m->pose.body_yaw!=-17950 || m->pose.motion!=Motion::crouch_walk || m->pose.direction!=Direction::left || m->pose.appearance!=pose.pose.appearance || m->pose.equipment!=pose.pose.equipment || m->pose.health!=450) return 11;
    auto bad=b; bad[2]=3; if(decode(bad.data(),bad.size())) return 12;
    bad=b; bad[37]=255; if(decode(bad.data(),bad.size())) return 13;
    bad=b; bad[38]=255; if(decode(bad.data(),bad.size())) return 14;
    bad=b; bad[35]=255; bad[36]=255; if(decode(bad.data(),bad.size())) return 15;
    auto invalid=pose; invalid.pose.body_yaw=18001; if(!encode(invalid).empty()) return 16;
    bad=b; bad[79]=255; bad[80]=255; if(decode(bad.data(),bad.size())) return 21;
    invalid=pose; invalid.pose.health=1001; if(!encode(invalid).empty()) return 22;
    pose.pose.look={0,0,0}; if(!encode(pose).empty()) return 10;
    Message action{Kind::action,42}; action.action={1,Motion::jump};
    b=encode(action); m=decode(b.data(),b.size());
    if(b.size()!=17 || !m || m->action.sequence!=1 || m->action.motion!=Motion::jump) return 17;
    for(std::size_t i=0;i<b.size();++i) if(decode(b.data(),i)) return 18;
    b.back()=static_cast<std::uint8_t>(Motion::run); if(decode(b.data(),b.size())) return 19;
    action.action.sequence=0; if(!encode(action).empty()) return 20;
    Message request{Kind::interact,2}; request.interaction={7,42,1,ObjectAction::open};
    b=encode(request); m=decode(b.data(),b.size());
    if(b.size()!=29 || !m || m->interaction.object!=42 || m->interaction.sequence!=7) return 23;
    for(std::size_t n=0;n<b.size();++n) if(decode(b.data(),n)) return 24;
    b.back()=255; if(decode(b.data(),b.size())) return 25;
    Message state{Kind::world_snapshot,1}; state.world={42,{ObjectKind::container,true,false,2}};
    b=encode(state); m=decode(b.data(),b.size());
    if(b.size()!=26 || !m || !m->world.state.open || m->world.state.revision!=2) return 26;
    b.back()=4; if(decode(b.data(),b.size())) return 27;
    state.id=2; if(!encode(state).empty()) return 28;
    return 0;
}
