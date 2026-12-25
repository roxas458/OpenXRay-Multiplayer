#include "host_only_recovery.hpp"
#include "native_guest_motion.hpp"
#include <chrono>
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace hor=host_only_rollback; namespace fs=std::filesystem;
using u64=std::uint64_t;
constexpr auto FALSE=0;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed checkpoint guard line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
struct NativeActor {
    float hp=1.f;
    float GetfHealth()const{return hp;}
    bool g_Alive()const{return hp>0.f;}
};
NativeActor story_actor;NativeActor* g_actor=&story_actor;
namespace native {
    bool host=true,shared=true,loading=false;
    bool is_host(){return host;}
    bool shared_campaign(){return shared;}
    bool ordinary_host_pending(){return loading;}
    struct Authority {const void* endpoint;u64 session;std::uint32_t world;bool open()const{return world!=0;}};
    Authority authority{};
    Authority companion_authority(){return authority;}
}
namespace campaign_world {
    party_profile::World value{};
    auto capture(){return value;}
}
namespace checkpoints {bool travelling=false;bool travel_active(){return travelling;}}
namespace typed_stock_quest::native {bool transaction=false;bool transaction_active(){return transaction;}}
namespace oxrmp::pending_inventory {bool world_drop_pending=false;bool managed_world_drop_blocked()noexcept{return world_drop_pending;}}
namespace native_guest_host_runtime {bool checkpoint_clear()noexcept;}
namespace party_rollback {
namespace impl {
    struct Runtime {hor::Gate observer_checkpoint;u64 epoch{},level{};bool managed_frozen{},managed_revoke{},managed_schedule{};} r;
    hor::Recovery observer_recovery;
    u64 owner_epoch{};u64 now(){return 100;}
    struct Lineage {dropin_lineage::Kind kind=dropin_lineage::Kind::marked;personal::Guid id{};} loaded_lineage;
    std::optional<hor::Context> context;
    bool session(){return context.has_value();}
    bool matching_host_actor(){return g_actor==&story_actor;}
    auto observer_context(){return context;}
    auto observer_life(float hp){return hp>0.f?hor::Life::alive:hor::Life::dead;}
    unsigned notices=0;
    template<class T> void notify(const char*,const T*){++notices;}
}
/*NATIVE_DEATH*/
#define OXRMP_PREPARED_GUEST_GAME_CONTEXT 1
/*NATIVE_WRITE_BLOCKED*/
#undef OXRMP_PREPARED_GUEST_GAME_CONTEXT
}
struct Lease {
    struct Offer {bootstrap::BaselineId base;bootstrap::Token token;} value;
    lifetime::Mark link;
    const Offer& offer()const{return value;}
    lifetime::Mark body_lifetime()const{return link;}
};
struct Participant {
    NativeActor actor;NativeActor* actor_=&actor;
    lifetime::Owner body;
    u64 step=31,contact_step=0;
    unsigned strikes=0;
    bool available=true;
    bool body_native_exact(u64& out)const{out=step;return available;}
    std::optional<lifetime::Mark> active_body_witness(){return available?std::optional<lifetime::Mark>(body.mark()):std::nullopt;}
    bool apply_static_impact(u64 after,u64 current,bool eligible){
        if(contact_step&&current>=contact_step){
            const auto used=std::exchange(contact_step,0);
            if(eligible&&used>after){++strikes;actor.hp=0.f;}
        }
        return true;
    }
};
struct CSE {float hp=1.f;void set_health(float x){hp=x;}float get_health()const{return hp;}};
struct Managed {
    struct ManagedIdentity {u64 birth,grant,role;};
    struct Exact {std::optional<ManagedIdentity> managed;lifetime::Mark actor_life;NativeActor* actor;party_profile::World world;
        unsigned native_actor,native_client;} exact;
    lifetime::Owner role_life;
    hor::ManagedLife native_life;
    struct { bool held=false; bool active() const noexcept { return held; } } medkit;
    struct { bool held=false; bool pending() const noexcept { return held; } } projectiles, zones;
    bool started=true,held=true,closing=false,damage_armed=false;
    u64 applied_step=30,damage_after=0;
};
struct ClientID {unsigned id;unsigned value()const{return id;}};
struct Row {
    Lease lease;personal::Binding member;
    std::unique_ptr<Participant> participant=std::make_unique<Participant>();
    std::unique_ptr<Managed> managed=std::make_unique<Managed>();
    std::unique_ptr<CSE> actor=std::make_unique<CSE>();
    ClientID client_id{9};std::uint16_t id=8;u64 birth=10;
    Row(Lease l,personal::Binding b):lease(std::move(l)),member(std::move(b)){}
};
struct Registry {
    std::thread::id thread_=std::this_thread::get_id();
    bool frame_active_=false,staging_=false,verified=true;
    unsigned verifies=0;
    struct Scope {std::uint32_t world=1;} scope_;
    struct Endpoint {std::optional<native_guest_role::Frame> ack;auto native_guest_role_current(const Lease&){return ack;}} endpoint_;
    std::array<std::unique_ptr<Row>,1> rows_;
    bool gate_ready(){return true;}
    unsigned handle(const Row& r){return r.id;}
    bool verify(unsigned,const Lease&,const personal::Binding&){++verifies;return verified;}
    Row* find(unsigned i){return rows_[0]&&rows_[0]->id==i?rows_[0].get():nullptr;}
    /*NATIVE_LIFE*/
#define OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE 1
    /*NATIVE_CHECKPOINT*/
#undef OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE
} registry;
namespace native_guest_host_runtime {bool checkpoint_clear()noexcept{return registry.managed_checkpoint_clear();}}
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-managed-boundary-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";const auto saves=root/"stock";
    CHECK(dropin_local::io::make_private_leaf(saves));
    const auto campaign=dropin_local::initialize(transfer);CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string nonce="00000000000000010000000000000002",player="00000000000000030000000000000004",marker=nonce+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    campaign_world::value={{7,8},{9,10}};const auto world=campaign_world::value;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+nonce),wire_version};
    const auto level=campaign_level_id(profile.adapter);auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    personal::Store store(root);CHECK(store.join(*member,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    const auto prior=personal::State{1000,0,0,0,{{1,personal::Kind::medkit,3,1000,0},{2,personal::Kind::bread,2,1000,0}},321};
    CHECK(pending_inventory::managed_state(prior));
    int server,scene,story;const hor::Owner owner{&server,&scene,&story,&story_actor,world,77,level,1,0,0};
    native::authority={&server,owner.epoch,owner.world_epoch};
    const checkpoint_file::Header header{UINT32_MAX,7,128};const std::string data="prior exact native writer image";
    const auto image=party_disk::capture(header.data(),data.data(),data.size());CHECK(image);
    const bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),1};
    const auto manifest=dropin_local::describe(profile,world,*campaign,base);CHECK(manifest&&dropin_local::publish(transfer,*manifest,image));
    auto sample=std::make_shared<save_world_witness::Sample>();sample->party={world,owner.epoch,level,owner.actor_id,{1}};
    sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});sample->journal={1,0,8,90};sample->object_digest=91;
    save_world_witness::Ledger ledger;auto proof=ledger.seal(sample,sample->party,*campaign,base,1);CHECK(proof);
    const personal::CheckpointKey key{level,base.receipt,base.byte_count};
    CHECK(store.seal_checkpoint(profile,*campaign,key,{{*member,1,prior}}).status==personal::Status::created);
    using namespace party_rollback::impl;
    r.epoch=owner_epoch=owner.epoch;r.level=level;loaded_lineage.id=*campaign;context=hor::Context{owner,profile,transfer,true};
    CHECK(r.observer_checkpoint.arm(owner,hor::Life::alive,{*manifest,*proof,image,transfer,true}));
    native_guest_role::Scope exact{{11,owner.epoch,3,7},99,owner.world_epoch,3,4,{8,9,10,member->player()}};
    lifetime::Owner link,actor_life;
    registry.rows_[0]=std::make_unique<Row>(Lease{{base,exact.token},link.mark()},*member);
    auto& row=*registry.rows_[0];row.managed->exact={Managed::ManagedIdentity{10,exact.grant,17},actor_life.mark(),row.participant->actor_,world,8,9};
    registry.endpoint_.ack=native_guest_role::Frame{native_guest_role::Op::grant,exact,4,{17,30}};
    pending_inventory::world_drop_pending=true;CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    pending_inventory::world_drop_pending=false;
    typed_stock_quest::native::transaction=true;CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    typed_stock_quest::native::transaction=false;
    registry.verified=false;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    registry.verified=true;CHECK(!party_rollback::native_write_blocked()); // establishes actual positive sample
    row.managed->projectiles.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->projectiles.held=false;
    row.managed->zones.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->zones.held=false;
    row.managed->medkit.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->medkit.held=false;
    row.participant->actor.hp=0.0025f;CHECK(!party_rollback::native_write_blocked());
    CHECK(guest_motion::living_health(row.actor->hp)==guest_motion::living_health(row.participant->actor.hp));
    row.participant->step=32;row.participant->contact_step=32;
    row.managed->medkit.held=true; // death wins over an unfinished healing timer
    // Next native physics step completes BEFORE the next normal owner frame.
    // A user save or travel request must itself consume that terminal edge
    // before native retirement, capture, or writing to a stock slot.
    CHECK(party_rollback::native_write_blocked());
    CHECK(row.participant->strikes==1&&row.participant->actor.hp==0&&row.actor->hp==0&&story_actor.hp==1);
    CHECK(r.managed_frozen&&r.managed_schedule&&r.managed_revoke&&observer_recovery.offered()&&observer_recovery.automatic());
    CHECK(!observer_recovery.queued()&&fs::is_empty(saves));
    const auto checks=registry.verifies;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==checks); // no duplicate edge
    checkpoints::travelling=true;CHECK(party_rollback::native_write_blocked());checkpoints::travelling=false;
    registry.rows_[0].reset();actor_life.retire();link.retire(); // exact old owner inverse completes, outside initial proof callback
    const auto solo=saves/"user.sav";{std::ofstream f(solo);f<<"untouched solo save";}
    auto cmd=observer_recovery.prepare(*context,hor::Life::alive,saves,300,200);CHECK(cmd);
    CHECK(observer_recovery.authorize(*context,hor::Life::alive,cmd->slot,300,201));
    const auto pinned=observer_recovery.loading(cmd->slot.c_str());CHECK(pinned==image);
    CHECK(observer_recovery.input(cmd->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(observer_recovery.stock_loaded(cmd->slot.c_str(),pinned,{world,*campaign,key,owner.actor_id}));
    CHECK(observer_recovery.event_ended(300));int new_story,new_actor;auto after=*context;after.owner.story=&new_story;after.owner.actor=&new_actor;after.owner.world_epoch=0;
    CHECK(observer_recovery.finish(after,hor::Life::alive)&&observer_recovery.take_resume());
    auto group=store.load_checkpoint(profile,*campaign,key);CHECK(group.members.size()==1&&group.members[0].state==prior);
    {std::ifstream f(solo);std::string value;std::getline(f,value);CHECK(value=="untouched solo save");}
    std::cout<<"NATIVE_MANAGED_CHECKPOINT_GUARD_OK stock callback before retirement, one genuine-source edge, actor0 alive, exact durable group\n";
}
