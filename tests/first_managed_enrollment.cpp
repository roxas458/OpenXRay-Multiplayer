#include "host_only_recovery.hpp"
#include "managed_supply_checkpoint.hpp"
#include "remote_live_group_save.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace oxrmp;
namespace hor=host_only_rollback; namespace pi=pending_inventory; namespace fs=std::filesystem;
#define CHECK(v) do{if(!(v)){std::cerr<<"first managed enrollment failed "<<__LINE__<<": " #v<<"\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-first-managed-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));
    struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const std::string session="00000000000000010000000000000002",player="00000000000000030000000000000004";
    const auto marker=session+player;
    const party_profile::World world{{7,8},{9,10}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"local-"+session),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    enum class Case{guest_death,host_death,wrong_base,wrong_owner,fenced,dead_before_pair,ordinary_missing,tampered,armed_guest_death,armed_host_death,wrong_recipe,wrong_recipe_inverse};
    for(auto which:{Case::guest_death,Case::host_death,Case::wrong_base,Case::wrong_owner,Case::fenced,Case::dead_before_pair,Case::ordinary_missing,Case::tampered,Case::armed_guest_death,Case::armed_host_death,Case::wrong_recipe,Case::wrong_recipe_inverse}){
        const auto dir=root/std::to_string(static_cast<unsigned>(which));CHECK(dropin_local::io::make_private_leaf(dir));
        const auto transfer=dir/"transfer";auto campaign=dropin_local::initialize(transfer);
        CHECK(campaign&&dropin_local::claim(transfer,*campaign));
        CHECK(dropin_local::io::write(dir,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
        const auto member=dropin_member::binding(transfer,profile,*campaign);CHECK(member);
        const personal::Store store(dir);
        int server,scene,story,actor,other;
        hor::Owner owner{&server,&scene,&story,&actor,world,77,level,1,0,0};
        const checkpoint_file::Header h{UINT32_MAX,7,128};const std::string data="first verified stock writer bytes";
        const auto image=party_disk::capture(h.data(),data.data(),data.size());CHECK(image);
        const bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),1};
        const auto package=dropin_local::describe(profile,world,*campaign,base);CHECK(package);
        save_world_witness::Ledger ledger;
        auto sample=std::make_shared<save_world_witness::Sample>();sample->party={world,owner.epoch,level,owner.actor_id,{1}};
        sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});sample->journal={1,0,8,90};sample->object_digest=91;
        const auto proof=ledger.seal(sample,sample->party,*campaign,base,1);
        CHECK(proof&&dropin_local::publish(transfer,*package,image));
        const bool armed=which==Case::armed_guest_death||which==Case::armed_host_death||which==Case::wrong_recipe;
        const auto kit=armed?personal::StarterKit::managed_armed:personal::StarterKit::managed_supplies;
        const auto reserved=which==Case::wrong_recipe?personal::StarterKit::managed_supplies:
            which==Case::wrong_recipe_inverse?personal::StarterKit::managed_armed:kit;
        const auto recipe=personal::managed_recipe(kit);
        const hor::Candidate candidate{*package,*proof,image,transfer,true};
        auto legacy=candidate;legacy.managed_supplies=false;
        hor::Gate gate,unmanaged;
        CHECK(!unmanaged.await_first(owner,hor::Life::alive,legacy));
        if(which==Case::ordinary_missing){
            CHECK(!gate.arm(owner,hor::Life::alive,candidate));
            CHECK(!gate.await_first(owner,hor::Life::alive,candidate)); // ordinary rejection not repairable
        }else CHECK(gate.await_first(owner,hor::Life::alive,candidate,reserved)&&!gate.observe(owner,hor::Life::alive));
        if(which==Case::fenced)gate.fence();
        if(which==Case::dead_before_pair){
            const auto closed=gate.observe(owner,hor::Life::dead);CHECK(closed&&!closed->eligible);
            CHECK(!gate.observe(owner,hor::Life::alive));
        }
        const auto key=hor::key(*package);const auto witness=[](){return true;};
        std::optional<pi::FirstEnrollment> first,returning;
        CHECK(!pi::prepare(store,profile,*campaign,key,*member,pi::Approval::returning,witness,true,&returning)&&!returning);
        const auto namespace_path=dir/"oxrmp-personal-v1";
        CHECK(!fs::exists(namespace_path));
        unsigned prepared=0;
        auto preflight=[&]{++prepared;return true;};
        if(armed){
            CHECK(!pi::prepare(store,profile,*campaign,key,*member,pi::Approval::first,witness,true,&first,kit)&&!first&&!fs::exists(namespace_path));
            CHECK(!pi::prepare(store,profile,*campaign,key,*member,pi::Approval::first,witness,true,&first,kit,[](){return false;})&&!first&&!fs::exists(namespace_path));
            CHECK(!pi::prepare(store,profile,*campaign,key,*member,pi::Approval::returning,witness,true,&first,kit,preflight)&&!first&&!prepared&&!fs::exists(namespace_path));
        }
        const auto group=pi::prepare(store,profile,*campaign,key,*member,pi::Approval::first,witness,true,&first,kit,preflight);
        CHECK(group&&group->size()==1&&group->front().state==recipe&&first&&prepared==(armed?1u:0u));
        if(armed){
            CHECK(!recipe.hand&&recipe.items.size()==5&&recipe.items[0].kind==personal::Kind::pm&&!recipe.items[0].rounds&&recipe.items[1].kind==personal::Kind::ammo9x18&&recipe.items[1].count==8&&pi::managed_carry_units(recipe)==6);
        }else CHECK(std::none_of(recipe.items.begin(),recipe.items.end(),[](const auto& item){return item.kind==personal::Kind::pm||item.kind==personal::Kind::ammo9x18;}));
        // Both repeated first-armed and ordinary returning restore only the
        // immutable previously selected recipe, never invoke preflight/mint.
        const auto repeated=pi::prepare(store,profile,*campaign,key,*member,pi::Approval::first,witness,true,&returning,personal::StarterKit::managed_armed,preflight);
        CHECK(repeated&&repeated->front().state==recipe&&!returning&&prepared==(armed?1u:0u));
        auto other_member=personal::bind_guest(profile,*campaign,{89,90});CHECK(other_member);
        auto other_key=key;++other_key.receipt;
        CHECK(!pi::prepare(store,profile,*campaign,other_key,*other_member,pi::Approval::first,witness,true,&returning,personal::StarterKit::managed_armed,preflight));
        CHECK(!returning&&store.join(*other_member,personal::Arrival::first,personal::StarterKit::managed_armed).status==personal::Status::conflict);
        CHECK(store.join(*other_member,personal::Arrival::returning).status==personal::Status::missing);
        CHECK(pi::prepare(store,profile,*campaign,key,*member,pi::Approval::returning,witness,true,&returning)&&!returning);
        hor::Gate later;CHECK(!later.await_first(owner,hor::Life::alive,candidate)); // no longer pristine
        if(which==Case::tampered){
            std::fstream f(transfer/(package->slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);
            f.seekp(-1,std::ios::end);f.put('X');
        }
        auto selected=base;auto live=owner;
        if(which==Case::wrong_base)++selected.generation;
        if(which==Case::wrong_owner)live.story=&other;
        const bool guest_death=which==Case::guest_death||which==Case::armed_guest_death;
        const bool ok=guest_death||which==Case::host_death||which==Case::armed_host_death;
        managed_supply::Handoff custody;const managed_supply::Source source{profile,*campaign,key,group->front()};
        lifetime::Owner fresh_owner,foreign_owner;
        CHECK(custody.acquire(source,fresh_owner.mark())==recipe);
        auto fresh_v8=recipe;fresh_v8.wounds=managed_wound::Snapshot{};
        fresh_v8.metabolism=managed_metabolism::capture(.8f,0.f,.85f,.95f);CHECK(fresh_v8.metabolism);
        fresh_v8.psy_health_bits=managed_metabolism::one;fresh_v8.survival=managed_survival::Snapshot{};
        CHECK(pi::managed_state(fresh_v8));
        CHECK(!custody.snapshot_live(source,fresh_owner.mark(),fresh_v8)&&!custody.retire(fresh_owner.mark(),fresh_v8));
        // A genuine prepared but not yet confirmed first receipt is still
        // not an actual fresh survival owner, and an arbitrary capture
        // cannot turn the unknown durable starter into known-empty V8.
        CHECK(!custody.expect_first_survival(fresh_owner.mark(),source,recipe,*first));
        CHECK(gate.confirm_first(live,hor::Life::alive,selected,*first)==ok);
        CHECK(!custody.expect_first_survival(foreign_owner.mark(),source,recipe,*first));
        const bool pinned_counter=which==Case::armed_guest_death;
        CHECK(custody.expect_first_survival(fresh_owner.mark(),source,recipe,*first,pinned_counter)==ok);
        if(ok&&pinned_counter){
            CHECK(!custody.survival_matches(fresh_owner.mark(),fresh_v8.survival));
            fresh_v8.survival->counter=0;
        }
        if(ok)CHECK(custody.survival_matches(fresh_owner.mark(),fresh_v8.survival)&&
                    !custody.survival_matches(foreign_owner.mark(),fresh_v8.survival));
        CHECK(!gate.confirm_first(owner,hor::Life::alive,base,*first)); // one reservation
        if(!ok){CHECK(!custody.snapshot_live(source,fresh_owner.mark(),fresh_v8));CHECK(!gate.await_first(owner,hor::Life::alive,candidate)&&!gate.arm(owner,hor::Life::alive,candidate));continue;}
        CHECK(!custody.expect_first_survival(fresh_owner.mark(),source,recipe,*first)); // one-use exact proof
        auto forged_marker=fresh_v8;forged_marker.survival->marked=100;
        CHECK(!custody.snapshot_live(source,fresh_owner.mark(),recipe)&&!custody.snapshot_live(source,fresh_owner.mark(),forged_marker));
        // Controlled actual post-body native readback only: a known-empty
        // expected snapshot is not the former standalone starter nor a
        // positive survival flag. Retired same-history custody preserves it.
        CHECK(custody.snapshot_live(source,fresh_owner.mark(),fresh_v8)&&custody.retire(fresh_owner.mark(),fresh_v8));
        CHECK(custody.acquire(source,foreign_owner.mark())==fresh_v8&&!custody.retire(foreign_owner.mark(),recipe));
        CHECK(custody.retire(foreign_owner.mark(),fresh_v8));
        managed_supply::Handoff historical_load;lifetime::Owner historic;
        CHECK(historical_load.acquire(source,historic.mark())==recipe&&!historical_load.retire(historic.mark(),fresh_v8));
        CHECK(historical_load.retire(historic.mark(),recipe)); // genuine old-world rollback remains unknown
        // Real owner-local life window evidence after first group; no old
        // standalone profile, fake ready guest or additional host save.
        lifetime::Owner role,body,link;hor::ManagedLife life;
        const native_guest_role::Scope exact{{11,owner.epoch,3,7},99,owner.world_epoch,3,4,{8,9,10,member->player()}};
        const native_guest_role::Frame ack{native_guest_role::Op::acknowledge,exact,4,{17,30}};
        CHECK(!life.observe(base,*member,world,exact,17,role.mark(),body.mark(),ack,31,true,1.f));
        CHECK(gate.present(life,link.mark(),100));
        if(guest_death){
            auto edge=life.observe(base,*member,world,exact,17,role.mark(),body.mark(),ack,32,false,0.f);CHECK(edge);
            CHECK(gate.confirm_managed(owner,hor::Life::alive,*edge)&&!gate.confirm_managed(owner,hor::Life::alive,*edge));
        }else{
            auto notice=gate.observe(owner,hor::Life::dead,110);CHECK(notice&&notice->eligible&&notice->base==base);
        }
        auto death=gate.take_death();hor::Recovery recovery;
        CHECK(death&&recovery.offer(std::move(*death))&&recovery.automatic());
        CHECK(recovery.managed()==guest_death);
        const hor::Context context{owner,profile,transfer,true};
        const auto host_life=guest_death?hor::Life::alive:hor::Life::dead;
        CHECK(recovery.current_dead(context,host_life,120));
        const auto original=store.load_checkpoint(profile,*campaign,key);
        CHECK(pi::exact_group(original,*member,true)&&original.members.front().state==recipe);
    }
    // Actual pristine three-guest immutable group supplies two secondary
    // body receipts exactly once, not a way to turn historical unknown into
    // fresh condition. A failed early receipt is burned independently.
    {
        const auto dir=root/"party-first";CHECK(dropin_local::io::make_private_leaf(dir));
        const auto transfer=dir/"transfer";const auto campaign=dropin_local::initialize(transfer);
        CHECK(campaign&&dropin_local::claim(transfer,*campaign));
        const std::string p2="00000000000000050000000000000006",p3="00000000000000070000000000000008";
        const auto all=session+player+p2+p3;
        CHECK(dropin_local::io::write(dir,"guest.member",dropin_local::Bytes(marker.begin(),marker.end())));
        CHECK(dropin_local::io::write(dir,"guest.party",dropin_local::Bytes(all.begin(),all.end())));
        const auto primary=dropin_member::binding(transfer,profile,*campaign);
        const auto roster=dropin_member::party_bindings(transfer,profile,*campaign);
        CHECK(primary&&roster&&roster->size()==3);
        int server,scene,story,actor;hor::Owner owner{&server,&scene,&story,&actor,world,77,level,1,0,0};
        const checkpoint_file::Header h{UINT32_MAX,7,128};const std::string data="pristine actual three-member writer";
        const auto image=party_disk::capture(h.data(),data.data(),data.size());CHECK(image);
        const bootstrap::BaselineId base{owner.epoch,level,image->receipt,image->bytes.size(),1};
        const auto package=dropin_local::describe(profile,world,*campaign,base);CHECK(package);
        save_world_witness::Ledger ledger;auto sample=std::make_shared<save_world_witness::Sample>();
        sample->party={world,owner.epoch,level,owner.actor_id,{1}};
        sample->objects.push_back({owner.actor_id,UINT16_MAX,UINT16_MAX,1});sample->journal={1,0,8,90};sample->object_digest=91;
        const auto proof=ledger.seal(sample,sample->party,*campaign,base,1);
        CHECK(proof&&dropin_local::publish(transfer,*package,image));
        const auto key=hor::key(*package);const personal::Store store(dir);
        const hor::Candidate candidate{*package,*proof,image,transfer,true};hor::Gate gate;
        CHECK(gate.await_first(owner,hor::Life::alive,candidate));
        CHECK(gate.managed_enrollment_ready(owner,base,*primary,true));
        CHECK(!gate.managed_enrollment_ready(owner,base,*primary,false));
        for(const auto& key:*roster)if(!pi::same(key,*primary))CHECK(!gate.managed_enrollment_ready(owner,base,key,true));
        std::optional<pi::FirstEnrollment> first,returning;std::vector<std::optional<pi::FirstEnrollment>> siblings,restored_siblings;
        const auto group=pi::prepare(store,profile,*campaign,key,*primary,pi::Approval::first,[]{return true;},true,
            &first,personal::StarterKit::managed_supplies,{},*roster,&siblings);
        CHECK(group&&first&&!first->secondary()&&siblings.size()==2&&siblings[0]&&siblings[1]);
        CHECK(siblings[0]->secondary()&&siblings[1]->secondary()&&!pi::same(siblings[0]->binding(),siblings[1]->binding()));
        CHECK(!gate.confirm_first(owner,hor::Life::alive,base,*siblings[0])); // cannot arm before actual primary
        CHECK(gate.confirm_first(owner,hor::Life::alive,base,*first));
        for(const auto& key:*roster)CHECK(gate.managed_enrollment_ready(owner,base,key,false));
        auto bad_base=base;++bad_base.generation;CHECK(!gate.managed_enrollment_ready(owner,bad_base,*primary,true));
        CHECK(!gate.confirm_first(owner,hor::Life::alive,base,*siblings[0])); // burned early receipt
        const auto* row=pi::select_member(*group,siblings[1]->binding());CHECK(row);
        CHECK(gate.managed_checkpoint_ready(owner,base,row->key));
        managed_supply::Source source{profile,*campaign,key,*row,*group};managed_supply::Handoff custody;
        lifetime::Owner actual,foreign;CHECK(custody.acquire(source,actual.mark())==row->state);
        CHECK(!custody.expect_first_survival(actual.mark(),source,row->state,*siblings[1]));
        CHECK(gate.confirm_first(owner,hor::Life::alive,base,*siblings[1]));
        CHECK(!custody.expect_first_survival(foreign.mark(),source,row->state,*siblings[1]));
        CHECK(custody.expect_first_survival(actual.mark(),source,row->state,*siblings[1],true));
        auto fresh=row->state;fresh.wounds=managed_wound::Snapshot{};
        fresh.metabolism=managed_metabolism::capture(.8f,0.f,.85f,.95f);CHECK(fresh.metabolism);
        fresh.psy_health_bits=managed_metabolism::one;fresh.survival=managed_survival::Snapshot{};fresh.survival->counter=0;
        CHECK(custody.snapshot_live(source,actual.mark(),fresh)&&custody.retire(actual.mark(),fresh));
        CHECK(!gate.confirm_first(owner,hor::Life::alive,base,*siblings[1])); // no replay
        CHECK(pi::prepare(store,profile,*campaign,key,row->key,pi::Approval::first,[]{return true;},true,
            &returning,personal::StarterKit::managed_supplies,{},*roster,&restored_siblings)&&!returning&&restored_siblings.empty());
        CHECK(pi::same_members(store.load_checkpoint(profile,*campaign,key).members,*group));
    }
    // Independent move-only proof-bank fixture using two genuinely issued
    // secondary immutable group receipts; this tests bank custody only,
    // not the separate authenticated native armed trial/stock writer gate.
    {
        const auto dir=root/"first-bank";CHECK(dropin_local::io::make_private_leaf(dir));
        const auto transfer=dir/"transfer";const auto campaign=dropin_local::initialize(transfer);
        CHECK(campaign&&dropin_local::claim(transfer,*campaign));
        auto a=personal::bind_guest(profile,*campaign,{101,102});
        auto b=personal::bind_guest(profile,*campaign,{103,104});
        auto c=personal::bind_guest(profile,*campaign,{105,106});CHECK(a&&b&&c);
        const pi::Roster roster{*a,*b,*c};const personal::CheckpointKey key{level,723,64};
        const personal::Store store(dir);std::optional<pi::FirstEnrollment> primary;
        std::vector<std::optional<pi::FirstEnrollment>> secondary;
        const auto group=pi::prepare(store,profile,*campaign,key,*a,pi::Approval::first,[]{return true;},true,&primary,
            personal::StarterKit::managed_supplies,{},roster,&secondary);
        CHECK(group&&primary&&secondary.size()==2&&secondary[0]&&secondary[1]);
        remote_live_group_save::FirstBank bank;
        const auto* first_row=pi::select_member(*group,secondary[0]->binding());
        const auto* second_row=pi::select_member(*group,secondary[1]->binding());CHECK(first_row&&second_row);
        const managed_supply::Source first{profile,*campaign,key,*first_row,*group},second{profile,*campaign,key,*second_row,*group};
        CHECK(bank.empty()&&bank.can_add(key,7));
        std::vector<std::optional<pi::FirstEnrollment>> legacy;
        legacy.emplace_back(std::move(*primary));legacy.emplace_back(std::move(*secondary[0]));legacy.emplace_back(std::move(*secondary[1]));
        // A non-authenticated cohort's genuine legacy first receipts are
        // still not proof of an actual authenticated armed stock cohort.
        CHECK(!bank.remember_cohort(key,7,*group,legacy)&&bank.empty()&&legacy[0]&&legacy[1]&&legacy[2]);
        CHECK(!bank.remember(key,7,std::move(*legacy[0]))&&bank.empty()); // legacy primary is not remotely bankable
        CHECK(bank.remember(key,7,std::move(*legacy[1]))&&bank.remember(key,7,std::move(*legacy[2]))&&bank.size()==2);
        CHECK(bank.contains(first.member.key)&&bank.contains(second.member.key));
        auto wrong=second;++wrong.checkpoint.receipt;
        CHECK(!bank.can_add(wrong.checkpoint,7)&&!bank.take(wrong,7)&&bank.size()==2);
        wrong=second;wrong.member.state.health=999;
        CHECK(!bank.take(wrong,7)&&!bank.take(second,6)&&bank.size()==2); // unspent exact row, same real load only
        auto taken=bank.take(second,7);CHECK(taken&&bank.size()==1&&bank.contains(first.member.key)&&!bank.contains(second.member.key));
        CHECK(!bank.take(second,7)&&taken->consume(key,second.member));
        CHECK(!bank.remember(key,7,std::move(*taken))&&bank.size()==1&&bank.contains(first.member.key));
        CHECK(!bank.take(first,8)&&bank.empty()); // a real newer reader invalidates the old uncarried proof
    }
    std::cout<<"FIRST_MANAGED_ENROLLMENT_OK exact single first group, first host/guest death, fences, returning non-mint, independent first bank\n";
}
