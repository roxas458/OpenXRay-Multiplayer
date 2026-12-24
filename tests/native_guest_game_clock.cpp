#include "oxrmp/native_guest_game.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace oxrmp;
namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("clock line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    const bootstrap::Token token{44,71,2,7};const personal::Guid member{91,30};
    const ng::Observation row{17,91,{{-300,200,101},9000,1000},-500,3,token,member,5};
    const ng::View own{row,16,4};
    ng::GameClock clock{86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false};
    CHECK(ng::valid(clock)&&clock.game_ms>UINT32_MAX);
    ng::GameFrame subscribe{ng::GameOp::subscribe,token,16,5,4,0,ng::game_identity(row),{}};
    auto bytes=ng::game_wire::encode(subscribe);CHECK(bytes.size()==ng::game_wire::header);
    auto decoded=ng::game_wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->op==ng::GameOp::subscribe&&ng::matches_game(own,*decoded));
    ng::GameFrame frame{ng::GameOp::context,token,16,5,4,1,ng::game_identity(row),clock};
    bytes=ng::game_wire::encode(frame);CHECK(bytes.size()==ng::game_wire::header+ng::game_wire::clock_size);
    decoded=ng::game_wire::decode(bytes.data(),bytes.size());CHECK(decoded&&decoded->clock&&*decoded->clock==clock&&ng::matches_game(own,*decoded));
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!ng::game_wire::decode(bytes.data(),n));
    auto noncanonical=bytes;noncanonical.back()=2;CHECK(!ng::game_wire::decode(noncanonical.data(),noncanonical.size()));
    auto paused=clock;paused.paused=true;CHECK(ng::valid(paused)&&ng::follows(clock,paused));
    auto bad=frame;bad.clock->game_factor=std::numeric_limits<float>::quiet_NaN();CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->environment_factor=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->game_ms=bad.clock->campaign_start_ms-1;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->environment_ms=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->phase=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->round=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->game_type=2;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->difficulty=4;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.clock->phase_elapsed_ms=UINT32_MAX;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.actor_sequence=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=frame;bad.identity.birth=0;CHECK(ng::game_wire::encode(bad).empty());
    bad=subscribe;bad.clock=clock;CHECK(ng::game_wire::encode(bad).empty());
    CHECK(ng::phase_elapsed(17u,UINT32_MAX-10u)==28u&&!ng::phase_elapsed(100u,200u));
    ng::GameMirror mirror;
    CHECK(!mirror.apply(own,subscribe));
    bad=frame;bad.identity.native_client++;CHECK(!mirror.apply(own,bad));
    bad=frame;bad.actor_sequence=5;CHECK(!mirror.apply(own,bad));
    CHECK(mirror.apply(own,frame)&&!mirror.apply(own,frame));
    auto next=frame;next.sequence=2;next.clock->game_ms+=1200;next.clock->environment_ms+=1000;next.clock->phase_elapsed_ms+=500;next.clock->difficulty=3;
    CHECK(mirror.apply(own,next)&&mirror.view()&&mirror.view()->clock==next.clock);
    bad=next;bad.sequence=3;bad.clock->game_ms--;CHECK(!mirror.apply(own,bad));
    bad=next;bad.sequence=3;bad.clock->campaign_start_ms++;CHECK(!mirror.apply(own,bad));
    bad=next;bad.sequence=3;bad.clock->environment_ms--;CHECK(!mirror.apply(own,bad));
    bad=next;bad.sequence=3;bad.clock->phase_elapsed_ms--;CHECK(!mirror.apply(own,bad));
    ng::GameFrame withdrawal{ng::GameOp::withdraw,token,16,5,4,3,ng::game_identity(row),{}};
    CHECK(mirror.apply(own,withdrawal)&&!mirror.view());next.sequence=4;CHECK(!mirror.apply(own,next));
    ng::GameMirror expired;CHECK(expired.apply(own,frame));expired.expire();CHECK(!expired.view()&&!expired.apply(own,next));
    std::cout<<"NATIVE_GAME_CLOCK_CODEC_OK full non-modulo clocks, finite exact factors, scope and non-regression\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
