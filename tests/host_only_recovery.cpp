#include "host_only_recovery.hpp"
#include "host_only_auto_fixture.hpp"
#include "pending_inventory_startup.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace hor=host_only_rollback;namespace fs=std::filesystem;
#define CHECK(v) do{if(!(v)){std::cerr<<"host-only recovery failed "<<__LINE__<<": " #v "\n";return 1;}}while(false)
int main(int argc,char** argv){
    const auto root=fs::temp_directory_path()/("oxrmp-host-only-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const auto transfer=root/"transfer";auto campaign=dropin_local::initialize(transfer);
    CHECK(campaign&&dropin_local::claim(transfer,*campaign));
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto marker=session+player;
    CHECK(dropin_local::io::write(root,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
    personal::Store store(root);
    CHECK(store.join(*member,personal::Arrival::first).status==personal::Status::created);
    int server,scene,story,actor;
    hor::Owner owner{&server,&scene,&story,&actor,world,77,level,1,0,0};
    save_world_witness::Ledger ledger;
    auto package=[&](unsigned generation,bool group=true){
        const checkpoint_file::Header header{UINT32_MAX,7,128};const std::string data="actual local native fixture "+std::to_string(generation);
        const auto image=party_disk::capture(header.data(),data.data(),data.size());
        bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),generation};
        const auto m=dropin_local::describe(profile,world,*campaign,base);
        auto sample=std::make_shared<save_world_witness::Sample>();sample->party={world,owner.epoch,level,owner.actor_id,{1}};
        sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});sample->journal={1,0,8,90};sample->object_digest=91;
        const auto proof=ledger.seal(sample,sample->party,*campaign,base,1);
        if(!m||!proof||!dropin_local::publish(transfer,*m,image))throw std::runtime_error("package");
        if(group&&store.seal_checkpoint(profile,*campaign,{base.level,base.receipt,base.byte_count},{{*member,1,personal::starter()}}).status!=personal::Status::created)
            throw std::runtime_error("group");
        return hor::Candidate{*m,*proof,image,transfer};
    };
    int other_owner=0;
    const auto saves=root/"stock-saves";CHECK(dropin_local::io::make_private_leaf(saves));
    const hor::Context live{owner,profile,transfer};
    hor::Gate gate;hor::Recovery restore;
    auto begin=[&](unsigned generation){
        auto c=package(generation);
        if(!gate.arm(owner,hor::Life::alive,c))throw std::runtime_error("arm");
        auto death=gate.observe(owner,hor::Life::dead);auto confirmed=gate.take_death();
        if(!death||!death->eligible||!confirmed||!restore.offer(std::move(*confirmed)))throw std::runtime_error("eligible death");
        return c;
    };
    // The test executable needs BOTH the explicit fixture argument and exact
    // flag. No production runtime calls this driver or reads this setting.
    const bool automatic_case=argc==2&&std::string_view(argv[1])=="--auto-fixture";
    hor::AutoFixture automatic(automatic_case,std::getenv("OXRMP_DEV_FIXTURE_HOST_AUTO_RECOVERY"));
    CHECK(automatic.enabled()==automatic_case);
    if(automatic_case){
        CHECK(!automatic.arm(restore,live,hor::Life::dead,100)); // no verified death offer
        auto saved_auto=begin(1);
        CHECK(automatic.arm(restore,live,hor::Life::dead,100)&&fs::is_empty(saves));
        CHECK(!automatic.arm(restore,live,hor::Life::dead,101)); // cannot reset countdown
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,701,3099)&&fs::is_empty(saves));
        auto queued=automatic.poll(restore,live,hor::Life::dead,saves,701,3100);
        CHECK(queued&&queued->ticket==701&&queued->slot==hor::slot_name(saved_auto.package.base));
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,702,3101)&&restore.queued());
        CHECK(restore.authorize(live,hor::Life::dead,queued->slot,701,3102));
        auto pin=restore.loading(queued->slot.c_str());CHECK(pin==saved_auto.image);
        CHECK(restore.input(queued->slot.c_str(),pin->bytes.data(),pin->bytes.size(),true));
        CHECK(restore.stock_loaded(queued->slot.c_str(),pin,{world,*campaign,{level,pin->receipt,pin->bytes.size()},owner.actor_id}));
        CHECK(restore.event_ended(701));
        int new_story=0,new_actor=0;auto after=live;after.owner.story=&new_story;after.owner.actor=&new_actor;after.owner.world_epoch=0;
        CHECK(restore.finish(after,hor::Life::alive));
        auto interrupted=begin(2);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        CHECK(!automatic.poll(restore,live,hor::Life::alive,saves,703,3100)&&!restore.offered());
        CHECK(!fs::exists(saves/(hor::slot_name(interrupted.package.base)+".scop")));
        auto late=begin(3);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,704,8100)&&restore.offered());
        CHECK(!automatic.arm(restore,live,hor::Life::dead,8101)&&!fs::exists(saves/(hor::slot_name(late.package.base)+".scop")));
        restore.clear();
        auto manual=begin(4);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        queued=restore.prepare(live,hor::Life::dead,saves,705,200);CHECK(queued&&queued->slot==hor::slot_name(manual.package.base));
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,706,3100)&&restore.queued()); // operator preempts timer
        CHECK(restore.authorize(live,hor::Life::dead,queued->slot,705,3101));restore.clear();
        auto wrong=begin(5);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        auto changed_owner=live;changed_owner.owner.story=&other_owner;
        CHECK(!automatic.poll(restore,changed_owner,hor::Life::dead,saves,707,3100)&&!restore.offered());
        CHECK(!fs::exists(saves/(hor::slot_name(wrong.package.base)+".scop")));
        auto tampered=begin(6);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        const auto altered=transfer/(tampered.package.slot+".scop");
        {std::fstream f(altered,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('X');}
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,708,3100)&&!restore.offered());
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,709,3101)&&!fs::exists(saves/(hor::slot_name(tampered.package.base)+".scop")));
        // A timer issued against one Recovery instance cannot drive another
        // coordinator, even in a fixture that intentionally duplicates proof.
        auto duplicated=begin(7);hor::Gate separate_gate;hor::Recovery separate_recovery;
        CHECK(separate_gate.arm(owner,hor::Life::alive,duplicated));
        const auto duplicate_death=separate_gate.observe(owner,hor::Life::dead);auto duplicate_proof=separate_gate.take_death();
        CHECK(duplicate_death&&duplicate_death->eligible&&duplicate_proof&&separate_recovery.offer(std::move(*duplicate_proof)));
        CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        CHECK(!automatic.poll(separate_recovery,live,hor::Life::dead,saves,710,3100)&&restore.offered()&&separate_recovery.offered());
        CHECK(!fs::exists(saves/(hor::slot_name(duplicated.package.base)+".scop")));
        restore.clear();
        auto rewound=begin(8);CHECK(automatic.arm(restore,live,hor::Life::dead,100));
        CHECK(!automatic.poll(restore,live,hor::Life::dead,saves,711,99)&&restore.offered());
        CHECK(!fs::exists(saves/(hor::slot_name(rewound.package.base)+".scop")));
        std::cout<<"HOST_AUTO_FIXTURE_OK explicit fixture opt-in, exact death/one-shot native coordinator, bounded timer, no engine auto-load\n";
        return 0;
    }
    hor::AutoFixture disabled_even_with_flag(false,"1"),disabled_without_flag(true,nullptr),bad_flag(true,"true");
    CHECK(!disabled_even_with_flag.enabled()&&!disabled_without_flag.enabled()&&!bad_flag.enabled());
    CHECK(!restore.prepare(live,hor::Life::dead,saves,101,100)); // even a dead actor is not a confirmed death edge
    (void)begin(1);
    CHECK(!gate.take_death()&&restore.offered()&&fs::is_empty(saves));
    CHECK(!automatic.arm(restore,live,hor::Life::dead,100)&&!automatic.poll(restore,live,hor::Life::dead,saves,999,3100)&&fs::is_empty(saves)); // still no native load or slot write
    auto alive=restore.prepare(live,hor::Life::alive,saves,101,100);
    CHECK(!alive&&!restore.offered()); // stale death no longer grants confirmation
    (void)begin(2);
    auto mismatched=live;mismatched.owner.story=&other_owner; // exact old owner no longer alive in this scope
    CHECK(!restore.prepare(mismatched,hor::Life::dead,saves,102,100)&&fs::is_empty(saves));
    auto changed=begin(3);
    const auto changed_path=transfer/(changed.package.slot+".scop");
    {std::fstream f(changed_path,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('X');}
    CHECK(!restore.prepare(live,hor::Life::dead,saves,103,100)&&fs::is_empty(saves));
    auto stale=begin(4);auto cmd=restore.prepare(live,hor::Life::dead,saves,104,100);
    CHECK(cmd&&cmd->slot==hor::slot_name(stale.package.base)&&cmd->ticket==104&&!restore.requires_pinned());
    CHECK(restore.current_dead(live,hor::Life::dead,5099)&&!restore.current_dead(live,hor::Life::dead,5100));
    CHECK(!restore.authorize(live,hor::Life::dead,cmd->slot,104,5100)); // exact timeout
    CHECK(!restore.loading(cmd->slot.c_str())&&!restore.fenced());
    auto collision=begin(5);const auto occupied=saves/(hor::slot_name(collision.package.base)+".scop");
    {std::ofstream f(occupied);f<<"untouched existing stock save";}
    CHECK(!restore.prepare(live,hor::Life::dead,saves,105,100));
    {std::ifstream f(occupied);std::string value;std::getline(f,value);CHECK(value=="untouched existing stock save");}
    (void)begin(6);cmd=restore.prepare(live,hor::Life::dead,saves,106,100);CHECK(cmd);
    {std::fstream f(saves/(cmd->slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('X');}
    CHECK(!restore.authorize(live,hor::Life::dead,cmd->slot,106,101)&&!restore.fenced());
    auto good=begin(7);cmd=restore.prepare(live,hor::Life::dead,saves,107,100);CHECK(cmd);
    CHECK(!restore.authorize(live,hor::Life::dead,"another-slot",107,101));
    CHECK(!restore.authorize(live,hor::Life::dead,cmd->slot,107,102)); // mismatched event cannot later replay
    good=begin(8);cmd=restore.prepare(live,hor::Life::dead,saves,108,100);CHECK(cmd);
    CHECK(restore.authorize(live,hor::Life::dead,cmd->slot,108,101)&&restore.requires_pinned()&&restore.fenced());
    CHECK(!restore.input_consumed()); // authorized alone is insufficient
    auto pinned=restore.loading(cmd->slot.c_str());CHECK(pinned==good.image);
    CHECK(!restore.input_consumed()); // borrowing the image is not consuming it
    CHECK(restore.input(cmd->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.input_consumed());
    const hor::StockFacts fact{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id};
    CHECK(restore.stock_loaded(cmd->slot.c_str(),pinned,fact));
    CHECK(restore.event_ended(108)&&!restore.requires_pinned()&&restore.fenced());
    int new_story=0,new_actor=0;
    auto after=live;after.owner.story=&new_story;after.owner.actor=&new_actor;after.owner.world_epoch=0; // closed transport fence
    CHECK(restore.finish(after,hor::Life::alive)&&!restore.fenced());
    CHECK(!restore.finish(after,hor::Life::alive)&&!restore.loading(cmd->slot.c_str()));
    auto badload=begin(9);cmd=restore.prepare(live,hor::Life::dead,saves,109,100);CHECK(cmd);
    CHECK(restore.authorize(live,hor::Life::dead,cmd->slot,109,101));
    pinned=restore.loading(cmd->slot.c_str());CHECK(pinned==badload.image);
    auto altered=pinned->bytes;altered.back()^=1;
    CHECK(!restore.input_consumed());
    CHECK(!restore.input(cmd->slot.c_str(),altered.data(),altered.size(),true));
    CHECK(restore.requires_pinned()&&!restore.input_consumed()); // rejected image cannot unload ALife
    CHECK(!restore.stock_loaded(cmd->slot.c_str(),pinned,fact)&&!restore.event_ended(109)&&restore.fenced());
    CHECK(!restore.finish(after,hor::Life::alive));restore.clear();
    auto wrong_world=begin(10);cmd=restore.prepare(live,hor::Life::dead,saves,110,100);CHECK(cmd);
    CHECK(restore.authorize(live,hor::Life::dead,cmd->slot,110,101));
    pinned=restore.loading(cmd->slot.c_str());CHECK(pinned==wrong_world.image);
    CHECK(!restore.input_consumed()); // borrowing the image is not consuming it
    CHECK(restore.input(cmd->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.input_consumed());
    auto wrong_fact=hor::StockFacts{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id};wrong_fact.campaign[0]^=1;
    CHECK(!restore.stock_loaded(cmd->slot.c_str(),pinned,wrong_fact)&&restore.fenced()&&!restore.event_ended(110));
    restore.clear();
    auto wrong_owner=begin(11);cmd=restore.prepare(live,hor::Life::dead,saves,111,100);CHECK(cmd);
    CHECK(restore.authorize(live,hor::Life::dead,cmd->slot,111,101));
    pinned=restore.loading(cmd->slot.c_str());CHECK(pinned==wrong_owner.image);
    CHECK(!restore.input_consumed()); // borrowing the image is not consuming it
    CHECK(restore.input(cmd->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.input_consumed());
    CHECK(restore.stock_loaded(cmd->slot.c_str(),pinned,{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id}));
    CHECK(restore.event_ended(111));after.owner.server=&other_owner;
    CHECK(!restore.finish(after,hor::Life::alive)&&restore.fenced());
    restore.clear();after.owner.server=owner.server;
    auto group=begin(12);cmd=restore.prepare(live,hor::Life::dead,saves,112,100);CHECK(cmd);
    CHECK(restore.authorize(live,hor::Life::dead,cmd->slot,112,101));
    pinned=restore.loading(cmd->slot.c_str());CHECK(pinned==group.image);
    CHECK(!restore.input_consumed()); // borrowing the image is not consuming it
    CHECK(restore.input(cmd->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.input_consumed());
    CHECK(restore.stock_loaded(cmd->slot.c_str(),pinned,{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id}));
    CHECK(restore.event_ended(112));
    const auto group_file=store.checkpoint_file(profile,*campaign,{level,pinned->receipt,pinned->bytes.size()});
    {std::fstream f(group_file,std::ios::in|std::ios::out|std::ios::binary);f.seekg(-1,std::ios::end);char byte{};f.get(byte);f.seekp(-1,std::ios::end);f.put(static_cast<char>(byte^1));}
    CHECK(!restore.finish(after,hor::Life::alive)&&restore.fenced());
    // A real managed row is not actor0. Its local HP edge can consume the same
    // pinned world and private inventory group while actor0 remains alive.
    restore.clear();auto managed=package(13);CHECK(gate.arm(owner,hor::Life::alive,managed));
    lifetime::Owner role_life,body_life,other_body;
    const auto base=managed.package.base;
    native_guest_role::Scope exact{{11,owner.epoch,3,7},99,owner.world_epoch,3,4,{8,9,10,member->player()}};
    native_guest_role::Frame ack{native_guest_role::Op::acknowledge,exact,4,{17,30}};
    auto sample=[&](hor::ManagedLife& window, const native_guest_role::Frame& a,const lifetime::Mark& mark,
                    std::uint64_t step,bool alive,float hp){
        return window.observe(base,*member,world,exact,17,role_life.mark(),mark,a,step,alive,hp);
    };
    hor::ManagedLife life;CHECK(!sample(life,ack,body_life.mark(),31,false,0)); // startup dead
    hor::ManagedLife swapped;CHECK(!sample(swapped,ack,body_life.mark(),31,true,1));
    CHECK(!sample(swapped,ack,other_body.mark(),32,false,0)); // recreated native body
    hor::ManagedLife replay;CHECK(!sample(replay,ack,body_life.mark(),31,true,1));
    CHECK(!sample(replay,ack,body_life.mark(),30,false,0)); // reverse native step
    hor::ManagedLife silent;CHECK(!sample(silent,ack,body_life.mark(),31,true,1));
    auto grant=ack;grant.op=native_guest_role::Op::grant;
    CHECK(!sample(silent,grant,body_life.mark(),32,false,0)); // sent, not acknowledged
    CHECK(!sample(silent,ack,body_life.mark(),33,false,0));
    hor::ManagedLife nonfinite;CHECK(!sample(nonfinite,ack,body_life.mark(),31,true,1));
    CHECK(!sample(nonfinite,ack,body_life.mark(),32,false,std::numeric_limits<float>::quiet_NaN()));
    CHECK(!sample(nonfinite,ack,body_life.mark(),33,false,0));
    hor::ManagedLife old;CHECK(!sample(old,ack,body_life.mark(),31,true,1));
    auto reused=ack;reused.scope.identity.birth++;
    CHECK(!sample(old,reused,body_life.mark(),32,false,0)); // same id is not the same birth
    hor::ManagedLife valid;CHECK(!sample(valid,ack,body_life.mark(),31,true,.0001f));
    auto edge=sample(valid,ack,body_life.mark(),32,false,-.1f);CHECK(edge);
    CHECK(!sample(valid,ack,body_life.mark(),33,false,0));
    CHECK(edge->belongs(owner.epoch,owner.level,world,owner.world_epoch,*campaign));
    CHECK(!edge->belongs(owner.epoch+1,owner.level,world,owner.world_epoch,*campaign));
    CHECK(!edge->belongs(owner.epoch,owner.level+1,world,owner.world_epoch,*campaign));
    CHECK(!edge->belongs(owner.epoch,owner.level,{},owner.world_epoch,*campaign));
    CHECK(!edge->belongs(owner.epoch,owner.level,world,owner.world_epoch+1,*campaign));
    CHECK(!edge->belongs(owner.epoch,owner.level,world,owner.world_epoch,member->player()));
    // Stock-owned bleeding can continue during a transient missing ACK.
    // Only the previously acknowledged same local role/body/link and a NEW
    // synchronous clock step with real positive->terminal HP is eligible.
    lifetime::Owner clock_link,wrong_link;
    auto tick=[&](hor::ManagedLife& window,const lifetime::Mark& marked_body,const lifetime::Mark& marked_link,
                  const native_guest_role::Scope& scoped,std::uint64_t step,float before,float after){
        return window.observe_wound_clock(base,*member,world,scoped.token,scoped.grant,scoped.world,scoped.identity,17,
            role_life.mark(),marked_body,marked_link,step,before>0.f,before,after>0.f,after);
    };
    auto admitted_clock=[&](hor::ManagedLife& window){return window.observe(base,*member,world,exact,17,role_life.mark(),body_life.mark(),ack,31,true,.2f,clock_link.mark());};
    hor::ManagedLife unacknowledged;CHECK(!tick(unacknowledged,body_life.mark(),clock_link.mark(),exact,32,.2f,0));
    hor::ManagedLife no_link;CHECK(!sample(no_link,ack,body_life.mark(),31,true,.2f));
    CHECK(!tick(no_link,body_life.mark(),clock_link.mark(),exact,32,.2f,0));
    hor::ManagedLife wrong_clock;CHECK(!admitted_clock(wrong_clock));wrong_clock.ack_gap();
    CHECK(!tick(wrong_clock,body_life.mark(),wrong_link.mark(),exact,32,.2f,0));
    CHECK(!tick(wrong_clock,body_life.mark(),clock_link.mark(),exact,33,.2f,0));
    hor::ManagedLife wrong_body_clock;CHECK(!admitted_clock(wrong_body_clock));wrong_body_clock.ack_gap();
    CHECK(!tick(wrong_body_clock,other_body.mark(),clock_link.mark(),exact,32,.2f,0));
    hor::ManagedLife wrong_token;CHECK(!admitted_clock(wrong_token));wrong_token.ack_gap();
    CHECK(!tick(wrong_token,body_life.mark(),clock_link.mark(),reused.scope,32,.2f,0));
    hor::ManagedLife hard_gap;CHECK(!admitted_clock(hard_gap));hard_gap.gap();
    CHECK(!tick(hard_gap,body_life.mark(),clock_link.mark(),exact,32,.2f,0));
    hor::ManagedLife same_step;CHECK(!admitted_clock(same_step));same_step.ack_gap();
    CHECK(!tick(same_step,body_life.mark(),clock_link.mark(),exact,31,.2f,0));
    CHECK(!tick(same_step,body_life.mark(),clock_link.mark(),exact,32,.2f,0));
    hor::ManagedLife live_clock;CHECK(!admitted_clock(live_clock));
    hor::Gate clock_gate;CHECK(clock_gate.arm(owner,hor::Life::alive,managed)&&clock_gate.present(live_clock,clock_link.mark(),100));
    live_clock.ack_gap();CHECK(!clock_gate.present(live_clock,clock_link.mark(),101)); // no fresh host-death presence from a clock
    CHECK(!tick(live_clock,body_life.mark(),clock_link.mark(),exact,32,.2f,.1f));live_clock.ack_gap();
    auto wound_edge=tick(live_clock,body_life.mark(),clock_link.mark(),exact,33,.1f,0.f);CHECK(wound_edge);
    CHECK(!tick(live_clock,body_life.mark(),clock_link.mark(),exact,34,.1f,0.f));
    CHECK(clock_gate.confirm_managed(owner,hor::Life::alive,*wound_edge)&&!clock_gate.confirm_managed(owner,hor::Life::alive,*wound_edge));
    auto wound_proof=clock_gate.take_death();hor::Recovery wound_recovery;
    CHECK(wound_proof&&wound_recovery.offer(std::move(*wound_proof))&&wound_recovery.managed()&&wound_recovery.automatic());
    // A genuinely synchronous native pulse can kill an already observed
    // actor at the same solve, unlike a wound tick which MUST advance.
    hor::ManagedLife pulse;CHECK(!admitted_clock(pulse));
    CHECK(pulse.observe(base,*member,world,exact,17,role_life.mark(),body_life.mark(),ack,31,false,0.f,clock_link.mark()));
    CHECK(gate.confirm_managed(owner,hor::Life::alive,*edge));
    CHECK(!gate.confirm_managed(owner,hor::Life::alive,*edge)); // one party rollback
    CHECK(!edge->belongs(owner.epoch,owner.level,world,owner.world_epoch,*campaign));
    auto proof=gate.take_death();CHECK(proof&&restore.offer(std::move(*proof)));
    role_life.retire();body_life.retire(); // source gone BEFORE QuickLoad
    CHECK(restore.managed()&&restore.current_dead(live,hor::Life::alive,200));
    CHECK(!restore.current_dead(live,hor::Life::unknown,200));
    auto queued=restore.prepare(live,hor::Life::alive,saves,113,200);CHECK(queued);
    CHECK(restore.authorize(live,hor::Life::alive,queued->slot,113,201));
    pinned=restore.loading(queued->slot.c_str());CHECK(pinned==managed.image);
    CHECK(restore.input(queued->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.stock_loaded(queued->slot.c_str(),pinned,{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id}));
    CHECK(restore.event_ended(113)&&restore.finish(after,hor::Life::alive));
    auto later=package(14);CHECK(gate.arm(owner,hor::Life::alive,later));
    CHECK(!gate.confirm_managed(owner,hor::Life::alive,*edge)); // old edge cannot consume new snapshot
    auto cargo=package(15,false);
    personal::State supplies{};supplies.money=321;supplies.hand=3;supplies.items={{1,personal::Kind::medkit,3,1000,0},{2,personal::Kind::bread,2,1000,0},{3,personal::Kind::pm,1,731,4},{4,personal::Kind::ammo9x18,17,1000,0}};
    CHECK(personal::exact_pm_condition(supplies.items[2],.73121f));
    supplies.wounds=managed_wound::Snapshot{};managed_wound::Row saved_wound{};saved_wound.bone=4;
    saved_wound.size_bits[7]=managed_wound::bits(.034561f);supplies.wounds->rows.push_back(saved_wound);supplies.wounds->bleeding=true;
    CHECK(store.seal_checkpoint(profile,*campaign,hor::key(cargo.package),{{*member,1,supplies}}).status==personal::Status::created);
    hor::Gate legacy;CHECK(!legacy.arm(owner,hor::Life::alive,cargo));
    CHECK(!legacy.managed_checkpoint_ready(owner,cargo.package.base,*member));
    cargo.managed_supplies=true;
    CHECK(gate.arm(owner,hor::Life::alive,cargo));
    CHECK(gate.managed_checkpoint_ready(owner,cargo.package.base,*member)); // exact durable V4 group already armed
    auto stale_owner=owner;stale_owner.world_epoch+=2;CHECK(!gate.managed_checkpoint_ready(stale_owner,cargo.package.base,*member));
    auto stale_base=cargo.package.base;stale_base.generation++;CHECK(!gate.managed_checkpoint_ready(owner,stale_base,*member));
    const auto foreign_member=personal::bind_guest(profile,*campaign,{91,92});CHECK(foreign_member&&!gate.managed_checkpoint_ready(owner,cargo.package.base,*foreign_member));
    auto host=gate.observe(owner,hor::Life::dead);auto confirmed=gate.take_death();CHECK(host&&host->eligible&&confirmed&&restore.offer(std::move(*confirmed)));
    CHECK(!gate.managed_checkpoint_ready(owner,cargo.package.base,*member)); // death irreversibly consumed prior candidate
    CHECK(!restore.current_dead(live,hor::Life::dead,700)); // cannot restore managed ruck as legacy
    auto managed_live=live;managed_live.managed_supplies=true;
    CHECK(restore.current_dead(managed_live,hor::Life::dead,700));queued=restore.prepare(managed_live,hor::Life::dead,saves,115,700);CHECK(queued);
    CHECK(restore.authorize(managed_live,hor::Life::dead,queued->slot,115,701));pinned=restore.loading(queued->slot.c_str());CHECK(pinned==cargo.image);
    CHECK(restore.input(queued->slot.c_str(),pinned->bytes.data(),pinned->bytes.size(),true));
    CHECK(restore.stock_loaded(queued->slot.c_str(),pinned,{world,*campaign,{level,pinned->receipt,pinned->bytes.size()},owner.actor_id}));
    CHECK(restore.event_ended(115));after.managed_supplies=true;CHECK(restore.finish(after,hor::Life::alive));
    auto resume=restore.take_resume();CHECK(resume&&!restore.take_resume());
    // An actual verified native post-load owner has replaced the old actor;
    // profile, world, level, immutable group and fresh world generation still
    // have to match before a one-shot re-export can enter the stock writer.
    hor::StockFacts source_facts{world,*campaign,hor::key(cargo.package),owner.actor_id};
    auto rejoined=after;rejoined.owner.world_epoch=3;
    auto stale_rejoin=rejoined;stale_rejoin.owner.world_epoch=0;CHECK(!resume->current(stale_rejoin,source_facts));
    auto foreign=rejoined;foreign.owner.epoch++;CHECK(!resume->current(foreign,source_facts));
    foreign=rejoined;foreign.owner.actor=&other_owner;CHECK(!resume->current(foreign,source_facts));
    auto wrong_facts=source_facts;wrong_facts.key.receipt++;CHECK(!resume->current(rejoined,wrong_facts));
    CHECK(resume->current(rejoined,source_facts));
    auto generated=resume->prepare(rejoined,source_facts,901);CHECK(generated&&checkpoint_file::valid_slot(*generated));
    CHECK(!resume->prepare(rejoined,source_facts,902));
    CHECK(!resume->enter("oxrmp_cp_153_0_0_0",rejoined,wrong_facts));
    CHECK(resume->enter(generated->c_str(),rejoined,source_facts)&&!resume->enter(generated->c_str(),rejoined,source_facts));
    // Simulate the new verified writer publication. It deliberately uses a
    // different world-image receipt yet keeps the independent durable row.
    const std::string new_data="new actual post-restore writer bytes";
    const checkpoint_file::Header new_header{UINT32_MAX,7,128};auto fresh=party_disk::capture(new_header.data(),new_data.data(),new_data.size());
    CHECK(fresh&&checkpoint_file::publish(saves,*generated,new_header,new_data.data(),new_data.size()));
    const auto new_key=personal::CheckpointKey{level,fresh->receipt,fresh->bytes.size()};
    const auto replayed=pending_inventory::capture_startup(pending_inventory::Approval::returning,false,
        pending_inventory::StartupSource{profile,*campaign,source_facts.key,*member,root},{},true);
    CHECK(replayed.state==personal_checkpoint_native::CaptureState::captured&&replayed.members.size()==1&&replayed.members.front().state==supplies);
    CHECK(store.seal_checkpoint(profile,*campaign,new_key,replayed.members).status==personal::Status::created);
    auto reconnect=pending_inventory::prepare(store,profile,*campaign,new_key,*member,pending_inventory::Approval::returning,[]{return true;},true);
    CHECK(reconnect&&reconnect->size()==1&&reconnect->front().state==supplies);
    const auto restored=hor::local_checkpoint(cargo);CHECK(restored&&restored->state==supplies);
    // A real host death auto-queues only for a still acknowledged local
    // participant. A plain pending observer retains the original manual path.
    auto presence_case=[&](unsigned generation,bool disconnect,std::uint64_t delay,bool automatic){
        auto snap=package(generation);hor::Gate g;hor::Recovery rr;
        if(!g.arm(owner,hor::Life::alive,snap))return false;
        hor::ManagedLife health;lifetime::Owner role,body,link;
        if(health.observe(snap.package.base,*member,world,exact,17,role.mark(),body.mark(),ack,31,true,1.f))return false;
        if(!g.present(health,link.mark(),100))return false;
        if(disconnect)link.retire();
        auto notice=g.observe(owner,hor::Life::dead,100+delay);auto death=g.take_death();
        return notice&&notice->eligible&&death&&rr.offer(std::move(*death))&&rr.automatic()==automatic&&
            !rr.current_dead(live,hor::Life::alive,101)&&rr.current_dead(live,hor::Life::dead,101);
    };
    CHECK(presence_case(16,false,10,true));
    CHECK(presence_case(17,true,10,false));
    CHECK(presence_case(18,false,750,false));
    // Cold restart can produce the same exact native checkpoint and process
    // counters. A new local death/owner proof may reuse the already verified
    // reserved file without overwriting it; no old event or authorization.
    auto repeated=package(19);
    auto arm_death=[&](hor::Gate& g,hor::Recovery& r,const hor::Context& context){
        if(!g.arm(context.owner,hor::Life::alive,repeated))return false;
        const auto notice=g.observe(context.owner,hor::Life::dead);
        auto dead=g.take_death();return notice&&notice->eligible&&dead&&r.offer(std::move(*dead));
    };
    hor::Gate prior_gate;hor::Recovery prior;
    CHECK(arm_death(prior_gate,prior,live));const auto old_cmd=prior.prepare(live,hor::Life::dead,saves,170,900);CHECK(old_cmd);
    const auto old_file=saves/(old_cmd->slot+".scop");CHECK(dropin_local::io::equal_bytes(old_file,repeated.image->bytes));
    const auto old_time=fs::last_write_time(old_file);prior.clear();
    int restarted_server,restarted_scene,restarted_story,restarted_actor;
    auto restarted=live;
    restarted.owner.server=&restarted_server;restarted.owner.scene=&restarted_scene;restarted.owner.story=&restarted_story;restarted.owner.actor=&restarted_actor;
    hor::Gate new_gate;hor::Recovery new_recovery;
    CHECK(arm_death(new_gate,new_recovery,restarted));
    const auto repeat_cmd=new_recovery.prepare(restarted,hor::Life::dead,saves,171,910);
    CHECK(repeat_cmd&&repeat_cmd->slot==old_cmd->slot&&repeat_cmd->ticket!=old_cmd->ticket);
    CHECK(fs::last_write_time(old_file)==old_time&&dropin_local::io::equal_bytes(old_file,repeated.image->bytes));
    CHECK(new_recovery.authorize(restarted,hor::Life::dead,repeat_cmd->slot,171,911));
    CHECK(new_recovery.loading(repeat_cmd->slot.c_str())==repeated.image);new_recovery.clear();
    // An exact byte copy with multiple native file links is not an immutable
    // private recovery slot. Where hard links are supported, refuse that
    // occupied name without removing or rewriting either linked file.
    std::error_code link_error;const auto extra=saves/"linked-copy.scop";
    fs::create_hard_link(old_file,extra,link_error);
    if(!link_error){
        hor::Gate linked_gate;hor::Recovery linked;
        CHECK(arm_death(linked_gate,linked,restarted));
        CHECK(!linked.prepare(restarted,hor::Life::dead,saves,172,920)&&!linked.offered());
        CHECK(fs::exists(extra)&&fs::last_write_time(old_file)==old_time&&dropin_local::io::equal_bytes(extra,repeated.image->bytes));
    }
    // A different legitimately selected member can later possess the
    // real native role. Recovery still pins the entire immutable group,
    // not the member whose UUID sorts first or the launcher primary.
    const std::string secondary_id="00000000000000610000000000000062";
    const auto secondary=personal::bind_guest(profile,*campaign,{97,98});
    CHECK(secondary&&store.join(*secondary,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
    const auto roster=session+secondary_id+player;
    CHECK(dropin_local::io::write(root,"guest.party",dropin_local::Bytes(roster.begin(),roster.end())));
    auto party_case=package(20,false);party_case.managed_supplies=true;
    auto secondary_state=personal::managed_starter();secondary_state.money=87;
    CHECK(store.seal_checkpoint(profile,*campaign,hor::key(party_case.package),{{*member,1,supplies},{*secondary,1,secondary_state}}).status==personal::Status::created);
    hor::Gate party_gate;hor::Recovery party_restore;
    CHECK(party_gate.arm(owner,hor::Life::alive,party_case));
    CHECK(party_gate.managed_checkpoint_ready(owner,party_case.package.base,*secondary));
    auto secondary_scope=exact;secondary_scope.identity.member=secondary->player();
    secondary_scope.token.peer=4;secondary_scope.token.serial=8;secondary_scope.grant=100;
    secondary_scope.identity.id=18;secondary_scope.identity.native_client=19;secondary_scope.identity.birth=20;
    auto secondary_ack=ack;secondary_ack.scope=secondary_scope;secondary_ack.solved.role=18;
    hor::ManagedLife secondary_life;lifetime::Owner secondary_role,secondary_body,secondary_link;
    CHECK(!secondary_life.observe(party_case.package.base,*secondary,world,secondary_scope,18,
        secondary_role.mark(),secondary_body.mark(),secondary_ack,31,true,1.f));
    CHECK(party_gate.present(secondary_life,secondary_link.mark(),1000));
    // Actual host-death rollback may remain automatic if any independently
    // acknowledged managed guest is fresh, even after another peer ACK gap.
    {
        hor::Gate concurrent;hor::Recovery host_recovery;
        CHECK(concurrent.arm(owner,hor::Life::alive,party_case));
        hor::ManagedLife primary_life,guest_life;
        lifetime::Owner p_role,p_body,p_link,g_role,g_body,g_link;
        CHECK(!primary_life.observe(party_case.package.base,*member,world,exact,17,p_role.mark(),p_body.mark(),ack,31,true,1.f));
        CHECK(!guest_life.observe(party_case.package.base,*secondary,world,secondary_scope,18,g_role.mark(),g_body.mark(),secondary_ack,31,true,1.f));
        CHECK(concurrent.present(primary_life,p_link.mark(),1000));
        CHECK(concurrent.present(guest_life,g_link.mark(),1001));
        guest_life.ack_gap();CHECK(!concurrent.present(guest_life,g_link.mark(),1002));
        const auto notice=concurrent.observe(owner,hor::Life::dead,1003);auto death=concurrent.take_death();
        CHECK(notice&&notice->eligible&&death&&host_recovery.offer(std::move(*death))&&host_recovery.automatic()); // a fresh guest survives another guest ACK gap
    }
    auto party_edge=secondary_life.observe(party_case.package.base,*secondary,world,secondary_scope,18,
        secondary_role.mark(),secondary_body.mark(),secondary_ack,32,false,0.f);
    CHECK(party_edge&&party_gate.confirm_managed(owner,hor::Life::alive,*party_edge));
    auto party_death=party_gate.take_death();CHECK(party_death&&party_restore.offer(std::move(*party_death)));
    CHECK(party_restore.managed()&&party_restore.current_dead(managed_live,hor::Life::alive,1001));
#ifdef _WIN32
    // Authenticated native campaign uses its actual DPAPI approved stable
    // roster, not the legacy guest.member/guest.party fixture. A native
    // death of the non-primary guest recovers both independent members.
    {
        const auto remote_root=root/"remote-authenticated";CHECK(dropin_local::io::make_private_leaf(remote_root));
        const auto remote_transfer=remote_root/"transfer";const auto remote_campaign=dropin_local::initialize(remote_transfer);
        CHECK(remote_campaign&&dropin_local::claim(remote_transfer,*remote_campaign));
        auto first=remote_member_auth::enroll_host(profile,*remote_campaign,true);CHECK(first);
        struct Revoke {
            const Profile& profile;personal::Guid campaign;std::vector<personal::Guid> ids;
            ~Revoke(){for(const auto& id:ids)(void)remote_member_auth::revoke(remote_member_auth::Role::host,profile,campaign,id,true);}
        } revoke{profile,*remote_campaign,{first->member}};
        auto second=remote_member_auth::enroll_host(profile,*remote_campaign,true);CHECK(second);revoke.ids.push_back(second->member);
        const auto a=personal::bind_guest(profile,*remote_campaign,first->member),b=personal::bind_guest(profile,*remote_campaign,second->member);
        CHECK(a&&b&&a->player()!=b->player());
        personal::Store private_store(remote_root);
        auto state_a=personal::managed_armed_starter(),state_b=state_a;state_a.money=78;state_b.money=98;
        auto native_owner=owner;
        checkpoint_file::Header header{UINT32_MAX,7,128};const std::string bytes="exact remote native group fixture";
        const auto image=party_disk::capture(header.data(),bytes.data(),bytes.size());CHECK(image);
        const bootstrap::BaselineId base{native_owner.epoch,native_owner.level,image->receipt,image->bytes.size(),1};
        const auto manifest=dropin_local::describe(profile,world,*remote_campaign,base);CHECK(manifest);
        auto first_key=hor::key(*manifest);first_key.receipt=first_key.receipt==1?2:1;
        CHECK(private_store.create_first_armed_group(profile,*remote_campaign,first_key,{*a,*b},[]{return true;}).status==personal::Status::created);
        CHECK(private_store.join(*b,personal::Arrival::first,personal::StarterKit::managed_armed).status==personal::Status::conflict);
        auto world_sample=std::make_shared<save_world_witness::Sample>();world_sample->party={world,native_owner.epoch,native_owner.level,native_owner.actor_id,{1}};
        world_sample->objects.push_back({native_owner.actor_id,UINT16_MAX,UINT16_MAX,1});world_sample->journal={1,0,8,90};world_sample->object_digest=91;
        save_world_witness::Ledger remote_world;
        const auto proof=remote_world.seal(world_sample,world_sample->party,*remote_campaign,base,1);
        CHECK(proof&&dropin_local::publish(remote_transfer,*manifest,image));
        CHECK(private_store.seal_checkpoint(profile,*remote_campaign,hor::key(*manifest),{{*a,1,state_a},{*b,1,state_b}}).status==personal::Status::created);
        const hor::Candidate candidate{*manifest,*proof,image,remote_transfer,true,true};
        hor::Context context{native_owner,profile,remote_transfer,true,{},true};
        hor::Gate authenticated_gate;hor::Recovery authenticated_recovery;
        CHECK(authenticated_gate.arm(native_owner,hor::Life::alive,candidate));
        CHECK(authenticated_gate.managed_checkpoint_ready(native_owner,base,*a)&&authenticated_gate.managed_checkpoint_ready(native_owner,base,*b));
        const auto& selected=a->player()<b->player()?*b:*a; // deliberately not representative/first
        auto scope=secondary_scope;scope.identity.member=selected.player();
        auto grant=secondary_ack;grant.scope=scope;
        hor::ManagedLife native_life;lifetime::Owner rr,bb,ll;
        CHECK(!native_life.observe(base,selected,world,scope,18,rr.mark(),bb.mark(),grant,31,true,1.f));
        CHECK(native_life.observed_positive()&&authenticated_gate.present(native_life,ll.mark(),1000));
        auto dead=native_life.observe(base,selected,world,scope,18,rr.mark(),bb.mark(),grant,32,false,0.f);
        CHECK(dead&&authenticated_gate.confirm_managed(native_owner,hor::Life::alive,*dead));
        CHECK(!authenticated_gate.confirm_managed(native_owner,hor::Life::alive,*dead));
        auto terminal=authenticated_gate.take_death();
        CHECK(terminal&&authenticated_recovery.offer(std::move(*terminal))&&authenticated_recovery.authenticated_remote()&&authenticated_recovery.automatic());
        auto remote_cmd=authenticated_recovery.prepare(context,hor::Life::alive,saves,190,1010);CHECK(remote_cmd);
        CHECK(authenticated_recovery.authorize(context,hor::Life::alive,remote_cmd->slot,190,1011));
        auto native_pin=authenticated_recovery.loading(remote_cmd->slot.c_str());CHECK(native_pin==image);
        CHECK(authenticated_recovery.input(remote_cmd->slot.c_str(),native_pin->bytes.data(),native_pin->bytes.size(),true));
        const hor::StockFacts fact{world,*remote_campaign,hor::key(*manifest),native_owner.actor_id};
        CHECK(authenticated_recovery.stock_loaded(remote_cmd->slot.c_str(),native_pin,fact)&&authenticated_recovery.event_ended(190));
        int destination_story{},destination_actor{};auto destination=context;
        destination.owner.story=&destination_story;destination.owner.actor=&destination_actor;destination.owner.world_epoch=0;
        CHECK(authenticated_recovery.finish(destination,hor::Life::alive));
        auto resume=authenticated_recovery.take_resume();
        destination.owner.world_epoch=3;
        CHECK(resume&&resume->authenticated_remote()&&resume->current(destination,fact));
        // Host death also automatically restores an explicitly shared
        // authenticated campaign if both enrolled members are currently absent.
        hor::Gate absent_gate;hor::Recovery absent_recovery;
        CHECK(absent_gate.arm(native_owner,hor::Life::alive,candidate));
        auto notice=absent_gate.observe(native_owner,hor::Life::dead);
        auto host_edge=absent_gate.take_death();
        CHECK(notice&&notice->eligible&&host_edge&&absent_recovery.offer(std::move(*host_edge))&&absent_recovery.automatic());
    }
#endif
    std::cout<<"HOST_ONLY_RECOVERY_OK manual dead-owner confirmation, generated exclusive slot, exact stock input, loaded graph and live actor proof, no fake guest load\n";
}
