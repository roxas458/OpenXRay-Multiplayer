// The real pinned registry, CSE, binary game graph, read-only capture and
// registered stock remove(). A fixture supplies one registry membership and
// exact verified host writer facts; no retail AI startup or remote actor.
#include "alife_object_registry.cpp"
#include "object_factory.h"
#include "bridge.hpp"
#include "menu_session.hpp"
#include "dropin_authority_transport.hpp"
#include "environment_transport.hpp"
#include "oxrmp/endpoint.hpp"
#include "host_snapshot_route.hpp"
#include <thread>
#include <iostream>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::cerr<<"stock observation "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct OneOwner {
    xrClientData* host;CSE_Abstract* member;
    IClient* GetServerClient(){return host;}
    CSE_Abstract* ID_to_entity(u16 id){return member&&member->ID==id?member:nullptr;}
};
int run(){
    xrGUID guid{{21,22}};Fvector pos{};pos.set(0,0,0);CMemoryWriter w;
    w.w_u8(XRAI_CURRENT_VERSION);w.w_u16(1);w.w_u32(0);w.w_u32(0);w.w(&guid,sizeof(guid));w.w_u8(1);
    w.w_stringZ("fixture");w.w_fvector3(pos);w.w_u8(4);w.w_stringZ("fixture");w.w(&guid,sizeof(guid));
    w.w_fvector3(pos);w.w_fvector3(pos);w.w_u32((42u<<8)|4u);
    for(unsigned j=0;j<GameGraph::LOCATION_TYPE_COUNT;j++)w.w_u8(0);
    w.w_u32(0);w.w_u32(0);w.w_u8(0);w.w_u8(0);w.w_u32(0);
    IReader r(w.pointer(),w.size());CGameGraph graph(r);
    const party_profile::World world{{11,12},{21,22}};
    const Profile profile{Game::call_of_pripyat,"openxray16:fixture",party_profile::manifest(world,"lab"),wire_version};
    std::uint16_t port=38471;Endpoint finder;
    while(port<38571&&!finder.listen(port,profile))++port;
    CHECK(port<38571);finder.close();
    menu_session::Settings config;config.shared_campaign=true;config.role=menu_session::Role::host;config.port=port;menu_session::select(config);
    const float position[]{1,2,3},look[]{0,0,1};const auto tick=[&]{
        native::submit_stock_probe(stock_probe::current());
        native::tick([](const char*){},"fixture",position,look,0,1,Motion::idle,Direction::forward,false,"actors/test",{},1.f,{},world);
    };
    tick();CHECK(native::is_host()&&native::campaign_manifest()==profile.manifest);
    struct Stop {~Stop(){native::stop();}} cleanup;
    const registry_origin::Scope scope{world,{81,82},{native::connection_epoch(),campaign_level_id(profile.adapter),73,1024,5}};
    CALifeObjectRegistry stock(nullptr);
    CSE_ALifeHumanStalker npc("test_stalker");npc.ID=24;npc.ID_Parent=UINT16_MAX;npc.ID_Phantom=UINT16_MAX;npc.m_tSpawnID=99;
    npc.m_story_id=UINT32_MAX;npc.m_bOnline=true;npc.m_tGraphID=0;npc.m_tNodeID=42;npc.set_health(.625f);
    npc.o_Position.set(1,2,3);npc.o_model=.25f;npc.o_torso.yaw=.75f;npc.o_torso.pitch=-.5f;npc.o_torso.roll=.125f;npc.s_flags.assign(0);
    xrClientData host;host.net_Accepted=TRUE;host.flags.bLocal=TRUE;npc.owner=&host;
    const auto cls=npc.m_tClassID;
    OneOwner owner{&host,&npc};
    namespace d=origin::detail;auto& state=d::book();
    const auto seed=[&](registry_origin::Scope at){
        const auto& base=at.base;origin::WriterPass serial(true);d::start(&stock,d::Phase::writer);
        d::append(&stock,npc.ID,1,d::Phase::writer,[&]{return registry_origin::Row{1,npc.ID,npc.m_tSpawnID,AgentKind::stalker,cls,"test_stalker"};});
        d::finish(&stock,1,d::Phase::writer);
        return origin::writer_verified(world,base.epoch,base.level,base.generation,base.receipt,base.byte_count,1)&&
               origin::capture_verified(profile,world,scope.campaign,base);
    };
    const auto sample=[&]{
        std::lock_guard<std::mutex> guard(state.mutex);
        stock_probe::detail::capture_locked(state,graph,npc,[&](const auto& c){return host_stalker::detail::checked(owner,graph,npc,c);});
    };
    CHECK(!stock_probe::current());CHECK(seed(scope));
    npc.m_tSpawnID++;sample();CHECK(!stock_probe::current());npc.m_tSpawnID--;
    host.net_Accepted=FALSE;sample();CHECK(!stock_probe::current());host.net_Accepted=TRUE;
    sample();auto found=stock_probe::current();
    CHECK(found&&found->row.ordinal==1&&found->row.entity==24&&found->row.section=="test_stalker"&&found->row.values[7]==.625f);
    CHECK(!stock_probe::detail::current_at(stock_probe::detail::Clock::now()+std::chrono::seconds(3)));
    CHECK(found->source.world==world&&found->source.base==scope.base&&found->source.campaign==scope.campaign);
    EnvironmentState sky;sky.level=scope.base.level;sky.revision=1;sky.cycle="mist";sky.frame_key={22,29};
    CHECK(native::observe_environment(sky)&&native::publish_agent_scan(true,{})&&native::observe_journal({}));
    Endpoint guest,second;CHECK(guest.connect_dropin(port,profile)&&second.connect_dropin(port,profile));native::stage_dropin_base(profile,scope.campaign,scope.base);
    const auto publication=native::canonical_journal_scope();CHECK(publication&&native::observe_canonical_journal(*publication,{}));
    auto wait=[&](auto ok){const auto end=std::chrono::steady_clock::now()+std::chrono::seconds(3);
        do{sample();tick();guest.poll();second.poll();if(ok())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        while(std::chrono::steady_clock::now()<end);return false;};
    CHECK(wait([&]{return guest.dropin_snapshot_complete()&&second.dropin_snapshot_complete();}));
    CHECK(guest.subscribe_entity()&&second.subscribe_entity());
    CHECK(wait([&]{return guest.entity_view()&&second.entity_view();}));
    // These are actual per-recipient tickets over two distinct native-bridge
    // ENet connections; never cast or promote their IDs to gameplay members.
    auto left=guest.dropin_offer(),right=second.dropin_offer();
    CHECK(left&&right&&left->token.peer!=right->token.peer&&left->token.serial!=right->token.serial);
    namespace hr=host_snapshot_route;
    auto ls=std::make_shared<hr::Link>();auto rs=std::make_shared<hr::Link>();hr::Host router;
    CHECK(router.install(left->token.session,profile,found->source));
    if(left->token.serial<right->token.serial){CHECK(router.bind(ls,*left)&&router.bind(rs,*right));}
    else{CHECK(router.bind(rs,*right)&&router.bind(ls,*left));}
    auto native_capture=router.capture();CHECK(native_capture);
    auto lv=router.for_peer(ls,*native_capture),rv=router.for_peer(rs,*native_capture);CHECK(lv&&rv);
    CHECK(guest.entity_view()->token==lv->offer().token&&second.entity_view()->token==rv->offer().token);
    CHECK(router.still_current(ls,*lv)&&!router.still_current(rs,*lv));
    bool seen=false;
    CHECK(router.visit(rs,*rv,[&](const auto& to,const auto& row){seen=to==right->token&&row.entity==npc.ID&&row.values[7]==.625f;}));
    CHECK(seen);
    CHECK(wait([&]{return guest.entity_view()&&guest.entity_view()->row.values[7]==.625f;}));
    npc.set_health(.375f);npc.o_Position.x=12.5f;
    CHECK(wait([&]{return guest.entity_view()&&guest.entity_view()->row.values[7]==.375f&&guest.entity_view()->row.values[0]==12.5f;}));
    CHECK(wait([&]{return second.entity_view()&&second.entity_view()->row.values[7]==.375f;}));
    CHECK(!router.still_current(ls,*lv)&&!router.still_current(rs,*rv)); // delayed pose cannot escape on either socket
    CHECK(!guest.is_ready()&&!guest.id()&&!second.is_ready()&&!second.id());
    // Erasure/recycling from the actual patched stock registry withdraws this
    // exact save ordinal, even if a freshly constructed CSE copies its number.
    stock.objects().emplace(npc.ID,nullptr);stock.remove(npc.ID);CHECK(!stock_probe::current());sample();CHECK(!stock_probe::current());
    CHECK(wait([&]{return !guest.entity_view()&&!second.entity_view();})&&!router.capture());
    auto next=scope;next.base.generation++;next.base.receipt++;CHECK(seed(next));sample();
    auto again=stock_probe::current();CHECK(again&&again->source.base==next.base);
    origin::scene_gone(npc.ID);CHECK(!stock_probe::current());
    // Re-verifying the exact same bytes in a later registry writer does not
    // license cached observations or a different incarnation in the old stream.
    CHECK(seed(next));CHECK(!stock_probe::current());sample();CHECK(!stock_probe::current());
    auto third=next;++third.base.generation;++third.base.receipt;CHECK(seed(third));sample();CHECK(stock_probe::current());
    origin::invalidate();CHECK(!stock_probe::current());
    std::cout<<"NATIVE_STOCK_STALKER_SOURCE_OK: actual CSE, pinned graph, detached capture, accepted owner, exact save ordinal, real native bridge + ENet + stock remove + fresh epoch\n";
    return 0;
}
int main(){
    Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;
    setenv("OXRMP_LOCAL_DROPIN","1",1);setenv("OXRMP_MANIFEST","lab",1);setenv("OXRMP_LOCAL_DROPIN_DIR",".",1);int result;
    {
        static char ini[]="[test_stalker]\nclass = AI_STL\nmax_item_mass = 35\nef_creature_type = 1\ngoing_speed = 2\nterrain = 0,0,0,0\nMaxHealthValue = 1\neye_range = 40\n[monsters_common]\nstay_after_death_time_interval = 1\n[script]\ncurrent_server_entity_version = 1\n";
        IReader reader(ini,sizeof(ini)-1);CInifile cfg(&reader);pSettings=&cfg;g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        result=run();
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }
    Memory._destroy();return result;
}
