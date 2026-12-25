#include "oxrmp/endpoint.hpp"
#include "oxrmp/observer_action.hpp"
#include "pending_resident_book.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <stdexcept>
using namespace oxrmp;
using namespace std::chrono;
namespace oa=observer_action;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct Body{};
template<class F> void wait(const char* label,F f){
    const auto end=steady_clock::now()+seconds(5);
    while(steady_clock::now()<end){if(f())return;std::this_thread::sleep_for(milliseconds(2));}
    throw std::runtime_error(std::string("wait: ")+label);
}
int main()try{
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"action"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    const personal::Guid campaign{700,414},player{5,17};
    const auto member=*personal::bind_guest(profile,campaign,player),wrong=*personal::bind_guest(profile,campaign,{99,71});
    constexpr std::uint64_t epoch=17;
    const bootstrap::Token t{9,epoch,2,7};const companion_input::Permit permit{{9,1,1},2};
    oa::Frame claim{t,permit,oa::Op::claim};claim.member=player;
    auto bytes=oa::wire::encode(claim);CHECK(!bytes.empty());
    const auto decoded=oa::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&decoded->member==player&&decoded->token==t&&decoded->permit==permit);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!oa::wire::decode(bytes.data(),n));
    oa::Frame result{t,permit,oa::Op::receipt};result.receipt={1,oa::Kind::inspect,oa::Result::inspected,1,true};
    bytes=oa::wire::encode(result);CHECK(oa::wire::decode(bytes.data(),bytes.size())->receipt.medkits==1);
    result.receipt.medkits=2;bytes=oa::wire::encode(result);CHECK(oa::wire::decode(bytes.data(),bytes.size())->receipt.medkits==2);
    result.receipt.medkits=64;bytes=oa::wire::encode(result);CHECK(oa::wire::decode(bytes.data(),bytes.size())->receipt.medkits==64);
    result.receipt.medkits=65;CHECK(oa::wire::encode(result).empty());
    result.receipt={1,oa::Kind::pickup_medkit,oa::Result::picked_up,2,true};CHECK(oa::wire::encode(result).empty());
    result.receipt={1,oa::Kind::use_nearby,oa::Result::talk_requested,1,true};CHECK(oa::wire::encode(result).empty());
    Endpoint host,fox,raven,duplicate,reader,disabled;
    // Test private game-only loopback; a fixed small set of separate sockets.
    unsigned port=32939;for(;port<32959&&!host.listen_dropin(static_cast<std::uint16_t>(port),profile,825);++port){}
    CHECK(port<32959&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_environment(sky));
    AgentState a;a.id=2;a.section=21;a.level=level;a.health=1000;
    CHECK(host.observe_agent(a)&&host.publish_agent_scan(true,{{2,AgentLife::alive}})&&host.observe_journal({}));
    bootstrap::BaselineId base{epoch,level,821,45000,1};CHECK(host.publish_dropin(profile,campaign,base));
    for(auto g:{&fox,&raven,&duplicate,&reader,&disabled})
        CHECK(g->connect_dropin(static_cast<std::uint16_t>(port),profile,"127.0.0.1",true,true,g!=&reader));
    observer_control::Book<Body> book;int server,scene,story;
    bool enabled=false,process=true;
    int executions=0;std::uint8_t inspect_count=1;
    auto callback=[&](const personal::Binding& b,oa::Kind kind)->oa::Outcome{
        CHECK(b.player()==player&&b.campaign()==campaign&&b.manifest()==profile.manifest);
        ++executions;
        if(kind==oa::Kind::use_nearby)return oa::Result::talk_requested;
        if(kind==oa::Kind::inspect)return {oa::Result::inspected,inspect_count,true};
        if(kind==oa::Kind::drop_medkit)return {oa::Result::dropped,0,true};
        return {oa::Result::picked_up,1,true};
    };
    auto pump=[&]{
        host.poll();for(auto g:{&fox,&raven,&duplicate,&reader,&disabled})g->poll();
        if(enabled)CHECK(host.enable_observer_actions_host(member));
        const auto links=host.observer_control_links();
        const observer_control::Scope scope{&server,&scene,&story,epoch,links.world,level};
        book.sync(scope,links,[](const auto&){return std::make_unique<Body>();});
        for(std::size_t n=0;n<links.size;++n)if(auto l=book.lease(links.members[n].offer.token)){
            CHECK(host.arm_observer_control(*l));
            host.publish_observer_feedback(*l,{{0,0,0},0,1000},0);
            if(process)host.handle_observer_action(*l,callback);
        }
        CHECK(host.sync_members().empty());
    };
    auto connect=[&](Endpoint& g){
        wait("snapshot",[&]{pump();return g.dropin_snapshot_complete();});
        const auto offer=*g.dropin_offer();CHECK(g.request_observer_control(offer)&&!g.ready()&&!g.id());
        wait("body",[&]{pump();return bool(g.observer_control_view(offer));});return offer;
    };
    const auto d=connect(disabled);
    CHECK(disabled.request_observer_pairing(d,member));
    // Disabled host must not dispatch even if the viewer and body are valid.
    auto till=steady_clock::now()+milliseconds(100);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!disabled.observer_pairing_ready(d)&&!disabled.submit_observer_action(d,oa::Kind::use_nearby)&&executions==0);
    enabled=true;
    CHECK(!disabled.request_observer_pairing(d,member)&&!disabled.retry_observer_pairing(d,member));
    const auto f=connect(fox),r=connect(raven),u=connect(duplicate),v=connect(reader);
    CHECK(!reader.request_observer_pairing(v,member)&&!reader.submit_observer_action(v,oa::Kind::use_nearby));
    CHECK(!fox.submit_observer_action(f,oa::Kind::use_nearby));
    CHECK(raven.request_observer_pairing(r,wrong)); // incorrect local claimant
    till=steady_clock::now()+milliseconds(100);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!raven.observer_pairing_ready(r)&&!raven.request_observer_pairing(r,member)&&!raven.retry_observer_pairing(r,member));
    CHECK(fox.request_observer_pairing(f,member));
    wait("pair",[&]{pump();return fox.observer_pairing_ready(f);});
    CHECK(!fox.request_observer_pairing(f,member)&&!fox.retry_observer_pairing(f,member)); // one completed intent per grant
    CHECK(duplicate.request_observer_pairing(u,member));
    till=steady_clock::now()+milliseconds(100);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(!duplicate.observer_pairing_ready(u)&&!duplicate.submit_observer_action(u,oa::Kind::use_nearby));
    const auto lease=book.lease(f.token);CHECK(lease&&host.observer_action_binding(*lease)->player()==player);
    auto changed=f;changed.checksum++;
    CHECK(!fox.submit_observer_action(changed,oa::Kind::use_nearby)&&!fox.observer_action_receipt(changed));
    CHECK(fox.submit_observer_action(f,oa::Kind::use_nearby)&&!fox.submit_observer_action(f,oa::Kind::use_nearby));
    wait("use once",[&]{pump();auto rec=fox.observer_action_receipt(f);return rec&&rec->kind==oa::Kind::use_nearby&&rec->result==oa::Result::talk_requested;});
    till=steady_clock::now()+milliseconds(250);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(executions==1&&!raven.observer_action_receipt(r)&&!duplicate.observer_action_receipt(u));
    CHECK(fox.submit_observer_action(f,oa::Kind::inspect));
    wait("inspect",[&]{pump();auto rec=fox.observer_action_receipt(f);return rec&&rec->sequence==2&&rec->kind==oa::Kind::inspect&&rec->result==oa::Result::inspected&&rec->inventory_known&&rec->medkits==1;});
    CHECK(executions==2);
    till=steady_clock::now()+milliseconds(250);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    process=false;CHECK(fox.submit_observer_action(f,oa::Kind::drop_medkit));
    till=steady_clock::now()+milliseconds(400);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    process=true;pump();CHECK(executions==2); // expired while native owner blocked
    enabled=false;host.fence_dropin();CHECK(!host.observer_action_binding(*lease)&&!host.handle_observer_action(*lease,callback));
    wait("revoke",[&]{pump();return !fox.dropin_offer()&&!fox.observer_pairing_ready(f);});
    CHECK(!fox.observer_action_receipt(f)&&!fox.submit_observer_action(f,oa::Kind::inspect)&&executions==2);
    // A replacement exact baseline can pair again, but the prior queued
    // action/receipt remains retired forever.
    ++base.generation;++base.receipt;++sky.revision;(void)host.observe_journal({});
    CHECK(host.observe_environment(sky)&&host.publish_agent_scan(true,{{2,AgentLife::alive}})&&host.publish_dropin(profile,campaign,base));
    enabled=true;
    const auto next=connect(fox);
    CHECK(!bootstrap::same(f,next)&&fox.request_observer_pairing(next,member));
    wait("fresh pair",[&]{pump();return fox.observer_pairing_ready(next);});
    CHECK(!fox.observer_action_receipt(next)&&!fox.observer_action_receipt(f)&&!host.observer_action_binding(*lease));
    CHECK(fox.submit_observer_action(next,oa::Kind::pickup_medkit));
    wait("fresh receipt",[&]{pump();auto rec=fox.observer_action_receipt(next);return rec&&rec->sequence==1&&rec->result==oa::Result::picked_up&&rec->inventory_known&&rec->medkits==1;});
    CHECK(executions==3);
    till=steady_clock::now()+milliseconds(250);while(steady_clock::now()<till){pump();std::this_thread::sleep_for(milliseconds(2));}
    inspect_count=64;CHECK(fox.submit_observer_action(next,oa::Kind::inspect));
    wait("full managed count",[&]{pump();auto rec=fox.observer_action_receipt(next);return rec&&rec->sequence==2&&
        rec->kind==oa::Kind::inspect&&rec->result==oa::Result::inspected&&rec->inventory_known&&rec->medkits==64;});
    CHECK(executions==4&&!raven.observer_action_receipt(next)&&!duplicate.observer_action_receipt(next));
    enabled=false;host.disable_observer_actions_host();
    wait("local pairing withdrawn",[&]{pump();return !fox.observer_pairing_ready(next);});
    CHECK(!fox.observer_action_receipt(next)&&!fox.submit_observer_action(next,oa::Kind::inspect)&&executions==4);
    CHECK(fox.observer_control_view(next)); // pairing revocation does not withdraw movement normally
    std::cout<<"OBSERVER_ACTION_OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 2;}
