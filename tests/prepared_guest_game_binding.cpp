#include "prepared_guest_game_binding.hpp"
#include <stdexcept>
#include <iostream>
using namespace oxrmp;
namespace ga=guest_actor::binding;
namespace gg=guest_game::binding;
namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("Game owner binding line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    lifetime::Owner socket,scene,actor,game_resource,other;
    int level{};
    const party_profile::World world{{11,12},{15,16}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"binding"),wire_version};
    const personal::Guid campaign{700,414},member{5,17};
    const auto local=*personal::bind_guest(profile,campaign,member);
    const bootstrap::Offer offer{{44,71,2,7},profile,{71,campaign_level_id(profile.adapter),821,45000,1},0,0,85,campaign,bootstrap::Basis::live_after_save};
    const ng::View host{{17,91,{{-300,200,101},9000,1000},-500,3,offer.token,member,5},16,1};
    const ga::Scope scope{offer,world,"zaton",local,socket.mark(),scene.mark(),&level,16,host};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(host),offer.token,16,5,1,1,clock};
    auto sample=gg::capture(scope,game);CHECK(sample&&sample->actor==17&&sample->client==91&&sample->clock.phase_elapsed_ms==91725&&sample->clock.difficulty==3);
    CHECK(sample->clock.game_ms==clock.game_ms&&sample->clock.environment_ms==clock.environment_ms);
    // Host elapsed time is retained verbatim; no receiver StartTime exists.
    auto bad=game;bad.id++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.native_client++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.birth++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.offer.serial++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.grant++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.world+=2;CHECK(!gg::capture(scope,bad));
    bad=game;bad.member[0]++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.actor_sequence++;CHECK(!gg::capture(scope,bad));
    bad=game;bad.sequence=0;CHECK(!gg::capture(scope,bad));
    bad=game;bad.clock.phase_elapsed_ms=UINT32_MAX;CHECK(!gg::capture(scope,bad));
    bad=game;bad.clock.difficulty=4;CHECK(!gg::capture(scope,bad));
    bad=game;bad.clock.paused=true;auto paused=gg::capture(scope,bad);CHECK(paused&&paused->clock.paused);
    gg::Fence live;CHECK(live.begin(scope,game,actor.mark(),game_resource.mark()));
    auto next_scope=scope;next_scope.host.sequence++;next_scope.host.body.position[0]++;
    auto next_game=game;next_game.sequence++;next_game.actor_sequence++;next_game.clock.game_ms+=100;next_game.clock.environment_ms+=100;next_game.clock.phase_elapsed_ms+=50;
    CHECK(live.refresh(next_scope,next_game,actor.mark(),game_resource.mark())&&live.refresh(next_scope,next_game,actor.mark(),game_resource.mark()));
    CHECK(live.captured()&&*live.captured()==*sample); // immutable native Game resource capture, no replacement per tick
    auto changed=next_game;changed.clock.game_ms++;CHECK(!live.refresh(next_scope,changed,actor.mark(),game_resource.mark())&&live.retired()&&!live.begin(scope,game,actor.mark(),game_resource.mark()));
    gg::Fence difficulty;CHECK(difficulty.begin(scope,game,actor.mark(),game_resource.mark()));next_game.clock.difficulty=2;CHECK(!difficulty.refresh(next_scope,next_game,actor.mark(),game_resource.mark())&&difficulty.retired());
    gg::Fence replacement;CHECK(replacement.begin(scope,game,actor.mark(),game_resource.mark()));CHECK(!replacement.refresh(scope,game,other.mark(),game_resource.mark())&&replacement.retired());
    gg::Fence wrong_game;CHECK(wrong_game.begin(scope,game,actor.mark(),game_resource.mark()));CHECK(!wrong_game.refresh(scope,game,actor.mark(),other.mark()));
    gg::Fence stale;CHECK(stale.begin(scope,game,actor.mark(),game_resource.mark()));socket.retire();CHECK(!stale.captured());CHECK(!stale.refresh(scope,game,actor.mark(),game_resource.mark())&&stale.retired());
    std::cout<<"exact OV2 to dormant local Game capture, relative phase clock and immutable owner/fresh receipt fence\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
