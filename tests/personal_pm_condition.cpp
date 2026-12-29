#include "oxrmp/personal_profile_store.hpp"
#include "managed_supply_checkpoint.hpp"
#include "managed_pm_reload.hpp"
#include "managed_pm_hand.hpp"
#include "managed_supply_debit.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace p=personal;namespace rl=managed_supply::reload;namespace ph=managed_supply::hand;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"precise private condition line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"wear"),wire_version};
    const p::Guid campaign{1,2};auto fox=p::bind_guest(profile,campaign,{3,4}),raven=p::bind_guest(profile,campaign,{5,6});CHECK(fox&&raven);
    auto old=p::managed_armed_starter();CHECK(!old.hand&&!old.wounds&&!old.items.front().condition_bits);
    auto v1=p::encode(*fox,{1,p::starter()}),v2=p::encode(*fox,{1,old});
    auto wound_before=old;wound_before.wounds=managed_wound::Snapshot{};
    auto v3=p::encode(*fox,{1,wound_before});
    CHECK(v1[4]==1&&v2[4]==2&&v3[4]==3);
    for(const auto* blob:{&v1,&v2,&v3}){auto rec=p::decode(*fox,*blob);CHECK(rec&&!rec->state.items.front().condition_bits&&p::encode(*fox,*rec)==*blob);}
    CHECK(!p::condition_value(old.items.front())&&p::condition_float(old.items.front())==1.f);
    auto precise=old;CHECK(p::exact_pm_condition(precise.items.front(),.9999f));
    CHECK(precise.items.front().condition==1000&&precise.items.front().condition_bits&&p::condition_float(precise.items.front())==.9999f&&!(precise==old));
    auto precise_next=precise;CHECK(p::exact_pm_condition(precise_next.items.front(),.9998f));
    CHECK(precise_next.items.front().condition==precise.items.front().condition&&!(precise_next==precise));
    const auto v4=p::encode(*fox,{2,precise}),v4b=p::encode(*fox,{2,precise_next});
    CHECK(v4[4]==4&&!v4[7]&&v4!=v4b&&p::decode(*fox,v4)->state==precise&&p::encode(*fox,*p::decode(*fox,v4))==v4&&!p::decode(*raven,v4));
    auto both=precise;both.wounds=managed_wound::Snapshot{};managed_wound::Row wound{};wound.bone=2;wound.size_bits[7]=managed_wound::bits(.00123f);both.wounds->rows.push_back(wound);
    const auto v4w=p::encode(*fox,{2,both});CHECK(v4w[4]==4&&v4w[7]==1&&p::decode(*fox,v4w)->state==both&&p::encode(*fox,*p::decode(*fox,v4w))==v4w);
    // Exact PM bits and real condition words coexist; no reinterpretation
    // of the old V4 binary rows.
    auto both_metabolism=both;both_metabolism.metabolism=managed_metabolism::capture(.55f,.001f,.75f,.8f);
    const auto v5=p::encode(*fox,{2,both_metabolism});
    CHECK(v5[4]==5&&v5[7]==1&&v5.size()==v4w.size()+p::metabolism_bytes&&p::decode(*fox,v5)->state==both_metabolism);
    CHECK(p::encode(*fox,*p::decode(*fox,v4w))==v4w&&!p::decode(*fox,v4w)->state.metabolism);
    for(const auto* blob:{&v4,&v4w})for(std::size_t n=0;n<blob->size();++n)CHECK(!p::decode(*fox,{blob->begin(),blob->begin()+n}));
    auto repair=[](p::Bytes bytes){bytes.resize(bytes.size()-4);p::detail::put(bytes,p::detail::check(bytes,bytes.size()),4);return bytes;};
    // V10 generic identity is a bounded observed native value; old PM records
    // remain untouched. Only an independently validated actual owner can
    // materialize a supported carrier. Named original variants never alias base.
    namespace nw=native_weapon;
    auto generic=precise;auto& sidearm=generic.items.front();sidearm.kind=p::Kind::weapon;
    sidearm.native_weapon=nw::Record{nw::Section::fort,nw::Family::pistol,nw::Slot::sidearm,nw::Ammo::fmj9x18,12,0,0,false};
    sidearm.rounds=11;
    CHECK(p::valid(generic)&&pending_inventory::managed_state(generic)&&!pending_inventory::legacy_state(generic));
    const auto v10=p::encode(*fox,{2,generic});CHECK(v10[4]==10&&v10[7]==0&&p::decode(*fox,v10)->state==generic&&p::encode(*fox,*p::decode(*fox,v10))==v10);
    CHECK(!p::decode(*raven,v10));for(std::size_t n=0;n<v10.size();++n)CHECK(!p::decode(*fox,{v10.begin(),v10.begin()+n}));
    auto sunrise=generic;sunrise.items.push_back({6,p::Kind::jacket,1,1000,0});
    auto& outfit=sunrise.items.back();outfit.native_outfit=p::OutfitSection::sunrise;
    CHECK(p::exact_jacket_condition(outfit,.9375f)&&p::valid(sunrise)&&pending_inventory::managed_state(sunrise));
    const auto v11=p::encode(*fox,{2,sunrise});CHECK(v11[4]==11&&p::decode(*fox,v11)->state==sunrise&&p::encode(*fox,*p::decode(*fox,v11))==v11);
    CHECK(!p::decode(*raven,v11));for(std::size_t n=0;n<v11.size();++n)CHECK(!p::decode(*fox,{v11.begin(),v11.begin()+n}));
    // V13 exact independent continuation for a genuine installed native belt.
    // These are codec/owner-value fixtures, not a local native activation.
    auto active_belt=sunrise;active_belt.items.push_back({7,p::Kind::medusa,1,1000,0});
    active_belt.outfit=6;active_belt.belt=7;active_belt.wounds=managed_wound::Snapshot{};
    active_belt.metabolism=managed_metabolism::capture(.55f,.5f,.75f,.8f);
    active_belt.psy_health_bits=managed_metabolism::one;
    active_belt.native_worn=p::NativeWornOutfit{6,*active_belt.items[active_belt.items.size()-2].condition_bits,1,2,3,4,5};
    namespace ab=managed_medusa_belt;
    auto ticking=ab::advance(ab::Clock{},.05f,ab::stock_rate);CHECK(ticking&&ticking->due==0.f);
    auto second_tick=ab::advance(ticking->next,.05f,ab::stock_rate);CHECK(second_tick&&second_tick->due==0.f);
    auto pulse=ab::advance(second_tick->next,.03f,ab::stock_rate);CHECK(pulse&&pulse->due==0.f&&pulse->next.elapsed_bits==0&&pulse->next.pending_bits!=0);
    auto due_after_inverse=ab::advance(pulse->next,.02f,0.f);CHECK(due_after_inverse&&due_after_inverse->due==ab::stock_rate*.1f&&!due_after_inverse->next.pending_bits);
    CHECK(!ab::advance(pulse->next,.02f,.001f));
    active_belt.medusa_clock=pulse->next;
    CHECK(pending_inventory::managed_worn_checkpoint_state(active_belt)&&!pending_inventory::managed_state(active_belt));
    const auto belted_hand=ph::project_worn(active_belt,true);CHECK(belted_hand&&belted_hand->belt==active_belt.belt&&belted_hand->medusa_clock==active_belt.medusa_clock);
    CHECK(ph::project_worn(*belted_hand,false)==std::optional<p::State>(active_belt));
    const auto v13=p::encode(*fox,{2,active_belt});CHECK(!v13.empty()&&v13[4]==13&&p::decode(*fox,v13)->state==active_belt&&p::encode(*fox,*p::decode(*fox,v13))==v13);
    // Real stock fdelta_time accrues ONCE for a time skip. At the next
    // update, the previous elapsed interval pays a delta for the update
    // after that. Neither sleeping, saving nor unequipping earns a replay.
    for(unsigned hours=1;hours<=24;++hours){
        const auto secs=float(hours*3600u);
        CHECK(!ab::advance(ab::Clock{},secs,ab::stock_rate));
        const auto jump=ab::advance_sleep(ticking->next,secs,hours,ab::stock_rate);
        CHECK(jump&&jump->due==0.f&&jump->next.elapsed_bits==managed_wound::bits(.05f+secs)&&ab::long_clock(jump->next));
        const auto queued=ab::advance(jump->next,.03f,ab::stock_rate);
        CHECK(queued&&queued->due==0.f&&!queued->next.elapsed_bits&&ab::long_clock(queued->next));
        const float delta=ab::stock_rate*(.05f+secs);
        CHECK(queued->next.pending_bits==managed_wound::bits(delta));
        const auto wake=ab::advance(queued->next,.02f,0.f);CHECK(wake&&wake->due==delta&&!ab::long_clock(wake->next));
        const auto next=ab::advance(wake->next,.03f,0.f);CHECK(next&&next->due==0.f);
        for(const auto clock:{jump->next,queued->next}){
            auto asleep=active_belt;asleep.medusa_clock=clock;
            const auto v14=p::encode(*fox,{2,asleep});CHECK(!v14.empty()&&v14[4]==14);
            const auto read=p::decode(*fox,v14);CHECK(read&&read->state==asleep&&p::encode(*fox,*read)==v14&&!p::decode(*raven,v14));
            // An old version tag cannot admit otherwise valid long clock
            // words, even with an intact ordinary profile checksum.
            auto wrong=v14;wrong[4]=13;const auto hash=p::detail::check(wrong,wrong.size()-4);
            for(unsigned k=0;k<4;++k)wrong[wrong.size()-4+k]=std::uint8_t(hash>>(8*k));
            CHECK(!p::decode(*fox,wrong));
        }
        // If age was due BEFORE sleeping, stock flushes only that old
        // short age, without adding the hours to the emitted amount.
        const auto mature=ab::advance_sleep(second_tick->next,secs,hours,ab::stock_rate);
        CHECK(mature&&!ab::long_clock(mature->next)&&mature->next.pending_bits==managed_wound::bits(ab::stock_rate*.1f));
    }
    CHECK(!ab::advance_sleep(ab::Clock{},3599.f,1,ab::stock_rate));
    CHECK(!ab::advance_sleep(ab::Clock{},3611.f,1,ab::stock_rate));
    CHECK(!ab::advance_sleep(ab::Clock{},90000.f,25,ab::stock_rate));
    CHECK(!ab::valid({managed_wound::bits(1800.f),0}));
    CHECK(!ab::valid({managed_wound::bits(3600.f),managed_wound::bits(-.001f)}));
    CHECK(!ab::valid_due(-1.f)&&!ab::valid_due(.1f));
    CHECK(!p::decode(*raven,v13));for(std::size_t n=0;n<v13.size();++n)CHECK(!p::decode(*fox,{v13.begin(),v13.begin()+n}));
    auto inactive_belt=active_belt;inactive_belt.belt=0;CHECK(p::decode(*fox,p::encode(*fox,{2,inactive_belt}))->state==inactive_belt);
    auto unknown_belt=active_belt;unknown_belt.medusa_clock.reset();CHECK(p::encode(*fox,{2,unknown_belt}).empty());
    auto foreign_belt=active_belt;foreign_belt.belt=6;CHECK(!p::valid(foreign_belt));
    auto positive_delta=active_belt;positive_delta.medusa_clock->pending_bits=managed_wound::bits(.1f);CHECK(!p::valid(positive_delta));
    auto mixed_belt=active_belt;p::Item belted_fifth{8,p::Kind::ammo,13,1000,0};belted_fifth.native_ammo=nw::Ammo::ss190_556;
    mixed_belt.items.push_back(belted_fifth);CHECK(p::valid(mixed_belt)&&pending_inventory::managed_worn_checkpoint_state(mixed_belt));
    const auto v13_fifth=p::encode(*fox,{2,mixed_belt});CHECK(v13_fifth[4]==13&&p::decode(*fox,v13_fifth)->state==mixed_belt);
    auto sixth_belt=mixed_belt;p::Item belted_sixth{9,p::Kind::ammo,6,1000,0};belted_sixth.native_ammo=nw::Ammo::h1_762;
    sixth_belt.items.push_back(belted_sixth);CHECK(p::valid(sixth_belt)&&pending_inventory::managed_worn_checkpoint_state(sixth_belt));
    const auto v13_sixth=p::encode(*fox,{2,sixth_belt});CHECK(v13_sixth[4]==13&&p::decode(*fox,v13_sixth)->state==sixth_belt);
    CHECK(p::encode(*fox,{2,active_belt})==v13);
    CHECK(p::encode(*fox,{2,sunrise})==v11); // old bytes unchanged
    auto no_generic_weapon=sunrise;no_generic_weapon.items.erase(no_generic_weapon.items.begin());
    const auto v11_empty_weapons=p::encode(*fox,{2,no_generic_weapon});
    CHECK(v11_empty_weapons[4]==11&&p::decode(*fox,v11_empty_weapons)->state==no_generic_weapon);
    auto downgraded=sunrise;downgraded.items.back().native_outfit.reset();
    CHECK(p::valid(downgraded)&&!p::retains_condition_knowledge(sunrise,downgraded));
    auto counterfeit_outfit=sunrise;counterfeit_outfit.items.back().native_outfit=p::OutfitSection(2);
    CHECK(!p::valid(counterfeit_outfit)&&p::encode(*fox,{2,counterfeit_outfit}).empty());
    counterfeit_outfit=sunrise;counterfeit_outfit.items.back().condition_bits.reset();
    CHECK(!p::valid(counterfeit_outfit));
    const auto picked_sunrise=managed_supply::world_pickup::project(generic,p::Kind::jacket,{},p::OutfitSection::sunrise);
    CHECK(picked_sunrise&&pending_inventory::managed_state(*picked_sunrise));
    const auto picked_jacket=std::find_if(picked_sunrise->items.begin(),picked_sunrise->items.end(),[](const auto& row){return row.kind==p::Kind::jacket;});
    CHECK(picked_jacket!=picked_sunrise->items.end()&&picked_jacket->native_outfit==p::OutfitSection::sunrise&&p::condition_value(*picked_jacket)==1.f);
    CHECK(!managed_supply::world_pickup::project(*picked_sunrise,p::Kind::jacket,{},p::OutfitSection::sunrise));
    CHECK(!managed_supply::world_drop::project_jacket(*picked_sunrise));
    auto generic_held=ph::project(generic,true);CHECK(generic_held&&generic_held->hand==sidearm.id);
    auto unsupported=generic;unsupported.items.front().native_weapon->section=nw::Section::fort_snag;
    CHECK(p::valid(unsupported)&&!pending_inventory::managed_state(unsupported)&&!p::retains_condition_knowledge(generic,unsupported));
    auto counterfeit=generic;counterfeit.items.front().native_weapon->section=nw::Section::ak74;
    CHECK(!p::valid(counterfeit)&&p::encode(*fox,{2,counterfeit}).empty());
    auto no_exact=generic;no_exact.items.front().condition_bits.reset();CHECK(!p::valid(no_exact));
    auto wrong_capacity=generic;wrong_capacity.items.front().native_weapon->capacity=11;CHECK(p::valid(wrong_capacity)&&!pending_inventory::managed_state(wrong_capacity));
    auto bad_rounds=generic;bad_rounds.items.front().rounds=13;CHECK(!p::valid(bad_rounds));
    auto empty=generic;empty.items.erase(empty.items.begin());
    const auto picked=managed_supply::world_pickup::project(empty,p::Kind::weapon,sidearm);
    CHECK(picked&&*picked==generic);
    // Normal armed starter genuinely retains its existing PM while a new
    // exact loose Fort becomes an independent physical/logical row.
    const auto additional=managed_supply::world_pickup::project(precise,p::Kind::weapon,sidearm);
    CHECK(additional&&additional->items.size()==precise.items.size()+1&&!managed_supply::closed_pm_continuity(precise,*additional));
    const auto* acquired=managed_supply::world_pickup::acquired_weapon(precise,*additional);CHECK(acquired&&acquired->id!=precise.items.front().id&&acquired->native_weapon==sidearm.native_weapon);
    auto held_first=ph::project(*additional,true);CHECK(held_first&&held_first->hand==precise.items.front().id);
    auto held_second=ph::project_cycle(*held_first);CHECK(held_second&&held_second->hand==acquired->id&&held_second->items==additional->items);
    CHECK(ph::project_cycle(*held_second)==held_first&&ph::project(*held_second,false)==additional);
    auto ring=*additional;for(unsigned i=2;i<nw::max_private_sidearms;++i){const auto extra=managed_supply::world_pickup::project(ring,p::Kind::weapon,sidearm);CHECK(extra);ring=*extra;}
    CHECK(!managed_supply::world_pickup::project(ring,p::Kind::weapon,sidearm));
    CHECK(p::valid(*additional)&&pending_inventory::managed_state(*additional)&&p::decode(*fox,p::encode(*fox,{2,*additional}))->state==*additional);
    CHECK(!managed_supply::world_pickup::project(empty,p::Kind::weapon)&&!managed_supply::closed_pm_continuity(empty,generic));
    // Reviewed original stock carriers across the existing four native C++ classes.
    // The full generic catalogue remains value-only for other families.
    for(const auto& spec:nw::private_specs){
        auto one=generic;auto& row=one.items.front();row.native_weapon=nw::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,0,false};
        row.rounds=std::uint8_t(spec.capacity-1);CHECK(p::valid(one)&&pending_inventory::managed_state(one));
        CHECK(p::decode(*fox,p::encode(*fox,{2,one}))->state==one&&ph::project(one,true));
        if(spec.ammo!=nw::Ammo::fmj9x18)CHECK(!rl::project(one)); // do not refill 9x19/.45 from the legacy 9x18 box
        const auto* name=nw::ammo_section(spec.ammo);const auto* alt=managed_supply::pm_recipe::alternate_for(spec.ammo);CHECK(name);
        const auto table=managed_supply::pm_recipe::ammo(alt?std::string(name)+","+alt:std::string(name),spec.ammo);
        CHECK(table&&table->size==(alt?2u:1u)&&table->names[table->fmj_index]==name);
        if(!alt)CHECK(spec.ammo==nw::Ammo::h1_762&&!managed_supply::pm_recipe::ammo(std::string(name)+",ammo_9x18_fmj",spec.ammo));
        if(spec.ammo!=nw::Ammo::fmj9x18)CHECK(!managed_supply::pm_recipe::ammo("ammo_9x18_fmj,ammo_9x18_pmm",spec.ammo));
    }
    // Retail CoP writes a C-style lowercase f suffix on some stock control
    // inertia scalars. The private stock field must accept that exact syntax,
    // but no arbitrary trailing text, invalid ranges or nonfinite tokens.
    namespace recipe=managed_supply::pm_recipe;
    for(auto raw:{"1.1","1.1f","1.2f","1.4f","1.5f","2.2f"})
        CHECK(recipe::control_inertion_text(raw));
    CHECK(recipe::control_inertion_text("1.4f")==recipe::control_inertion_text("1.4"));
    for(auto raw:{"","f","1.4ff","1.4junk","nanf","inff","0f","101f"})
        CHECK(!recipe::control_inertion_text(raw));
    // The additional stock primary carriers keep exact native mode order;
    // a permanent original scope does not create an addon inventory row.
    for(auto section:{nw::Section::abakan,nw::Section::g36,nw::Section::l85}){
        auto one=generic;auto& row=one.items.front();const auto* spec=nw::private_spec(section);CHECK(spec);
        row.native_weapon=nw::Record{section,spec->family,spec->slot,spec->ammo,spec->capacity,0,0,false};
        row.rounds=4;
        const auto text=section==nw::Section::abakan?"1, 2, -1":section==nw::Section::g36?"1, 3, -1":"1, -1";
        const auto modes=managed_supply::pm_recipe::modes(row,std::string_view(text));CHECK(modes&&modes->count==spec->mode_count);
        CHECK(!managed_supply::pm_recipe::modes(row,std::string_view("1, 4, -1"))&&pending_inventory::managed_state(one));
        auto invented=one;invented.items.front().native_weapon->addons=1;CHECK(!pending_inventory::managed_state(invented));
        CHECK(p::decode(*fox,p::encode(*fox,{2,one}))->state==one);
    }
    // Actual primary source retains all original mode identities; the
    // remote action remains one deliberate first-shot edge (not a queue).
    auto primary=generic;auto& machine=primary.items.front();
    const auto* primary_spec=nw::private_spec(nw::Section::mp5);CHECK(primary_spec&&primary_spec->slot==nw::Slot::primary);
    machine.native_weapon=nw::Record{primary_spec->section,primary_spec->family,primary_spec->slot,primary_spec->ammo,primary_spec->capacity,0,2,false};
    machine.rounds=15;CHECK(pending_inventory::managed_state(primary)&&managed_supply::pm_recipe::slot_for(machine)==nw::Slot::primary);
    const auto original_modes=managed_supply::pm_recipe::modes(machine,std::string_view("1, 3, -1"));
    CHECK(original_modes&&original_modes->count==3&&original_modes->values[2]==-1&&managed_supply::pm_recipe::mode_index(machine)==2);
    CHECK(!managed_supply::pm_recipe::modes(machine,std::nullopt)&&!managed_supply::pm_recipe::modes(machine,std::string_view("1, -1, 3")));
    const auto machine_bytes=p::encode(*fox,{2,primary});CHECK(machine_bytes[4]==10&&p::decode(*fox,machine_bytes)->state==primary);
    auto wrong_primary=primary;wrong_primary.items.front().native_weapon->slot=nw::Slot::sidearm;CHECK(!pending_inventory::managed_state(wrong_primary));
    wrong_primary=primary;wrong_primary.items.front().native_weapon->fire_mode=3;CHECK(!pending_inventory::managed_state(wrong_primary));
    const auto picked_primary=machine;
    p::Item native_box{7,p::Kind::ammo,15,1000,0};native_box.native_ammo=nw::Ammo::fmj9x19;primary.items.push_back(native_box);
    auto long_refill=rl::project(primary);CHECK(long_refill&&long_refill->pm_after.rounds==30&&long_refill->ammo_before==native_box&&long_refill->pm_after.native_weapon==picked_primary.native_weapon);
    CHECK(managed_supply::closed_pm_continuity(primary,long_refill->after));
    auto legacy_plus_primary=managed_supply::world_pickup::project(old,p::Kind::weapon,picked_primary);CHECK(legacy_plus_primary&&pending_inventory::managed_state(*legacy_plus_primary));
    auto primary_held_first=ph::project(*legacy_plus_primary,true);CHECK(primary_held_first&&primary_held_first->hand==1);
    auto held_primary=ph::project_cycle(*primary_held_first);CHECK(held_primary&&held_primary->items==legacy_plus_primary->items&&held_primary->hand!=1);
    auto stock_primary=generic;auto& ak=stock_primary.items.front();
    const auto* ak_spec=nw::private_spec(nw::Section::ak74u);CHECK(ak_spec&&ak_spec->family==nw::Family::ak74&&ak_spec->slot==nw::Slot::primary);
    ak.native_weapon=nw::Record{ak_spec->section,ak_spec->family,ak_spec->slot,ak_spec->ammo,ak_spec->capacity,0,1,false};ak.rounds=12;
    CHECK(pending_inventory::managed_state(stock_primary)&&managed_supply::pm_recipe::modes(ak,std::string_view("1, -1")));
    CHECK(!managed_supply::pm_recipe::modes(ak,std::string_view("1, 3, -1")));
    p::Item native_reserve{7,p::Kind::ammo,18,1000,0};native_reserve.native_ammo=nw::Ammo::fmj545;stock_primary.items.push_back(native_reserve);
    auto ak_refill=rl::project(stock_primary);CHECK(ak_refill&&ak_refill->ammo_before==native_reserve&&ak_refill->pm_after.rounds==30);
    CHECK(managed_supply::closed_pm_continuity(stock_primary,ak_refill->after));
    const auto ak_bytes=p::encode(*fox,{2,stock_primary});CHECK(ak_bytes[4]==12&&p::decode(*fox,ak_bytes)->state==stock_primary);
    auto counterfeit_primary=stock_primary;counterfeit_primary.items.front().native_weapon->addons=4;CHECK(!pending_inventory::managed_state(counterfeit_primary));
    counterfeit_primary=stock_primary;counterfeit_primary.items.front().native_weapon->fire_mode=2;CHECK(!pending_inventory::managed_state(counterfeit_primary));
    // The full-size stock variant has the same private primary lane but
    // retains its own stable native section. No addon or second carrier is
    // introduced by an ordinary unloaded addon slot in its installed config.
    auto ak_original=stock_primary;ak_original.items.front().native_weapon->section=nw::Section::ak74;
    CHECK(pending_inventory::managed_state(ak_original));
    const auto ak_original_refill=rl::project(ak_original);CHECK(ak_original_refill&&ak_original_refill->pm_after.native_weapon->section==nw::Section::ak74);
    CHECK(ak_original_refill->pm_after.rounds==30&&managed_supply::closed_pm_continuity(ak_original,ak_original_refill->after));
    CHECK(!managed_supply::closed_pm_continuity(stock_primary,ak_original));
    ak_original.items.front().native_weapon->addons=2;CHECK(!pending_inventory::managed_state(ak_original));
    // Genuine same-family stock primaries retain distinct section identity
    // and use only their own original fifth item lane in a mixed ruck.
    for(auto section:{nw::Section::lr300,nw::Section::sig550}){
        auto mixed=stock_primary;auto& row=mixed.items.front();
        const auto* spec=nw::private_spec(section);CHECK(spec&&spec->ammo==nw::Ammo::ss190_556);
        row.native_weapon=nw::Record{section,spec->family,spec->slot,spec->ammo,spec->capacity,0,std::uint8_t(spec->mode_count-1),false};
        CHECK(pending_inventory::managed_state(mixed)&&!rl::project(mixed));
        p::Item fifth{8,p::Kind::ammo,18,1000,0};fifth.native_ammo=nw::Ammo::ss190_556;
        mixed.items.push_back(fifth);CHECK(pending_inventory::managed_state(mixed));
        const auto own_refill=rl::project(mixed);CHECK(own_refill&&own_refill->ammo_before==fifth&&own_refill->pm_after.native_weapon->section==section);
        CHECK(own_refill->pm_after.rounds==30&&managed_supply::closed_pm_continuity(mixed,own_refill->after));
        const auto fifth_bytes=p::encode(*fox,{2,mixed});CHECK(fifth_bytes[4]==12&&p::decode(*fox,fifth_bytes)->state==mixed);
        auto contaminated=own_refill->after;contaminated.items.back().count++;
        CHECK(!managed_supply::closed_pm_continuity(mixed,contaminated));
    }
    // Distinct stock scoped classes have no alternate native cartridge in
    // their original installed table. One real sixth reserve does not feed
    // the earlier primary, and never represents a detachable scope item.
    for(auto section:{nw::Section::svd,nw::Section::svu}){
        auto mixed=stock_primary;auto& row=mixed.items.front();
        const auto* spec=nw::private_spec(section);CHECK(spec&&spec->ammo==nw::Ammo::h1_762);
        row.native_weapon=nw::Record{section,spec->family,spec->slot,spec->ammo,spec->capacity,0,0,false};row.rounds=4;
        CHECK(pending_inventory::managed_state(mixed)&&!rl::project(mixed)&&!nw::next_private_mode(*row.native_weapon));
        p::Item sixth{8,p::Kind::ammo,6,1000,0};sixth.native_ammo=nw::Ammo::h1_762;
        mixed.items.push_back(sixth);CHECK(pending_inventory::managed_state(mixed));
        const auto own_refill=rl::project(mixed);CHECK(own_refill&&own_refill->ammo_before==sixth&&own_refill->pm_after.native_weapon->section==section);
        CHECK(own_refill->pm_after.rounds==spec->capacity&&managed_supply::closed_pm_continuity(mixed,own_refill->after));
        const auto sixth_bytes=p::encode(*fox,{2,mixed});CHECK(sixth_bytes[4]==12&&p::decode(*fox,sixth_bytes)->state==mixed);
        auto invented_scope=mixed;invented_scope.items.front().native_weapon->addons=1;CHECK(!pending_inventory::managed_state(invented_scope));
    }
    auto disguised10=v10;disguised10[4]=4;CHECK(!p::decode(*fox,repair(disguised10)));
    const auto at=v2.size()-4;
    for(auto invalid:{std::uint32_t{0x80000000u},std::uint32_t{0xbf800000u},std::uint32_t{0x7f800000u},std::uint32_t{0x7fc00000u},std::uint32_t{0x3f800001u},std::uint32_t{0x3f000000u}}){
        auto bad=precise;bad.items.front().condition_bits=invalid;CHECK(!p::valid(bad)&&p::encode(*fox,{2,bad}).empty());
        auto corrupt=v4;for(unsigned i=0;i<4;++i)corrupt[at+p::condition_header_bytes+2+i]=static_cast<std::uint8_t>(invalid>>(8*i));
        CHECK(!p::decode(*fox,repair(corrupt)));
    }
    auto malformed=v4;malformed[at]=0;CHECK(!p::decode(*fox,repair(malformed)));
    malformed=v4;malformed[at]=65;CHECK(!p::decode(*fox,repair(malformed)));
    malformed=v4;malformed[at+1]=2;CHECK(!p::decode(*fox,repair(malformed))); // ammo row cannot have PM wear
    malformed=v4;malformed[at+1]=99;CHECK(!p::decode(*fox,repair(malformed)));
    malformed=v4;malformed[7]=1;CHECK(!p::decode(*fox,repair(malformed))); // missing declared wounds
    malformed=v4w;malformed[7]=0;CHECK(!p::decode(*fox,repair(malformed))); // extra extension
    malformed=v4;malformed[7]=2;CHECK(!p::decode(*fox,repair(malformed)));
    malformed=v4;malformed[4]=3;CHECK(!p::decode(*fox,repair(malformed)));
    auto bad=old;bad.items[1].condition_bits=managed_wound::bits(1.f);CHECK(!p::valid(bad));
    bad=precise;bad.money.reset();CHECK(!p::valid(bad));
    auto two=precise;two.items.push_back({6,p::Kind::pm,1,1000,0});CHECK(p::exact_pm_condition(two.items.back(),.5f));
    const auto multi=p::encode(*fox,{2,two});CHECK(multi[at+p::row_bytes]==2&&p::decode(*fox,multi)->state==two);
    malformed=multi;const auto ext=at+p::row_bytes;malformed[ext+p::condition_header_bytes+p::condition_row_bytes]=1;CHECK(!p::decode(*fox,repair(malformed))); // duplicate exact row ID
    CHECK(!pending_inventory::legacy_state(precise)&&!p::retains_condition_knowledge(precise,old));
    // V7 exact native owned novice-jacket wear: independent from the V6
    // physiology image. Old profiles without this gear keep byte-identical
    // formats, and no new known wear can be smuggled into V4/V5/V6.
    auto jacket=precise;jacket.items.push_back({6,p::Kind::jacket,1,1000,0});
    const auto pristine=p::encode(*fox,{2,jacket});CHECK(pristine[4]==4);
    CHECK(p::exact_jacket_condition(jacket.items.back(),.9999f));
    CHECK(jacket.items.back().condition==1000&&p::condition_value(jacket.items.back())==.9999f&&pending_inventory::managed_state(jacket));
    CHECK(!managed_supply::jacket_recipe::item(jacket.items.back())&&managed_supply::jacket_recipe::owned_item(jacket.items.back()));
    CHECK(!managed_supply::world_drop::project_jacket(jacket)&&!pending_inventory::legacy_state(jacket));
    const auto v7=p::encode(*fox,{2,jacket});CHECK(v7[4]==7&&v7[7]==0&&p::decode(*fox,v7)->state==jacket&&p::encode(*fox,*p::decode(*fox,v7))==v7);
    CHECK(!p::decode(*raven,v7));auto disguised=v7;disguised[4]=4;CHECK(!p::decode(*fox,repair(disguised)));
    auto noncanonical=v4;noncanonical[4]=7;CHECK(!p::decode(*fox,repair(noncanonical)));
    auto jacket_v6=jacket;jacket_v6.wounds=both_metabolism.wounds;jacket_v6.metabolism=both_metabolism.metabolism;jacket_v6.psy_health_bits=managed_metabolism::capture_psy(.421875f);
    const auto full_v7=p::encode(*fox,{2,jacket_v6});CHECK(full_v7[4]==7&&full_v7[7]==7&&p::decode(*fox,full_v7)->state==jacket_v6);
    for(auto invalid:{2u,4u,5u,6u,8u}){auto flags=full_v7;flags[7]=static_cast<std::uint8_t>(invalid);CHECK(!p::decode(*fox,repair(flags)));}
    for(const auto* blob:{&v7,&full_v7})for(std::size_t n=0;n<blob->size();++n)CHECK(!p::decode(*fox,{blob->begin(),blob->begin()+n}));
    auto damaged_missing=jacket;damaged_missing.items.back().condition_bits.reset();CHECK(!p::retains_condition_knowledge(jacket,damaged_missing));
    auto bad_jacket=jacket;bad_jacket.items.back().condition_bits=0x80000000u;CHECK(!p::valid(bad_jacket));
    bad_jacket=jacket;bad_jacket.items.back().condition=999;CHECK(!p::valid(bad_jacket));
    bad_jacket=jacket;bad_jacket.outfit=6;CHECK(!pending_inventory::managed_state(bad_jacket)); // slot is deliberately NOT admitted by this wear prerequisite
    // V9 stores a separately measured actual worn body/table identity.
    // These are pure fixture fingerprints, not a native equip authority.
    auto worn=jacket_v6;worn.outfit=6;
    worn.native_worn=p::NativeWornOutfit{6,*worn.items.back().condition_bits,11,22,33,44,55};
    CHECK(p::valid(worn)&&pending_inventory::managed_worn_checkpoint_state(worn)&&!pending_inventory::managed_state(worn));
    const auto v9=p::encode(*fox,{2,worn});CHECK(v9[4]==9&&v9[7]==7&&p::decode(*fox,v9)->state==worn&&p::encode(*fox,*p::decode(*fox,v9))==v9&&!p::decode(*raven,v9));
    auto worn_survival=worn;worn_survival.survival=managed_survival::Snapshot{};
    const auto v9s=p::encode(*fox,{2,worn_survival});CHECK(v9s[4]==9&&v9s[7]==15&&p::decode(*fox,v9s)->state==worn_survival);
    CHECK(v9s.size()==v9.size()+p::survival_bytes);
    const auto native_at=v9.size()-4-p::wound_header_bytes-worn.wounds->rows.size()*p::wound_row_bytes-p::native_worn_bytes;
    auto wrong_worn=v9;wrong_worn[native_at]=1;CHECK(!p::decode(*fox,repair(wrong_worn)));
    wrong_worn=v9;std::fill_n(wrong_worn.begin()+native_at+2,4,0);CHECK(!p::decode(*fox,repair(wrong_worn)));
    wrong_worn=v9;std::fill_n(wrong_worn.begin()+native_at+2+4+4*8,8,0);CHECK(!p::decode(*fox,repair(wrong_worn)));
    wrong_worn=v9;wrong_worn[7]=3;CHECK(!p::decode(*fox,repair(wrong_worn)));
    for(const auto* blob:{&v9,&v9s})for(std::size_t n=0;n<blob->size();++n)CHECK(!p::decode(*fox,{blob->begin(),blob->begin()+n}));
    auto no_witness=worn;no_witness.native_worn.reset();CHECK(p::encode(*fox,{2,no_witness})[4]==7&&!pending_inventory::managed_worn_checkpoint_state(no_witness)&&!p::retains_condition_knowledge(worn,no_witness));
    auto wrong_slot=worn;wrong_slot.outfit=0;CHECK(!p::valid(wrong_slot)&&p::encode(*fox,{2,wrong_slot}).empty());
    wrong_slot=worn;wrong_slot.hand=6;CHECK(!p::valid(wrong_slot));
    const auto worn_held=ph::project_worn(worn,true);CHECK(worn_held&&worn_held->hand==1&&worn_held->items==worn.items&&worn_held->native_worn==worn.native_worn);
    CHECK(pending_inventory::managed_worn_checkpoint_state(*worn_held)&&!pending_inventory::managed_state(*worn_held)&&!ph::project(*worn_held,false));
    const auto worn_held_v9=p::encode(*fox,{2,*worn_held});CHECK(worn_held_v9[4]==9&&p::decode(*fox,worn_held_v9)->state==*worn_held);
    CHECK(ph::project_worn(*worn_held,false)==worn&&!ph::project_worn(*worn_held,true));
    // Actual persisted second weapon on a worn rig must be restored by
    // saved logical identity. Generic targetless equip still selects the PM.
    auto worn_multi=worn;auto saved_primary=picked_primary;saved_primary.id=17;worn_multi.items.push_back(saved_primary);
    CHECK(pending_inventory::managed_worn_checkpoint_state(worn_multi));
    auto worn_saved=worn_multi;worn_saved.hand=saved_primary.id;
    const auto roundtrip=p::decode(*fox,p::encode(*fox,{2,worn_saved}));CHECK(roundtrip&&roundtrip->state==worn_saved);
    CHECK(ph::project_worn(worn_multi,true)&&ph::project_worn(worn_multi,true)->hand==1);
    CHECK(ph::project_worn_restore(worn_multi,roundtrip->state)==std::optional<p::State>(worn_saved));
    CHECK(!ph::project_worn_restore(worn_saved,worn_saved)&&!ph::project_worn_restore(worn_multi,worn_multi));
    auto foreign_saved=worn_saved;foreign_saved.hand=999;CHECK(!ph::project_worn_restore(worn_multi,foreign_saved));
    foreign_saved=worn_saved;foreign_saved.hand=worn_saved.outfit;CHECK(!ph::project_worn_restore(worn_multi,foreign_saved));
    foreign_saved=worn_saved;++*foreign_saved.money;CHECK(!ph::project_worn_restore(worn_multi,foreign_saved));
    foreign_saved=worn_saved;--foreign_saved.items.back().rounds;CHECK(!ph::project_worn_restore(worn_multi,foreign_saved));
    foreign_saved=worn_saved;++foreign_saved.native_worn->skin_rig;CHECK(!ph::project_worn_restore(worn_multi,foreign_saved));
    namespace debit=managed_supply::debit;
    const auto worn_treated=debit::project_worn_medicine(*worn_held,p::Kind::medkit,1);
    CHECK(worn_treated&&worn_treated->native_worn==worn.native_worn&&worn_treated->hand==worn_held->hand&&
          worn_treated->outfit==worn.outfit&&worn_treated->money==worn.money&&worn_treated->health==worn.health);
    CHECK(!debit::project(*worn_held,p::Kind::medkit,1)&&!debit::project_worn_medicine(*worn_held,p::Kind::bread,1)&&
          !debit::project_worn_medicine(*worn_held,p::Kind::medkit,2)&&!debit::project_worn_medicine(active_belt,p::Kind::medkit,1));
    const auto wound_bandage=debit::project_worn_medicine(*worn_held,p::Kind::bandage,1);CHECK(wound_bandage&&wound_bandage->wounds==worn_held->wounds);
    auto unwounded=*worn_held;unwounded.wounds=managed_wound::Snapshot{};
    CHECK(!debit::project_worn_medicine(unwounded,p::Kind::bandage,1)); // no actual wounds
    const auto worn_food=debit::project_worn_consumable(*worn_held,p::Kind::bread,1);
    CHECK(worn_food&&worn_food->native_worn==worn.native_worn&&worn_food->hand==worn_held->hand&&
          worn_food->metabolism==worn.metabolism&&worn_food->health==worn.health);
    CHECK(!debit::project_worn_consumable(*worn_held,p::Kind::medkit,1)&&
          !debit::project_worn_consumable(*worn_held,p::Kind::bread,2)&&!debit::project_worn_consumable(active_belt,p::Kind::bread,1));


    auto unknown=worn;unknown.psy_health_bits.reset();CHECK(!p::valid(unknown));
    const p::CheckpointKey worn_key{campaign_level_id(profile.adapter),166,500};
    managed_supply::Handoff worn_audit;const managed_supply::Source passive_source{profile,campaign,worn_key,{*fox,2,jacket_v6}};
    lifetime::Owner audit_owner,other_owner;
    CHECK(worn_audit.acquire(passive_source,audit_owner.mark())==jacket_v6&&worn_audit.audit_worn_checkpoint(audit_owner.mark(),jacket_v6,worn));
    CHECK(!worn_audit.audit_worn_checkpoint(other_owner.mark(),jacket_v6,worn)&&!worn_audit.snapshot_live(passive_source,audit_owner.mark(),worn));
    auto wrong_value=worn;++*wrong_value.money;CHECK(!worn_audit.audit_worn_checkpoint(audit_owner.mark(),jacket_v6,wrong_value));
    CHECK(!worn_audit.retire(audit_owner.mark(),worn)&&worn_audit.retire(audit_owner.mark(),jacket_v6)); // audit never persists active state
    managed_supply::Handoff worn_resume;const managed_supply::Source worn_source{profile,campaign,worn_key,{*fox,2,worn}};
    lifetime::Owner worn_owner;
    CHECK(worn_resume.acquire(worn_source,worn_owner.mark())==worn);
    CHECK(!worn_resume.snapshot_live(worn_source,other_owner.mark(),worn));
    CHECK(!worn_resume.snapshot_live(worn_source,worn_owner.mark(),jacket_v6));
    auto wrong_skin=worn;++wrong_skin.native_worn->skin_rig;
    CHECK(!worn_resume.snapshot_live(worn_source,worn_owner.mark(),wrong_skin));
    CHECK(worn_resume.snapshot_live(worn_source,worn_owner.mark(),worn));
    CHECK(worn_resume.worn_pm_source(worn_owner.mark(),*worn_held)&&!worn_resume.worn_pm_source(other_owner.mark(),*worn_held));
    CHECK(!worn_resume.jacket_activation_source(worn_owner.mark(),*worn_held,false));
    CHECK(worn_resume.snapshot_live(worn_source,worn_owner.mark(),*worn_held));
    CHECK(worn_resume.worn_medicine_source(worn_owner.mark(),*worn_held)&&
          !worn_resume.worn_medicine_source(other_owner.mark(),*worn_held)&&!worn_resume.worn_medicine_source(worn_owner.mark(),wrong_skin));
    CHECK(worn_resume.snapshot_live(worn_source,worn_owner.mark(),*worn_treated));
    CHECK(worn_resume.retire(worn_owner.mark(),worn)&&worn_resume.snapshot(worn_source));
    managed_supply::Handoff jacket_slot; lifetime::Owner jacket_owner;
    CHECK(jacket_slot.acquire(passive_source,jacket_owner.mark())==jacket_v6);
    CHECK(!jacket_slot.note_jacket_activation(other_owner.mark(),jacket_v6,worn,true));
    CHECK(!jacket_slot.note_jacket_activation(jacket_owner.mark(),jacket_v6,wrong_value,true));
    CHECK(jacket_slot.note_jacket_activation(jacket_owner.mark(),jacket_v6,worn,true));
    CHECK(jacket_slot.snapshot_live(passive_source,jacket_owner.mark(),worn));
    CHECK(!jacket_slot.note_jacket_activation(jacket_owner.mark(),jacket_v6,worn,true)); // no replay
    auto unworn=worn;unworn.outfit=0;unworn.native_worn.reset();
    CHECK(jacket_slot.note_jacket_activation(jacket_owner.mark(),worn,unworn,false));
    CHECK(jacket_slot.retire(jacket_owner.mark(),unworn));
    // Same exact owner-carried item: R/T/Y change rounds, reserve or hand,
    // never its condition and never grant a second item on re-enrollment.
    const auto r=rl::project(precise);CHECK(r&&r->after.items.front().condition_bits==precise.items.front().condition_bits&&r->after.items.front().rounds==8&&!rl::project(r->after));
    const auto t=ph::project(r->after,true);CHECK(t&&t->hand==1&&t->items==r->after.items);
    const auto y=ph::project(*t,false);CHECK(y&&y->hand==0&&y->items==t->items);
    // V12 is a complete private profile, not a counted starter grant. A
    // generic weapon plus V11 outfit plus two independently typed boxes
    // round-trips; its absent preceding tables are canonical when unused.
    auto ammo_state=p::managed_armed_starter();ammo_state.hand=7;
    p::Item native_pistol{7,p::Kind::weapon,1,1000,0};
    const auto* spec=native_weapon::private_spec(native_weapon::Section::hpsa);
    CHECK(spec);native_pistol.native_weapon=native_weapon::Record{spec->section,spec->family,native_weapon::Slot::sidearm,spec->ammo,spec->capacity,0,0,false};
    CHECK(p::exact_pm_condition(native_pistol,1.f));ammo_state.items.push_back(native_pistol);
    p::Item same_box{8,p::Kind::ammo,10,1000,0};same_box.native_ammo=native_weapon::Ammo::fmj9x19;ammo_state.items.push_back(same_box);
    p::Item other_box{9,p::Kind::ammo,6,1000,0};other_box.native_ammo=native_weapon::Ammo::fmj45;ammo_state.items.push_back(other_box);
    p::Item ammo_outfit{10,p::Kind::jacket,1,1000,0};ammo_outfit.native_outfit=p::OutfitSection::sunrise;
    CHECK(p::exact_jacket_condition(ammo_outfit,1.f));ammo_state.items.push_back(ammo_outfit);
    const auto v12=p::encode(*fox,{2,ammo_state});CHECK(!v12.empty()&&v12[4]==12&&p::decode(*fox,v12)->state==ammo_state);
    for(std::size_t n=0;n<v12.size();++n)CHECK(!p::decode(*fox,{v12.begin(),v12.begin()+n}));
    const auto exact_refill=rl::project(ammo_state);CHECK(exact_refill&&exact_refill->ammo_before==same_box&&exact_refill->pm_after.rounds==10&&exact_refill->after.items.back()==ammo_outfit);
    CHECK(std::find(exact_refill->after.items.begin(),exact_refill->after.items.end(),other_box)!=exact_refill->after.items.end());
    CHECK(managed_supply::closed_pm_continuity(ammo_state,exact_refill->after));
    auto cross=exact_refill->after;cross.items.push_back(same_box);std::sort(cross.items.begin(),cross.items.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    CHECK(!managed_supply::closed_pm_continuity(ammo_state,cross));
    auto wrong_ammo=ammo_state;wrong_ammo.items.erase(std::find(wrong_ammo.items.begin(),wrong_ammo.items.end(),same_box));CHECK(!rl::project(wrong_ammo));
    const auto picked_ammo=managed_supply::world_pickup::project(wrong_ammo,p::Kind::ammo,{},std::nullopt,same_box);
    CHECK(picked_ammo&&managed_supply::world_pickup::acquired_ammo(wrong_ammo,*picked_ammo)&&!managed_supply::world_pickup::project(ammo_state,p::Kind::ammo,{},std::nullopt,same_box));
    auto duplicate_ammo=ammo_state;same_box.id=11;duplicate_ammo.items.push_back(same_box);CHECK(!pending_inventory::managed_state(duplicate_ammo));
    auto untyped=ammo_state;untyped.items[6].native_ammo.reset();CHECK(!p::valid(untyped));
    auto only_ammo=p::managed_starter();same_box.id=6;only_ammo.items.push_back(same_box);const auto pure12=p::encode(*fox,{2,only_ammo});
    CHECK(!pure12.empty()&&pure12[4]==12&&p::decode(*fox,pure12)->state==only_ammo);
    const auto root=fs::temp_directory_path()/("oxrmp-pm-wear-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    const p::Store store(root);
    CHECK(store.join(*fox,p::Arrival::first,p::StarterKit::managed_armed).status==p::Status::created&&store.join(*raven,p::Arrival::first).status==p::Status::created);
    const p::CheckpointKey first{campaign_level_id(profile.adapter),111,500},second{first.level,222,500},third{first.level,333,500};
    CHECK(store.seal_checkpoint(profile,campaign,first,{{*fox,1,old}}).status==p::Status::created);
    managed_supply::Handoff custody;const managed_supply::Source source{profile,campaign,first,{*fox,1,old}};lifetime::Owner initial,rejoin;
    CHECK(custody.acquire(source,initial.mark())==old&&custody.retire(initial.mark(),*t));
    CHECK(custody.acquire(source,rejoin.mark())==*t); // no new starter/box after transient reconnect
    auto forgotten=*y;forgotten.items.front().condition_bits.reset();
    CHECK(!custody.retire(rejoin.mark(),forgotten)&&!custody.snapshot_live(source,rejoin.mark(),forgotten));
    // A plausible shape is not evidence that the actual previously owned
    // PM/box/rounds can be replaced during transient custody.
    auto dupe=*y;dupe.items.insert(dupe.items.begin()+1,{2,p::Kind::ammo9x18,1,1000,0});
    CHECK(pending_inventory::managed_state(dupe)&&!custody.retire(rejoin.mark(),dupe)&&!custody.snapshot_live(source,rejoin.mark(),dupe));
    auto replayed_starter=*y;replayed_starter.items.front().rounds=0;replayed_starter.items.insert(replayed_starter.items.begin()+1,{2,p::Kind::ammo9x18,8,1000,0});
    CHECK(pending_inventory::managed_state(replayed_starter)&&!custody.retire(rejoin.mark(),replayed_starter)); // same total but retired box revived
    auto replacement=*y;replacement.items.front().id=2;CHECK(pending_inventory::managed_state(replacement)&&!custody.retire(rejoin.mark(),replacement));
    auto gone=*y;gone.items.erase(gone.items.begin());CHECK(pending_inventory::managed_state(gone)&&!custody.retire(rejoin.mark(),gone));
    auto repaired=*y;CHECK(p::exact_pm_condition(repaired.items.front(),1.f)&&!custody.retire(rejoin.mark(),repaired));
    CHECK(custody.retire(rejoin.mark(),*y));
    // One closed weapon spend can reduce rounds and exact wear; following
    // a disconnect the same-live prior is that audited spend, not the world
    // snapshot's starter. This value check is never permission to fire.
    const p::CheckpointKey loaded_key{first.level,444,500};
    CHECK(store.seal_checkpoint(profile,campaign,loaded_key,{{*fox,1,*t}}).status==p::Status::created);
    managed_supply::Handoff spent_custody;const managed_supply::Source loaded_source{profile,campaign,loaded_key,{*fox,1,*t}};
    lifetime::Owner spent_owner,spent_rejoin;
    auto spent=*t;--spent.items.front().rounds;CHECK(p::exact_pm_condition(spent.items.front(),.9998f));
    CHECK(spent_custody.acquire(loaded_source,spent_owner.mark())==*t&&spent_custody.retire(spent_owner.mark(),spent));
    CHECK(spent_custody.acquire(loaded_source,spent_rejoin.mark())==spent&&!spent_custody.retire(spent_rejoin.mark(),*t));
    CHECK(spent_custody.retire(spent_rejoin.mark(),spent));
    const auto current=custody.snapshot(source);CHECK(current&&current->members.front().state==*y);
    CHECK(store.seal_checkpoint(profile,campaign,first,current->members).status==p::Status::conflict); // identical stock bytes, different private state
    CHECK(store.seal_checkpoint(profile,campaign,second,current->members).status==p::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,first).members.front().state==old&&store.load_checkpoint(profile,campaign,second).members.front().state==*y);
    managed_supply::Handoff actual_rollback;lifetime::Owner new_world;
    CHECK(actual_rollback.acquire(source,new_world.mark())==old); // genuine new-world old checkpoint is an intentional rollback
    const auto returning=pending_inventory::prepare(store,profile,campaign,second,*fox,pending_inventory::Approval::first,[](){return true;},true,nullptr,p::StarterKit::managed_armed,[](){return false;});
    CHECK(returning&&returning->front().state==*y); // even first mode cannot mint again
    CHECK(store.update(*fox,1,*y).status==p::Status::updated&&store.update(*fox,2,forgotten).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,third,{{*fox,2,forgotten}}).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,third,{{*fox,2,*t},{*raven,1,p::starter()}}).status==p::Status::created);
    const auto later=store.load_checkpoint(profile,campaign,third);CHECK(later.members.size()==2&&later.members.front().state==*t&&later.members[1].state==p::starter());
    std::cout<<"PERSONAL_PM_CONDITION_OK V1/V2/V3 unchanged, exact V4 wear+optional wounds, R/T/Y custody and rejoin, immutable rollback, no starter replay\n";
}
