// Isolated stock xrServer + class catalog + bounded ENet loopback connections.
// No game level, control actor, game data files, Lua, save or published actor.
#include "StdAfx.h"
#include "companion_factory_server.hpp"
#include "object_factory.h"
#include <chrono>
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
// The stock compressor constructor queries the frontend's game mode even for a
// server which will never send. No frontend or persistent renderer/sound exists
// in this executable. Supply exactly that one query under the cold-only guard;
// the real compressor, xrServer, entity registry/IDs and CSE factories still run.
static unsigned mode_queries=0;
bool IsGameTypeSingle() noexcept {
    if(!companion_factory::cold_context())std::abort();
    ++mode_queries;return true;
}
#define CHECK(b) do{if(!(b)){std::fprintf(stderr,"cold native factory line %d: %s\n",__LINE__,#b);return 1;}}while(false)
int run(){
    using namespace std::chrono;
    namespace f=companion_factory;
    static_assert(!std::is_constructible_v<companion::LabLink>);
    static_assert(!std::is_convertible_v<f::RegistryLab::Handle,companion::Lease>);
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"factory"),wire_version};
    personal::Guid campaign{1,9},story{3,5};const auto fox=*personal::bind_guest(p,campaign,{4,7}),raven=*personal::bind_guest(p,campaign,{8,9});
    Endpoint host,one,two;std::uint16_t port=38510;while(port<38540&&!host.listen(port,p))++port;
    CHECK(port<38540&&host.ready()&&one.connect(port,p)&&two.connect(port,p));
    auto wait=[&](auto fn){auto end=steady_clock::now()+seconds(4);do{
        host.poll();for(auto* g:{&one,&two})if(g->active())for(const auto& m:g->poll())if(m.kind==Kind::welcome)g->ready();
        if(fn())return true;
        std::this_thread::sleep_for(milliseconds(2));
    }while(steady_clock::now()<end);return false;};
    CHECK(wait([&]{return host.sync_members().size()==2;}));CHECK(host.companion_configure(campaign,story));
    auto a=host.companion_lab_link(one.id(),fox);CHECK(a&&!host.companion_lab_link(two.id(),fox));
    auto b=host.companion_lab_link(two.id(),raven);CHECK(b);
    CHECK(!g_pGameLevel&&!g_actor);
    CHECK(!F_entity_Create("oxrmp_companion",true)&&!object_factory().client_object(f::cls));
    // Known class but wrong config must reject before any factory constructor.
    auto* cfg=pSettings;static char bad[]="[oxrmp_companion]\nclass=OX_COLD\nmax_item_mass=35\nef_creature_type=1\ncustom_data=blocked.ltx\n";
    IReader r2(bad,sizeof(bad)-1);CInifile badCfg(&r2);pSettings=&badCfg;
    CHECK(!f::RegistryLab::open(host,*a,fox)&&!F_entity_Create("oxrmp_companion",true));pSettings=cfg;
    CHECK(!f::RegistryLab::open(one,*a,fox)&&!f::RegistryLab::open(host,*a,raven));
    auto lab=f::RegistryLab::open(host,*a,fox);CHECK(lab&&lab->story_intact()&&lab->entity_count()==1);
    CHECK(!f::RegistryLab::open(host,*b,raven)&&!F_entity_Create("oxrmp_companion",true));
    auto h=lab->create(*a,fox),j=lab->create(*b,raven);CHECK(h&&j&&h->id()!=j->id());
    CHECK(lab->contains(*h)&&lab->contains(*j)&&lab->story_intact()&&lab->entity_count()==3);
    CHECK(!lab->create(*a,fox)&&!lab->create(*b,fox)&&!lab->create(*a,raven));
    CHECK(!host.companion_lab_link(two.id(),fox));
    CHECK(!F_entity_Create("oxrmp_companion",true)&&!object_factory().client_object(f::cls));
    host.dialogue_barrier(true,true);CHECK(lab->reap()==0&&lab->contains(*h));
    host.dialogue_barrier(true);host.dialogue_barrier(false);
    CHECK(!lab->contains(*h)&&!lab->contains(*j)&&lab->reap()==2&&lab->entity_count()==1&&lab->story_intact());
    CHECK(!lab->create(*a,fox)&&!lab->retire(*h)&&!lab->retire(*j));
    a=host.companion_lab_link(one.id(),fox);CHECK(a);
    auto h2=lab->create(*a,fox);CHECK(h2&&lab->contains(*h2)&&!lab->retire(*h));
    one.close();CHECK(wait([&]{return host.sync_members().size()==1;}));
    CHECK(!lab->contains(*h2)&&lab->reap()==1&&lab->entity_count()==1&&lab->story_intact());
    CHECK(one.connect(port,p)&&wait([&]{return host.sync_members().size()==2;}));
    a=host.companion_lab_link(one.id(),fox);CHECK(a);auto h3=lab->create(*a,fox);
    CHECK(h3&&lab->contains(*h3)&&lab->retire(*h3)&&!lab->retire(*h3)&&lab->story_intact());
    h3=lab->create(*a,fox);CHECK(h3);lab.reset(); // active row destroyed before private server/owner
    lab=f::RegistryLab::open(host,*a,fox);CHECK(lab&&lab->entity_count()==1&&lab->story_intact()&&!lab->retire(*h3));
    auto h4=lab->create(*a,fox);CHECK(h4&&h4->id()==h->id()&&lab->contains(*h4)&&!lab->retire(*h));
    b=host.companion_lab_link(two.id(),raven);CHECK(b);auto j4=lab->create(*b,raven);CHECK(j4);
    auto storykit=lab->seed_story_medkit();CHECK(storykit&&!lab->seed_story_medkit()&&lab->story_intact());
    auto pack1=lab->issue_medkit(*h4,fox);CHECK(pack1&&!lab->issue_medkit(*h4,fox));
    auto pack2=lab->issue_medkit(*j4,raven);CHECK(pack2&&lab->entity_count()==6);
    CHECK(pack1->id()!=pack2->id()&&pack1->id()!=*storykit&&pack2->id()!=*storykit);
    CHECK(!lab->observe_medkit(*j4,raven,*storykit)&&!lab->observe_medkit(*h4,fox,*storykit));
    CHECK(!lab->observe_medkit(*j4,raven,pack1->id())&&!lab->observe_medkit(*h4,raven,pack1->id()));
    CHECK(lab->observe_medkit(*h4,fox,pack1->id())&&lab->observe_medkit(*j4,raven,pack2->id()));
    CHECK(!lab->consume_medkit(*j4,raven,*pack1)&&!lab->consume_medkit(*h4,raven,*pack1));
    CHECK(lab->no_guest_save_rows()&&lab->story_intact());
    auto spent=lab->consume_medkit(*h4,fox,*pack1);
    CHECK(spent&&lab->spent_for(*spent,*h4,fox)&&!lab->spent_for(*spent,*j4,raven));
    CHECK(!lab->consume_medkit(*h4,fox,*pack1)&&!lab->observe_medkit(*h4,fox,pack1->id()));
    CHECK(lab->observe_medkit(*j4,raven,pack2->id())&&lab->entity_count()==5);
    CHECK(lab->retire(*h4)&&!lab->spent_for(*spent,*h4,fox));h4=lab->create(*a,fox);
    CHECK(h4&&!lab->issue_medkit(*h4,fox)); // no extra kit for a recycled actor
    host.dialogue_barrier(true);host.dialogue_barrier(false);
    CHECK(!lab->consume_medkit(*j4,raven,*pack2)&&lab->reap()==2&&lab->entity_count()==2);
    CHECK(lab->story_intact()&&lab->no_guest_save_rows());
    lab.reset();a=host.companion_lab_link(one.id(),fox);CHECK(a);
    // A modded/quest-tagged medkit is not the fixed ordinary control section.
    static char protectedIni[]="[oxrmp_companion]\nclass=OX_COLD\nmax_item_mass=35\nef_creature_type=1\n"
        "[oxrmp_lab_story]\nclass=O_ACTOR\nmax_item_mass=35\nef_creature_type=1\n"
        "[medkit]\nclass=II_MEDKI\ninv_weight=0.3\ncost=150\nquest_item=true\n";
    IReader protectedReader(protectedIni,sizeof(protectedIni)-1);CInifile protectedCfg(&protectedReader);
    pSettings=&protectedCfg;lab=f::RegistryLab::open(host,*a,fox);CHECK(lab);
    auto guard=lab->create(*a,fox);CHECK(guard&&!lab->issue_medkit(*guard,fox)&&!lab->seed_story_medkit());
    CHECK(lab->entity_count()==2&&lab->story_intact());lab.reset();pSettings=cfg;
    a=host.companion_lab_link(one.id(),fox);b=host.companion_lab_link(two.id(),raven);CHECK(a&&b);
    lab=f::RegistryLab::open(host,*a,fox);CHECK(lab);
    auto fa=lab->create(*a,fox),rb=lab->create(*b,raven);CHECK(fa&&rb);
    auto hostStock=lab->seed_story_medkit();auto carried=lab->issue_medkit(*fa,fox);CHECK(hostStock&&carried);
    const auto fixedId=carried->id();const auto fixedCount=lab->entity_count();
    CHECK(lab->stage_position(*fa,fox,{10,0,10})&&lab->stage_position(*rb,raven,{13,0,10}));
    CHECK(!lab->stage_position(*fa,raven,{11,0,10})&& !lab->stage_position(*fa,fox,{NAN,0,0}));
    CHECK(!lab->drop_medkit(*rb,raven,*carried));
    auto drop=lab->drop_medkit(*fa,fox,*carried);CHECK(drop&&drop->id()==fixedId&&drop->instance()==carried->instance()&&lab->entity_count()==fixedCount);
    auto seen=lab->visible_ground(*rb,raven);CHECK(seen.size()==1&&seen[0].id()==fixedId&&seen[0].position()[0]==10.f);
    CHECK(!lab->observe_medkit(*fa,fox,fixedId)&&!lab->consume_medkit(*fa,fox,*carried)&&!lab->drop_medkit(*fa,fox,*carried));
    CHECK(!lab->pickup_medkit(*rb,raven,seen[0])&&!lab->cancel_drop(*rb,raven,*drop)&&lab->no_guest_save_rows());
    CHECK(lab->stage_position(*rb,raven,{80,0,10})&&lab->visible_ground(*rb,raven).empty());
    host.dialogue_barrier(true,true);CHECK(lab->visible_ground(*fa,fox).size()==1);host.dialogue_barrier(false);
    auto back=lab->cancel_drop(*fa,fox,*drop);CHECK(back&&back->id()==fixedId&&lab->visible_ground(*fa,fox).empty());
    CHECK(!lab->consume_medkit(*fa,fox,*carried)&&!lab->drop_medkit(*fa,fox,*carried)); // old possession must stay dead
    auto drop2=lab->drop_medkit(*fa,fox,*back);CHECK(drop2&&!lab->pickup_medkit(*fa,fox,*drop)); // old ground ticket
    CHECK(lab->stage_position(*rb,raven,{12.001f,0,10})&&!lab->pickup_medkit(*rb,raven,*drop2));
    CHECK(lab->stage_position(*rb,raven,{12,0,10}));
    auto received=lab->pickup_medkit(*rb,raven,*drop2);CHECK(received&&received->id()==fixedId&&received->instance()==carried->instance());
    CHECK(!lab->pickup_medkit(*fa,fox,*drop2)&&!lab->pickup_medkit(*rb,raven,*drop2)&&!lab->cancel_drop(*fa,fox,*drop2));
    CHECK(lab->entity_count()==fixedCount&&lab->observe_medkit(*rb,raven,fixedId)&&!lab->observe_medkit(*fa,fox,fixedId));
    CHECK(!lab->observe_medkit(*rb,raven,*hostStock)&&lab->story_intact());
    auto finalDrop=lab->drop_medkit(*rb,raven,*received);CHECK(finalDrop);
    two.close();CHECK(wait([&]{return host.sync_members().size()==1;}));CHECK(lab->reap()==1);
    CHECK(lab->visible_ground(*fa,fox).size()==1&&lab->story_intact()); // donor disconnected; host owns ground
    auto again=lab->pickup_medkit(*fa,fox,*finalDrop);CHECK(again&&again->instance()==carried->instance());
    CHECK(!lab->consume_medkit(*fa,fox,*carried)); // same actor and same stock item, but old custody
    auto orphan=lab->drop_medkit(*fa,fox,*again);CHECK(orphan&&lab->no_guest_save_rows());
    host.dialogue_barrier(true);host.dialogue_barrier(false);
    CHECK(!lab->pickup_medkit(*fa,fox,*orphan)&&lab->reap()==1&&lab->entity_count()==2&&lab->story_intact());
    CHECK(!g_actor&&!g_pGameLevel&&mode_queries>0);
    std::puts("cold actual ground item: unchanged stock ID, fresh ownership, 2m native distance, cancel and destructive epoch cleanup");
    std::puts("cold actual medkit: separate stock parent chains, one guest item consumed once, host item untouched, zero guest save records");
    std::puts("cold actual xrServer: canonical owner untouched; local factory -> registered CSE -> checked release/reuse, no broadcast or frontend");
    return 0;
}
int main(){
    Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;
    int result=0;
    {static char ini[]="[oxrmp_companion]\nclass=OX_COLD\nmax_item_mass=35\nef_creature_type=1\n"
           "[oxrmp_lab_story]\nclass=O_ACTOR\nmax_item_mass=35\nef_creature_type=1\n"
           "[medkit]\nclass=II_MEDKI\ninv_weight=0.3\ncost=150\n[script]\ncurrent_server_entity_version=1\n";
        IReader reader(ini,sizeof(ini)-1);CInifile cfg(&reader);pSettings=&cfg;
        g_object_factory=xr_new<CObjectFactory>(); // exact staged stock register_classes; no world/Lua init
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
