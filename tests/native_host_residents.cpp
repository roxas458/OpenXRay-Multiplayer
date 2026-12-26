// Actual stock CSE constructors, local synthetic INI, no playable frontend.
#include "StdAfx.h"
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "resident_dynamic_walk.hpp"
#include "pending_observer_reach.hpp"
#include "pending_resident_display.hpp"
#include "xrServerEntities/clsid_game.h"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstdio>
#include <thread>
#include <type_traits>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
namespace {
constexpr auto fixture_class=xray::make_clsid("OX_RESID");
struct NoSpawn final:CObjectItemAbstract{
    NoSpawn():CObjectItemAbstract(fixture_class,"resident_test_actor"){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{std::abort();}
    CSE_Abstract* server_object(LPCSTR)const override{std::abort();}
};
struct Catalog final:CObjectFactory {void enable(){add(xr_new<NoSpawn>());}};
// The CSE and collision mesh are genuine stock objects. This test attaches
// actual localhost ENet socket lifetimes to the two private native bodies.
bool linked_walk(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp;using namespace std::chrono;
    using companion_input::Move;using companion_input::BodyPose;
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"resident-native-walk"),wire_version};
    Endpoint host,a,b;std::uint16_t port=46326;
    while(port<46426&&!host.listen(port,p))++port;
    if(port==46426||!host.ready()||!a.connect(port,p)||!b.connect(port,p))return false;
    auto pump=[&](){host.poll();if(a.active())a.poll();if(b.active())b.poll();};
    auto wait=[&](auto condition){const auto end=steady_clock::now()+seconds(5);do{
        pump();if(condition())return true;std::this_thread::sleep_for(milliseconds(2));
    }while(steady_clock::now()<end);return false;};
    if(!wait([&]{return a.id()>1&&b.id()>1;})||!a.ready()||!b.ready()||
       !wait([&]{return host.resident_links().size==2&&a.ground_generation()&&b.ground_generation();}))return false;
    const auto links=host.resident_links();
    int server,scene,story;const std::uint64_t session=0x5EDE;
    resident::Book<resident::Body> book;resident::Domain d{&server,&scene,&story,session,links.world};
    std::size_t next=0;
    if(book.sync(d,links,[&](){
        Fvector born;born.set(0,.1f,links.members[next++].id==a.id()?-1.f:1.f);
        return resident::Body::at_host(born,fixture_class);
    })!=2)return false;
    const auto east=book.control_lease(a.id()),west=book.control_lease(b.id());
    if(!east||!west||!host.enable_control_host(session)||!a.request_control()||!b.request_control())return false;
    if(!wait([&]{host.arm_resident_control(*east);host.arm_resident_control(*west);return a.has_control()&&b.has_control();}))return false;
    const Move east_move{100,0,9000,0},west_move{100,0,-9000,0};
    for(unsigned n=0;n<12;++n){
        const auto due=steady_clock::now()+milliseconds(55);
        while(steady_clock::now()<due){pump();std::this_thread::sleep_for(milliseconds(2));}
        if(!a.submit_control(east_move)||!b.submit_control(west_move))return false;
        // The channel is sequenced, but retries from a previous fixed sample
        // are okay: a 50 ms host tick consumes the freshest unexpired intent.
        std::optional<Move> em,wm;
        if(!wait([&]{em=host.read_resident_control(*east);wm=host.read_resident_control(*west);
            return em&&wm&&*em==east_move&&*wm==west_move;}))return false;
        std::optional<BodyPose> pe,pw;
        if(!book.observe(east->peer(),[&](resident::Body& x){if(!x.drive(mesh,bounds,*em,.05f))return false;pe=x.walk_pose();return bool(pe);})||
           !book.observe(west->peer(),[&](resident::Body& x){if(!x.drive(mesh,bounds,*wm,.05f))return false;pw=x.walk_pose();return bool(pw);})||
           !pe||!pw||!host.publish_resident_feedback(*east,*pe)||!host.publish_resident_feedback(*west,*pw))return false;
        if(!wait([&]{const auto pa=a.resident_control_view(),pb=b.resident_control_view();return pa&&pb&&*pa==*pe&&*pb==*pw;}))return false;
    }
    const auto pa=a.resident_control_view(),pb=b.resident_control_view();
    if(!pa||!pb||pa->position[0]<58||pa->position[0]>=69||pb->position[0]>-115||
       pa->position[2]!=-100||pb->position[2]!=100||pa->health!=1000||pb->health!=1000)return false;
    const auto dead_id=a.id();a.close();
    if(!wait([&]{return !east->alive()&&host.resident_links().size==1;})||host.read_resident_control(*east)||
       host.publish_resident_feedback(*east,*pa)||book.with(dead_id,[](const resident::Body&){return true;}))return false;
    return host.resident_control_active(*west)&&book.with(west->peer(),[](const resident::Body& x){return bool(x.walk_position());});
}

}
// Pending offer lifetimes are not ordinary P1/P2 roster identities.
bool pending_bodies(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp;
    using namespace oxrmp::observer_control;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"observer-native-walk"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    lifetime::Owner one,two;
    bootstrap::BaselineId base{71,level,1,1024,1};
    bootstrap::Offer first{{991,71,2,1},profile,base,0,0,99,{88,89},bootstrap::Basis::live_after_save};
    auto second=first;second.token.peer=3;second.token.serial=2;
    Links links;links.world=3;links.size=2;
    links.members[0]={first,one.mark(),3};links.members[1]={second,two.mark(),3};
    int server,scene,story;Scope scope{&server,&scene,&story,71,3,level};
    Book<resident::Body> book;
    unsigned births=0;
    auto create=[&](const Link& l){
        ++births;Fvector pos;pos.set(0,.1f,l.offer.token.peer==2?-1.f:1.f);
        auto body=resident::Body::at_host(pos,fixture_class);
        if(!body||!body->drive(mesh,bounds,{},0.f))return std::unique_ptr<resident::Body>{};
        return body;
    };
    if(book.sync(scope,links,create)!=2||births!=2)return false;
    auto a=book.lease(first.token);auto b=book.lease(second.token);
    if(!a||!b||!a->alive()||!b->alive()||a->same_lifetime(*b))return false;
    if(!book.observe(*a,[&](resident::Body& x){
        if(!x.drive(mesh,bounds,{100,0,9000,25},.05f))return false;
        const auto p=x.walk_pose();return p&&p->position[0]==10&&x.walk_pitch()==25;})||
       !book.observe(*b,[&](resident::Body& x){const auto p=x.walk_pose();const auto q=x.walk_position();return p&&q&&p->position[0]==0&&q->z==1.f;}))return false;
    // Actual stock render broad-phase registrations, with a tiny fixture in
    // place of GPU/model-pool allocation. Presentation follows opaque body
    // lifetimes, not the numerical peer field or ordinary player roster.
    ISpatial_DB visual_space("OXRMP pending visuals");Fbox visual_bounds;
    visual_bounds.set(-12,-12,-12,12,12,12);visual_space.initialize(visual_bounds);
    struct Marker final:SpatialBase{
        explicit Marker(ISpatial_DB& space):SpatialBase(space){
            spatial.type=STYPE_RENDERABLE;spatial.sphere.P.set(0,0,0);spatial.sphere.R=.4f;spatial_register();
        }
        ~Marker()override{spatial_unregister();}
    };
    DisplayBook<Marker> display;unsigned displayed=0;
    auto model_create=[&](const std::string&){++displayed;return std::make_unique<Marker>(visual_space);};
    auto model_place=[](Marker& m,const Presentation& p){
        m.spatial.sphere.P.set(p.pose.position[0]*.01f,p.pose.position[1]*.01f,p.pose.position[2]*.01f);m.spatial_move();return true;
    };
    std::vector<Presentation> rows;
    auto add_row=[&](const Lease& l){return book.observe(l,[&](resident::Body& x){
        const auto p=x.walk_pose();if(!p)return false;rows.push_back({l,*p,false,Direction::forward});return true;
    });};
    if(!add_row(*a)||!add_row(*b)||display.sync(rows,"actors\\fixture",model_create,model_place)!=2||
       display.sync(rows,"actors\\fixture",model_create,model_place)!=2||displayed!=2||visual_space.Stats.ObjectCount!=2)return false;
    // A revoke retires the offer-specific mark, never merely an apparent ID.
    one.retire();if(a->alive()||book.observe(*a,[](resident::Body&){return true;})||
       display.sync(rows,"actors\\fixture",model_create,model_place)!=1||displayed!=2||visual_space.Stats.ObjectCount!=1)return false;
    links.members[0]=links.members[1];links.size=1;
    if(book.sync(scope,links,create)!=1||a->alive()||!b->alive()||book.observe(*a,[](resident::Body&){return true;}))return false;
    // A replacement token with the same numeric peer has a new body and
    // ownership lifetime even if a transport handle is reused.
    lifetime::Owner replacement;links.members[0].offer.token.serial=3;links.members[0].socket=replacement.mark();
    if(book.sync(scope,links,create)!=1||b->alive()||births!=3)return false;
    auto c=book.lease(links.members[0].offer.token);if(!c||!c->alive()||c->same_lifetime(*b))return false;
    rows.clear();if(!add_row(*c)||display.sync(rows,"actors\\fixture",model_create,model_place)!=1||displayed!=3||visual_space.Stats.ObjectCount!=1)return false;
    ++scope.world;if(book.sync(scope,links,create)||c->alive()||
       display.sync(rows,"actors\\fixture",model_create,model_place)||visual_space.Stats.ObjectCount)return false;
    // Pause: no new Body, but discarded scope remains retired.
    scope.world=links.world;
    if(book.sync(scope,links,create,false)||book.lease(links.members[0].offer.token)||births!=3)return false;
    unsigned rejected=0;auto refuse=[&](const Link&){++rejected;return std::unique_ptr<resident::Body>{};};
    if(book.sync(scope,links,refuse)||book.sync(scope,links,refuse)||rejected!=1)return false;
    // Matching digits are insufficient when an offer targets another level.
    ++scope.level;
    if(book.sync(scope,links,create)||book.lease(links.members[0].offer.token)||births!=3)return false;
    return !g_actor&&!g_ai_space&&!g_pGameLevel;
}

// Two actual pending observers never obtain a gameplay member ID or Ready.
// Their typed motion is executed by two stock private CSEs on a real CDB mesh.
bool pending_linked_walk(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp;using namespace std::chrono;
    using namespace oxrmp::observer_control;using companion_input::Move;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"observer-wire-walk"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    const std::uint64_t session=71;const party_profile::Guid campaign{700,414};
    bootstrap::BaselineId base{session,level,821,45000,1};
    Endpoint host,a,b;std::uint16_t port=46426;
    while(port<46526&&!host.listen_dropin(port,profile,825))++port;
    if(port==46526||!host.ready()||!host.enable_observer_control_host()||
       !a.connect_dropin(port,profile,"127.0.0.1",true,true)||!b.connect_dropin(port,profile,"127.0.0.1",true,true))return false;
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    AgentState npc;npc.id=2;npc.section=21;npc.level=level;npc.health=1000;npc.name="Fixture NPC";
    if(!host.observe_environment(sky)||!host.observe_agent(npc)||!host.publish_agent_scan(true,{{2,AgentLife::alive}})||
       !host.observe_journal({})||!host.publish_dropin(profile,campaign,base))return false;
    auto pump=[&](){host.poll();if(a.active())a.poll();if(b.active())b.poll();};
    auto wait=[&](auto condition){const auto end=steady_clock::now()+seconds(5);do{
        pump();if(condition())return true;std::this_thread::sleep_for(milliseconds(2));
    }while(steady_clock::now()<end);return false;};
    if(!wait([&]{return a.dropin_snapshot_complete()&&b.dropin_snapshot_complete();})||host.observer_control_links().size)return false;
    const auto oa=a.dropin_offer(),ob=b.dropin_offer();
    if(!oa||!ob||oa->token.peer==ob->token.peer||!a.request_observer_control(*oa)||!b.request_observer_control(*ob)||
       !wait([&]{return host.observer_control_links().size==2;}))return false;
    const auto links=host.observer_control_links();int server,scene,story;
    Scope scope{&server,&scene,&story,session,links.world,level};
    Book<resident::Body> book;
    if(book.sync(scope,links,[&](const Link& l){
        Fvector born;born.set(0,.1f,l.offer.token==oa->token?-1.f:1.f);
        auto body=resident::Body::at_host(born,fixture_class);
        if(!body||!body->drive(mesh,bounds,{},0.f))return std::unique_ptr<resident::Body>{};
        return body;
    })!=2)return false;
    auto la=book.lease(oa->token),lb=book.lease(ob->token);
    if(!la||!lb||!host.arm_observer_control(*la)||!host.arm_observer_control(*lb)||
       !wait([&]{return a.has_observer_control(*oa)&&b.has_observer_control(*ob);}))return false;
    auto publish=[&](const Lease& l){return book.observe(l,[&](resident::Body& x){
        const auto p=x.walk_pose();return p&&host.publish_observer_feedback(l,*p,x.walk_pitch());});};
    if(!publish(*la)||!publish(*lb)||!wait([&]{
        const auto va=a.observer_control_view(*oa),vb=b.observer_control_view(*ob);
        return va&&vb&&va->body.position[0]==0&&vb->body.position[0]==0&&va->body.position[2]==-100&&vb->body.position[2]==100;
    }))return false;
    const Move east{100,0,9000,125},west{100,0,-9000,-250};
    for(unsigned n=0;n<12;++n){
        const auto due=steady_clock::now()+milliseconds(55);
        while(steady_clock::now()<due){pump();std::this_thread::sleep_for(milliseconds(2));}
        if(!a.submit_observer_control(*oa,east)||!b.submit_observer_control(*ob,west))return false;
        std::optional<Move> ma,mb;
        if(!wait([&]{ma=host.read_observer_control(*la);mb=host.read_observer_control(*lb);return ma&&mb&&*ma==east&&*mb==west;}))return false;
        if(!book.observe(*la,[&](resident::Body& x){return x.drive(mesh,bounds,*ma,.05f);})||
           !book.observe(*lb,[&](resident::Body& x){return x.drive(mesh,bounds,*mb,.05f);})||!publish(*la)||!publish(*lb))return false;
        std::optional<companion_input::BodyPose> pa,pb;
        book.observe(*la,[&](resident::Body& x){pa=x.walk_pose();return bool(pa);});
        book.observe(*lb,[&](resident::Body& x){pb=x.walk_pose();return bool(pb);});
        if(!pa||!pb||!wait([&]{
            const auto va=a.observer_control_view(*oa),vb=b.observer_control_view(*ob);
            return va&&vb&&va->body==*pa&&vb->body==*pb&&va->pitch==125&&vb->pitch==-250;
        }))return false;
    }
    const auto va=a.observer_control_view(*oa),vb=b.observer_control_view(*ob);
    if(!va||!vb||va->body.position[0]<58||va->body.position[0]>=69||vb->body.position[0]>-115||
       a.id()||b.id()||a.ready()||b.ready()||a.is_ready()||b.is_ready()||!host.sync_members().empty())return false;
    host.fence_dropin();
    if(la->alive()||lb->alive()||host.observer_control_active(*la)||host.observer_control_active(*lb)||
       host.publish_observer_feedback(*la,va->body,125)||book.observe(*la,[](resident::Body&){return true;}))return false;
    if(book.sync(scope,host.observer_control_links(),[](const Link&){return std::unique_ptr<resident::Body>{};}))return false;
    return wait([&]{return !a.dropin_offer()&&!b.dropin_offer();})&&!a.observer_control_view(*oa)&&!b.observer_control_view(*ob)&&host.sync_members().empty();
}

// Actual pinned ISpatial_DB, registered bounding spheres and native CDB. No
// stock NPC assets or callback/physics construction in this fixture.
bool native_dynamic_walk(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp::resident;
    ISpatial_DB world("OXRMP private walk collision");Fbox world_bounds;
    world_bounds.set(-12,-12,-12,12,12,12);world.initialize(world_bounds);
    SpatialBase object(world),trigger(world);
    object.spatial.type=STYPE_COLLIDEABLE;object.spatial.sphere.P.set(.8f,.8f,-2.f);object.spatial.sphere.R=.23f;object.spatial_register();
    trigger.spatial.type=STYPE_RENDERABLE;trigger.spatial.sphere.P.set(.1f,.8f,-2.f);trigger.spatial.sphere.R=.8f;trigger.spatial_register();
    auto accept=[](ISpatial&){return true;};
    auto clear=[&](const Fvector& a,const Fvector& b){return dynamic_walk::allows(world,a,b,accept);};
    Fvector anchor;anchor.set(0,0,-2);
    auto body=Body::at_host(anchor,fixture_class);if(!body||!body->drive(mesh,bounds,{},0.f,clear))return false;
    const oxrmp::companion_input::Move east{100,0,9000,0};
    for(unsigned i=0;i<5;++i)if(!body->drive(mesh,bounds,east,.05f,clear))return false;
    const auto stopped=body->position().x;
    if(stopped<.1f||stopped>.25f)return false; // actual .23m native sphere and body radius + skin
    object.spatial.sphere.P.set(0,.8f,2.f);object.spatial_move();
    if(!body->drive(mesh,bounds,east,.05f,clear)||body->position().x<=stopped)return false;
    // A collidable can enter the stationary body. The next step away may
    // retreat from the overlap; a step deeper must not progress.
    object.spatial.sphere.P.set(body->position().x+.1f,.8f,-2.f);object.spatial_move();
    const auto inside=body->position().x;const oxrmp::companion_input::Move west{100,0,-9000,0};
    if(!body->drive(mesh,bounds,east,.05f,clear)||body->position().x!=inside||
       !body->drive(mesh,bounds,west,.05f,clear)||body->position().x>=inside)return false;
    object.spatial_unregister();
    // Spawn search keeps an initially overlapping body clear of local native
    // spheres and never ignores a stock blocker at its destination.
    object.spatial.sphere.P.set(0,.8f,1.f);object.spatial.sphere.R=.65f;object.spatial_register();
    anchor.set(0,0,1.f);
    auto spawn=dynamic_walk::nearby_spawn(mesh,bounds,anchor,[&](const Fvector& p){return clear(p,p);});
    if(!spawn||spawn->distance_to(anchor)<1.f||!clear(*spawn,*spawn))return false;
    object.spatial_unregister();trigger.spatial_unregister();
    // Other private bodies never enter the stock spatial DB. Their known
    // authoritative body volumes still block one another on the host.
    dynamic_walk::Reservations squad;Fvector friend_pos;friend_pos.set(.8f,0,-2.f);squad.add(friend_pos);
    anchor.set(0,0,-2.f);auto companion=Body::at_host(anchor,fixture_class);
    const auto team_clear=[&](const Fvector& a,const Fvector& b){return squad.allows(a,b);};
    if(!companion||!companion->drive(mesh,bounds,{},0.f,team_clear))return false;
    for(unsigned i=0;i<5;++i)if(!companion->drive(mesh,bounds,east,.05f,team_clear))return false;
    if(world.Stats.ObjectCount!=0||companion->position().x>.1f)return false;
    // Three independently observed private guest footprints; a fourth
    // pending movement must not pass through even one. Missing reservation
    // evidence blocks movement/spawn rather than treating an unknown peer
    // as empty space. A pre-existing overlap may retreat but not deepen.
    dynamic_walk::Reservations three;Fvector a,b,c,from,to;
    a.set(.6f,0.f,0.f);b.set(-.6f,0.f,0.f);c.set(3.f,0.f,3.f);
    if(!three.add(a)||!three.add(b)||!three.add(c)||!three.complete())return false;
    from.set(0.f,0.f,0.f);to.set(.1f,0.f,0.f);
    if(three.allows(from,to))return false;
    to.set(0.f,0.f,.1f);if(!three.allows(from,to))return false; // outward from both overlap centers
    from.set(2.f,0.f,3.f);to.set(2.4f,0.f,3.f);if(three.allows(from,to))return false;
    three.invalidate();to.set(10.f,0.f,10.f);if(three.complete()||three.allows(to,to)||three.add(to))return false;
    return world.Stats.ObjectCount==0;
}

// Actual CSE gaze, stock CDB and registered native dynamic bounds. No retail
// NPC script/actor interaction is executed by this fixture.
bool native_observer_reach(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp::resident;
    using namespace reach_geometry;
    Fvector anchor;anchor.set(0,0,-1);
    auto body=Body::at_host(anchor,fixture_class);if(!body||!body->drive(mesh,bounds,{0,0,9000,-500},0.f))return false;
    auto eye=from_body(*body);if(!eye)return false;
    Fvector foot,center;foot.set(.42f,0,-1);center.set(.42f,1.5f,-1);
    ISpatial_DB world("OXRMP pending reach");Fbox world_bounds;world_bounds.set(-12,-12,-12,12,12,12);world.initialize(world_bounds);
    auto all=[](ISpatial&){return true;};
    if(!visible(mesh,bounds,world,*eye,foot,center,all))return false;
    foot.set(1.5f,0,-1);center.set(1.5f,1.5f,-1);
    if(visible(mesh,bounds,world,*eye,foot,center,all))return false; // thin native CDB wall
    foot.set(-.42f,0,-1);center.set(-.42f,1.5f,-1);
    if(visible(mesh,bounds,world,*eye,foot,center,all))return false; // authoritative gaze points away
    foot.set(.42f,0,-1);center.set(.42f,1.5f,-1);
    SpatialBase obstruction(world);obstruction.spatial.type=STYPE_COLLIDEABLE;
    obstruction.spatial.sphere.P.set(.23f,1.53f,-1);obstruction.spatial.sphere.R=.13f;obstruction.spatial_register();
    if(visible(mesh,bounds,world,*eye,foot,center,all))return false;
    if(!visible(mesh,bounds,world,*eye,foot,center,[&](ISpatial& r){return &r!=&obstruction;}))return false;
    obstruction.spatial.sphere.P.set(.23f,1.53f,2);obstruction.spatial_move();
    if(!visible(mesh,bounds,world,*eye,foot,center,all))return false;
    obstruction.spatial_unregister();
    // Ground item on the floor: endpoint on the floor is not an intervening
    // wall; the authoritative body pitches down, rather than trusting a
    // client-supplied target position.
    if(!body->drive(mesh,bounds,{0,0,9000,-7500},0.f))return false;
    eye=from_body(*body);foot.set(.42f,0,-1);
    if(!eye||!visible(mesh,bounds,world,*eye,foot,foot,all))return false;
    foot.set(2.2f,0,-1);if(visible(mesh,bounds,world,*eye,foot,foot,all))return false;
    return world.Stats.ObjectCount==0;
}

// Actual targetless action receipt over a paired pending ENet link, evaluated
// by the same native CSE gaze and CDB reach code. The synthetic point can
// only report inspected/no_target; no retail quest or item is executed.
bool linked_native_reach(const CDB::MODEL& mesh,const Fbox& bounds){
    using namespace oxrmp;using namespace std::chrono;using namespace oxrmp::observer_control;
    using namespace oxrmp::resident;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-action-reach"),wire_version};
    const auto level=campaign_level_id(profile.adapter);const std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};const auto member=personal::bind_guest(profile,campaign,{5,17});
    Endpoint host,guest;std::uint16_t port=46526;
    while(port<46626&&!host.listen_dropin(port,profile,825))++port;
    if(!member||port==46626||!host.ready()||!host.enable_observer_control_host()||
       !guest.connect_dropin(port,profile,"127.0.0.1",true,true,true))return false;
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    AgentState npc;npc.id=2;npc.section=21;npc.level=level;npc.health=1000;
    if(!host.observe_environment(sky)||!host.observe_agent(npc)||!host.publish_agent_scan(true,{{2,AgentLife::alive}})||
       !host.observe_journal({})||!host.publish_dropin(profile,campaign,{epoch,level,821,45000,1})||!host.enable_observer_actions_host(*member))return false;
    ISpatial_DB world("OXRMP pending action reach");Fbox world_bounds;world_bounds.set(-12,-12,-12,12,12,12);world.initialize(world_bounds);
    Fvector foot,center;foot.set(.42f,0,-1);center.set(.42f,1.5f,-1);
    observer_control::Book<Body> book;int server,scene,story;unsigned calls=0;
    auto pump=[&](){
        host.poll();if(guest.active())guest.poll();
        host.enable_observer_actions_host(*member);
        const auto links=host.observer_control_links();const Scope scope{&server,&scene,&story,epoch,links.world,level};
        book.sync(scope,links,[&](const observer_control::Link&){
            Fvector at;at.set(0,0,-1);auto body=Body::at_host(at,fixture_class);
            if(!body||!body->drive(mesh,bounds,{0,0,9000,-500},0.f))return std::unique_ptr<Body>{};return body;
        });
        for(std::size_t i=0;i<links.size;++i)if(const auto l=book.lease(links.members[i].offer.token)){
            host.arm_observer_control(*l);
            book.observe(*l,[&](Body& b){
                if(!b.drive(mesh,bounds,{0,0,b.walk_yaw(),b.walk_pitch()},0.f))return false;
                const auto p=b.walk_pose();
                if(p&&host.publish_observer_feedback(*l,*p,b.walk_pitch()))
                    host.handle_observer_action(*l,[&](const personal::Binding& paired,observer_action::Kind kind)->observer_action::Outcome{
                        ++calls;if(!observer_action::same(*member,paired)||kind!=observer_action::Kind::use_nearby)return observer_action::Result::denied;
                        const auto eye=reach_geometry::from_body(b);
                        return eye&&reach_geometry::visible(mesh,bounds,world,*eye,foot,center,[](ISpatial&){return true;})?
                            observer_action::Result::inspected:observer_action::Result::no_target;
                    });
                return true;
            });
        }
    };
    auto wait=[&](auto condition){const auto end=steady_clock::now()+seconds(5);do{
        pump();if(condition())return true;std::this_thread::sleep_for(milliseconds(2));
    }while(steady_clock::now()<end);return false;};
    if(!wait([&]{return guest.dropin_snapshot_complete();}))return false;
    const auto offer=guest.dropin_offer();if(!offer||!guest.request_observer_control(*offer)||
       !wait([&]{return bool(guest.observer_control_view(*offer));})||!guest.request_observer_pairing(*offer,*member)||
       !wait([&]{return guest.observer_pairing_ready(*offer);}))return false;
    using observer_action::Kind;using observer_action::Result;
    if(!guest.submit_observer_action(*offer,Kind::use_nearby)||guest.submit_observer_action(*offer,Kind::use_nearby)||
       !wait([&]{const auto r=guest.observer_action_receipt(*offer);return r&&r->sequence==1&&r->result==Result::inspected;}))return false;
    const auto until=steady_clock::now()+milliseconds(250);
    while(steady_clock::now()<until){pump();std::this_thread::sleep_for(milliseconds(2));}
    if(calls!=1)return false;
    // The target position belongs to the local fixture, not to the packet.
    foot.set(1.5f,0,-1);center.set(1.5f,1.5f,-1);
    if(!guest.submit_observer_action(*offer,Kind::use_nearby)||!wait([&]{
        const auto r=guest.observer_action_receipt(*offer);return r&&r->sequence==2&&r->result==Result::no_target;
    })||calls!=2||guest.id()||guest.is_ready()||!host.sync_members().empty())return false;
    const auto l=book.lease(offer->token);host.fence_dropin();
    return l&&!l->alive()&&!host.observer_action_binding(*l)&&wait([&]{return !guest.dropin_offer();})&&!guest.submit_observer_action(*offer,Kind::use_nearby)&&calls==2;
}

int main(){
    using namespace oxrmp;
    static_assert(!std::is_convertible_v<resident::Body*,CSE_Abstract*>);
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    int rc=0;{
        // If constructor accidentally follows the optional normal `custom_data`
        // path it would access the nonexistent ALife/FS in this test process.
        static char config[]="[actor]\nclass=OX_RESID\nef_creature_type=1\nmax_item_mass=35\ncustom_data=not-mounted-in-this-fixture\n";
        IReader reader(config,sizeof(config)-1);CInifile settings(&reader);pSettings=&settings;
        auto* cat=xr_new<Catalog>();g_object_factory=cat;cat->enable();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        Fvector spawn;spawn.set(1,2,3);
        if(resident::Body::at_host(spawn,xray::make_clsid("WRONG   ")))rc=1;
        auto first=resident::Body::at_host(spawn,fixture_class),second=resident::Body::at_host(spawn,fixture_class);
        if(!first||!second||first==second||!first->detached()||!second->detached())rc=2;
        if(!rc){
            native::RemoteView view{};view.id=22;view.health=1000;view.position={4,5,6};view.body_yaw=1.5f;view.pose_age_s=.1;
            if(!first->present(view)||first->position().x!=4||second->position().x!=1)rc=3;
            view.position[0]=45;view.pose_age_s=3.;if(first->present(view)||first->position().x!=4)rc=4;
            view.pose_age_s=0.;view.health=0;if(first->present(view)||g_actor||g_pGameLevel||g_ai_space||pSettings!=&settings)rc=5;
        }
        // Native CDB: floor ending at x=3 and a thin vertical wall at x=1.
        // Triangles have arbitrary orientation and are never stock scene entities.
        Fvector v[8];v[0].set(-3,0,-3);v[1].set(3,0,-3);v[2].set(3,0,3);v[3].set(-3,0,3);
        v[4].set(1,0,-3);v[5].set(1,3,-3);v[6].set(1,3,0);v[7].set(1,0,0);
        CDB::TRI tri[4]{};const unsigned faces[4][3]={{0,1,2},{0,2,3},{4,5,6},{4,6,7}};
        for(unsigned i=0;i<4;++i)for(unsigned j=0;j<3;++j)tri[i].verts[j]=faces[i][j];
        CDB::MODEL mesh;mesh.build(v,8,tri,4);
        Fbox bounds;bounds.vMin.set(-3,-.1f,-3);bounds.vMax.set(3,3,3);
        Fvector foot;foot.set(0,.1f,-1);
        auto walker=resident::Body::at_host(foot,fixture_class);
        auto walker2=resident::Body::at_host(foot,fixture_class);
        if(!rc){
            // Deliberately poison the legacy presentation; first native input must
            // begin at the host-provided anchor rather than the guest report.
            native::RemoteView remote{};remote.id=5;remote.health=1;remote.position={2,0,2};remote.pose_age_s=.1;
            if(!walker||!walker2||!walker->present(remote))rc=7;
            companion_input::Move east{100,0,9000,0};
            if(!walker->drive(mesh,bounds,east,.05f)||!walker->walk_position()||
                std::abs(walker->position().x-.1f)>.005f||std::abs(walker->position().y)>.005f||
                walker2->walk_position())rc=8;
            for(int i=0;i<25&&!rc;++i)if(!walker->drive(mesh,bounds,east,.05f))rc=9;
            if(!rc&&(walker->position().x>=.69f||walker->position().x<.58f))rc=10;
            const auto prior=walker->position();
            if(walker->drive(mesh,bounds,east,10.f)||walker->drive(mesh,bounds,{101,0,0,0},.05f)||
                walker->position().distance_to(prior)>.001f)rc=11;
            remote.position={99,99,99};remote.health=1;if(!walker->present(remote)||
                remote.position[0]!=walker->position().x||remote.health!=1000)rc=12;
            // Another independent body in the open region cannot walk off the floor.
            foot.set(2.4f,0,1);auto cliff=resident::Body::at_host(foot,fixture_class);
            for(int i=0;i<25&&!rc;++i)if(!cliff||!cliff->drive(mesh,bounds,east,.05f))rc=13;
            if(!rc&&(cliff->position().x>2.69f||cliff->position().x<2.5f))rc=14;
            if(!rc&&!linked_walk(mesh,bounds))rc=15;
            if(!rc&&!pending_bodies(mesh,bounds))rc=16;
            if(!rc&&!pending_linked_walk(mesh,bounds))rc=17;
            if(!rc&&!native_dynamic_walk(mesh,bounds))rc=18;
            if(!rc&&!native_observer_reach(mesh,bounds))rc=19;
            if(!rc&&!linked_native_reach(mesh,bounds))rc=20;
        }
        first.reset();second.reset();if(g_actor||g_pGameLevel||g_ai_space)rc=6;
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_HOST_RESIDENT_OK: distinct non-saving CSEs, stock swept geometry blocks wall/ledge, host pose replaces peer report; two actual ENet guests receive distinct native poses; pending non-ready observers move distinct CSEs and fence withdraws both; native spatial blockers, companion reservations and exact pending render lifetimes; native authoritative reach and occlusion; paired targetless action native result");
    else std::fprintf(stderr,"NATIVE_HOST_RESIDENT_FAILED: check %d\n",rc);
    return rc;
}
