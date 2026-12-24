// Two separate fixture processes use actual pinned xrGame CSEs and real ENet.
// The only out-of-band signals are empty synchronization files, never game data.
#include "StdAfx.h"
#include "entity_probe_stock_row.hpp"
#include "remote_stalker_update.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
namespace {
#include "native_stalker_graph_fixture.inc"
using namespace oxrmp;
using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"native NPC "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct Trial {
    Endpoint net;
    party_profile::World world{{3,4},{1,2}};party_profile::Guid campaign{5,6};
    Profile profile{Game::call_of_pripyat,"openxray16:fixture",party_profile::manifest(world,"lab"),wire_version};
    bootstrap::BaselineId base{83,campaign_level_id(profile.adapter),55,256,2};
    registry_origin::Scope scope()const{return {world,campaign,base};}
    entity_probe::Source source()const{return {world,campaign,base};}
    registry_origin::Row row(unsigned ordinal)const{return {ordinal,12,8,AgentKind::stalker,CLSID_AI_STALKER,"test_stalker"};}
    // An independent synthetic stock-save ordering in each process, not a row
    // unpacked from a network packet; a real native file is not loaded here.
    std::optional<registry_origin::Bound> local_key(registry_origin::Lease& lease,unsigned ordinal){
        registry_origin::Trace t;t.begin();
        for(unsigned n=1;n<ordinal;n++)if(!t.row(n,std::uint16_t(n),{}))return {};
        if(!t.row(ordinal,12,row(ordinal))||!t.seal(ordinal)||!lease.install(scope(),t))return {};
        return lease.scene(scope(),12,AgentKind::stalker,CLSID_AI_STALKER,"test_stalker");
    }
    template<class Predicate> bool wait(Predicate f){
        const auto until=steady_clock::now()+seconds(8);
        do{net.poll();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<until);
        return false;
    }
    void mark(const char* name){std::ofstream f(name);if(!f)std::abort();}
    bool waitmark(const char* name){return wait([&]{return std::filesystem::exists(name);});}
    bool publish(){
        EnvironmentState sky;sky.level=base.level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};JournalBook journal;
        return net.observe_environment(sky)&&net.publish_agent_scan(true,{})&&net.observe_journal(journal)&&
            net.publish_dropin(profile,campaign,base);
    }
    void advance(){++base.generation;++base.receipt;}
};
void pose(CSE_ALifeHumanStalker& npc,int n){
    npc.o_Position.set(n+1.25f,22.5f,-3.f);npc.o_model=n+.25f;
    npc.o_torso.yaw=.75f+n;npc.o_torso.pitch=-.5f;npc.o_torso.roll=.125f;npc.set_health(.625f-.125f*n);
}
void set_host(CSE_ALifeHumanStalker& n,xrClientData& h,int step){
    n.ID=12;n.ID_Parent=UINT16_MAX;n.ID_Phantom=UINT16_MAX;n.owner=&h;n.m_bOnline=true;n.m_tSpawnID=8;
    n.m_tGraphID=3;n.m_tNodeID=42;n.s_flags.assign(0);n.client_data={13,21,34};pose(n,step);
}
int run_host(Trial& t,const CGameGraph& graph,unsigned short port){
    CHECK(t.net.listen_dropin(port,t.profile,0x7654));CHECK(t.net.ready());CHECK(t.publish());
    t.mark("listening");xrClientData h;h.net_Accepted=TRUE;h.flags.bLocal=TRUE;
    registry_origin::Lease lease;auto active=t.local_key(lease,3);CHECK(active);
    CSE_ALifeHumanStalker npc("test_stalker");set_host(npc,h,0);
    RegistryFixture registry{&h,&npc};
    auto publish_row=[&](const CSE_ALifeHumanStalker& n){
        auto bound=lease.scene(t.scope(),n.ID,AgentKind::stalker,n.m_tClassID,n.s_name.c_str());
        if(!bound||bound->origin.spawn!=n.m_tSpawnID)return false;
        host_stalker::Context ctx{t.base.epoch,t.base.generation,t.world.graph,4};
        auto cap=host_stalker::detail::checked(registry,graph,n,ctx);
        if(!cap)return false;
        auto packed=stock_probe::pack_row(*cap,*bound);
        return packed&&t.net.observe_entity(t.source(),*packed);
    };
    CHECK(publish_row(npc)&&t.waitmark("created"));pose(npc,1);
    CHECK(publish_row(npc)&&t.waitmark("updated"));
    CHECK(npc.owner==&h&&npc.s_flags.get()==0&&npc.client_data.size()==3&&npc.client_data[2]==34);
    registry.member=nullptr;lease.remove(12);
    CHECK(t.net.retire_entity(t.source(),12,3)&&t.waitmark("despawned"));
    // A real, distinct stock allocation reuses the precise server ID, spawn
    // template and section. No recapture until another independently sealed save.
    CSE_ALifeHumanStalker replacement("test_stalker");set_host(replacement,h,2);registry.member=&replacement;
    CHECK(!publish_row(replacement)&&!lease.lookup(t.scope(),12,active->origin));
    t.net.fence_dropin();CHECK(t.waitmark("fenced"));t.advance();(void)t.net.observe_journal({});
    CHECK(t.net.publish_dropin(t.profile,t.campaign,t.base));
    CHECK(t.local_key(lease,4)&&publish_row(replacement)&&t.waitmark("rebound"));
    CHECK(replacement.owner==&h&&replacement.s_flags.get()==0&&replacement.client_data.size()==3&&!h.owner);
    CHECK(t.net.sync_members().empty());return 0;
}
int run_guest(Trial& t,const CGameGraph& graph,unsigned short port){
    CHECK(t.net.connect_dropin(port,t.profile)&&t.wait([&]{return t.net.dropin_snapshot_complete();}));
    registry_origin::Lease local;auto key=t.local_key(local,3);CHECK(key);
    detached_stalker::Permit permit{*key,t.base.generation,0,9,512,"test_stalker",t.world,4};
    detached_stalker::Observer observer;const CSE_ALifeHumanStalker* identity=nullptr;
    remote_stalker::Preview preview;
    auto sample=[&](float f){return preview.sample(t.net,graph,t.profile,permit,f);};
    CHECK(remote_stalker::stock_dispatch()==remote_stalker::Block::incompatible_updates);
    auto read=[&](const detached_stalker::Permit& p,int step,bool keep){
        bool seen=false;
        const bool ok=observer.visit(t.net,graph,t.profile,p,[&](const CSE_ALifeHumanStalker& n){
            if(keep&&!identity)identity=&n;
            seen=(!keep||identity==&n)&&n.get_health()==.625f-.125f*step&&n.o_Position.x==step+1.25f&&
                 n.o_Position.y==22.5f&&n.o_Position.z==-3.f&&n.o_model==step+.25f&&n.o_torso.yaw==.75f+step&&
                 n.o_torso.pitch==-.5f&&n.o_torso.roll==.125f&&n.m_tGraphID==3&&n.m_tNodeID==42&&
                 n.owner==nullptr&&n.ID==UINT16_MAX&&!n.net_Ready&&!n.m_bOnline&&!n.m_bALifeControl&&
                 !n.s_flags.get()&&n.children.empty()&&n.client_data.empty();});
        return ok&&seen;
    };
    CHECK(t.net.subscribe_entity()&&t.wait([&]{return bool(t.net.entity_view());}));
    auto wrong=permit;++wrong.origin.origin.ordinal;CHECK(!read(wrong,0,false));
    CHECK(read(permit,0,true)&&read(permit,0,true));
    auto a=sample(.5f);CHECK(a&&a->x==1.25f&&a->body_yaw==.25f);
    CHECK(remote_stalker::target_boundary(t.net,t.profile,permit)==remote_stalker::Block::no_client_world);
    t.mark("created");
    CHECK(t.wait([&]{return t.net.entity_view()&&t.net.entity_view()->op==entity_probe::Op::update;}));
    CHECK(read(permit,1,true));
    auto middle=sample(.5f),end=sample(1.f);CHECK(middle&&end&&std::abs(middle->x-1.75f)<.0001f&&
        std::abs(middle->body_yaw-.75f)<.0001f&&std::abs(middle->look_yaw-1.25f)<.0001f&&end->x==2.25f);
    CHECK(!sample(std::numeric_limits<float>::quiet_NaN()));t.mark("updated");const auto first=t.net.dropin_offer()->token;
    CHECK(t.wait([&]{return !t.net.entity_view();})&&t.net.dropin_snapshot_complete()&&!read(permit,1,true));
    CHECK(!sample(.5f));identity=nullptr;t.mark("despawned");
    CHECK(t.wait([&]{return !t.net.dropin_offer();})&&!read(permit,1,false));t.mark("fenced");
    CHECK(t.wait([&]{return t.net.dropin_snapshot_complete();})&&!(t.net.dropin_offer()->token==first));
    CHECK(t.net.subscribe_entity()&&t.wait([&]{return bool(t.net.entity_view());}));
    CHECK(!read(permit,2,false));const auto old_scope=permit.origin.scope;
    t.advance();key=t.local_key(local,4);CHECK(key);
    permit.origin=*key;permit.revision=t.base.generation;
    // Keep identical server ID, spawn, section, class AND new ordinal. Reject
    // an old base with precisely these values and an otherwise valid revision.
    wrong=permit;wrong.origin.scope=old_scope;wrong.revision=old_scope.base.generation;
    CHECK(!read(wrong,2,false));
    wrong=permit;wrong.origin.scope.base.receipt=old_scope.base.receipt;CHECK(!read(wrong,2,false));
    wrong=permit;wrong.origin.origin.ordinal=3;CHECK(!read(wrong,2,false));
    CHECK(read(permit,2,true)&&!t.net.id()&&!t.net.is_ready());
    auto replacement=sample(.5f);CHECK(replacement&&replacement->x==3.25f); // no blending across save/lifetime
    t.mark("rebound");return 0;
}
}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;
    int result=2;
    {
        static char ini[]="[test_stalker]\nclass = AI_STL\nmax_item_mass = 35\nef_creature_type = 1\n"
            "going_speed = 2\nterrain = 0,0,0,0\nMaxHealthValue = 1\neye_range = 40\n"
            "[monsters_common]\nstay_after_death_time_interval = 1\n[script]\ncurrent_server_entity_version = 1\n";
        IReader reader(ini,sizeof(ini)-1);CInifile cfg(&reader);pSettings=&cfg;g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        {
            CMemoryWriter bytes;graph_fixture(bytes);IReader graph_reader(bytes.pointer(),bytes.size());
            CGameGraph graph(graph_reader);Trial t;auto port=static_cast<unsigned short>(std::stoul(argv[2]));
            if(std::string(argv[1])=="host")result=run_host(t,graph,port);
            if(std::string(argv[1])=="guest")result=run_guest(t,graph,port);
        }
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }
    Memory._destroy();
    if(!result)std::cout<<"NATIVE_TWO_PROCESS_ENET_STALKER_OK "<<argv[1]<<"\n";
    return result;
}
