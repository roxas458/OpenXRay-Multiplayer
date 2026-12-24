// Actual stock CSE constructors, local synthetic INI, no playable frontend.
#include "StdAfx.h"
#include "resident_actor.hpp"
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
        }
        first.reset();second.reset();if(g_actor||g_pGameLevel||g_ai_space)rc=6;
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();
    if(!rc)std::puts("NATIVE_HOST_RESIDENT_OK: distinct non-saving CSEs, stock swept geometry blocks wall/ledge, host pose replaces peer report; two actual ENet guests receive distinct native poses");
    else std::fprintf(stderr,"NATIVE_HOST_RESIDENT_FAILED: check %d\n",rc);
    return rc;
}
