// Genuine native CSE, xrServer stock registry and independent prepared
// xrClientData owner; the pending ENet guest is NEVER made Ready.
#include "StdAfx.h"
#include "native_guest_registry.hpp"
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "object_factory.h"
#include <chrono>
#include <cstdio>
#include <thread>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
using namespace oxrmp;
using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::fprintf(stderr,"native guest registry line %d: %s\n",__LINE__,#b);return false;}}while(false)
// The native compressor asks for game mode during cold server construction.
// Supply only this answer, with no frontend or native transport initialized.
bool IsGameTypeSingle() noexcept{
    if(!GEnv.isDedicatedServer||g_pGameLevel||g_actor||g_ai_space||GEnv.ScriptEngine)std::abort();
    return true;
}
namespace {
constexpr auto fixture_class=xray::make_clsid("OX_GREG ");
struct NoFactory final:CObjectItemAbstract{
    NoFactory():CObjectItemAbstract(fixture_class,"guest_registry_actor"){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{std::abort();}
    CSE_Abstract* server_object(LPCSTR)const override{std::abort();}
};
struct Catalog final:CObjectFactory {void enable(){add(xr_new<NoFactory>());}};
}
namespace oxrmp::native_guest {
// Access-only friend staged in the test header, no change to xrServer layout.
class Fixture final:private xrServer{
    xrClientData local_,candidate_;
    lifetime::Owner candidate_lifetime_;
    CSE_ALifeCreatureActor story_{resident::stock_actor_section()};
    struct Graph final:CALifeGraphRegistry{explicit Graph(CSE_ALifeCreatureActor* s){m_actor=s;}}graph_{&story_};
    unsigned unexpected_=0;
public:
    Fixture(){
        game=nullptr;local_.server=this;local_.ID.set(1);local_.flags.bLocal=true;local_.flags.bConnected=true;
        candidate_.server=this;candidate_.ID.set(91);candidate_.flags.bLocal=false;candidate_.flags.bConnected=false;
        candidate_.net_PassUpdates=FALSE;SV_Client=&local_;
        net_players.AddNewClient(&local_);net_players.AddNewClient(&candidate_);
        story_.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);story_.m_bALifeControl=true;story_.m_wVersion=SPAWN_VERSION;
        story_.ID=PerformIDgen(u16(-1));story_.owner=&local_;local_.owner=&story_;entities.emplace(story_.ID,&story_);
    }
    ~Fixture(){
        if(candidate_.owner||entities.size()!=1||ID_to_entity(story_.ID)!=&story_||local_.owner!=&story_)std::terminate();
        entities.erase(story_.ID);FreeID(story_.ID,0);story_.owner=nullptr;
        net_players.FindAndEraseClient([this](IClient* c){return c==&candidate_;});
        net_players.FindAndEraseClient([this](IClient* c){return c==&local_;});
        local_.owner=nullptr;local_.server=candidate_.server=nullptr;SV_Client=nullptr;
    }
    xrServer& server(){return *this;}
    xrClientData& host(){return local_;}
    xrClientData& candidate(){return candidate_;}
    lifetime::Mark candidate_mark()const{return candidate_lifetime_.mark();}
    CSE_ALifeCreatureActor& story(){return story_;}
    bool stable()const{
        return graph_.actor()==&story_&&story_.owner==&local_&&local_.owner==&story_&&
            !candidate_.net_Ready&&!candidate_.net_Accepted&&!candidate_.flags.bConnected&&!unexpected_&&
            !g_actor&&!g_pGameLevel&&!g_ai_space;
    }
    std::size_t count(){return GetEntitiesNum();}
    bool stock_ok(){
#ifdef DEBUG
        if(!verify_entities())return false;
#endif
        return stable()&&ID_to_entity(story_.ID)==&story_&&ID_to_client(candidate_.ID)==&candidate_;
    }
private:
    void SendBroadcast(ClientID,NET_Packet&,u32)override{++unexpected_;}
    void SendTo_LL(ClientID,void*,u32,u32,u32)override{++unexpected_;}
};
}
namespace {
bool run(){
    using namespace native_guest;
    using namespace observer_control;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"native-guest-registry"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    constexpr std::uint64_t epoch=71;
    const personal::Guid campaign{700,414};
    const auto member=personal::bind_guest(profile,campaign,{5,17}),other=personal::bind_guest(profile,campaign,{5,18});
    CHECK(member&&other);
    Endpoint host,guest,unpaired;std::uint16_t port=46650;while(port<46750&&!host.listen_dropin(port,profile,825))++port;
    CHECK(port<46750&&host.ready()&&host.enable_observer_control_host());
    EnvironmentState sky;sky.level=level;sky.revision=1;sky.cycle="mist";sky.frame_key={77,78};
    CHECK(host.observe_environment(sky)&&host.publish_agent_scan(true,{})&&host.observe_journal({}));
    bootstrap::BaselineId base{epoch,level,821,45000,1};
    CHECK(host.publish_dropin(profile,campaign,base)&&guest.connect_dropin(port,profile,"127.0.0.1",true,true,true));
    Fixture stock;int scene;Scope scope{&stock.server(),&scene,&stock.story(),epoch,host.ground_generation(),level};
    CHECK(stock.stock_ok()&&stock.count()==1);
    Fvector v[4];v[0].set(-3,0,-3);v[1].set(3,0,-3);v[2].set(3,0,3);v[3].set(-3,0,3);
    CDB::TRI tri[2]{};const unsigned faces[2][3]={{0,1,2},{0,2,3}};
    for(unsigned i=0;i<2;++i)for(unsigned j=0;j<3;++j)tri[i].verts[j]=faces[i][j];
    CDB::MODEL mesh;mesh.build(v,4,tri,2);Fbox bounds;bounds.vMin.set(-3,-.1f,-3);bounds.vMax.set(3,3,3);
    Book<resident::Body> bodies;
    auto pump=[&]{
        host.poll();if(guest.active())guest.poll();if(unpaired.active())unpaired.poll();host.enable_observer_actions_host(*member);
        const auto links=host.observer_control_links();bodies.sync(scope,links,[&](const Link&){
            Fvector at;at.set(1,0,1);auto b=resident::Body::at_host(at,fixture_class);
            return b&&b->drive(mesh,bounds,{0,0,9000,-500},0.f)?std::move(b):nullptr;
        });
        for(std::size_t i=0;i<links.size;++i)if(auto l=bodies.lease(links.members[i].offer.token)){
            host.arm_observer_control(*l);
            bodies.observe(*l,[&](auto& b){auto p=b.walk_pose();return p&&host.publish_observer_feedback(*l,*p,b.walk_pitch());});
        }
    };
    auto wait=[&](auto f){auto end=steady_clock::now()+seconds(5);do{pump();if(f())return true;std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);return false;};
    CHECK(wait([&]{return guest.dropin_snapshot_complete();}));const auto offer=guest.dropin_offer();CHECK(offer&&guest.request_observer_control(*offer));
    CHECK(wait([&]{return bool(guest.observer_control_view(*offer));}));const auto lease=bodies.lease(offer->token);CHECK(lease);
    bool allow=true,reject_post=false;unsigned actual_rollback_checks=0,native_reads=0;
    auto seed=[&](const Lease& l){std::optional<Registry::Seed> p;bodies.observe(l,[&](auto& b){if(auto a=b.walk_pose())p=Registry::Seed{*a,b.walk_pitch()};return bool(p);});return p;};
    auto make_registry=[&]{return std::make_unique<Registry>(host,stock.server(),stock.story(),stock.host(),scope,
        [&]{++native_reads;return allow&&stock.stable();},
        [&](u16 id){ // This callback makes rollback exercise an actually inserted stock object.
            if(reject_post&&stock.server().ID_to_entity(id)){++actual_rollback_checks;return false;}
            return true; // fixture has no ALife registry; production must prove actual absence
        },
        seed);};
    auto registry=make_registry();
    CHECK(!registry->create(*lease,*member,stock.candidate(),stock.candidate_mark())); // not paired
    CHECK(!registry->create(*lease,*member,stock.candidate(),{}));
    CHECK(guest.request_observer_pairing(*offer,*member)&&wait([&]{return guest.observer_pairing_ready(*offer);}));
    CHECK(!registry->create(*lease,*member,stock.candidate(),{}));
    // A replacement Registry in the same process must not prepare a second
    // authoritative native row while the original owner domain is alive.
    {
        Registry competing(host,stock.server(),stock.story(),stock.host(),scope,[&]{return stock.stable();},[](u16){return true;},seed);
        CHECK(!competing.create(*lease,*member,stock.candidate(),stock.candidate_mark()));
    }
    CHECK(stock.count()==1&&!stock.candidate().owner);
    CHECK(!registry->create(*lease,*other,stock.candidate(),stock.candidate_mark())&&!registry->create(*lease,*member,stock.host(),stock.candidate_mark()));
    reject_post=true;CHECK(!registry->create(*lease,*member,stock.candidate(),stock.candidate_mark())&&actual_rollback_checks==1&&stock.count()==1&&
        !stock.candidate().owner&&stock.stock_ok());
    reject_post=false;auto h=registry->create(*lease,*member,stock.candidate(),stock.candidate_mark());
    CHECK(h&&stock.count()==2&&stock.stock_ok());
    auto actual=registry->resolve(*h,*lease,*member);
    CHECK(actual&&actual->id==h->id()&&actual->native_client==91&&actual->body.position[0]==100&&actual->body.position[2]==100&&actual->body.yaw==9000&&actual->pitch==-500&&actual->birth&&actual->offer==offer->token&&actual->member==member->player()&&actual->world==scope.world);
    // A real native proof is still refused on the older optional NPS9 mode.
    auto first_proof=registry->evidence(*h,*lease,*member);CHECK(first_proof&&host.enable_native_guest_actor_host());
    const auto old_body=guest.observer_control_view(*offer);CHECK(old_body);const auto old_grant=old_body->grant_serial;
    CHECK(!host.publish_guest_actor(*first_proof)&&!guest.native_guest_actor_view(*offer,*member,old_grant));
    bool worker_denied=false;std::thread worker([&]{worker_denied=!registry->resolve(*h,*lease,*member)&&!registry->retire(*h)&&registry->reap()==0;});worker.join();
    CHECK(worker_denied&&registry->resolve(*h,*lease,*member));
    auto* registered=dynamic_cast<CSE_ALifeCreatureActor*>(stock.server().ID_to_entity(h->id()));
    CHECK(registered&&registered==stock.candidate().owner&&registered->owner==&stock.candidate()&&registered!=&stock.story()&&
          !registered->m_bALifeControl&&!registered->m_bDirectControl&&!registered->can_save()&&!registered->net_Ready&&
          !registered->s_flags.is(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER)&&registered->m_wVersion==SPAWN_VERSION);
    CALifeObjectRegistry isolated(nullptr);isolated.objects().emplace(h->id(),registered);
    CMemoryWriter bytes;isolated.save(bytes);isolated.objects().erase(h->id());
    IReader saved(bytes.pointer(),bytes.size());CHECK(saved.find_chunk(OBJECT_CHUNK_DATA)==sizeof(u32)&&saved.r_u32()==0);
    CHECK(!registry->resolve(*h,*lease,*other)&&!registry->create(*lease,*member,stock.candidate(),stock.candidate_mark())&&host.sync_members().empty()&&!guest.id()&&!guest.is_ready());
    host.fence_dropin();
    CHECK(!lease->alive()&&!registry->resolve(*h,*lease,*member)&&registry->reap()==1&&stock.count()==1&&!stock.candidate().owner&&stock.stock_ok());
    CHECK(!registry->retire(*h)&&!registry->create(*lease,*member,stock.candidate(),stock.candidate_mark()));
    CHECK(wait([&]{return !guest.dropin_offer();})&&!host.publish_guest_actor(*first_proof));
    // Reconnect with the separate NPSB native-preparation opt-in. NPSA remains
    // visual-only; native preparation without actions is refused.
    guest.close();host.disable_native_guest_actor_host();
    CHECK(!guest.connect_dropin(port,profile,"127.0.0.1",true,true,false,false,true));
    CHECK(!guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,true,true));
    CHECK(guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    CHECK(unpaired.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true));
    ++base.generation;++base.receipt;++sky.revision;
    CHECK(wait([&]{return host.observe_environment(sky);})&&host.publish_agent_scan(true,{})&&host.publish_dropin(profile,campaign,base));
    CHECK(wait([&]{return guest.dropin_snapshot_complete()&&unpaired.dropin_snapshot_complete();}));auto next=guest.dropin_offer();const auto other_offer=unpaired.dropin_offer();
    CHECK(next&&other_offer&&!bootstrap::same(*offer,*next)&&guest.request_observer_control(*next)&&unpaired.request_observer_control(*other_offer)&&
          wait([&]{return bool(guest.observer_control_view(*next))&&bool(unpaired.observer_control_view(*other_offer));}));
    const auto fresh=bodies.lease(next->token);CHECK(fresh&&guest.request_observer_pairing(*next,*member)&&wait([&]{return guest.observer_pairing_ready(*next);}));
    CHECK(unpaired.request_observer_pairing(*other_offer,*member)); // duplicate same local member is refused
    auto h2=registry->create(*fresh,*member,stock.candidate(),stock.candidate_mark());CHECK(h2&&!registry->resolve(*h,*fresh,*member)&&registry->resolve(*h2,*fresh,*member));
    auto proof=registry->evidence(*h2,*fresh,*member);CHECK(proof&&!host.publish_guest_actor(*proof)&&host.enable_native_guest_actor_host());
    auto own_view=[&](const bootstrap::Offer& o){
        const auto own=guest.observer_control_view(o);
        return own?guest.native_guest_actor_view(o,*member,own->grant_serial):std::nullopt;
    };
    CHECK(wait([&]{host.publish_guest_actor(*proof);return bool(own_view(*next));}));
    const auto own=own_view(*next);auto expected=registry->resolve(*h2,*fresh,*member);
    CHECK(own&&expected&&native_guest_actor::same_identity(*own,*expected)&&own->body==expected->body&&own->pitch==expected->pitch);
    CHECK(!guest.native_guest_actor_view(*next,*other,own->grant)&&!guest.native_guest_actor_view(*offer,*member,own->grant)&&
          !guest.native_guest_actor_view(*next,*member,own->grant+1));
    const auto other_body=unpaired.observer_control_view(*other_offer);CHECK(other_body);const auto other_grant=other_body->grant_serial;
    CHECK(!unpaired.observer_pairing_ready(*other_offer)&&!unpaired.native_guest_actor_view(*other_offer,*member,other_grant));
    // Stop supplying native observations while continuing both ENet links.
    // Poll must not re-read a cached native registry pointer or keep a stale
    // descriptor alive. This exact grant cannot revive after its withdrawal.
    const auto reads=native_reads;auto until=steady_clock::now()+milliseconds(550);
    while(steady_clock::now()<until){pump();std::this_thread::sleep_for(milliseconds(2));}
    CHECK(native_reads==reads&&guest.observer_pairing_ready(*next)&&!own_view(*next)&&!host.publish_guest_actor(*proof));
    CHECK(registry->retire(*h2)&&!registry->resolve(*h2,*fresh,*member)&&!registry->create(*fresh,*member,stock.candidate(),stock.candidate_mark())&&stock.stock_ok());
    // Native owner can only stage a successor from a genuinely fresh Offer.
    unpaired.close();host.fence_dropin();CHECK(wait([&]{return !guest.dropin_offer();}));
    auto publish_next=[&]{
        ++base.generation;++base.receipt;++sky.revision;
        return wait([&]{return host.observe_environment(sky);})&&host.publish_agent_scan(true,{})&&host.publish_dropin(profile,campaign,base);
    };
    CHECK(publish_next()&&wait([&]{return guest.dropin_snapshot_complete();}));auto last=guest.dropin_offer();
    CHECK(last&&guest.request_observer_control(*last)&&wait([&]{return bool(guest.observer_control_view(*last));}));
    const auto final=bodies.lease(last->token);CHECK(final&&guest.request_observer_pairing(*last,*member)&&wait([&]{return guest.observer_pairing_ready(*last);}));
    auto h3=registry->create(*final,*member,stock.candidate(),stock.candidate_mark());
    CHECK(h3&&registry->resolve(*h3,*final,*member)&&!registry->resolve(*h2,*final,*member));
    auto proof3=registry->evidence(*h3,*final,*member);CHECK(proof3&&wait([&]{host.publish_guest_actor(*proof3);return bool(own_view(*last));}));
    const auto last_view=own_view(*last);CHECK(last_view&&!own_view(*next)&&!host.publish_guest_actor(*proof));
    // Retire actual CSE before destroying its native client; weak-source
    // withdrawal follows even if nobody calls publish again.
    registry.reset(); // destroy the actual native Registry before its client/server
    CHECK(stock.count()==1&&!stock.candidate().owner&&stock.stock_ok());
    CHECK(!host.publish_guest_actor(*proof3)&&wait([&]{return guest.observer_pairing_ready(*last)&&!own_view(*last);}));
    registry=make_registry();
    // A replacement Registry must not mint another native actor from a
    // previously claimed, still-live original body grant.
    CHECK(!registry->create(*final,*member,stock.candidate(),stock.candidate_mark()));
    host.fence_dropin();CHECK(wait([&]{return !guest.dropin_offer();})&&publish_next()&&wait([&]{return guest.dropin_snapshot_complete();}));
    auto end=guest.dropin_offer();CHECK(end&&guest.request_observer_control(*end)&&wait([&]{return bool(guest.observer_control_view(*end));}));
    auto end_lease=bodies.lease(end->token);CHECK(end_lease&&guest.request_observer_pairing(*end,*member)&&wait([&]{return guest.observer_pairing_ready(*end);}));
    auto h4=registry->create(*end_lease,*member,stock.candidate(),stock.candidate_mark());CHECK(h4);
    auto proof4=registry->evidence(*h4,*end_lease,*member);CHECK(proof4&&wait([&]{host.publish_guest_actor(*proof4);return bool(own_view(*end));}));
    const auto end_view=own_view(*end);CHECK(end_view&&end_view->birth>last_view->birth);
    CHECK(host.sync_members().empty()&&!guest.id()&&!guest.is_ready()&&!guest.ready());
    guest.close();CHECK(wait([&]{return !end_lease->alive();}));
    CHECK(!registry->resolve(*h4,*end_lease,*member)&&registry->reap()==1&&stock.count()==1&&!stock.candidate().owner&&stock.stock_ok());
    CHECK(!host.publish_guest_actor(*proof4)&&!guest.native_guest_actor_view(*end,*member,1));
    std::puts("NATIVE_GUEST_REGISTRY_OK: actual CSE/id/owner + exact own NPSB descriptor; legacy/duplicate refusal, expiry/withdraw/fence/reconnect, no gameplay Ready");
    return true;
}
}
int main(){
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    bool ok=false;{
        static char config[]="[actor]\nclass=OX_GREG\nef_creature_type=1\nmax_item_mass=35\ncustom_data=not-mounted-in-this-fixture\n";
        IReader reader(config,sizeof(config)-1);CInifile settings(&reader);pSettings=&settings;
        auto* cat=xr_new<Catalog>();g_object_factory=cat;cat->enable();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        ok=run();
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }Memory._destroy();return ok?0:1;
}
