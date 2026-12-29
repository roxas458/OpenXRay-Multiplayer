"""Exercise the actual PersistentFrontend orchestration against receipt/native owner spies.

The real stock actor, inventory, NETID row, pose sweep, camera and inverse are
tested separately by the native world fixture. This test is sequencing/owner
logic, not a loaded retail map, renderer or gameplay admission.
"""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1]
source=(root/"adapters/openxray16/persistent_guest_owner.inc").read_text()
fixture=r'''
#include "prepared_guest_game_binding.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/native_solved_body.hpp"
#include "oxrmp/remote_native_motion.hpp"
#define OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT 1
#include "prepared_guest_view_contract.hpp"
#include "prepared_guest_pose.hpp"
#include "observer_action_panel.hpp"
#include "managed_view_input.hpp"
#include <iostream>
#include <vector>
#include <memory>
#include <stdexcept>
using namespace oxrmp;
namespace ng=native_guest_actor;
namespace ga=guest_actor::binding;
using Clock=std::chrono::steady_clock;
using static_surface::PairingPhase;using static_surface::ManagedViewInput;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("persistent owner line ")+std::to_string(__LINE__)+": " #b);}while(false)
struct ISpatial{};
struct CLevel {
    bool frontend=true,body=false,row=false,game=false,world=false,view=false,rows=false;
    bool OXRMP_PreparedGuestFrontend()const{return frontend;}
};
CLevel* native_level{};
bool requested=true,managed_mode=false,fail_row=false,fail_game=false,allow_publish=true;
std::vector<std::string> steps;
bool native_persistent_requested(){return requested;}
bool native_managed_requested(){return managed_mode;}
bool cold(const CLevel& l){return !l.game&&!l.body&&!l.world&&!l.row;}
void Msg(const char*){}
const party_profile::World world{{11,12},{15,16}};
const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"binding"),wire_version};
const personal::Guid campaign{700,414},member{5,17};
const auto local=*personal::bind_guest(profile,campaign,member);
const bootstrap::Offer offer{{44,71,2,7},profile,{71,campaign_level_id(profile.adapter),821,45000,1},0,0,85,campaign,bootstrap::Basis::live_after_save};
const ng::View base_host{{17,91,{{100,0,-200},9000,750},3000,3,offer.token,member,5},16,1};
const ng::GameClock fixed_clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
const ng::GameView base_game{ng::game_identity(base_host),offer.token,16,5,1,1,fixed_clock};
struct Ticket{
    native_solved_body::Stance pose=native_solved_body::Stance::standing;
    lifetime::Owner socket;
    ng::View host=base_host;ng::GameView view=base_game;
    bool available=false,requested=false;int reads{},withdraw_after=-1;
    bool role_requested=false,role_available=false,role_ack=false,solved_available=false,solved_withdrawn=false;unsigned wishes{};std::uint64_t role_step=1;std::uint32_t role_sequence=1;bool ahead=false,ack_pressure=false;
    bool request_native_role(std::uint64_t grant,const native_guest_role::LocalSource& owner){role_requested=owner.alive()&&owner.socket.same(socket.mark())&&grant==host.grant&&available;return role_requested;}
    std::optional<native_guest_role::Frame> native_role_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!role_requested||!role_available||!owner.alive()||grant!=host.grant)return {};
        auto s=native_guest_role::scope(host,view);if(!s)return {};if(ahead)++s->actor_sequence;
        return native_guest_role::Frame{native_guest_role::Op::grant,*s,role_sequence,{77,role_step}};
    }
    std::optional<native_solved_body::Frame> solved_body_view(std::uint64_t grant,const native_guest_role::LocalSource& owner,const personal::Binding&,const ng::View& actor,const ng::GameView& game)const{
        if(!role_requested||!solved_available||solved_withdrawn||!owner.alive()||grant!=actor.grant)return {};
        const auto scope=native_guest_role::scope(actor,game);if(!scope)return {};
        return native_solved_body::Frame{native_solved_body::Op::snapshot,*scope,actor.sequence,{77,role_step},
            native_solved_body::Sample{actor.body,actor.pitch,{.7f,pose==native_solved_body::Stance::low?.85f:pose==native_solved_body::Stance::crouch?1.1f:1.6f,.7f},.35f,{0,0,0},role_step,.02f,double(role_step)*.02,
                pose,false,false,true,false,true}};
    }
    bool solved_body_withdrawn(const native_guest_role::LocalSource&)const{return solved_withdrawn;}
    bool send_managed_motion(std::uint64_t grant,const native_guest_role::LocalSource& owner,const native_guest_role::Frame& installed,
        const native_solved_body::Frame& solved,const native_guest_motion::Wish& wish){
        if(!role_ack||!owner.alive()||grant!=host.grant||!solved_available||installed.solved.role!=solved.solved.role||
            installed.solved.step>solved.solved.step||solved.scope.actor_sequence!=host.sequence||!native_guest_motion::valid(wish))return false;
        ++wishes;return true;
    }
    enum class NativeAckProgress{accepted,pending,lost};
    NativeAckProgress acknowledge_native_role(std::uint64_t grant,const native_guest_role::LocalSource& owner,const native_guest_role::Frame& installed){
        const auto actual=native_role_view(grant,owner);
        if(!actual||actual->sequence!=installed.sequence||!(actual->solved==installed.solved)||!native_guest_motion::exact_scope(actual->scope,installed.scope))return NativeAckProgress::lost;
        if(ack_pressure)return NativeAckProgress::pending;
        role_ack=true;return NativeAckProgress::accepted;
    }
    void release_native_role(){role_requested=false;role_ack=false;}

    bool native_actor_capable()const{return true;}
    bool request_native_game(std::uint64_t grant){requested=grant==host.grant&&available;return requested;}
    template<class V>bool visit_native_game(std::uint64_t grant,V visitor){
        if(!available||!requested||grant!=host.grant||!socket.mark().alive())return false;
        ++reads;visitor(offer,world,std::string("zaton"),local,socket.mark(),host,view);
        if(withdraw_after==reads)available=false;
        return true;
    }
};
struct Assets{bool valid=true;bool current(const party_profile::World& w,const CLevel*)const{return valid&&w==world;}};
struct Pending{std::unique_ptr<Ticket> link=std::make_unique<Ticket>();Assets world;};
bool map_matches(CLevel& l,const Pending& p){return &l==native_level&&p.world.valid;}
namespace oxrmp::guest_game{struct Prepared;}
namespace oxrmp::guest_actor {
struct Prepared{
    lifetime::Owner owner; lifetime::Mark game_mark;bool physics=false,held=false,registered_row=false,view_resource=false;
    ng::View pose;
    static inline int alloc{};
    static std::unique_ptr<Prepared> allocate(){if(!native_level||!cold(*native_level))return {};steps.push_back("actor create");++alloc;return std::make_unique<Prepared>();}
    std::optional<lifetime::Mark> witness(){return owner.mark().alive()?std::optional<lifetime::Mark>(owner.mark()):std::nullopt;}
    bool matches(const lifetime::Mark& mark){return owner.mark().same(mark)&&mark.alive()&&!held;}
    bool prepare_physics(const guest_game::Prepared&,const guest_game::Seed&);
    bool physics_prepared()const{return physics&&game_mark.alive()&&!held;}
    bool register_body(const ng::View& host){if(fail_row||!held||native_level->row||!pose::advance(pose,host))return false;
        registered_row=true;native_level->row=true;steps.push_back("row insert");return true;}
    bool registered()const{return owner.mark().alive()&&game_mark.alive()&&registered_row&&native_level->row&&held&&native_level->body;}
    bool refresh_registered_pose(const ng::View& n){if(!registered()||!pose::advance(pose,n))return false;pose=n;steps.push_back("host pose");return true;}
    bool refresh_solved_pose(const ng::View& n,const native_solved_body::Frame& body){
        if(!registered()||!native_solved_body::valid(body)||!(n.body==body.sample->body))return false;
        pose=n;steps.push_back("solved pose");return true;
    }
    bool open_view(bool real){if(!real||!registered()||!native_level->game||view_resource)return false;
        view_resource=true;native_level->view=true;steps.push_back("view create");return true;}
    std::optional<view_contract::CameraFrame> camera_frame(const ng::View& host){
        if(!registered()||!view_resource||!(host.body==pose.body))return {};
        return view_contract::CameraFrame{{host.body.position[0]*.01f,1.3f,host.body.position[2]*.01f},{1,0,0},{0,1,0}};
    }
    void invalidate(){owner.retire();}
    void clear()noexcept{
        if(native_level->rows)std::abort();
        if(view_resource){steps.push_back("view remove");view_resource=false;native_level->view=false;}
        if(registered_row){steps.push_back("row erase");registered_row=false;native_level->row=false;}
        if(held){steps.push_back("body destroy");held=false;native_level->body=false;}
        steps.push_back("actor destroy");owner.retire();
    }
};
}
namespace oxrmp::guest_game {
struct Prepared{
    lifetime::Owner owner;Seed seed;bool attached{};ClockSample clock;
    explicit Prepared(const Seed& s):seed(s),clock(s.clock){}
    static inline int alloc{};
    static std::unique_ptr<Prepared> allocate(const Seed& s){if(!native_level||!cold(*native_level))return {};steps.push_back("Game create");++alloc;return std::make_unique<Prepared>(s);}
    bool matches(const Seed& s)const{return owner.mark().alive()&&!attached&&seed==s;}
    std::optional<lifetime::Mark> witness(const Seed& s)const{return matches(s)?std::optional<lifetime::Mark>(owner.mark()):std::nullopt;}
    bool attach_frontend(CLevel& l,guest_actor::Prepared& a,const Seed& s,const ClockSample& c){
        if(fail_game||!matches(s)||!a.registered()||l.game||c.paused)return false;
        attached=true;l.game=true;clock=c;steps.push_back("Game attach");return true;
    }
    bool attached_current(const Seed& s)const{return attached&&native_level->game&&owner.mark().alive()&&seed==s;}
    bool refresh_frontend(const Seed& s,const ClockSample& c){if(!attached_current(s)||!ng::follows(clock,c)||c.paused)return false;clock=c;steps.push_back("host clock");return true;}
    void invalidate(){owner.retire();}
    void clear()noexcept{if(native_level->row||native_level->body||native_level->view)std::abort();
        if(attached){steps.push_back("Game detach");native_level->game=false;attached=false;}steps.push_back("Game destroy");owner.retire();}
};
}
bool guest_actor::Prepared::prepare_physics(const guest_game::Prepared& g,const guest_game::Seed& s){if(!g.matches(s)||physics)return false;game_mark=*g.witness(s);physics=true;steps.push_back("physics prepare");return true;}
namespace oxrmp::guest_world{
struct Lease{
    CLevel& level;lifetime::Mark actor,game;bool opened{};
    Lease(CLevel& l,const ga::Scope&,const lifetime::Mark& a,const lifetime::Mark& g):level(l),actor(a),game(g){}
    ~Lease(){if(opened)std::abort();}
    bool open(){if(!cold(level))return false;opened=true;level.world=true;steps.push_back("world create");return true;}
    bool held()const{return opened&&level.world&&actor.alive()&&game.alive();}
    bool hold_body(guest_actor::Prepared& a,const guest_game::Seed&,const ga::Scope& exact){if(!held()||a.held)return false;a.pose=exact.host;a.held=true;level.body=true;steps.push_back("body create");return true;}
    bool publish_scene_rows(const std::vector<const ISpatial*>&){if(!held()||!level.row||!level.game)return false;level.rows=true;steps.push_back("rows publish");return allow_publish;}
    bool retire_scene_rows(){if(!opened||!level.body||!level.row)return false;level.rows=false;steps.push_back("rows retire");return true;}
    bool close(){if(!opened||level.body||level.row||level.game||level.rows||level.view)return false;opened=false;level.world=false;steps.push_back("world destroy");return true;}
};
}
'''+source+r'''
int main()try{
    CLevel level;native_level=&level;const auto now=Clock::now();
    auto verify_closed=[&](){CHECK(!level.world&&!level.body&&!level.row&&!level.game&&!level.view&&!level.rows&&persistent_frontend_owner==nullptr);};
    {
        Pending p;PersistentFrontend owner(level);
        CHECK(owner.frame(p,16,PairingPhase::unpaired,now)&&!owner.active()&&guest_actor::Prepared::alloc==0);
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&!owner.active());
        CHECK(!owner.frame(p,16,PairingPhase::paired,now+std::chrono::seconds(6)));owner.clear();verify_closed();
    }
    {
        Pending p;p.link->available=true;PersistentFrontend owner(level);
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.context(&level)&&level.world&&level.row&&level.game&&level.view);
        CHECK(owner.camera().has_value()&&guest_actor::Prepared::alloc==1&&guest_game::Prepared::alloc==1);
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.context(&level));
        ++p.link->host.sequence;++p.link->view.sequence;++p.link->view.actor_sequence;p.link->host.body.position[0]+=10;++p.link->view.clock.game_ms;
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.camera()&&std::abs(owner.camera()->position[0]-1.1f)<.00001f&&guest_actor::Prepared::alloc==1);
        CHECK(owner.begin_scene_rows()&&owner.publish_scene_rows({})&&level.rows);
        p.link->available=false;CHECK(!owner.frame(p,16,PairingPhase::paired,now)&&!owner.context(&level)&&level.row&&level.body);
        owner.clear();verify_closed();
        const std::vector<std::string> inverse{"rows retire","view remove","row erase","body destroy","actor destroy","Game detach","Game destroy","world destroy"};
        CHECK(steps.size()>=inverse.size()&&std::equal(inverse.rbegin(),inverse.rend(),steps.rbegin()));
    }
    for(auto which:{0,1,2}){
        Pending p;p.link->available=true;PersistentFrontend owner(level);
        fail_row=which==0;fail_game=which==1;allow_publish=which!=2;
        if(which<2)CHECK(!owner.frame(p,16,PairingPhase::paired,now));
        else CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.begin_scene_rows()&&!owner.publish_scene_rows({}));
        owner.clear();verify_closed();fail_row=fail_game=false;allow_publish=true;
    }
    {
        Pending p;p.link->available=true;p.link->withdraw_after=3;PersistentFrontend owner(level);
        CHECK(!owner.frame(p,16,PairingPhase::paired,now));owner.clear();verify_closed();
    }
    {
        managed_mode=true;Pending p;p.link->available=true;PersistentFrontend owner(level);
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.context(&level));
        CHECK(owner.managed_frame(p,16)&&p.link->role_requested&&!owner.managed()&&!p.link->role_ack&&!owner.motion_receipt()&&!owner.send_motion(p,16,{}));
        p.link->role_available=true;p.link->ahead=true; // newly decoded data not installed in local native body yet
        CHECK(owner.managed_frame(p,16)&&!owner.managed()&&!p.link->role_ack);
        p.link->ahead=false;CHECK(owner.managed_frame(p,16)&&!owner.managed()&&!p.link->role_ack); // no native solved receipt
        p.link->solved_available=true;CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.solved());
        p.link->ack_pressure=true;
        CHECK(owner.managed_frame(p,16)&&owner.context(&level)&&owner.camera()&&!owner.managed()&&!p.link->role_ack&&!owner.motion_receipt()&&!owner.dialogue_source()&&!owner.send_motion(p,16,{}));
        p.link->ack_pressure=false;
        CHECK(owner.managed_frame(p,16)&&owner.managed()&&p.link->role_ack);
        CHECK(owner.motion_receipt()&&owner.send_motion(p,16,{{100,0,9000,3000},native_guest_motion::Pace::run,false,false,true})&&p.link->wishes==1);
        CHECK(!owner.send_motion(p,17,{})&&p.link->wishes==1);
        auto still=owner.stationary_managed_wish(now);
        CHECK(still&&!still->crouch&&still->pace==native_guest_motion::Pace::walk);
        // A newer real installed role under transient reliable queue pressure
        // retains the exact scene, but cannot reuse the previous ACK for input.
        p.link->pose=native_solved_body::Stance::crouch;
        ++p.link->role_sequence;++p.link->role_step;++p.link->host.sequence;++p.link->view.sequence;++p.link->view.actor_sequence;
        CHECK(owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(20)));
        p.link->ack_pressure=true;
        CHECK(owner.managed_frame(p,16)&&owner.context(&level)&&!owner.managed()&&!owner.motion_receipt()&&!owner.dialogue_source()&&!owner.send_motion(p,16,{})&&p.link->wishes==1);
        p.link->ack_pressure=false;CHECK(owner.managed_frame(p,16)&&owner.managed()&&owner.motion_receipt()->role.sequence==p.link->role_sequence);
        still=owner.stationary_managed_wish(now+std::chrono::milliseconds(20));CHECK(still&&still->crouch&&still->pace==native_guest_motion::Pace::run&&
            !still->axes.side&&!still->axes.forward&&!still->jump&&!still->aim&&still->axes.yaw==9000&&still->axes.pitch==3000);
        CHECK(!owner.stationary_managed_wish(now+std::chrono::milliseconds(770))); // expired even if still installed
        p.link->pose=native_solved_body::Stance::low;
        ++p.link->role_sequence;++p.link->role_step;++p.link->host.sequence;++p.link->view.sequence;++p.link->view.actor_sequence;
        CHECK(owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(40))&&owner.managed_frame(p,16));
        still=owner.stationary_managed_wish(now+std::chrono::milliseconds(40));CHECK(still&&still->crouch&&still->pace==native_guest_motion::Pace::walk);
        const auto neutral=owner.neutral_observer_wish();CHECK(!neutral.forward&&!neutral.side&&neutral.yaw==9000&&neutral.pitch==3000);
        // New OV1 alone cannot move the retained actor after solved handoff.
        p.link->solved_available=false;++p.link->host.sequence;++p.link->view.sequence;++p.link->view.actor_sequence;
        p.link->host.body.position[1]+=35;
        CHECK(owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(100))&&owner.camera()&&owner.solved()&&!owner.managed());
        CHECK(owner.camera()->position[1]==1.3f&&owner.managed_frame(p,16)&&!owner.managed()&&!owner.motion_receipt()&&!owner.send_motion(p,16,{})&&p.link->wishes==1);
        p.link->solved_withdrawn=true;CHECK(!owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(101))&&!owner.context(&level));
        p.link->role_available=false;CHECK(!owner.managed_frame(p,16)&&!owner.managed()&&!owner.context(&level));
        owner.release_managed(p);CHECK(!p.link->role_ack&&!p.link->role_requested);owner.clear();verify_closed();managed_mode=false;
    }
    {
        managed_mode=true;Pending p;p.link->available=true;PersistentFrontend owner(level);
        CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.managed_frame(p,16));
        p.link->solved_available=true;CHECK(owner.frame(p,16,PairingPhase::paired,now)&&owner.solved());
        CHECK(owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(700))); // duplicate cannot renew
        p.link->solved_available=false;
        CHECK(!owner.frame(p,16,PairingPhase::paired,now+std::chrono::milliseconds(751))&&!owner.context(&level));
        owner.clear();verify_closed();managed_mode=false;
    }
    {
        // The remote owner spends the actual static scene and exact socket
        // marks, reuses the same Prepared resource factory, and cannot arm
        // native movement on a descriptor or on a merely decoded role.
        Pending p;p.link->available=true;lifetime::Owner install;
        const auto actors=guest_actor::Prepared::alloc,games=guest_game::Prepared::alloc;
        PersistentFrontend owner(level,install.mark());
        std::optional<native_solved_body::Frame> body;
        auto read=[&]()->std::optional<PersistentFrontend::Receipt>{
            return PersistentFrontend::Receipt{ga::Scope{offer,world,"zaton",local,p.link->socket.mark(),install.mark(),&level,16,p.link->host},p.link->view,body};
        };
        CHECK(owner.remote_frame(read,now)&&owner.context(&level)&&!owner.motion_receipt());
        CHECK(owner.remote_source()&&owner.remote_source()->scene.same(install.mark())&&owner.remote_source()->socket.same(p.link->socket.mark()));
        CHECK(guest_actor::Prepared::alloc==actors+1&&guest_game::Prepared::alloc==games+1);
        const auto retained_setup=read();CHECK(retained_setup&&owner.remote_matches_context(*retained_setup));
        // After the held setup the fresh signed host context must actually
        // refresh the retained native body and Game before requesting role.
        ++p.link->host.sequence;++p.link->view.sequence;++p.link->view.actor_sequence;++p.link->view.clock.game_ms;
        CHECK(owner.remote_frame(read,now)&&owner.remote_matches_context(*read())&&!owner.remote_matches_context(*retained_setup));
        CHECK(!owner.motion_receipt()&&guest_actor::Prepared::alloc==actors+1&&guest_game::Prepared::alloc==games+1);
        p.link->role_sequence=p.link->host.sequence;
        const auto source=*owner.remote_source();
        CHECK(p.link->request_native_role(16,source));
        p.link->role_available=p.link->solved_available=true;
        const auto role=p.link->native_role_view(16,source);
        body=p.link->solved_body_view(16,source,local,p.link->host,p.link->view);
        CHECK(role&&body&&!owner.remote_exact_feedback(*role,*body));
        CHECK(owner.remote_frame(read,now)&&owner.remote_exact_feedback(*role,*body)&&!owner.motion_receipt());
        auto mismatched=*role;++mismatched.scope.actor_sequence;
        CHECK(!owner.remote_exact_feedback(mismatched,*body));
        CHECK(owner.remote_acknowledged(*role,*body)&&owner.motion_receipt());
        owner.remote_suspend();CHECK(!owner.motion_receipt());
        CHECK(owner.remote_frame(read,now)&&owner.remote_acknowledged(*role,*body));
        CHECK(guest_actor::Prepared::alloc==actors+1&&guest_game::Prepared::alloc==games+1);
        install.retire();CHECK(!owner.remote_source()&&!owner.remote_frame(read,now)&&!owner.context(&level));
        owner.clear();verify_closed();
    }
    std::cout<<"actual PersistentFrontend orchestration: unique owner/clock, repeated+advanced pose, stale/failure paths and scene→view→row→body→actor→Game→world inverse (native owner spies)\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
'''
with tempfile.TemporaryDirectory() as td:
    path=Path(td)/"test.cpp";path.write_text(fixture);exe=path.with_suffix("")
    subprocess.run(["c++","-std=c++17","-Wall","-Wextra","-Wpedantic","-Werror","-fsanitize=undefined","-fno-sanitize-recover=all",
       "-I"+str(root/"adapters/openxray16"),"-I"+str(root/"core/include"),str(path),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
