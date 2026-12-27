// Genuine native CSE, xrServer stock registry and independent prepared
// xrClientData owner; the pending ENet guest is NEVER made Ready.
#include "StdAfx.h"
#include "native_guest_registry.hpp"
#include "native_guest_lifecycle.hpp"
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "object_factory.h"
#include "xrCore/_quaternion.h"
#include "native_guest_game_host.hpp"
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
    unsigned unexpected_=0;bool candidate_attached_=true;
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
        if(candidate_attached_)net_players.FindAndEraseClient([this](IClient* c){return c==&candidate_;});
        net_players.FindAndEraseClient([this](IClient* c){return c==&local_;});
        local_.owner=nullptr;local_.server=candidate_.server=nullptr;SV_Client=nullptr;
    }
    xrServer& server(){return *this;}
    xrClientData& host(){return local_;}
    xrClientData& candidate(){return candidate_;}
    bool detach_candidate(){
        if(!candidate_attached_||candidate_.owner||net_players.FindAndEraseClient([this](IClient* c){return c==&candidate_;})!=&candidate_)return false;
        candidate_attached_=false;candidate_lifetime_.retire();candidate_.server=nullptr;return true;
    }
    IClient* other_stock_client(){return net_players.GetFoundClient([this](IClient* c){return c!=&local_;});}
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
        return stable()&&ID_to_entity(story_.ID)==&story_&&ID_to_client(candidate_.ID)==(candidate_attached_?&candidate_:nullptr);
    }
private:
    void SendBroadcast(ClientID,NET_Packet&,u32)override{++unexpected_;}
    void SendTo_LL(ClientID,void*,u32,u32,u32)override{++unexpected_;}
};
}
namespace {
// Actual stock equations used by CActor::g_Orientate and
// CCameraFirstEye::Update after CActor::net_Spawn's camera Set. Compare the
// physical forward vectors with independent wire convention, not a sign
// round trip between two new helper functions.
bool actual_facing(const CSE_ALifeCreatureActor& actor,std::int16_t yaw,std::int16_t pitch){
    Fmatrix model,camera;model.rotateY(-actor.o_model);
    Fquaternion q;q.rotationYawPitchRoll(0.f,-actor.o_torso.yaw,actor.o_torso.pitch);
    camera.rotation(q);camera.transpose();
    constexpr float rad=3.14159265358979323846f/18000.f;
    const auto y=yaw*rad,p=pitch*rad;
    Fvector expected_model,expected_camera;
    expected_model.set(std::sin(y),0.f,std::cos(y));
    expected_camera.set(std::sin(y)*std::cos(p),std::sin(p),std::cos(y)*std::cos(p));
    return model.k.distance_to(expected_model)<.0001f&&camera.k.distance_to(expected_camera)<.0001f;
}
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
    std::vector<personal::Binding> expected_members{*member};
    auto pump=[&]{
        host.poll();if(guest.active())guest.poll();if(unpaired.active())unpaired.poll();host.enable_observer_party_actions_host(expected_members);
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
    std::function<void()> current_hook;std::function<void(u16,const CSE_Abstract*)> excluded_hook;
    std::optional<std::uint64_t> withheld_seed_peer;
    auto seed=[&](const Lease& l){std::optional<Registry::Seed> p;if(withheld_seed_peer&&*withheld_seed_peer==l.peer())return p;bodies.observe(l,[&](auto& b){if(auto a=b.walk_pose())p=Registry::Seed{*a,b.walk_pitch()};return bool(p);});return p;};
    // Real stock ALife time manager in cold fixture config. There is NO live
    // Level/Game/ALife world, so actual production capture must refuse; the
    // fixture-only GameRead combines the real stock clock with explicitly
    // synthetic test phase metadata to exercise ENet without retail assets.
    CALifeTimeManager stock_clock("oxr_clock_fixture");unsigned cold_clock_refusals=0;
    auto fixture_clock=[&](const Lease& l)->std::optional<native_guest_actor::GameClock>{
        const auto p=seed(l);if(!p)return {};
        const native_guest_seed::Nomination nomination{l,scope,{p->body,p->pitch}};
        if(native_guest_game_host::capture(nomination))return {}; // never substitute a fake actual host context
        ++cold_clock_refusals;
        const auto game=stock_clock.game_time();const auto factor=stock_clock.time_factor();
        return native_guest_actor::GameClock{stock_clock.start_game_time(),game,game,factor,factor,100,-1,1,1,2,false};
    };
    auto make_registry=[&]{return std::make_unique<Registry>(host,stock.server(),stock.story(),stock.host(),scope,
        [&]{++native_reads;if(current_hook)current_hook();return allow&&stock.stable();},
        [&](u16 id,const CSE_Abstract* actual){ // This callback makes rollback exercise an actually inserted stock object.
            if(excluded_hook)excluded_hook(id,actual);
            if(reject_post&&stock.server().ID_to_entity(id)){++actual_rollback_checks;return false;}
            return true; // fixture has no ALife registry; production must prove actual absence
        },
        seed,fixture_clock);};
    using native_guest_lifecycle::Gate;using native_guest_lifecycle::Target;using native_guest_lifecycle::Boundary;
    Gate lifecycle;const native_guest_lifecycle::Scope gate_scope{&stock.server(),static_cast<IPureServer*>(&stock.server()),&scene,static_cast<IClient*>(&stock.host()),static_cast<CSE_Abstract*>(&stock.story()),stock.story().ID};
    auto registry=make_registry();
    CHECK(!registry->create(*lease,*member,stock.candidate(),stock.candidate_mark())); // not paired
    CHECK(!registry->create(*lease,*member,stock.candidate(),{}));
    CHECK(guest.request_observer_pairing(*offer,*member)&&wait([&]{return guest.observer_pairing_ready(*offer);}));
    CHECK(!registry->create(*lease,*member,stock.candidate(),{}));
    // A replacement Registry in the same process must not prepare a second
    // authoritative native row while the original owner domain is alive.
    {
        Registry competing(host,stock.server(),stock.story(),stock.host(),scope,[&]{return stock.stable();},[](u16,const CSE_Abstract*){return true;},seed);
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
    CHECK(actual_facing(*registered,actual->body.yaw,actual->pitch));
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
    ++base.generation;++base.receipt;++sky.revision;(void)host.observe_journal({});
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
        ++base.generation;++base.receipt;++sky.revision;(void)host.observe_journal({});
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
    // Actual owner allocation: only the fixture's single stock story client is
    // registered. The frame must create/reap its own separate native owner;
    // no caller-supplied native ClientID or reusable detached candidate.
    registry.reset();CHECK(stock.detach_candidate()&&stock.server().GetClientsCount()==1&&stock.stock_ok());
    auto fresh_pair=[&](bool native_mode,bool pair)->std::optional<Lease>{
        guest.close();host.fence_dropin();
        if(!guest.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,native_mode)||!publish_next()||!wait([&]{return guest.dropin_snapshot_complete();}))return {};
        auto o=guest.dropin_offer();if(!o||!guest.request_observer_control(*o)||!wait([&]{return bool(guest.observer_control_view(*o));}))return {};
        if(pair&&(!guest.request_observer_pairing(*o,*member)||!wait([&]{return guest.observer_pairing_ready(*o);})))return {};
        return bodies.lease(o->token);
    };
    auto fresh_registry=[&]{registry=make_registry();return registry->attach_lifecycle(lifecycle,gate_scope);};
    registry=make_registry();auto legacy=fresh_pair(false,true);CHECK(legacy&&host.enable_native_guest_actor_host());
    CHECK(registry->attach_lifecycle(lifecycle,gate_scope));
    CHECK(!registry->frame(*legacy)&&stock.server().GetClientsCount()==1&&stock.count()==1);
    auto managed=fresh_pair(true,false);CHECK(managed&&host.enable_native_guest_actor_host());
    CHECK(!registry->frame(*managed)&&stock.server().GetClientsCount()==1&&stock.count()==1);
    auto mo=managed->offer();CHECK(guest.request_observer_pairing(mo,*member)&&wait([&]{return guest.observer_pairing_ready(mo);}));
    host.disable_native_guest_actor_host();CHECK(!registry->frame(*managed)&&stock.server().GetClientsCount()==1);
    CHECK(host.enable_native_guest_actor_host());
    // Candidate-only stage: a real registered native owner with no reserved
    // entity row must be visible to the synchronous stock teardown callback.
    bool candidate_boundary=false,unlinked_at_boundary=false;
    current_hook=[&]{if(!candidate_boundary&&stock.server().GetClientsCount()==2&&stock.count()==1){
        auto* candidate=stock.other_stock_client();candidate_boundary=candidate&&lifecycle.staged_client(&stock.server(),candidate);
        if(candidate_boundary)unlinked_at_boundary=lifecycle.before(Target::level(&scene),Boundary::save)&&stock.server().GetClientsCount()==1&&stock.count()==1;
    }};
    CHECK(!registry->frame(*managed));current_hook={};
    CHECK(candidate_boundary&&unlinked_at_boundary&&stock.stock_ok()&&!registry->frame(*managed));
    registry.reset();CHECK(fresh_registry());
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    // Reserved native ID but no entity map insertion: a reentrant pre-map
    // lifecycle boundary consumes candidate AND row tickets, not just rows
    // that happened to be linked at the moment of teardown.
    bool reserved_boundary=false;u16 reserved_id=UINT16_MAX;
    excluded_hook=[&](u16 id,const CSE_Abstract* e){if(!reserved_boundary&&stock.server().GetClientsCount()==2&&!stock.server().ID_to_entity(id)){
        reserved_id=id;auto* c=stock.other_stock_client();reserved_boundary=c&&e&&lifecycle.staged_client(&stock.server(),c)&&lifecycle.exclude_connect(&stock.server(),id,e)&&
            lifecycle.before(Target::server(&stock.server()),Boundary::travel)&&stock.server().GetClientsCount()==1&&stock.count()==1;
    }};
    CHECK(!registry->frame(*managed));excluded_hook={};
    CHECK(reserved_boundary&&reserved_id!=UINT16_MAX&&!stock.server().ID_to_entity(reserved_id)&&stock.stock_ok()&&!registry->frame(*managed));
    registry.reset();CHECK(fresh_registry());
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    // Post-map reentrant teardown must observe the exact exclusion ticket
    // and both owner directions before synchronously unwinding them.
    bool inserted_boundary=false;
    excluded_hook=[&](u16 id,const CSE_Abstract* actual){auto* c=stock.other_stock_client();auto* e=stock.server().ID_to_entity(id);if(!inserted_boundary&&e&&c&&e==actual){
        inserted_boundary=lifecycle.staged_client(&stock.server(),c)&&lifecycle.exclude_connect(&stock.server(),id,e)&&
            static_cast<xrClientData*>(c)->owner==e&&e->owner==c&&
            lifecycle.before(Target::server_base(static_cast<IPureServer*>(&stock.server())),Boundary::quickload)&&stock.server().GetClientsCount()==1&&stock.count()==1&&
            !lifecycle.exclude_connect(&stock.server(),id,e)&&!lifecycle.staged_client(&stock.server(),c);
    }};
    CHECK(!registry->frame(*managed));excluded_hook={};
    CHECK(inserted_boundary&&stock.stock_ok()&&!registry->frame(*managed));
    registry.reset();CHECK(fresh_registry());
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    reject_post=true;const auto before_fail=actual_rollback_checks;
    CHECK(!registry->frame(*managed)&&actual_rollback_checks==before_fail+1&&stock.server().GetClientsCount()==1&&stock.count()==1&&stock.stock_ok());
    reject_post=false;CHECK(!registry->frame(*managed)&&stock.server().GetClientsCount()==1); // no native allocation retry on refused body birth
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    CHECK(wait([&]{return registry->frame(*managed)&&bool(own_view(mo));}));
    const auto managed_view=own_view(mo);CHECK(managed_view&&stock.server().GetClientsCount()==2&&stock.count()==2&&stock.stock_ok());
    ClientID managed_id;managed_id.set(managed_view->native_client);
    auto* prepared=stock.server().ID_to_client(managed_id);CHECK(prepared&&prepared!=&stock.host()&&prepared!=&stock.candidate()&&prepared->server==&stock.server()&&
        !prepared->flags.bLocal&&!prepared->flags.bConnected&&!prepared->flags.bVerified&&!prepared->net_Ready&&!prepared->net_Accepted&&!prepared->net_PassUpdates&&!prepared->ps);
    auto* native_body=dynamic_cast<CSE_ALifeCreatureActor*>(stock.server().ID_to_entity(managed_view->id));
    CHECK(native_body&&prepared->owner==native_body&&native_body->owner==prepared&&!native_body->m_bALifeControl&&!native_body->net_Ready);
    CHECK(lifecycle.staged_client(&stock.server(),static_cast<IClient*>(prepared))&&lifecycle.exclude_connect(&stock.server(),managed_view->id,static_cast<CSE_Abstract*>(native_body)));
    CHECK(cold_clock_refusals==0&&!guest.native_guest_game_view(mo,*member,managed_view->grant));
    CHECK(guest.request_native_guest_game(mo,*member,managed_view->grant));
    CHECK(wait([&]{return registry->frame(*managed)&&bool(guest.native_guest_game_view(mo,*member,managed_view->grant));}));
    const auto context=guest.native_guest_game_view(mo,*member,managed_view->grant);
    CHECK(context&&context->birth==managed_view->birth&&context->clock.campaign_start_ms==stock_clock.start_game_time()&&
          context->clock.game_ms==stock_clock.game_time()&&context->clock.environment_ms==stock_clock.game_time()&&
          context->clock.game_factor==stock_clock.time_factor()&&context->clock.game_ms>UINT32_MAX&&cold_clock_refusals>0);
    stock_clock.change_game_time(1250); // real stock manager in the isolated native fixture
    CHECK(wait([&]{if(!registry->frame(*managed))return false;const auto c=guest.native_guest_game_view(mo,*member,managed_view->grant);
        return c&&c->clock.game_ms==stock_clock.game_time()&&c->sequence>context->sequence;}));
    // Owner-frame refresh must read the actual host CDB Body, not preserve its
    // initial staged pose or accept a guest-reported position.
    CHECK(bodies.observe(*managed,[&](auto& b){return b.drive(mesh,bounds,{100,0,1800,700},.05f);}));
    const auto moved_seed=seed(*managed);CHECK(moved_seed&&!(moved_seed->body==managed_view->body));
    CHECK(wait([&]{if(!registry->frame(*managed))return false;auto v=own_view(mo);return v&&v->body==moved_seed->body&&v->pitch==moved_seed->pitch;}));
    const auto moved=own_view(mo);CHECK(moved&&native_guest_actor::same_identity(*moved,*managed_view)&&std::lround(native_body->o_Position.x*100)==moved->body.position[0]&&std::lround(native_body->o_Position.z*100)==moved->body.position[2]);
    for(auto angles:std::array<std::array<std::int16_t,2>,5>{{{{0,0}},{{9000,3000}},{{-9000,-3000}},{{18000,-3000}},{{-18000,3000}}}}){
        CHECK(bodies.observe(*managed,[&](auto& b){return b.drive(mesh,bounds,{0,0,angles[0],angles[1]},0.f);}));
        CHECK(registry->frame(*managed)&&actual_facing(*native_body,angles[0],angles[1]));
    }
    std::thread invalid_thread([&]{worker_denied=!registry->frame(*managed)&&!registry->close_prepared()&&!lifecycle.before(Target::server(&stock.server()),Boundary::server_disconnect);});invalid_thread.join();
    CHECK(worker_denied&&stock.count()==2&&stock.server().GetClientsCount()==2);
    host.disable_native_guest_actor_host();CHECK(!registry->frame(*managed)&&stock.count()==1&&stock.server().GetClientsCount()==1&&
        !stock.server().ID_to_client(managed_id)&&!stock.server().ID_to_entity(managed_view->id)&&stock.stock_ok());
    CHECK(wait([&]{return !own_view(mo);})&&host.enable_native_guest_actor_host()&&!registry->frame(*managed));
    CHECK(!lifecycle.staged_client(&stock.server(),static_cast<IClient*>(prepared))&&!lifecycle.exclude_connect(&stock.server(),managed_view->id,static_cast<CSE_Abstract*>(native_body)));
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    CHECK(wait([&]{return registry->frame(*managed)&&bool(own_view(mo));}));const auto successor=own_view(mo);CHECK(successor&&successor->native_client!=managed_view->native_client&&successor->birth>managed_view->birth);
    // The owner-side teardown precedes server/client teardown and can run
    // after current gameplay proof is gone, while exact native anchors live.
    allow=false;CHECK(lifecycle.before(Target::server(&stock.server()),Boundary::server_clear)&&stock.count()==1&&stock.server().GetClientsCount()==1&&stock.stock_ok());allow=true;
    CHECK(!registry->frame(*managed)); // a still-live prior grant cannot recreate its erased native row
    registry.reset();CHECK(fresh_registry());
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    CHECK(wait([&]{return registry->frame(*managed)&&bool(own_view(mo));}));
    // Teardown during a managed refresh callback must not leave the caller
    // using a CSE or owner pointer that Gate already retired synchronously.
    bool refresh_boundary=false;
    current_hook=[&]{if(!refresh_boundary&&stock.count()==2){refresh_boundary=lifecycle.before(Target::level(&scene),Boundary::level_stop);}};
    CHECK(!registry->frame(*managed));current_hook={};
    CHECK(refresh_boundary&&stock.count()==1&&stock.server().GetClientsCount()==1&&stock.stock_ok());
    registry.reset();CHECK(fresh_registry());
    managed=fresh_pair(true,true);CHECK(managed&&host.enable_native_guest_actor_host());mo=managed->offer();
    CHECK(wait([&]{return registry->frame(*managed)&&bool(own_view(mo));}));
    guest.close();CHECK(wait([&]{return !managed->alive();}));
    CHECK(!registry->frame(std::nullopt)&&stock.count()==1&&stock.server().GetClientsCount()==1&&stock.stock_ok());
    // An empty Gate also disappears at a stock boundary without callback.
    CHECK(lifecycle.before(Target::level(&scene),Boundary::level_remove));
    CHECK(registry->detach_lifecycle());
    CHECK(host.sync_members().empty()&&!guest.id()&&!guest.is_ready());
    // Two actual independently prepared stock clients/CSEs under the SAME
    // exclusive native Registry and Gate. Do not copy actor0/native owner.
    registry.reset();CHECK(fresh_registry());expected_members={*member,*other};
    host.fence_dropin();CHECK(publish_next());
    auto pair_on_current=[&](Endpoint& ep,const personal::Binding& b,const std::optional<Lease>& keep={}) -> std::optional<Lease>{
        auto during=[&](auto condition){return wait([&]{
            if(keep&&!registry->frame_party({Registry::FrameMember{*keep,true}}))return false;
            return condition();
        });};
        if(!ep.connect_dropin(port,profile,"127.0.0.1",true,true,true,false,true)||!during([&]{return ep.dropin_snapshot_complete();}))return {};
        const auto o=ep.dropin_offer();if(!o||!ep.request_observer_control(*o)||!during([&]{return bool(ep.observer_control_view(*o));}))return {};
        const auto l=bodies.lease(o->token);if(!l||!ep.request_observer_pairing(*o,b)||!during([&]{return ep.observer_pairing_ready(*o);}))return {};
        return l;
    };
    const auto left=pair_on_current(guest,*member),right=pair_on_current(unpaired,*other);
    CHECK(left&&right&&host.enable_native_guest_actor_host());
    auto party_view=[&](Endpoint& ep,const Lease& l,const personal::Binding& b){
        const auto v=ep.observer_control_view(l.offer());
        return v?ep.native_guest_actor_view(l.offer(),b,v->grant_serial):std::nullopt;
    };
    withheld_seed_peer=right->peer();
    CHECK(registry->frame_party({{*left,true},{*right,true}})&&stock.server().GetClientsCount()==2&&stock.count()==2);
    withheld_seed_peer.reset(); // genuinely fresh seed after safe preflight refusal can stage once
    CHECK(wait([&]{return registry->frame_party({{*left,true},{*right,true}})&&party_view(guest,*left,*member)&&party_view(unpaired,*right,*other);}));
    const auto left_view=party_view(guest,*left,*member),right_view=party_view(unpaired,*right,*other);
    CHECK(left_view&&right_view&&left_view->id!=right_view->id&&left_view->native_client!=right_view->native_client&&left_view->birth!=right_view->birth);
    ClientID left_client,right_client;left_client.set(left_view->native_client);right_client.set(right_view->native_client);
    auto* a=stock.server().ID_to_entity(left_view->id);auto* b=stock.server().ID_to_entity(right_view->id);
    CHECK(a&&b&&a!=b&&a->owner==stock.server().ID_to_client(left_client)&&b->owner==stock.server().ID_to_client(right_client)&&
        a->owner!=b->owner&&a->owner!=&stock.host()&&b->owner!=&stock.host()&&stock.server().GetClientsCount()==3&&stock.count()==3&&stock.stock_ok());
    CHECK(lifecycle.staged_client(&stock.server(),a->owner)&&lifecycle.staged_client(&stock.server(),b->owner)&&
        lifecycle.exclude_connect(&stock.server(),left_view->id,a)&&lifecycle.exclude_connect(&stock.server(),right_view->id,b));
    guest.close();CHECK(wait([&]{return !left->alive();}));
    CHECK(registry->frame_party({{*right,true}})&&stock.server().GetClientsCount()==2&&stock.count()==2&&
        !stock.server().ID_to_entity(left_view->id)&&!stock.server().ID_to_client(left_client)&&stock.server().ID_to_entity(right_view->id)==b);
    const auto returned=pair_on_current(guest,*member,right);CHECK(returned&&!left->same_lifetime(*returned));
    CHECK(wait([&]{return registry->frame_party({{*returned,true},{*right,true}})&&party_view(guest,*returned,*member)&&party_view(unpaired,*right,*other);}));
    const auto new_view=party_view(guest,*returned,*member),still=party_view(unpaired,*right,*other);
    CHECK(new_view&&still&&new_view->birth>left_view->birth&&new_view->native_client!=left_view->native_client&&
        native_guest_actor::same_identity(*still,*right_view)&&stock.server().ID_to_entity(right_view->id)==b&&stock.count()==3&&stock.stock_ok());
    CHECK(!party_view(guest,*left,*member)&&!guest.id()&&!unpaired.id()&&!guest.is_ready()&&!unpaired.is_ready()&&host.sync_members().empty());
    CHECK(lifecycle.before(Target::level(&scene),Boundary::level_remove)&&registry->detach_lifecycle()&&stock.count()==1&&stock.server().GetClientsCount()==1&&stock.stock_ok());
    std::puts("NATIVE_GUEST_REGISTRY_PARTY_OK two independent actual protected stock clients/CSEs, exact one-row departure, rejoin and group inverse");
    std::puts("NATIVE_GUEST_REGISTRY_OK: actual CSE/id/owner + exact own NPSB descriptor; provider-owned candidate allocation/refresh/unlink, no gameplay Ready");
    return true;
}
}
int main(){
    Memory._initialize();static char args[]="";Core.Params=args;GEnv.isDedicatedServer=true;
    bool ok=false;{
        static char config[]="[actor]\nclass=OX_GREG\nef_creature_type=1\nmax_item_mass=35\ncustom_data=not-mounted-in-this-fixture\n[oxr_clock_fixture]\nstart_time=09:00:00\nstart_date=01.05.2012\ntime_factor=9.125\nnormal_time_factor=9.125\n";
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
