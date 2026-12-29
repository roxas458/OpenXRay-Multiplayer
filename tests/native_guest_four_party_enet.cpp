#include "oxrmp/endpoint.hpp"
#include "pending_resident_book.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <string>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using namespace std::chrono;
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace na=native_guest_action;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("four party line ")+std::to_string(__LINE__)+": " #x);}while(false)
namespace oxrmp::native_guest {
// Owner-thread fixture supplies only native identity/solver observations;
// no stock actor, AI, gameplay, inventory or Windows validation is implied.
class Registry{
    lifetime::Owner registry_,actor_,client_,role_,controller_;
public:
    ng::Evidence proof(const observer_control::Lease& lease,const personal::Binding& member,std::uint64_t birth,int cm){
        const ng::Observation row{std::uint16_t(16+birth),std::uint32_t(100+birth),{{cm,2,3},9000,1000},-500,birth,lease.offer().token,member.player(),lease.world()};
        return ng::Evidence(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),lease,member,row,[row]{return std::optional<ng::Observation>(row);},[]{
            return std::optional<ng::GameClock>({86400000ULL*1300,86400000ULL*1300+456789,86400000ULL*1500+12,9.125f,.00027f,56000,-1,1,1,2,false});});
    }
    nr::HostEvidence role(const observer_control::Lease& lease,const personal::Binding& member,const nr::Scope& exact,nr::Solved& solved){
        return nr::HostEvidence(nr::HostSource(ng::Source(registry_.mark(),actor_.mark(),client_.mark()),role_.mark(),controller_.mark()),
            lease,member,exact,[&solved]{return std::optional<nr::Solved>(solved);});
    }
};
}
struct Body{};
struct Guest {
    Endpoint ep;personal::Binding binding;std::uint64_t birth;int cm;
    std::optional<bootstrap::Offer> offer;std::optional<observer_control::Lease> lease;
    std::uint64_t grant{};native_guest::Registry source;
    lifetime::Owner scene,actor,game;std::optional<nr::LocalSource> local;
    nr::Solved solved;std::optional<ng::Evidence> proof;std::optional<nr::HostEvidence> role;
    Guest(personal::Binding b,std::uint64_t born,int x):binding(std::move(b)),birth(born),cm(x),solved{1000+born,1}{}
    std::optional<ng::View> actor_view()const{return offer?ep.native_guest_actor_view(*offer,binding,grant):std::nullopt;}
    std::optional<nr::Frame> role_view()const{return offer&&local?ep.native_guest_role_view(*offer,binding,grant,*local):std::nullopt;}
    std::optional<na::Outcome> action_view()const{return offer&&local?ep.native_guest_action_view(*offer,binding,grant,*local):std::nullopt;}
};
template<class F> void wait(const char* label,F f){
    const auto end=steady_clock::now()+seconds(6);
    while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}
    throw std::runtime_error(std::string("wait: ")+label);
}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"four-party"),wire_version};
    const auto level=campaign_level_id(profile.adapter);constexpr std::uint64_t epoch=72;
    const personal::Guid campaign{700,414};
    const auto fox=*personal::bind_guest(profile,campaign,{5,17}),raven=*personal::bind_guest(profile,campaign,{5,18}),
        lynx=*personal::bind_guest(profile,campaign,{5,19});
    std::vector<personal::Binding> expected{fox,raven,lynx};
    Endpoint host,extra;std::uint16_t port=46940;
    while(port<46970&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<46970&&host.ready()&&host.enable_observer_control_host());
    Guest a(fox,1,1),b(raven,2,5),c(lynx,3,7);
    std::array<Guest*,3> guests{{&a,&b,&c}};
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    AgentState npc;npc.id=71;npc.story=19;npc.section=9;npc.level=level;npc.health=1000;npc.name="Guide";
    JournalBook journal;journal.rows.push_back({{17,66,0},0,QuestPhase::active,true,"Meet Guide","Speak at camp"});
    agent_roster::List members{{npc.id,npc.life}};
    CHECK(host.observe_environment(sky)&&host.observe_journal(journal)&&host.observe_agent(npc)&&
        host.publish_agent_scan(true,members)&&host.publish_dropin(profile,campaign,{epoch,level,821,45000,1}));
    for(auto g:guests)CHECK(g->ep.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    observer_control::Book<Body> book;int server,scene,story;Pose pose;pose.look={0,0,1000};std::uint32_t seq=0;
    auto pump=[&]{
        host.poll();for(auto g:guests)if(g->ep.active())g->ep.poll();if(extra.active())extra.poll();
        CHECK(host.enable_observer_party_actions_host(expected));
        const auto links=host.observer_control_links();const observer_control::Scope s{&server,&scene,&story,epoch,links.world,level};
        book.sync(s,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));host.publish_observer_feedback(*l,{{1,2,3},9000,1000},-500);
        }
        host.observe_agent(npc);CHECK(host.publish_agent_scan(true,members));host.observe_journal(journal);
        pose.sequence=++seq;host.publish(pose);
        for(auto g:guests){
            if(g->proof)host.publish_guest_actor(*g->proof);
            if(g->role){++g->solved.step;host.publish_native_guest_role(*g->role);}
            if(g->role_view())CHECK(g->ep.acknowledge_native_guest_role(*g->offer,g->binding,g->grant,*g->local));
        }
        CHECK(host.sync_members().empty());
    };
    CHECK(!host.native_guest_party_members());
    auto pair=[&](Guest& g){
        wait("snapshot",[&]{pump();return g.ep.dropin_snapshot_complete();});g.offer=*g.ep.dropin_offer();
        CHECK(g.ep.request_observer_control(*g.offer));
        wait("body",[&]{pump();return bool(g.ep.observer_control_view(*g.offer));});
        CHECK(g.ep.request_observer_pairing(*g.offer,g.binding));
        wait("exact private binding",[&]{pump();if(!g.ep.observer_pairing_ready(*g.offer))(void)g.ep.retry_observer_pairing(*g.offer,g.binding);
            return g.ep.observer_pairing_ready(*g.offer);});
        CHECK(host.enable_native_guest_actor_host()&&host.enable_native_guest_role_host());
        g.lease=book.lease(g.offer->token);CHECK(g.lease);
        g.grant=g.ep.observer_control_view(*g.offer)->grant_serial;g.local=nr::LocalSource{g.scene.mark(),g.actor.mark(),g.game.mark(),g.ep.dropin_link_lifetime()};
        if(&g==&c){ // A distinct binding cannot reuse another actual native incarnation.
            const auto collision=g.source.proof(*g.lease,g.binding,a.birth,g.cm);
            CHECK(!host.publish_guest_actor(collision)); // ambiguous native actor identity rejected
            CHECK(host.native_guest_role_current(*a.lease));
        }
        g.proof=g.source.proof(*g.lease,g.binding,g.birth,g.cm);
        wait("own actor",[&]{pump();return bool(g.actor_view());});
        CHECK(g.ep.request_native_guest_game(*g.offer,g.binding,g.grant));
        wait("own game",[&]{pump();return bool(g.ep.native_guest_game_view(*g.offer,g.binding,g.grant));});
        CHECK(g.ep.request_native_guest_role(*g.offer,g.binding,g.grant,*g.local));
        wait("own role request",[&]{pump();return bool(host.native_guest_role_request(*g.lease));});
        const auto scope=*host.native_guest_role_request(*g.lease);
        if(&g==&c){nr::Solved collision{a.solved.role,1};const auto proof=g.source.role(*g.lease,g.binding,scope,collision);
            CHECK(!host.publish_native_guest_role(proof)); // duplicate solver identity rejected
            CHECK(host.native_guest_role_current(*a.lease));}
        g.role=g.source.role(*g.lease,g.binding,scope,g.solved);
        wait("own ACK",[&]{pump();const auto current=host.native_guest_role_current(*g.lease);return current&&g.role_view()&&current->solved.role==g.solved.role;});
    };
    pair(a);CHECK(!host.native_guest_party_members());pair(b);CHECK(!host.native_guest_party_members());pair(c);
    wait("three independent acknowledged owner leases",[&]{pump();const auto cohort=host.native_guest_party_members();return cohort&&cohort->size()==3;});
    auto cohort=host.native_guest_party_members();CHECK(cohort&&cohort->size()==3);
    for(auto g:guests){unsigned found=0;for(const auto& row:*cohort)if(row.lease.same_lifetime(*g->lease)){
        ++found;CHECK(row.binding.player()==g->binding.player()&&row.acknowledged.scope.identity.birth==g->birth&&
            row.acknowledged.scope.grant==g->grant&&row.acknowledged.solved.role==g->solved.role);
    }CHECK(found==1&&!host.native_guest_only_party_member(*g->lease));}
    CHECK(extra.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    wait("fourth native guest rejected",[&]{pump();return !extra.active();});
    CHECK(!extra.dropin_offer());
    wait("three admitted roles survive rejected fourth",[&]{pump();const auto live=host.native_guest_party_members();return live&&live->size()==3;});
    // Two other actual managed visuals share a recipient. An invalid/stale
    // step of one subject must withdraw only that subject's overlay.
    const auto model=model_id("actors/hero_starter");
    CHECK(a.ep.request_native_combat(*a.offer,a.binding,a.grant));
    wait("managed combat subscription",[&]{pump();return host.capture_native_combat();});
    bool stale_c=false;
    auto visual_pump=[&]{
        pump();std::vector<observer_scene::Observation> scene_rows;
        std::vector<native_combat::ManagedSample> rows;
        for(auto g:guests){const auto body=g->actor_view();CHECK(body);
            scene_rows.push_back({*g->lease,body->body,model,false,Direction::forward});
            rows.push_back({*g->lease,*body,g->solved.step,model,0,{visual_overlay::Kind::idle,0,0,body->body.health,false}});
        }
        CHECK(host.publish_observer_scene(scene_rows));
        if(stale_c)--rows.back().step;
        CHECK(host.publish_native_managed_combat(rows)==!stale_c);
    };
    wait("both other managed body overlays",[&]{visual_pump();const auto view=a.ep.native_combat_view(*a.offer);
        return native_combat::match(view,native_combat::Domain::companion,b.grant,model)&&native_combat::match(view,native_combat::Domain::companion,c.grant,model);});
    stale_c=true;
    wait("a stale visual lane cannot erase another guest",[&]{visual_pump();const auto view=a.ep.native_combat_view(*a.offer);
        return native_combat::match(view,native_combat::Domain::companion,b.grant,model)&&!native_combat::match(view,native_combat::Domain::companion,c.grant,model);});
    stale_c=false;
    wait("fresh independent body restores its own overlay",[&]{visual_pump();const auto view=a.ep.native_combat_view(*a.offer);
        return native_combat::match(view,native_combat::Domain::companion,b.grant,model)&&native_combat::match(view,native_combat::Domain::companion,c.grant,model);});
    constexpr auto private_caps=na::use_medkit_cap|na::refresh_weapon_cap;
    CHECK(!host.set_native_guest_action_host(*a.lease,na::drop_medkit_cap,true)); // shared world mutation forbidden
    bool c_readonly=false;
    auto action_pump=[&]{pump();for(auto g:guests){
        if(g==&c&&c_readonly)(void)host.set_native_guest_action_readonly_host(*g->lease,true);
        else (void)host.set_native_guest_action_host(*g->lease,private_caps,true);
    }};
    wait("three exact action subscriptions",[&]{action_pump();bool complete=true;for(auto g:guests){
        (void)g->ep.subscribe_native_guest_action(*g->offer,g->binding,g->grant,*g->local);
        (void)host.handle_native_guest_action(*g->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==na::Verb::subscribe&&req.lease().same_lifetime(*g->lease));
            na::Outcome state{na::Status::idle,std::uint8_t(3+g->birth),true};state.weapon={true,false,false,0,0};return state;});
        const auto v=g->action_view();complete=complete&&v&&v->status==na::Status::idle&&v->capabilities==private_caps;
    }return complete;});
    CHECK(!host.enable_native_guest_action_host(na::all_caps)); // global API cannot overwrite scoped owners
    CHECK(!a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::drop_medkit));
    CHECK(!host.set_native_guest_action_host(*b.lease,na::drop_medkit_cap)); // single guard cannot be bypassed
    c_readonly=true;
    wait("stale capability revoked for one exact owner",[&]{action_pump();return c.ep.submit_native_guest_action(*c.offer,c.binding,c.grant,*c.local,na::Verb::use_medkit);});
    unsigned denied_callbacks=0;
    wait("old private display cannot invoke withdrawn owner",[&]{action_pump();
        (void)host.handle_native_guest_action(*c.lease,[&](const auto&){++denied_callbacks;return na::Outcome{};});
        const auto v=c.action_view();return v&&v->status==na::Status::denied;});
    CHECK(!denied_callbacks&&c.action_view()->capabilities==na::refresh_weapon_cap);
    CHECK((a.action_view()->capabilities&na::use_medkit_cap)&&(b.action_view()->capabilities&na::use_medkit_cap));
    // Same exact read-only refresh is independently allowed, not a bag
    // mutation; re-proved medicine later becomes visible without a rejoin.
    c_readonly=false;
    wait("exact personal read-only refresh",[&]{action_pump();return c.ep.submit_native_guest_action(*c.offer,c.binding,c.grant,*c.local,na::Verb::refresh_weapon);});
    wait("independent readback receipt",[&]{action_pump();(void)host.handle_native_guest_action(*c.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::refresh_weapon&&req.request().ordinal==2&&req.lease().same_lifetime(*c.lease));
        na::Outcome state{na::Status::applied,std::uint8_t(3+c.birth),true};state.weapon={true,false,false,0,0};return state;});
        const auto v=c.action_view();return v&&v->status==na::Status::applied&&v->capabilities==private_caps;});
    std::array<bool,3> sent{},handled{},settled{};
    wait("three independent reliable action ordinals",[&]{action_pump();for(std::size_t i=0;i<guests.size();++i){auto& g=*guests[i];
        if(!sent[i])sent[i]=g.ep.submit_native_guest_action(*g.offer,g.binding,g.grant,*g.local,na::Verb::use_medkit);
        if(!handled[i])handled[i]=host.handle_native_guest_action(*g.lease,[&](const na::Accepted& req){
            CHECK(req.lease().same_lifetime(*g.lease)&&req.request().verb==na::Verb::use_medkit&&req.request().ordinal==(i==2?3u:1u)&&req.request().ack.scope.identity.member==g.binding.player());
            return na::Outcome{na::Status::pending};});
    }return std::all_of(handled.begin(),handled.end(),[](bool v){return v;});});
    // Complete in reverse order. Every result names that guest's own native
    // lease and count, despite independent request ordinals.
    for(std::size_t k=guests.size();k--;) {auto& g=*guests[k];
        wait("own private reverse-order result",[&]{action_pump();return host.complete_native_guest_action(*g.lease,{na::Status::applied,std::uint8_t(2+g.birth),true});});
        CHECK(!host.complete_native_guest_action(*g.lease,{na::Status::applied,std::uint8_t(2+g.birth),true}));
    }
    wait("three independent private receipts",[&]{action_pump();for(std::size_t i=0;i<guests.size();++i){const auto& g=*guests[i];const auto v=g.action_view();
        settled[i]=v&&v->status==na::Status::applied&&v->inventory_known&&v->medkits==2+g.birth;
    }return std::all_of(settled.begin(),settled.end(),[](bool v){return v;});});
    // Shared custody caps remain separately stamped; pickup alone does not
    // grant drop, box, gear or other broad native verbs.
    constexpr auto ground_caps=private_caps|na::pickup_medkit_cap;
    CHECK(!host.set_native_guest_action_host(*a.lease,na::drop_medkit_cap,true,false));
    CHECK(!host.set_native_guest_action_host(*a.lease,na::take_box_medkit_cap,true,false));
    CHECK(!host.set_native_guest_action_host(*a.lease,na::reload_pm_cap,true,true));
    auto ground_pump=[&]{pump();for(auto g:guests){
        if(!host.set_native_guest_action_host(*g->lease,ground_caps,true,true))
            (void)host.set_native_guest_action_readonly_host(*g->lease,true);
    }};
    for(auto g:{&a,&b}){
        wait("read-only actual bag refresh advertises only ground pickup",[&]{ground_pump();return g->ep.submit_native_guest_action(*g->offer,g->binding,g->grant,*g->local,na::Verb::refresh_weapon);});
        wait("exact ordinary pickup readiness",[&]{ground_pump();(void)host.handle_native_guest_action(*g->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==na::Verb::refresh_weapon);
            na::Outcome state{na::Status::applied,std::uint8_t(2+g->birth),true};state.weapon={true,false,false,0,0};return state;});
            const auto v=g->action_view();return v&&v->capabilities==ground_caps;});
    }
    CHECK(!a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::drop_medkit));
    CHECK(!a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::take_box_medkit));
    wait("first same-world stock pickup request",[&]{ground_pump();return a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::pickup_medkit);});
    wait("retain first exact owner shared removal",[&]{ground_pump();return host.handle_native_guest_action(*a.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::pickup_medkit&&req.lease().same_lifetime(*a.lease));return na::Outcome{na::Status::pending};});});
    wait("second stale excited pickup request",[&]{ground_pump();return b.ep.submit_native_guest_action(*b.offer,b.binding,b.grant,*b.local,na::Verb::pickup_medkit);});
    unsigned second_begin=0;
    wait("other owner may not enter shared removal while first retained",[&]{ground_pump();
        (void)host.handle_native_guest_action(*b.lease,[&](const auto&){++second_begin;return na::Outcome{na::Status::pending};});
        const auto v=b.action_view();return v&&v->status==na::Status::denied;});
    CHECK(!second_begin&&!host.complete_native_guest_action(*b.lease,{na::Status::applied,std::uint8_t(3+b.birth),true}));
    wait("only exact first owner receives the historical pickup",[&]{ground_pump();return host.complete_native_guest_action(*a.lease,{na::Status::applied,std::uint8_t(3+a.birth),true});});
    CHECK(!host.complete_native_guest_action(*a.lease,{na::Status::applied,std::uint8_t(3+a.birth),true}));
    wait("one retained native pickup credit",[&]{ground_pump();const auto own=a.action_view(),other=b.action_view();return own&&other&&
        own->status==na::Status::applied&&own->medkits==3+a.birth&&other->status==na::Status::denied;});
    constexpr auto full_ground_caps=ground_caps|na::drop_medkit_cap|na::take_box_medkit_cap;
    auto full_ground_pump=[&]{pump();for(auto g:guests){
        if(!host.set_native_guest_action_host(*g->lease,full_ground_caps,true,true))
            (void)host.set_native_guest_action_readonly_host(*g->lease,true);
    }};
    for(auto g:{&a,&b}){
        wait("read exact ordinary direct drop and box provider",[&]{full_ground_pump();return g->ep.submit_native_guest_action(*g->offer,g->binding,g->grant,*g->local,na::Verb::refresh_weapon);});
        wait("receive distinct ordinary supply capabilities",[&]{full_ground_pump();(void)host.handle_native_guest_action(*g->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==na::Verb::refresh_weapon);na::Outcome v{na::Status::applied,std::uint8_t((g==&a?3:2)+g->birth),true};v.weapon={true,false,false,0,0};return v;});
            const auto v=g->action_view();return v&&v->capabilities==full_ground_caps;});
    }
    wait("one native direct supply promotion",[&]{full_ground_pump();return a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::drop_medkit);});
    wait("retain exact owner stock promotion",[&]{full_ground_pump();return host.handle_native_guest_action(*a.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::drop_medkit&&req.lease().same_lifetime(*a.lease));return na::Outcome{na::Status::pending};});});
    wait("another owner stale box selection while promotion held",[&]{full_ground_pump();return b.ep.submit_native_guest_action(*b.offer,b.binding,b.grant,*b.local,na::Verb::take_box_medkit);});
    unsigned concurrent_box=0;
    wait("box source must not mutate before promotion settles",[&]{full_ground_pump();
        (void)host.handle_native_guest_action(*b.lease,[&](const auto&){++concurrent_box;return na::Outcome{na::Status::pending};});
        const auto v=b.action_view();return v&&v->status==na::Status::denied;});
    CHECK(!concurrent_box&&!host.complete_native_guest_action(*b.lease,{na::Status::applied,std::uint8_t(3+b.birth),true}));
    wait("exact drop receipt",[&]{full_ground_pump();return host.complete_native_guest_action(*a.lease,{na::Status::applied,std::uint8_t(2+a.birth),true});});
    CHECK(!host.complete_native_guest_action(*a.lease,{na::Status::applied,std::uint8_t(2+a.birth),true}));
    wait("drop settled on original owner only",[&]{full_ground_pump();const auto own=a.action_view(),other=b.action_view();return own&&other&&own->status==na::Status::applied&&own->medkits==2+a.birth&&other->status==na::Status::denied;});
    wait("another owner refreshes exact box readiness",[&]{full_ground_pump();return b.ep.submit_native_guest_action(*b.offer,b.binding,b.grant,*b.local,na::Verb::refresh_weapon);});
    wait("box readiness recovered",[&]{full_ground_pump();(void)host.handle_native_guest_action(*b.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::refresh_weapon);na::Outcome v{na::Status::applied,std::uint8_t(2+b.birth),true};v.weapon={true,false,false,0,0};return v;});
        const auto v=b.action_view();return v&&v->capabilities==full_ground_caps;});
    wait("actual second owner box operation",[&]{full_ground_pump();return b.ep.submit_native_guest_action(*b.offer,b.binding,b.grant,*b.local,na::Verb::take_box_medkit);});
    wait("only exact box owner accepted",[&]{full_ground_pump();return host.handle_native_guest_action(*b.lease,[&](const na::Accepted& req){
        CHECK(req.request().verb==na::Verb::take_box_medkit&&req.lease().same_lifetime(*b.lease));return na::Outcome{na::Status::pending};});});
    CHECK(!host.complete_native_guest_action(*a.lease,{na::Status::applied,std::uint8_t(3+a.birth),true}));
    wait("exact box owner receives one credit",[&]{full_ground_pump();return host.complete_native_guest_action(*b.lease,{na::Status::applied,std::uint8_t(3+b.birth),true});});
    CHECK(!host.complete_native_guest_action(*b.lease,{na::Status::applied,std::uint8_t(3+b.birth),true}));
    wait("box receipt leaves other bag unchanged",[&]{full_ground_pump();const auto own=b.action_view(),other=a.action_view();return own&&other&&own->status==na::Status::applied&&own->medkits==3+b.birth&&other->medkits==2+a.birth;});
    // Exact already-owned Echo/PM slots use the serialized provider lane,
    // not the old sole-guest or generic weapon authority. All historical
    // responses still belong to that lease; other guests retain their slots.
    constexpr auto equipment_caps=private_caps|na::equip_pm_cap|na::holster_pm_cap;
    CHECK(!host.set_native_guest_action_host(*a.lease,equipment_caps,true,false));
    CHECK(!host.set_native_guest_action_host(*a.lease,na::reload_pm_cap,true,true));
    auto equip_pump=[&]{pump();for(auto g:guests){
        if(host.set_native_guest_action_host(*g->lease,equipment_caps,true,true))
            (void)host.set_native_guest_echo_active_host(*g->lease,true);
        else (void)host.set_native_guest_action_readonly_host(*g->lease,true);
    }};
    const auto equipment_state=[&](Guest& g,bool echo,bool hand,na::Verb effect){
        na::Outcome state{na::Status::applied,std::uint8_t((&g==&a?2:3)+g.birth),true,0,2,true,{true,true,hand,8,2}};
        state.extended={true,{0,0,0,0}};state.jacket_known=true;state.echo_known=state.echo_carried=true;state.medusa_known=true;
        state.echo_active=echo;state.native_echo_activate=effect==na::Verb::activate_echo;state.native_echo_deactivate=effect==na::Verb::deactivate_echo;
        return state;
    };
    for(auto g:{&a,&b}){
        wait("read exact multi owner carried detector and PM",[&]{equip_pump();return g->ep.submit_native_guest_action(*g->offer,g->binding,g->grant,*g->local,na::Verb::refresh_weapon);});
        wait("receive scoped equipment readback",[&]{equip_pump();(void)host.handle_native_guest_action(*g->lease,[&](const na::Accepted& req){
            CHECK(req.request().verb==na::Verb::refresh_weapon);return equipment_state(*g,false,false,na::Verb::refresh_weapon);});
            const auto v=g->action_view();return v&&v->echo_activation_available&&(v->capabilities&na::equip_pm_cap);});
    }
    auto toggle=[&](Guest& g,na::Verb verb,bool echo,bool hand){
        wait("exact independent slot request",[&]{equip_pump();return g.ep.submit_native_guest_action(*g.offer,g.binding,g.grant,*g.local,verb);});
        CHECK(!g.ep.submit_native_guest_action(*g.offer,g.binding,g.grant,*g.local,verb));
        unsigned changed=0;
        wait("exact own native equipment callback once",[&]{equip_pump();return host.handle_native_guest_action(*g.lease,[&](const na::Accepted& req){
            CHECK(req.lease().same_lifetime(*g.lease)&&req.request().verb==verb);++changed;return equipment_state(g,echo,hand,verb);});});
        wait("own active slot receipt",[&]{equip_pump();const auto v=g.action_view();
            return v&&v->status==na::Status::applied&&v->echo_active==echo&&v->weapon.hand==hand&&
                v->native_echo_activate==(verb==na::Verb::activate_echo)&&v->native_echo_deactivate==(verb==na::Verb::deactivate_echo);});
        CHECK(changed==1&&!host.handle_native_guest_action(*g.lease,[&](const auto&){++changed;return na::Outcome{};})&&changed==1);
    };
    toggle(a,na::Verb::activate_echo,true,false);
    CHECK(b.action_view()&&!b.action_view()->echo_active&&a.action_view()->echo_active);
    CHECK(!a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::equip_pm));
    toggle(b,na::Verb::activate_echo,true,false);
    CHECK(a.action_view()->echo_active&&b.action_view()->echo_active);
    toggle(a,na::Verb::deactivate_echo,false,false);
    CHECK(!a.action_view()->echo_active&&b.action_view()->echo_active);
    toggle(a,na::Verb::equip_pm,false,true);
    CHECK(!a.ep.submit_native_guest_action(*a.offer,a.binding,a.grant,*a.local,na::Verb::activate_echo)&&b.action_view()->echo_active&&!b.action_view()->weapon.hand);
    toggle(a,na::Verb::holster_pm,false,false);
    CHECK(!a.action_view()->weapon.hand&&b.action_view()->echo_active);
    toggle(b,na::Verb::deactivate_echo,false,false);
    CHECK(!a.action_view()->echo_active&&!b.action_view()->echo_active);
    const auto old=*c.lease;c.proof.reset();c.role.reset();
    // Simulate the pending owner's Book rejection before native Registry
    // close. A dead exact lease still identifies its own inverse, not
    // another Book's expired body with the same wire token.
    auto retained=host.observer_control_links();const observer_control::Scope same_scope{&server,&scene,&story,epoch,retained.world,level};
    observer_control::Book<Body> alias;
    CHECK(alias.sync(same_scope,retained,[](const auto&){return std::make_unique<Body>();})==3);
    const auto alien=alias.lease(c.offer->token);CHECK(alien);alias.clear();
    std::size_t kept=0;
    for(std::size_t i=0;i<retained.size;++i)if(!(retained.members[i].offer.token==c.offer->token))retained.members[kept++]=retained.members[i];
    retained.size=kept;CHECK(book.sync(same_scope,retained,[](const auto&){return std::make_unique<Body>();})==2);
    CHECK(!old.alive()&&old.control_lifetime().alive()&&old.same_retirement_lifetime(*c.lease));
    CHECK(!host.retire_observer_control(*alien)&&host.retire_observer_control(old)&&!old.control_lifetime().alive());
    wait("retired native offer cannot recreate old pending control",[&]{pump();return !c.ep.has_observer_control(*c.offer);});
    const auto after=host.observer_control_links();
    CHECK(after.size==2&&!book.lease(c.offer->token)&&host.native_guest_role_current(*a.lease)&&host.native_guest_role_current(*b.lease));
    c.ep.close();
    wait("one disconnected guest cannot invalidate the others",[&]{pump();const auto current=host.native_guest_party_members();return current&&current->size()==2;});
    CHECK(!host.native_guest_role_current(old)&&!host.observer_action_binding(old)&&host.native_guest_role_current(*a.lease)&&host.native_guest_role_current(*b.lease));
    // Third slot becomes available, but a pending unmatched socket is NOT a
    // complete gameplay cohort and cannot renew the departed owner's role.
    CHECK(extra.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    wait("vacant third slot gets its own offer",[&]{pump();return extra.dropin_snapshot_complete();});
    CHECK(extra.dropin_offer()->token.peer>old.peer()&&!host.native_guest_party_members());
    CHECK(!host.set_native_guest_action_host(*a.lease,private_caps,true)); // incomplete physical cohort has no private mutation stamp
    CHECK(host.native_guest_role_current(*a.lease)&&host.native_guest_role_current(*b.lease));
    std::cout<<"NATIVE_MANAGED_FOUR_PARTY_OK exact three remote owner leases, same-map cohort, private action ordinals and replacement socket"<<std::endl;
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
