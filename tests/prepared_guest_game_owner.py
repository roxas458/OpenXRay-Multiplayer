"""Exercise the actual optional Viewer Game owner with map/Ticket/resource spies.
The real stock constructor and OV2 transport are tested independently; this
fixture checks ownership order, not a loaded retail map or active player.
"""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
owner=(root/"adapters/openxray16/prepared_guest_game_owner.inc").read_text()
fixture=r'''
#include "prepared_guest_game_binding.hpp"
#include "prepared_guest_world_order.hpp"
#define OXRMP_PREPARED_GUEST_WORLD 1
#define OXRMP_PREPARED_GUEST_BODY 1
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <cstring>
using namespace oxrmp;
namespace ga=guest_actor::binding;
namespace ng=native_guest_actor;
using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("Game owner line ")+std::to_string(__LINE__)+": " #x);}while(false)
bool game_mode=true,physics_mode=false,world_mode=false,body_mode=false;
bool native_game_requested(){return game_mode;}
bool native_physics_requested(){return physics_mode;}
bool native_world_requested(){return world_mode;}
bool native_body_requested(){return body_mode;}
std::string log_line;void Msg(const char* line){log_line=line;}
struct CLevel{};
const party_profile::World world{{11,12},{15,16}};
const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"binding"),wire_version};
const personal::Guid campaign{700,414},member{5,17};
const auto local=*personal::bind_guest(profile,campaign,member);
const bootstrap::Offer offer{{44,71,2,7},profile,{71,campaign_level_id(profile.adapter),821,45000,1},0,0,85,campaign,bootstrap::Basis::live_after_save};
const ng::View host{{17,91,{{-300,200,101},9000,1000},-500,3,offer.token,member,5},16,1};
const ng::GameClock host_clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
const ng::GameView game{ng::game_identity(host),offer.token,16,5,1,1,host_clock};
struct Ticket {
    lifetime::Owner link;
    ng::View actor=host;ng::GameView context=game;
    bool available=false,requested=false;int reads=0,withdraw_after=-1,move_after=-1;
    bool request_native_game(std::uint64_t grant){if(grant!=host.grant)return false;requested=true;return true;}
    template<class V>bool visit_native_game(std::uint64_t grant,V visitor){
        if(!requested||!available||!link.mark().alive()||grant!=host.grant)return false;
        ++reads;visitor(offer,world,std::string("zaton"),local,link.mark(),actor,context);
        if(withdraw_after==reads)available=false;
        if(move_after==reads){++actor.sequence;++context.actor_sequence;++context.sequence;++actor.body.position[0];++context.clock.game_ms;}
        return true;
    }
};
struct Assets {bool valid=true;unsigned checks{};bool current(const party_profile::World& w,const CLevel*){++checks;return valid&&w==world;}};
struct Pending {std::unique_ptr<Ticket> link=std::make_unique<Ticket>();Assets world;CLevel* native{};bool mounted=true;};
bool level_matches(CLevel& l,const Pending& p){return p.native==&l&&p.mounted;}
namespace oxrmp::guest_game {
struct Prepared{
    lifetime::Owner owner;Seed seed;
    static inline int alloc{},destroy{},retire{};
    static inline bool fail=false;
    explicit Prepared(const Seed& s):seed(s){}
    ~Prepared(){++destroy;}
    static std::unique_ptr<Prepared> allocate(const Seed& s){if(fail)return {}; ++alloc;return std::make_unique<Prepared>(s);}
    bool matches(const Seed& s)const{return owner.mark().alive()&&seed==s;}
    std::optional<lifetime::Mark> witness(const Seed& s)const{return matches(s)?std::optional<lifetime::Mark>(owner.mark()):std::nullopt;}
    void invalidate(){if(owner.mark().alive())++retire;owner.retire();}
    void clear()noexcept{invalidate();}
};
}
namespace oxrmp::guest_actor {
struct Prepared{
    lifetime::Owner owner;lifetime::Mark game;bool prepared=false;std::optional<ng::View> body;static inline int prepares{},body_reads{};
    std::optional<lifetime::Mark> witness(){return owner.mark().alive()?std::optional<lifetime::Mark>(owner.mark()):std::nullopt;}
    bool matches(const lifetime::Mark& mark){return owner.mark().same(mark);}
    bool prepare_physics(const guest_game::Prepared& g,const guest_game::Seed& s){if(prepared||!g.matches(s)||s.clock.paused)return false;game=*g.witness(s);prepared=true;++prepares;return true;}
    bool physics_prepared()const{return prepared&&game.alive();}
    std::optional<bool> body_snapshot(const ng::View& current){++body_reads;return body&&owner.mark().alive()&&
        ng::same_identity(*body,current)&&body->body==current.body&&body->pitch==current.pitch?std::optional<bool>(true):std::nullopt;}
    void clear()noexcept{if(body)std::abort();owner.retire();prepared=false;}
};
}
namespace oxrmp::guest_world {
struct Lease {
    lifetime::Mark actor,game;
    bool active=false;
    static inline int opens{},closes{},body_opens{},body_closes{};
    static inline bool allow=true;
    Lease(CLevel&,const ga::Scope&,const lifetime::Mark& a,const lifetime::Mark& g):actor(a),game(g){}
    bool open(){++opens;return allow&&(active=true);}
    bool current(){return active&&actor.alive()&&game.alive();}
    template<class V>bool prove_body(guest_actor::Prepared& actual,const guest_game::Seed&,const ga::Scope& exact,V verify){
        if(!active||!actor.alive()||!game.alive())return false;
        return guest_world::prove_body([&]{++body_opens;actual.body=exact.host;return true;},verify,
            [&]{++body_closes;const bool held=actual.body.has_value();actual.body.reset();return held;});
    }
    bool close()noexcept{++closes;const bool ok=active&&!actor.alive()&&!game.alive();active=false;return ok;}
};
}
'''+owner+r'''
int main()try{
    using G=guest_game::Prepared;using A=guest_actor::Prepared;
    CLevel level;auto now=Clock::now();lifetime::Owner scene;
    auto create=[&]{Pending p;p.native=&level;return p;};
    auto scope=[&](Pending& p){return ga::Scope{offer,world,"zaton",local,p.link->link.mark(),scene.mark(),&level,16,p.link->actor};};
    {
        auto p=create();A actor;PreparedGameBinding g;
        CHECK(g.frame(level,p,scope(p),actor,now)&&G::alloc==0&&p.link->requested);
        CHECK(!g.frame(level,p,scope(p),actor,now+std::chrono::seconds(6))&&G::alloc==0);
        p.link->available=true;CHECK(!g.frame(level,p,scope(p),actor,now+std::chrono::seconds(7)));
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;
        p.world.valid=false;CHECK(!g.frame(level,p,scope(p),actor,now)&&G::alloc==0);
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->withdraw_after=1;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&G::alloc==1&&G::destroy==1);
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;
        CHECK(g.frame(level,p,scope(p),actor,now)&&G::alloc==2&&std::strstr(g.text(),"NOT PLAYER"));
        CHECK(g.frame(level,p,scope(p),actor,now)&&G::alloc==2);
        ++p.link->actor.sequence;++p.link->context.sequence;++p.link->context.actor_sequence;
        p.link->context.clock.game_ms+=100;p.link->context.clock.environment_ms+=100;++p.link->context.clock.phase_elapsed_ms;
        CHECK(g.frame(level,p,scope(p),actor,now)&&G::alloc==2);
        p.link->available=false;CHECK(!g.frame(level,p,scope(p),actor,now)&&G::retire==1&&G::destroy==1);
        g.clear();g.clear();CHECK(G::destroy==2);
    }
    physics_mode=true;
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->context.clock.paused=true;
        CHECK(g.frame(level,p,scope(p),actor,now)&&A::prepares==0&&G::alloc==2);
        CHECK(!g.frame(level,p,scope(p),actor,now+std::chrono::seconds(6))&&A::prepares==0);
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;
        CHECK(g.frame(level,p,scope(p),actor,now)&&A::prepares==1&&actor.physics_prepared()&&G::alloc==3);
        CHECK(g.frame(level,p,scope(p),actor,now)&&A::prepares==1);
        p.link->context.clock.paused=true;++p.link->context.sequence;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&!actor.physics_prepared()&&G::destroy==2);
        actor.owner.retire();g.clear();CHECK(G::destroy==3);
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->withdraw_after=2;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&A::prepares==2&&!actor.physics_prepared()&&G::destroy==3);
        actor.owner.retire();g.clear();CHECK(G::destroy==4);
    }
    world_mode=true;
    using W=guest_world::Lease;
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::opens==1&&W::closes==1&&!actor.witness()&&!actor.physics_prepared());
        g.clear();
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->withdraw_after=3;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::opens==2&&W::closes==2&&!actor.witness()&&!actor.physics_prepared());
        g.clear();
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;W::allow=false;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::opens==3&&W::closes==2&&!actor.physics_prepared());
        W::allow=true;actor.clear();g.clear();
    }
    body_mode=true;
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::body_opens==1&&W::body_closes==1&&A::body_reads==1&&!actor.body&&!actor.witness());
        CHECK(log_line.find("native actor body proof, body removed")!=std::string::npos);g.clear();
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->withdraw_after=4;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::body_opens==2&&W::body_closes==2&&A::body_reads==1&&!actor.body&&!actor.witness());
        CHECK(log_line.find("body proof refused")!=std::string::npos);g.clear();
    }
    {
        auto p=create();A actor;PreparedGameBinding g;p.link->available=true;p.link->move_after=4;
        CHECK(!g.frame(level,p,scope(p),actor,now)&&W::body_opens==3&&W::body_closes==3&&A::body_reads==2&&!actor.body&&!actor.witness());
        CHECK(log_line.find("body proof refused")!=std::string::npos);g.clear();
    }
    std::cout<<"actual Viewer Game owner exact capture, recheck, pause/withdraw, one-shot world proof and no duplicate resource allocation (fixture spies)\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
'''
with tempfile.TemporaryDirectory() as td:
    source=Path(td)/"test.cpp";source.write_text(fixture);exe=source.with_suffix("")
    subprocess.run(["c++","-std=c++17","-Wall","-Wextra","-Wpedantic","-Werror","-fsanitize=undefined","-fno-sanitize-recover=all",
        "-I"+str(root/"adapters/openxray16"),"-I"+str(root/"core/include"),str(source),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
