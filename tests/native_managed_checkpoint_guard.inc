#include "host_only_recovery.hpp"
#include "native_guest_motion.hpp"
#include "managed_scripted_emission.hpp"
#include "managed_scripted_first_wave.hpp"
#include "managed_scripted_final_wave.hpp"
#include "managed_clock_change_native.hpp"
#include "managed_sleep_state.hpp"
#include "managed_sleep_story.hpp"
#include "managed_guest_attribution.hpp"
#include <chrono>
#include <string>
#include <string_view>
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
namespace oxrmp::menu_session {bool wanted=true;bool wants_campaign()noexcept{return wanted;}}
namespace oxrmp::pending_inventory {
    bool world_drop_pending=false,custody_failed=false;
    bool managed_world_drop_blocked()noexcept{return world_drop_pending;}
    bool managed_checkpoint_faulted()noexcept{return custody_failed;}
    bool managed_requested()noexcept{return true;}
}
namespace oxrmp::managed_sleep_story{std::optional<Flags> observed=Flags{};auto flags()noexcept{return observed;}}
namespace native_guest_host_runtime {bool checkpoint_clear()noexcept;}
namespace party_rollback {
namespace impl {
    struct Runtime {hor::Gate observer_checkpoint;u64 epoch{},level{};bool managed_frozen{},managed_revoke{},managed_schedule{};} r;
    hor::Recovery observer_recovery;
    bool loaded_registry_bad=false;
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
    unsigned strikes=0,wound_ticks=0;
    u64 wound_step{},wound_clock_game_{};bool wound_tick_terminal=false,wound_tick_fault=false;
    struct NativeClock{u64 game=10000;} clock;
    // Actual portable clock interval predicate; the fixture only doubles
    // the already verified native host scene/body owner and its clock read.
    bool wound_clock_current(u64 step)const noexcept{return available&&!managed_clock_change::checkpoint_blocked()&&
        managed_clock_change::current_step(wound_step,wound_clock_game_,step,clock.game);}
    struct { bool held=false; bool active() const noexcept { return held; } } wound_medicine_;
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
struct CSE {float hp=1.f;std::uint16_t killer=UINT16_MAX;void set_health(float x){hp=x;}float get_health()const{return hp;}std::uint16_t get_killer_id()const{return killer;}};
struct Managed {
    struct ManagedIdentity {u64 birth,grant,role;};
    struct Exact {std::optional<ManagedIdentity> managed;lifetime::Mark actor_life;NativeActor* actor;party_profile::World world;
        unsigned native_actor,native_client;} exact;
    lifetime::Owner role_life;
    hor::ManagedLife native_life;
    struct { bool held=false; bool active() const noexcept { return held; } } medkit;
    struct { bool held=false; bool pending() const noexcept { return held; } void clear()noexcept{held=false;} } projectiles, melee, zones;
    bool wound_known=false,wound_capture_fault=false,medkit_fault=false;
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
    unsigned verifies=0,custody_checks=0;bool custody_current=true;
    struct Scope {std::uint32_t world=1;} scope_;
    struct Endpoint {std::optional<native_guest_role::Frame> ack;auto native_guest_role_current(const Lease&){return ack;}} endpoint_;
    std::array<std::unique_ptr<Row>,1> rows_;
    bool gate_ready(){return true;}
    unsigned handle(const Row& r){return r.id;}
    bool verify(unsigned,const Lease&,const personal::Binding&){++verifies;return verified;}
    Row* find(unsigned i){return rows_[0]&&rows_[0]->id==i?rows_[0].get():nullptr;}
    // Explicit native doubles. The extracted production sample decides which
    // exact life edge wins, not this mocked stock wound tick itself.
    bool observe_wound_step(Row& row,u64 step){
        auto& p=*row.participant;
        if(!row.managed->wound_known)return true;
        if(!p.actor.g_Alive())return false; // actual stock wound provider refuses terminal condition
        if(step!=p.wound_step){p.wound_step=step;p.wound_clock_game_=p.clock.game;++p.wound_ticks;if(p.wound_tick_terminal)p.actor.hp=0.f;}
        return !p.wound_tick_fault;
    }
    bool checkpoint_wounds(Row& row,u64){return !row.managed->wound_capture_fault;}
    // Controlled whole native bag/Handoff preflight. The extracted actual
    // checkpoint function must invoke this after life+health and reject a
    // mismatch while both native row and previously sealed group remain.
    bool checkpoint_managed_ruck(unsigned h,const Lease&,const personal::Binding&,u64 step){
        ++custody_checks;const auto* row=find(h);
        return custody_current&&row&&row->participant->step==step&&!row->managed->wound_capture_fault&&
            row->participant->actor.hp==row->actor->hp&&guest_motion::living_health(row->participant->actor.hp)==guest_motion::living_health(row->actor->hp);
    }
    /*NATIVE_LIFE*/
#define OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE 1
    /*NATIVE_CHECKPOINT*/
#undef OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE
} registry;
namespace native_guest_host_runtime {bool checkpoint_clear()noexcept{return registry.managed_checkpoint_clear();}}
int main(int argc,char** argv){
    const bool wound_case=argc==2&&std::string_view(argv[1])=="wound-clock";
    const bool pulse_case=argc==2&&std::string_view(argv[1])=="synchronous-terminal";
    const bool fault_case=argc==2&&std::string_view(argv[1])=="unverified-clock";
    CHECK(argc==1||wound_case||pulse_case||fault_case);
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
    auto prior=personal::State{1000,0,0,0,{{1,personal::Kind::medkit,3,1000,0},{2,personal::Kind::bread,2,1000,0}},321};
    if(wound_case||pulse_case||fault_case){
        prior.items.push_back({3,personal::Kind::pm,1,1000,4});CHECK(personal::exact_pm_condition(prior.items.back(),.99983f));
        prior.items.push_back({4,personal::Kind::ammo9x18,4,1000,0});prior.hand=3;
        prior.wounds=managed_wound::Snapshot{};managed_wound::Row wound{};wound.bone=2;wound.size_bits[7]=managed_wound::bits(.034567f);
        prior.wounds->rows.push_back(wound);prior.wounds->bleeding=true;
    }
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
    row.managed->wound_known=wound_case||pulse_case||fault_case;
    registry.endpoint_.ack=native_guest_role::Frame{native_guest_role::Op::grant,exact,4,{17,30}};
    party_rollback::managed_condition_fault(owner.epoch+1,owner.level,owner.world_epoch,*campaign,world);
    party_rollback::managed_condition_fault(owner.epoch,owner.level,owner.world_epoch,*campaign,{});
    CHECK(!r.managed_frozen&&!r.managed_schedule); // stale/foreign world cannot poison current game
    // The production local fence, exercised with exact scene/server/role
    // doubles (not a synthetic gameplay/sleep claim).
    lifetime::Owner clock_role;
    CHECK(managed_clock_change::watch(&scene,&server,clock_role.mark()));
    CHECK(managed_clock_change::record_stock_change(&scene,&server,3600,3600000,100,3600100));
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    // Same host lineage, temporary loss of the ordinary transport does not
    // release an actual clock change whose native condition is unsettled.
    clock_role.retire();native::host=false;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=true;
    managed_clock_change::reset_stock_world(); // controlled fixture world reset only
    // Actual started-but-uncertain original pulse: the old callback lost
    // transport authority, so managed_frozen intentionally remains false.
    // The independently stored native history must still reject both save
    // and its dedicated sleep preflight before querying a new owner row.
    namespace se=managed_scripted_emission;
    se::native_load_completed();
    const se::Pulse pulse{{owner.epoch,owner.level,owner.world_epoch,9,se::native_load_serial()},
        1,0,"fx_blowout_day",.015f,se::Kind::original_telepatic,7,5000};
    CHECK(se::psychic_ledger().begin(pulse));se::psychic_ledger().fault(pulse);
    CHECK(!r.managed_frozen&&se::checkpoint_faulted());
    CHECK(party_rollback::native_write_blocked()&&party_rollback::native_sleep_preflight_blocked()&&registry.verifies==0);
    native::host=false;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=true;
    auto reopened=pulse;++reopened.world.epoch;++reopened.world.scene;++reopened.serial;++reopened.stock_game;
    CHECK(!se::psychic_ledger().begin(reopened));
    se::native_load_completed(); // verified stock reconstruction double
    CHECK(!se::checkpoint_faulted()&&!r.managed_frozen);
    // A real first-wave stage is not a durable profile field. Its save
    // interlock remains while the observer socket disappears, until exact
    // original end or the actual subsequent stock reader resets this stage.
    const se::WaveBirth wave{{owner.epoch,owner.level,owner.world_epoch,9,se::native_load_serial()},1,120,119,120,10000,500.f};
    CHECK(se::first_wave_book().born(wave));
    CHECK(party_rollback::native_write_blocked()&&party_rollback::native_sleep_preflight_blocked()&&registry.verifies==0);
    native::host=false;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=true;
    CHECK(!se::first_wave_book().end(wave.serial,wave.world.scene+1,wave.world.load));
    CHECK(party_rollback::native_write_blocked());
    CHECK(se::first_wave_book().end(wave.serial,wave.world.scene,wave.world.load));
    CHECK(!se::first_wave_book().checkpoint_blocked());
    // The final-wave hold requires a real ahead sample; only a verified
    // stock load (not an end or transport rebind) clears unresolved survival.
    const se::WaveBirth final_wave{wave.world,2,840,167,168,20000,10.f};
    se::WavePlane final_plane{final_wave.world,2,840,20000,10.f};
    se::WaveOwner final_owner{{5,17},owner.epoch,31,20,owner.world_epoch,101,17};
    CHECK(se::final_wave_book().born(final_wave));
    CHECK(!se::final_wave_book().checkpoint_blocked());
    CHECK(se::final_wave_book().observe_plane(final_plane)&&se::final_wave_book().observe_guest(final_owner,0.f,se::WaveCover::outside)==se::FinalWaveDecision::none);
    CHECK(party_rollback::native_write_blocked()&&party_rollback::native_sleep_preflight_blocked()&&registry.verifies==0);
    ++final_plane.tick;++final_plane.game;final_plane.z=7.f;++final_owner.step;
    CHECK(se::final_wave_book().observe_plane(final_plane)&&se::final_wave_book().observe_guest(final_owner,8.f,se::WaveCover::outside)==se::FinalWaveDecision::unresolved_survival);
    se::unresolved_final_survival(final_wave.world.load);
    CHECK(se::final_wave_book().end(final_wave.serial,final_wave.world.scene,final_wave.world.load));
    native::host=false;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=true;
    se::native_load_completed();se::final_wave_book().reset_stock_world();
    CHECK(!se::checkpoint_faulted()&&!se::final_wave_book().checkpoint_blocked());
    loaded_registry_bad=true;CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    loaded_registry_bad=false;
    pending_inventory::world_drop_pending=true;CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    pending_inventory::world_drop_pending=false;
    // Actual failed managed custody is distinct from an outstanding journal
    // or a remaining Registry row, and still fences the next stock writer.
    pending_inventory::custody_failed=true;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=false;
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);native::host=true;
    pending_inventory::custody_failed=false; // controlled verified completed stock load
    typed_stock_quest::native::transaction=true;CHECK(party_rollback::native_write_blocked()&&registry.verifies==0);
    typed_stock_quest::native::transaction=false;
    registry.verified=false;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    registry.verified=true;CHECK(!party_rollback::native_write_blocked()); // establishes actual positive sample
    const auto bag_checks=registry.custody_checks;registry.custody_current=false;
    CHECK(party_rollback::native_write_blocked()&&registry.custody_checks==bag_checks+1&&!r.managed_frozen);
    // An ordinary temporarily unavailable full native read is not a fake
    // death or persistent custody failure. The same owner can retry safely.
    registry.custody_current=true;CHECK(!party_rollback::native_write_blocked()&&registry.custody_checks==bag_checks+2);
    // Opening the original dialog before any vote, declining/expiry while
    // still open, and non-idle/orphaned stock flags are not durable saves.
    // The exact native read-only sleep preflight does not self-block on its
    // own transient flag; all other custody/condition gates remain intact.
    CHECK(!managed_sleep::busy());const auto sleep_checks=registry.verifies;
    managed_sleep_story::observed=managed_sleep_story::Flags{true,false,false};
    CHECK(party_rollback::native_write_blocked()&&registry.verifies==sleep_checks);
    CHECK(!party_rollback::native_sleep_preflight_blocked());
    pending_inventory::world_drop_pending=true;CHECK(party_rollback::native_sleep_preflight_blocked());pending_inventory::world_drop_pending=false;
    managed_sleep_story::observed=managed_sleep_story::Flags{false,true,true};
    CHECK(party_rollback::native_write_blocked());managed_sleep_story::observed.reset();CHECK(party_rollback::native_write_blocked());
    managed_sleep_story::observed=managed_sleep_story::Flags{false,false,true};
    CHECK(!party_rollback::native_write_blocked()); // persistent tutorial alone is not a lock

    if(row.managed->wound_known){
        // Controlled stock clock double: the same body step can see a
        // large original game-time change before its next condition tick.
        // The extracted production checkpoint guard must refuse the new
        // save/route without re-ticking or fabricating a terminal life edge.
        auto& p=*row.participant;const auto prior_clock=p.clock.game;const auto ticks=p.wound_ticks;
        p.clock.game+=3600000;
        CHECK(party_rollback::native_write_blocked()&&p.wound_ticks==ticks&&!r.managed_frozen);
        p.clock.game=prior_clock-1;
        CHECK(party_rollback::native_write_blocked()&&p.wound_ticks==ticks&&!r.managed_frozen);
        // Test double restores the prior observed value to exercise the
        // other independent terminal cases below. This is not a game action.
        p.clock.game=prior_clock+1;
        CHECK(!party_rollback::native_write_blocked()&&p.wound_ticks==ticks);
    }
    row.managed->projectiles.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->projectiles.held=false;
    row.managed->melee.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->melee.held=false;
    row.managed->zones.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->zones.held=false;
    row.managed->medkit.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->medkit.held=false;
    row.participant->wound_medicine_.held=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.participant->wound_medicine_.held=false;
    row.managed->medkit_fault=true;CHECK(party_rollback::native_write_blocked()&&!r.managed_frozen);
    row.managed->medkit_fault=false;
    row.participant->actor.hp=0.0025f;CHECK(!party_rollback::native_write_blocked());
    CHECK(row.actor->hp==row.participant->actor.hp&&guest_motion::living_health(row.actor->hp)==guest_motion::living_health(row.participant->actor.hp));
    const auto wound_ticks=row.participant->wound_ticks;
    if(wound_case||fault_case){
        if(wound_case)registry.endpoint_.ack.reset();
        row.participant->step=32;row.participant->wound_tick_terminal=true;
        row.participant->wound_tick_fault=fault_case;
        row.managed->projectiles.held=true; // no stale queued hit consumption needed for real wound death
    }else if(pulse_case){
        row.participant->actor.hp=0.f; // synchronous stock pulse after positive sample on same step
    }else{row.participant->step=32;row.participant->contact_step=32;}
    row.managed->medkit.held=true; // death wins over an unfinished healing timer
    // Next native physics step completes BEFORE the next normal owner frame.
    // A user save or travel request must itself consume that terminal edge
    // before native retirement, capture, or writing to a stock slot.
    CHECK(party_rollback::native_write_blocked());
    if(fault_case){
        // Stock condition did reach zero but its own final proof failed. No
        // fabricated CSE death or automatic load, even with fresh ACK.
        CHECK(row.participant->actor.hp==0&&row.actor->hp>0&&story_actor.hp==1&&r.managed_frozen&&r.managed_revoke&&!r.managed_schedule&&!observer_recovery.offered());
        const auto previous=store.load_checkpoint(profile,*campaign,key);CHECK(previous.members.size()==1&&previous.members[0].state==prior&&fs::is_empty(saves));
        std::cout<<"NATIVE_MANAGED_CONDITION_FAULT_OK no fake death, prior private V4 group retained\n";return 0;
    }
    CHECK(row.participant->strikes==((wound_case||pulse_case)?0u:1u)&&row.participant->actor.hp==0&&row.actor->hp==0&&story_actor.hp==1);
    CHECK(row.participant->wound_ticks==(wound_ticks+(wound_case?1u:0u))); // no alive-only condition call for already-dead pulse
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
