#include "managed_echo_active.hpp"
#include "pending_inventory_actions.hpp"
#include "managed_supply_checkpoint.hpp"
#include "remote_live_group_save.hpp"
#include "managed_world_drop.hpp"
#include "managed_supply_debit.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/inventory_cell_pack.hpp"
#include "oxrmp/remote_bag_action.hpp"
#include "managed_action_panel.hpp"
#include "oxrmp/native_quick_use.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace pi=pending_inventory;
namespace ri=resident_inventory;
namespace {
struct Kit{
    static inline unsigned live=0;
    ri::Point where{};
    Kit(){++live;}~Kit(){--live;}
    static bool config(){return true;}bool detached()const{return true;}
    static std::unique_ptr<Kit> create(){return std::make_unique<Kit>();}
    void place(const ri::Point& at)noexcept{where=at;}ri::Point position()const noexcept{return where;}
};
#define CHECK(x) do{if(!(x)){std::cerr<<"pending inventory line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
}
int main(){
    // The original 7x14 bag never overlaps rows, loses an item or makes an
    // out-of-range footprint selectable. A full grid advances exactly once.
    {
        inventory_cell_pack::Pack grid;
        CHECK(!grid.add(0,1)&&!grid.add(8,1)&&!grid.add(1,15));
        std::array<std::array<bool,98>,3> actual{};
        for(unsigned n=0;n<40;++n){const auto placed=grid.add(3,2);CHECK(placed&&placed->page<3&&placed->x+3<=7&&placed->y+2<=14);
            for(unsigned y=placed->y;y<placed->y+2;++y)for(unsigned x=placed->x;x<placed->x+3;++x){CHECK(!actual[placed->page][y*7+x]);actual[placed->page][y*7+x]=true;}}
        CHECK(grid.pages()==3);inventory_cell_pack::Pack whole;const auto first=whole.add(7,14),second=whole.add(7,14);
        CHECK(first&&second&&first->page==0&&second->page==1&&whole.pages()==2);
    }

    {
        namespace ba=remote_bag_action;namespace na=native_guest_action;namespace rb=remote_native_bag;
        rb::View view{7,{0,0,0,0,0,{{1,personal::Kind::medkit,2,1000,0}}},41};
        na::Outcome actual{na::Status::idle};actual.inventory_known=true;actual.medkits=2;actual.capabilities=na::use_medkit_cap|na::drop_medkit_cap;
        CHECK(rb::valid(view.image)&&na::valid(actual));
        const ba::Choice use{41,7,1,na::Verb::use_medkit};CHECK(remote_bag_action::allowed(use,view,actual));
        auto drop=use;drop.verb=na::Verb::drop_medkit;CHECK(ba::allowed(drop,view,actual));
        auto bogus=use;bogus.verb=na::Verb::fire_pm_flight;CHECK(!ba::allowed(bogus,view,actual));
        auto other=use;other.logical=2;CHECK(!ba::allowed(other,view,actual));
        auto newer=view;++newer.edition;CHECK(!ba::allowed(use,newer,actual));
        actual.medkits=1;CHECK(!ba::allowed(use,view,actual));actual.medkits=2;
        actual.capabilities=0;CHECK(!ba::allowed(use,view,actual));actual.capabilities=na::use_medkit_cap;
        auto duplicate=view;duplicate.image.rows.push_back({2,personal::Kind::medkit,1,1000,0});actual.medkits=3;
        CHECK(rb::valid(duplicate.image)&&!ba::allowed(use,duplicate,actual));
        actual.medkits=2;actual.status=na::Status::waiting;CHECK(!ba::allowed(use,view,actual));
    }

    {
        namespace na=native_guest_action;
        CHECK(native_quick_use::section("medkit")==na::Verb::use_medkit&&native_quick_use::section("conserva")==na::Verb::consume_tin);
        CHECK(!native_quick_use::section("medkit_army")&&!native_quick_use::section("")&&!native_quick_use::section("wpn_pm"));
        static_surface::ManagedActionPanel panel;na::Outcome ready{na::Status::idle};ready.inventory_known=true;ready.medkits=2;ready.capabilities=na::use_medkit_cap;
        panel.focus(true);panel.update(ready,true);panel.quick_press(41,na::Verb::use_medkit,true);CHECK(panel.take()==na::Verb::use_medkit);
        panel.quick_press(41,na::Verb::use_medkit,true);CHECK(!panel.take());
        panel.focus(false);panel.focus(true);panel.update(ready,true);panel.quick_press(41,na::Verb::use_medkit,true);CHECK(!panel.take());
        CHECK(panel.release_quick(41));panel.quick_press(41,na::Verb{},true);panel.quick_press(41,na::Verb::use_medkit,true);CHECK(!panel.take());
        CHECK(panel.release_quick(41));panel.quick_press(41,na::Verb::use_medkit,true);CHECK(panel.take()==na::Verb::use_medkit);
        CHECK(panel.release_quick(41));ready.medkits=0;panel.update(ready,true);panel.quick_press(42,na::Verb::use_medkit,true);CHECK(!panel.take());
    }
    using observer_action::Kind;using observer_action::Result;
    namespace fs=std::filesystem;
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"pending-actions"),wire_version};
    const personal::Guid campaign{5,6};auto key=personal::bind_guest(profile,campaign,{7,8}),absent=personal::bind_guest(profile,campaign,{9,10});CHECK(key&&absent);
    auto dir=fs::temp_directory_path()/("oxrmp-pending-actions-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{dir};
    personal::Store store(dir);
    const personal::CheckpointKey checkpoint{campaign_level_id(profile.adapter),111,500},missing{checkpoint.level,222,500};
    bool witness=true;auto proof=[&]{return witness;};
    // Three durable guests, selected primary not the first UUID. The group
    // remains immutable until a new full common save seals all rows.
    {
        const auto group_root=dir/"party";CHECK(fs::create_directory(group_root));
        personal::Store parties(group_root);
        const auto low=personal::bind_guest(profile,campaign,{1,2}),high=personal::bind_guest(profile,campaign,{31,32});
        CHECK(low&&high);
        const pi::Roster roster{*high,*key,*low}; // deliberately not disk order
        std::optional<pi::FirstEnrollment> first;
        auto initial=pi::prepare(parties,profile,campaign,checkpoint,*key,pi::Approval::first,proof,true,&first,
            personal::StarterKit::managed_supplies,{},roster);
        CHECK(initial&&initial->size()==3&&first);
        const auto* selected=pi::select_member(*initial,*key);CHECK(selected&&selected!=&initial->front());
        CHECK(first->consume(checkpoint,*selected));
        auto same_group=parties.load_checkpoint(profile,campaign,checkpoint);
        CHECK(pi::exact_group(same_group,roster,true)&&!pi::exact_group(same_group,*key,true));
        CHECK(!pi::exact_group(same_group,pi::Roster{*key,*key,*low},true));
        CHECK(!pi::exact_group(same_group,pi::Roster{*key,*low},true));
        CHECK(!pi::prepare(parties,profile,campaign,missing,*key,pi::Approval::first,proof,true,nullptr,
            personal::StarterKit::managed_supplies,{},roster)); // existing namespace cannot mint again
        managed_supply::Source source{profile,campaign,checkpoint,*selected,*initial};
        managed_supply::Handoff custody; lifetime::Owner selected_owner;
        auto live=custody.acquire(source,selected_owner.mark());CHECK(live);live->money=28;
        auto changed_base=source;changed_base.group.front().state.money=11;
        CHECK(!custody.snapshot_live(changed_base,selected_owner.mark(),*live));
        const auto settled=custody.snapshot_live(source,selected_owner.mark(),*live);CHECK(settled&&settled->members.size()==3);
        CHECK(pi::select_member(settled->members,*key)->state.money==28);
        CHECK(pi::select_member(settled->members,*low)->state==pi::select_member(*initial,*low)->state);
        CHECK(pi::select_member(settled->members,*high)->state==pi::select_member(*initial,*high)->state);
        CHECK(custody.retire(selected_owner.mark(),*live)&&pi::same_members(custody.snapshot(source)->members,settled->members));
        managed_supply::RetiredBank bank;
        const managed_supply::TransportWorld native_world{profile,{{1,2},{3,4}},campaign,group_root,11,45,0,9};
        CHECK(native_world.valid());
        // Two actual independent live Handoffs capture the same immutable
        // three-member group. The third (offline) bag must remain unchanged.
        {
            managed_supply::Handoff a,b; lifetime::Owner ao,bo;
            const auto* low_base=pi::select_member(*initial,*low);CHECK(low_base);
            const managed_supply::Source b_source{profile,campaign,checkpoint,*low_base,*initial};
            auto av=a.acquire(source,ao.mark());auto bv=b.acquire(b_source,bo.mark());CHECK(av&&bv);
            av->money=123;bv->money=456;
            const auto ac=a.snapshot_live(source,ao.mark(),*av),bc=b.snapshot_live(b_source,bo.mark(),*bv);
            CHECK(ac&&bc&&!a.snapshot_live(source,bo.mark(),*av)&&!b.snapshot_live(b_source,ao.mark(),*bv));
            std::vector<managed_supply::MemberImage> parts{{source,native_world,*ac},{b_source,native_world,*bc}};
            const auto merged=managed_supply::merge_member_images(parts);CHECK(merged);
            CHECK(pi::select_member(merged->members,*key)->state.money==123);
            CHECK(pi::select_member(merged->members,*low)->state.money==456);
            CHECK(pi::select_member(merged->members,*high)->state==pi::select_member(*initial,*high)->state);
            auto tampered=parts;for(auto& row:tampered[0].capture.members)if(ri::same(row.key,*high))row.state.money=1;
            CHECK(!managed_supply::merge_member_images(tampered));
            tampered=parts;tampered[1].world.stock_load++;CHECK(!managed_supply::merge_member_images(tampered));
            tampered=parts;tampered[1].world.epoch++;CHECK(!managed_supply::merge_member_images(tampered));
            tampered=parts;tampered[1].durable.checkpoint.receipt++;CHECK(!managed_supply::merge_member_images(tampered));
            tampered=parts;tampered[1].capture.members.front().expected_revision++;CHECK(!managed_supply::merge_member_images(tampered));
            tampered=parts;tampered[1]=tampered[0];CHECK(!managed_supply::merge_member_images(tampered));
            CHECK(a.retire(ao.mark(),*av)&&b.retire(bo.mark(),*bv));
            parts[0].capture=*a.snapshot(source);parts[1].capture=*b.snapshot(b_source);
            CHECK(pi::same_members(managed_supply::merge_member_images(parts)->members,merged->members));
            // Actual listener outage keeps the same original stock reader
            // and immutable checkpoint. Independently retired bags retain
            // their current money/state while the absent third remains the
            // original durable row. A new scene/load cannot use this lane.
            const auto same_package=dropin_local::describe(profile,native_world.world,campaign,
                {native_world.epoch,checkpoint.level,checkpoint.receipt,checkpoint.byte_count,3});CHECK(same_package);
            const pi::ReaderWorld reader{native_world.scene_birth,native_world.stock_load};
            CHECK(remote_live_group_save::same_listener_reader(*same_package,reader,*same_package,reader));
            CHECK(!remote_live_group_save::same_listener_reader(*same_package,reader,*same_package,{reader.scene,reader.load+1})&&
                  !remote_live_group_save::same_listener_reader(*same_package,reader,*same_package,{reader.scene+1,reader.load})&&
                  !remote_live_group_save::same_listener_reader(*same_package,{reader.scene,0},*same_package,{reader.scene,0}));
            auto other_writer=*same_package;++other_writer.base.generation;
            CHECK(!remote_live_group_save::same_listener_reader(*same_package,reader,other_writer,reader));
            const remote_live_group_save::Source outage{native_world,checkpoint,*initial};
            const auto retained=remote_live_group_save::merge(outage,parts);
            CHECK(retained&&pi::same_members(*retained,merged->members)&&pi::select_member(*retained,*key)->state.money==123&&
                  pi::select_member(*retained,*low)->state.money==456&&
                  pi::select_member(*retained,*high)->state==pi::select_member(*initial,*high)->state);
            auto wrong_reader=parts;++wrong_reader[1].world.stock_load;
            CHECK(!remote_live_group_save::merge(outage,wrong_reader));
            auto wrong_key=parts;++wrong_key[1].durable.checkpoint.receipt;
            CHECK(!remote_live_group_save::merge(outage,wrong_key));
            auto duplicate=parts;duplicate[1]=duplicate[0];CHECK(!remote_live_group_save::merge(outage,duplicate));

            // The real pre-retirement capture protects a cancelled stock
            // route independently of the ordinary listener outage lane.
            // No destination proof has entered a writer; two independently
            // retired bags and the third untouched row must still match.
            const save_world_witness::Scope owner{native_world.world,native_world.epoch,checkpoint.level,native_world.actor,{1}};
            const auto transfer=group_root/"transfer";
            const std::vector<personal::Guid> approved{low->player(),key->player(),high->player()};
            auto route_capture=remote_live_group_save::Capture::begin(outage,owner,transfer,approved,parts);
            CHECK(route_capture);
            auto destination=profile;destination.adapter="openxray16:jupiter";
            remote_live_group_save::Travel route(std::move(*route_capture),destination,7,8,1);
            CHECK(route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,*initial,parts));
            CHECK(!route.cancelled_source_current(*same_package,other_writer,reader,owner,transfer,approved,*initial,parts));
            CHECK(!route.cancelled_source_current(*same_package,*same_package,{reader.scene,reader.load+1},owner,transfer,approved,*initial,parts));
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,*initial,wrong_reader));
            auto changed_bags=parts;for(auto& row:changed_bags[0].capture.members)if(ri::same(row.key,*key))row.state.money=124;
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,*initial,changed_bags));
            auto removed=parts;removed.pop_back();
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,*initial,removed));
            auto changed_group=*initial;changed_group.front().state.money=1;
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,changed_group,parts));
            auto revoked=approved;revoked.pop_back(); // even a dormant third row cannot disappear
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,revoked,*initial,parts));
            auto added=approved;added.back()={33,34}; // a different approval is not original consent
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,added,*initial,parts));
            // No failed/attempted destination writer can borrow this lane.
            CHECK(!route.seal_arrival(native_arrival_writer::Proof{},transfer,parts));
            CHECK(!route.cancelled_source_current(*same_package,*same_package,reader,owner,transfer,approved,*initial,parts));

        }
        CHECK(bank.stash(custody,native_world)&&!custody.engaged()&&bank.contains(*key));
        const auto* low_row=pi::select_member(*initial,*low);CHECK(low_row);
        const managed_supply::Source low_source{profile,campaign,checkpoint,*low_row,*initial};
        lifetime::Owner low_owner;
        CHECK(bank.restore(custody,low_source,native_world)); // low has no earlier unsealed custody
        auto low_live=custody.acquire(low_source,low_owner.mark());CHECK(low_live);low_live->money=71;
        CHECK(!bank.stash(custody,native_world)); // actual native role has not retired
        const auto low_capture=custody.snapshot_live(low_source,low_owner.mark(),*low_live);CHECK(low_capture);
        const auto both=bank.compose(low_source,native_world,*low_capture);CHECK(both);
        CHECK(pi::select_member(both->members,*key)->state.money==28);
        CHECK(pi::select_member(both->members,*low)->state.money==71);
        CHECK(pi::select_member(both->members,*high)->state==pi::select_member(*initial,*high)->state);
        auto wrong_world=native_world;++wrong_world.stock_load;
        CHECK(!bank.compose(low_source,wrong_world,*low_capture)&&!bank.can_resume(source,wrong_world));
        auto unearned=*low_capture;for(auto& row:unearned.members)if(ri::same(row.key,*high))row.state.money=100;
        CHECK(!bank.compose(low_source,native_world,unearned)); // incoming selected role cannot change the dormant member
        CHECK(custody.retire(low_owner.mark(),*low_live)&&bank.stash(custody,native_world));
        CHECK(bank.contains(*key)&&bank.contains(*low)&&!bank.can_resume(changed_base,native_world));
        CHECK(!bank.restore(custody,changed_base,native_world)&&bank.contains(*key));
        CHECK(bank.restore(custody,source,native_world)&&!bank.contains(*key));
        lifetime::Owner new_owner;
        auto resumed=custody.acquire(source,new_owner.mark());CHECK(resumed&&resumed->money==28);
        CHECK(!custody.retire(selected_owner.mark(),*resumed)); // old native owner cannot mutate re-enrolled role
        resumed->money=35;
        const auto second_capture=custody.snapshot_live(source,new_owner.mark(),*resumed);CHECK(second_capture);
        const auto final_party=bank.compose(source,native_world,*second_capture);
        CHECK(final_party&&pi::select_member(final_party->members,*key)->state.money==35&&
            pi::select_member(final_party->members,*low)->state.money==71);
        CHECK(custody.retire(new_owner.mark(),*resumed));
        const auto group_save=bank.compose(source,native_world,*custody.snapshot(source));
        CHECK(group_save&&pi::same_members(group_save->members,final_party->members));
        CHECK(parties.seal_checkpoint(profile,campaign,missing,group_save->members).status==personal::Status::created);
        CHECK(pi::same_members(parties.load_checkpoint(profile,campaign,missing).members,group_save->members));
        // Interrupted first roster can leave standalone private files, but no
        // missing immutable group can be repaired from those rows.
        const auto interrupted_root=dir/"interrupted";CHECK(fs::create_directory(interrupted_root));
        personal::Store interrupted(interrupted_root);
        CHECK(interrupted.join(*low,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
        CHECK(!pi::prepare(interrupted,profile,campaign,checkpoint,*key,pi::Approval::first,proof,true,nullptr,
            personal::StarterKit::managed_supplies,{},roster));
        CHECK(interrupted.load_checkpoint(profile,campaign,checkpoint).status==personal::Status::missing);
    }
    // Storage only, not a proof of native admission: the live caller owns
    // authentication. One namespace/lock serves the entire authenticated
    // party; a separate per-guest first call is never a substitute.
    {
        const auto fresh_root=dir/"armed-cohort",orphan_root=dir/"armed-interrupted";
        CHECK(fs::create_directory(fresh_root)&&fs::create_directory(orphan_root));
        auto third=personal::bind_guest(profile,campaign,{31,32});CHECK(third);
        pi::Roster cohort{*third,*key,*absent};
        personal::Store fresh(fresh_root),orphan(orphan_root);
        CHECK(fresh.create_first_armed_group(profile,campaign,checkpoint,{*key,*key},proof).status==personal::Status::invalid);
        CHECK(!fs::exists(fresh.file_for(*key).parent_path()));
        auto created=fresh.create_first_armed_group(profile,campaign,checkpoint,cohort,proof);
        CHECK(created.status==personal::Status::created&&created.members.size()==3);
        CHECK(pi::exact_group(fresh.load_checkpoint(profile,campaign,checkpoint),cohort,true));
        for(const auto& m:cohort){
            const auto back=fresh.join(m,personal::Arrival::returning);
            CHECK(back.record&&back.status==personal::Status::restored&&back.record->state==personal::managed_armed_starter());
            CHECK(fresh.join(m,personal::Arrival::first,personal::StarterKit::managed_armed).status==personal::Status::conflict);
        }
        CHECK(fresh.create_first_armed_group(profile,campaign,missing,cohort,proof).status==personal::Status::conflict);
        auto closed=[&]{return !fs::exists(orphan.file_for(*key));}; // key sorts first
        CHECK(orphan.create_first_armed_group(profile,campaign,checkpoint,cohort,closed).status==personal::Status::conflict);
        CHECK(fs::exists(orphan.file_for(*key))&&!fs::exists(orphan.file_for(*absent)));
        CHECK(orphan.load_checkpoint(profile,campaign,checkpoint).status==personal::Status::missing);
        CHECK(orphan.create_first_armed_group(profile,campaign,checkpoint,cohort,proof).status==personal::Status::conflict);
    }
    CHECK(!pi::prepare(store,profile,campaign,checkpoint,*key,pi::Approval::returning,proof));
    witness=false;CHECK(!pi::prepare(store,profile,campaign,checkpoint,*key,pi::Approval::first,proof));witness=true;
    CHECK(store.join(*key,personal::Arrival::returning).status==personal::Status::missing);
    auto group=pi::prepare(store,profile,campaign,checkpoint,*key,pi::Approval::first,proof);CHECK(group&&group->size()==1&&pi::medkit_count(group->front().state)==1);
    CHECK(!pi::prepare(store,profile,campaign,missing,*key,pi::Approval::first,proof));
    CHECK(!pi::prepare(store,profile,campaign,checkpoint,*absent,pi::Approval::first,proof));
    // Interrupt exactly after the first durable profile arrives, not after a
    // fragile count of witness calls (additional pre-write checks are valid).
    CHECK(!pi::prepare(store,profile,campaign,missing,*absent,pi::Approval::first,
        [&]{return !fs::exists(store.file_for(*absent));}));
    CHECK(store.join(*absent,personal::Arrival::returning).status==personal::Status::restored);
    CHECK(store.load_checkpoint(profile,campaign,missing).status==personal::Status::missing);
    CHECK(!pi::prepare(store,profile,campaign,missing,*absent,pi::Approval::first,proof));
    {
        const auto managed=personal::bind_guest(profile,campaign,{21,22});CHECK(managed);
        auto state=pi::prepare(store,profile,campaign,missing,*managed,pi::Approval::first,proof,true);
        CHECK(state&&state->size()==1&&state->front().state.money==0u&&state->front().state.items.size()==3);
        CHECK(!state->front().state.hand&&pi::medkit_count(state->front().state)==1);
        CHECK(pi::prepare(store,profile,campaign,missing,*managed,pi::Approval::returning,proof,true));
        CHECK(!pi::prepare(store,profile,campaign,checkpoint,*key,pi::Approval::first,proof,true)); // no starter substitution
        CHECK(!pi::prepare(store,profile,campaign,{checkpoint.level,555,500},*managed,pi::Approval::first,proof,true));
        managed_supply::Handoff custody; lifetime::Owner born,other;
        managed_supply::Source previous{profile,campaign,missing,state->front()};
        CHECK(!custody.snapshot(previous));
        const auto next=custody.acquire(previous,born.mark());CHECK(next&&*next==state->front().state);
        CHECK(!custody.snapshot(previous)&&!custody.acquire(previous,other.mark())&&!custody.retire(other.mark(),*next));
        // Fixture of an audited actual passive native PM acquired by a
        // later provider; the first managed starter above remains PM-free.
        auto changed=*next;changed.money=271u;changed.items[1].count=1;
        changed.items.push_back({6,personal::Kind::pm,1,537,4});
        CHECK(pi::managed_state(changed)&&!pi::legacy_state(changed)&&pi::legacy_state(personal::starter()));
        const auto persisted=personal::encode(*managed,{state->front().expected_revision,changed});
        const auto decoded=personal::decode(*managed,persisted);
        CHECK(!persisted.empty()&&persisted[4]==2&&decoded&&decoded->revision==state->front().expected_revision&&decoded->state==changed);
        auto duplicate=changed;duplicate.items.push_back({7,personal::Kind::pm,1,900,0});CHECK(!pi::managed_state(duplicate));
        auto equipped=changed;equipped.hand=6;CHECK(pi::managed_state(equipped)&&!pi::legacy_state(equipped)&&pi::managed_carry_units(equipped)==pi::managed_carry_units(changed));
        // Mode is mutable only through this exact live native custody
        // receipt; generic knowledge and a claimed next index alone cannot
        // advance Handoff, alter other members, debit or restore ammo.
        auto mode_before=equipped;auto& mode_item=mode_before.items.back();
        mode_item.kind=personal::Kind::weapon;
        mode_item.native_weapon=native_weapon::Record{native_weapon::Section::mp5,native_weapon::Family::magazined,native_weapon::Slot::primary,native_weapon::Ammo::fmj9x19,30,0,2,false};
        CHECK(personal::exact_pm_condition(mode_item,.537f)&&pi::managed_state(mode_before));
        const auto mode_after=managed_supply::hand::project_mode(mode_before);CHECK(mode_after&&mode_after->items.back().native_weapon->fire_mode==0);
        CHECK(personal::retains_condition_knowledge(mode_before,*mode_after)&&!managed_supply::closed_pm_continuity(mode_before,*mode_after));
        CHECK(managed_supply::hand::project_mode(*mode_after,false)==std::optional<personal::State>(mode_before));
        auto mode_source=previous;mode_source.member.state=mode_before;
        managed_supply::Handoff mode_custody;lifetime::Owner mode_owner;
        CHECK(mode_custody.acquire(mode_source,mode_owner.mark())==std::optional<personal::State>(mode_before));
        CHECK(!mode_custody.snapshot_live(mode_source,mode_owner.mark(),*mode_after));
        auto wrong_mode=*mode_after;wrong_mode.items.back().rounds++;
        CHECK(!mode_custody.note_weapon_mode(mode_owner.mark(),mode_before,wrong_mode));
        CHECK(!mode_custody.note_weapon_mode(other.mark(),mode_before,*mode_after));
        CHECK(mode_custody.note_weapon_mode(mode_owner.mark(),mode_before,*mode_after));
        CHECK(mode_custody.snapshot_live(mode_source,mode_owner.mark(),*mode_after)&&!mode_custody.snapshot_live(mode_source,mode_owner.mark(),mode_before));
        CHECK(!mode_custody.note_weapon_mode(mode_owner.mark(),mode_before,*mode_after)&&mode_custody.retire(mode_owner.mark(),*mode_after));
        CHECK(mode_custody.acquire(mode_source,other.mark())==*mode_after);
        // Real owner-bound repair projection retains a held item, the
        // worn native rig identity, Medusa dose and other exact carry.
        // The Handoff may admit only the single paid repair, never a generic
        // increase of condition, cash, or replacement of an armor rig.
        {
            auto wearing=mode_before;wearing.money=1200;wearing.wounds=managed_wound::Snapshot{};
            wearing.metabolism=managed_metabolism::capture(.5f,.5f,.6f,.7f);wearing.psy_health_bits=managed_metabolism::one;
            personal::Item suit{11,personal::Kind::jacket,1,1000,0};suit.native_outfit=personal::OutfitSection::sunrise;
            CHECK(personal::exact_jacket_condition(suit,.75f));wearing.items.push_back(suit);
            wearing.items.push_back({12,personal::Kind::medusa,1,1000,0});wearing.outfit=11;wearing.belt=12;
            wearing.native_worn=personal::NativeWornOutfit{11,*suit.condition_bits,11,22,33,44,55};
            const auto dose=managed_medusa_belt::advance(managed_medusa_belt::Clock{},.05f,managed_medusa_belt::stock_rate);
            CHECK(dose);wearing.medusa_clock=dose->next;
            CHECK(pi::managed_worn_checkpoint_state(wearing));
            const native_repair::Quote armor_quote{11,*suit.condition_bits,150,1200};
            const auto repaired=native_repair::project(wearing,armor_quote);CHECK(repaired);
            auto expected=wearing;expected.money=1050;expected.native_worn->condition_bits=personal::max_condition_bits;
            CHECK(personal::exact_jacket_condition(expected.items[expected.items.size()-2],1.f));
            CHECK(*repaired==expected&&pi::managed_worn_checkpoint_state(*repaired));
            auto legacy=wearing;legacy.native_worn.reset();CHECK(!native_repair::project(legacy,armor_quote));
            auto stale=wearing;stale.money=1199;CHECK(!native_repair::project(stale,armor_quote));
            auto wrong_clock=wearing;wrong_clock.medusa_clock.reset();CHECK(!native_repair::project(wrong_clock,armor_quote));
            auto repair_source=previous;repair_source.member.state=wearing;
            managed_supply::Handoff repair_custody;lifetime::Owner repair_owner;
            CHECK(repair_custody.acquire(repair_source,repair_owner.mark())==std::optional<personal::State>{wearing});
            CHECK(!repair_custody.snapshot_live(repair_source,repair_owner.mark(),*repaired));
            auto fake=*repaired;fake.native_worn->armor_profile++;
            CHECK(!repair_custody.note_repair(repair_owner.mark(),wearing,armor_quote,fake));
            fake=*repaired;fake.money=1200;CHECK(!repair_custody.note_repair(repair_owner.mark(),wearing,armor_quote,fake));
            CHECK(!repair_custody.note_repair(other.mark(),wearing,armor_quote,*repaired));
            CHECK(repair_custody.note_repair(repair_owner.mark(),wearing,armor_quote,*repaired));
            CHECK(repair_custody.snapshot_live(repair_source,repair_owner.mark(),*repaired));
            CHECK(!repair_custody.note_repair(repair_owner.mark(),wearing,armor_quote,*repaired));
            const auto weapon_row=std::find_if(repaired->items.begin(),repaired->items.end(),[&](const auto& row){return row.id==repaired->hand;});
            CHECK(weapon_row!=repaired->items.end()&&weapon_row->condition_bits);
            const native_repair::Quote held_quote{weapon_row->id,*weapon_row->condition_bits,200,*repaired->money};
            const auto repaired_held=native_repair::project(*repaired,held_quote);CHECK(repaired_held&&repaired_held->money==850);
            auto held_expected=*repaired;held_expected.money=850;
            const auto held_row=std::find_if(held_expected.items.begin(),held_expected.items.end(),[&](const auto& row){return row.id==held_expected.hand;});
            CHECK(held_row!=held_expected.items.end()&&personal::exact_pm_condition(*held_row,1.f));
            CHECK(*repaired_held==held_expected&&!repair_custody.snapshot_live(repair_source,repair_owner.mark(),*repaired_held));
            CHECK(repair_custody.note_repair(repair_owner.mark(),*repaired,held_quote,*repaired_held));
            CHECK(repair_custody.retire(repair_owner.mark(),*repaired_held)&&repair_custody.acquire(repair_source,other.mark())==repaired_held);
            // Right click on the exact worn row must match independent OH
            // cash and active slots, not a stale quote for another item.
            namespace rb=remote_native_bag;namespace na=native_guest_action;namespace ba=remote_bag_action;
            const auto image=rb::project(wearing,1.f);CHECK(image);
            rb::View view{7,*image,41};na::Outcome ready{na::Status::idle};ready.inventory_known=ready.bandages_known=true;
            const auto held_summary=na::weapon_state(wearing);CHECK(held_summary);ready.weapon=*held_summary;ready.extended.known=true;
            ready.jacket_known=ready.jacket_carried=ready.jacket_active=ready.echo_known=true;
            ready.medusa_known=ready.medusa_carried=ready.medusa_belt_active=true;ready.repair_quote=armor_quote;
            const ba::Choice repair_click{41,7,11,na::Verb::repair_passive,armor_quote};
            CHECK(ba::allowed(repair_click,view,ready));
            auto stale_view=view;stale_view.image.money++;CHECK(!ba::allowed(repair_click,stale_view,ready));
            auto no_belt=ready;no_belt.medusa_belt_active=false;CHECK(!ba::allowed(repair_click,view,no_belt));
            auto wrong_item=repair_click;wrong_item.logical=wearing.hand;CHECK(!ba::allowed(wrong_item,view,ready));
        }
        auto wrong_hand=equipped;wrong_hand.hand=3;CHECK(!pi::managed_state(wrong_hand));
        wrong_hand.hand=99;CHECK(!pi::managed_state(wrong_hand));
        // Old logical book cannot distinguish a known-money legacy equipped
        // PM from actual managed gear. Do not silently downgrade that group.
        auto ambiguous=personal::starter();ambiguous.money=0;CHECK(!pi::legacy_state(ambiguous));
        CHECK(pi::legacy_state(personal::starter()));
        auto loose=changed;loose.items.push_back({7,personal::Kind::ammo9x18,64,1000,0});
        CHECK(pi::managed_state(loose)&&!pi::legacy_state(loose)&&pi::managed_unit_count(loose.items.back())==1&&pi::managed_carry_units(loose)==5);
        auto ammo_only=*next;ammo_only.items.push_back({7,personal::Kind::ammo9x18,64,1000,0});
        CHECK(pi::managed_state(ammo_only)&&!pi::legacy_state(ammo_only));
        auto jacket=loose;jacket.items.push_back({8,personal::Kind::jacket,1,1000,0});
        CHECK(pi::managed_state(jacket)&&!pi::legacy_state(jacket)&&pi::managed_carry_units(jacket)==6);
        auto equipped_jacket=jacket;equipped_jacket.outfit=8;
        CHECK(personal::valid(equipped_jacket)&&!pi::managed_state(equipped_jacket)&&!pi::legacy_state(equipped_jacket));
        auto old_logical_outfit=equipped_jacket;old_logical_outfit.money.reset();
        CHECK(pi::legacy_state(old_logical_outfit)); // genuine old unknown-money logical format stays readable
        // A structurally valid but not-yet-admitted known native outfit can
        // exist in an immutable profile format. Legacy diagnostic restore
        // must never become its alternate provider or mint a new starter.
        const personal::CheckpointKey active_outfit_key{missing.level,991,500};
        CHECK(store.seal_checkpoint(profile,campaign,active_outfit_key,{{*managed,state->front().expected_revision,equipped_jacket}}).status==personal::Status::created);
        const auto active_outfit_group=store.load_checkpoint(profile,campaign,active_outfit_key);
        CHECK(active_outfit_group.status==personal::Status::restored&&active_outfit_group.members.front().state==equipped_jacket);
        CHECK(!pi::exact_group(active_outfit_group,*managed,false)&&!pi::prepare(store,profile,campaign,active_outfit_key,*managed,pi::Approval::returning,proof));
        CHECK(!pi::prepare(store,profile,campaign,active_outfit_key,*managed,pi::Approval::first,proof));
        auto damaged_jacket=jacket;damaged_jacket.items.back().condition=999;CHECK(!pi::managed_state(damaged_jacket));
        auto extra_jacket=jacket;extra_jacket.items.push_back({9,personal::Kind::jacket,1,1000,0});CHECK(!pi::managed_state(extra_jacket));
        CHECK(managed_supply::closed_pm_continuity(jacket,jacket)&&!managed_supply::closed_pm_continuity(jacket,loose));
        const auto picked_jacket=managed_supply::world_pickup::project(loose,personal::Kind::jacket);
        CHECK(picked_jacket&&pi::managed_state(*picked_jacket)&&!managed_supply::world_pickup::project(*picked_jacket,personal::Kind::jacket));
        CHECK(!managed_supply::world_drop::supported(personal::Kind::jacket)&&!managed_supply::debit::supply(personal::Kind::jacket));
        const auto jacket_receipt=managed_supply::world_drop::movement_receipt(*picked_jacket,personal::Kind::jacket,0,false);
        CHECK(jacket_receipt.status==managed_supply::world_drop::Status::applied&&jacket_receipt.jacket_known&&jacket_receipt.jacket_carried&&jacket_receipt.moved_kind==personal::Kind::jacket);
        namespace wd=managed_supply::world_drop;
        CHECK(wd::promotion_supported(personal::Kind::jacket)&&!wd::supported(personal::Kind::jacket)&&!wd::box_supported(personal::Kind::jacket)&&!wd::reviewed_handoff(personal::Kind::jacket));
        CHECK(wd::project_jacket(jacket)==std::optional<personal::State>(loose)&&!wd::project_jacket(loose)&&!wd::project_jacket(equipped_jacket)&&!wd::project_jacket(damaged_jacket)&&!wd::project_jacket(extra_jacket));
        const auto drop_jacket_receipt=wd::movement_receipt(loose,personal::Kind::jacket,1,true);
        CHECK(drop_jacket_receipt.status==wd::Status::applied&&drop_jacket_receipt.jacket_known&&!drop_jacket_receipt.jacket_carried&&drop_jacket_receipt.moved_drop&&drop_jacket_receipt.moved_before==1);
        CHECK(wd::movement_receipt(loose,personal::Kind::jacket,0,true).status==wd::Status::recovery&&wd::movement_receipt(jacket,personal::Kind::jacket,1,true).status==wd::Status::recovery&&wd::movement_receipt(loose,personal::Kind::jacket,1,true,true).status==wd::Status::recovery);
        // Independent same-baseline handoff with an actual previously
        // captured jacket. No undocumented disappearance/new ID is accepted.
        managed_supply::Handoff jacket_custody;auto jacket_source=previous;jacket_source.member.state=jacket;
        CHECK(jacket_custody.acquire(jacket_source,born.mark())==std::optional<personal::State>(jacket));
        const auto old_jacket=std::optional<personal::Item>(jacket.items.back());auto wrong_jacket=*old_jacket;wrong_jacket.id=42;
        CHECK(!jacket_custody.snapshot_live(jacket_source,born.mark(),loose)&&!jacket_custody.note_jacket_world(other.mark(),old_jacket,loose,drop_jacket_receipt));
        CHECK(!jacket_custody.note_jacket_world(born.mark(),wrong_jacket,loose,drop_jacket_receipt));
        CHECK(jacket_custody.note_jacket_world(born.mark(),old_jacket,loose,drop_jacket_receipt)&&!jacket_custody.note_jacket_world(born.mark(),old_jacket,loose,drop_jacket_receipt));
        CHECK(jacket_custody.snapshot_live(jacket_source,born.mark(),loose)&&!jacket_custody.snapshot_live(jacket_source,born.mark(),*picked_jacket));
        CHECK(jacket_custody.note_jacket_world(born.mark(),std::nullopt,*picked_jacket,jacket_receipt)&&jacket_custody.retire(born.mark(),*picked_jacket));
        CHECK(jacket_custody.acquire(jacket_source,other.mark())==picked_jacket&&!jacket_custody.retire(other.mark(),loose));
        const auto picked_row=std::find_if(picked_jacket->items.begin(),picked_jacket->items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});CHECK(picked_row!=picked_jacket->items.end());
        CHECK(jacket_custody.note_jacket_world(other.mark(),*picked_row,loose,drop_jacket_receipt)&&jacket_custody.retire(other.mark(),loose));
        CHECK(jacket_custody.snapshot(jacket_source));
        // Actual provider readback contract for the separate passive Echo
        // pickup: one physical row, no stock active detector or box/drop.
        // A revealed ordinary Medusa is one independently owned native unit.
        // No starter grant, armor slot, belt action, drop or duplicate pickup.
        const auto medusa=managed_supply::world_pickup::project(jacket,personal::Kind::medusa);
        CHECK(medusa&&pi::managed_state(*medusa)&&!pi::legacy_state(*medusa)&&pi::managed_carry_units(*medusa)==pi::managed_carry_units(jacket)+1);
        CHECK(!managed_supply::world_pickup::project(*medusa,personal::Kind::medusa)&&
              !wd::promotion_supported(personal::Kind::medusa)&&!wd::box_supported(personal::Kind::medusa)&&!managed_supply::debit::supply(personal::Kind::medusa));
        const auto medusa_row=std::find_if(medusa->items.begin(),medusa->items.end(),[](const auto& row){return row.kind==personal::Kind::medusa;});
        CHECK(medusa_row!=medusa->items.end()&&managed_supply::medusa_recipe::item(*medusa_row));
        auto damaged_medusa=*medusa;std::find_if(damaged_medusa.items.begin(),damaged_medusa.items.end(),[](const auto& row){return row.kind==personal::Kind::medusa;})->condition=999;
        CHECK(!personal::valid(damaged_medusa)&&!pi::managed_state(damaged_medusa));
        auto slotted=*medusa;slotted.hand=medusa_row->id;CHECK(!personal::valid(slotted));
        const auto medusa_receipt=wd::movement_receipt(*medusa,personal::Kind::medusa,0,false);
        CHECK(medusa_receipt.status==wd::Status::applied&&medusa_receipt.medusa_known&&medusa_receipt.medusa_carried&&medusa_receipt.moved_kind==personal::Kind::medusa);
        CHECK(wd::movement_receipt(jacket,personal::Kind::medusa,1,true).status==wd::Status::recovery&&
              wd::movement_receipt(*medusa,personal::Kind::medusa,0,false,true).status==wd::Status::recovery);
        managed_supply::Handoff medusa_custody;CHECK(medusa_custody.acquire(jacket_source,born.mark()));
        CHECK(medusa_custody.medusa_pickup_source(born.mark(),jacket)&&!medusa_custody.snapshot_live(jacket_source,born.mark(),*medusa));
        CHECK(!medusa_custody.note_medusa_pickup(other.mark(),*medusa,medusa_receipt)&&medusa_custody.note_medusa_pickup(born.mark(),*medusa,medusa_receipt));
        CHECK(!medusa_custody.note_medusa_pickup(born.mark(),*medusa,medusa_receipt)&&!medusa_custody.snapshot_live(jacket_source,born.mark(),jacket));
        CHECK(medusa_custody.retire(born.mark(),*medusa)&&medusa_custody.acquire(jacket_source,other.mark())==medusa&&!medusa_custody.retire(other.mark(),jacket));
        CHECK(medusa_custody.retire(other.mark(),*medusa));
        const auto medusa_bytes=personal::encode(*managed,{state->front().expected_revision,*medusa});
        const auto medusa_decoded=personal::decode(*managed,medusa_bytes);CHECK(medusa_decoded&&medusa_decoded->state==*medusa);
        const auto echo=managed_supply::world_pickup::project(jacket,personal::Kind::echo);
        CHECK(echo&&pi::managed_state(*echo)&&!pi::legacy_state(*echo)&&pi::managed_carry_units(*echo)==pi::managed_carry_units(jacket)+1);
        const auto echo_row=std::find_if(echo->items.begin(),echo->items.end(),[](const auto& row){return row.kind==personal::Kind::echo;});CHECK(echo_row!=echo->items.end());
        auto active_echo=*echo;active_echo.detector=echo_row->id;
        CHECK(pi::managed_state(active_echo)&&!pi::legacy_state(active_echo));
        CHECK(managed_supply::echo_active::project(*echo,true)==std::optional<personal::State>(active_echo));
        CHECK(managed_supply::echo_active::project(active_echo,false)==echo&&
            !managed_supply::echo_active::project(active_echo,true)&&!managed_supply::echo_active::project(*echo,false));
        auto wrong_active=active_echo;wrong_active.detector=UINT16_MAX;CHECK(!pi::managed_state(wrong_active));
        auto damaged_echo=*echo;std::find_if(damaged_echo.items.begin(),damaged_echo.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;})->condition=999;CHECK(!pi::managed_state(damaged_echo));
        CHECK(!managed_supply::world_pickup::project(*echo,personal::Kind::echo)&&wd::promotion_supported(personal::Kind::echo)&&!wd::supported(personal::Kind::echo)&&!wd::box_supported(personal::Kind::echo)&&!managed_supply::debit::supply(personal::Kind::echo));
        const auto echo_receipt=wd::movement_receipt(*echo,personal::Kind::echo,0,false);
        CHECK(echo_receipt.status==wd::Status::applied&&echo_receipt.echo_known&&echo_receipt.echo_carried&&echo_receipt.moved_kind==personal::Kind::echo);
        const auto echo_drop_receipt=wd::movement_receipt(jacket,personal::Kind::echo,1,true);
        CHECK(echo_drop_receipt.status==wd::Status::applied&&echo_drop_receipt.echo_known&&!echo_drop_receipt.echo_carried&&echo_drop_receipt.moved_drop&&echo_drop_receipt.moved_before==1);
        CHECK(wd::movement_receipt(jacket,personal::Kind::echo,0,true).status==wd::Status::recovery&&wd::movement_receipt(*echo,personal::Kind::echo,1,true).status==wd::Status::recovery&&wd::movement_receipt(*echo,personal::Kind::echo,0,false,true).status==wd::Status::recovery);
        CHECK(wd::project_echo(*echo)==std::optional<personal::State>(jacket)&&!wd::project_echo(jacket)&&!wd::project_echo(active_echo)&&!wd::project_echo(damaged_echo));
        managed_supply::Handoff echo_custody;CHECK(echo_custody.acquire(jacket_source,born.mark()));
        CHECK(echo_custody.echo_pickup_source(born.mark(),jacket)&&!echo_custody.echo_pickup_source(born.mark(),*echo)&&!echo_custody.snapshot_live(jacket_source,born.mark(),*echo));
        CHECK(!echo_custody.note_echo_pickup(other.mark(),*echo,echo_receipt)&&echo_custody.note_echo_pickup(born.mark(),*echo,echo_receipt));
        CHECK(!echo_custody.note_echo_pickup(born.mark(),*echo,echo_receipt)&&!echo_custody.snapshot_live(jacket_source,born.mark(),jacket));
        CHECK(!echo_custody.snapshot_live(jacket_source,born.mark(),active_echo));
        CHECK(echo_custody.echo_activation_source(born.mark(),*echo,true));
        CHECK(!echo_custody.note_echo_activation(other.mark(),*echo,active_echo,true));
        CHECK(echo_custody.note_echo_activation(born.mark(),*echo,active_echo,true));
        CHECK(!echo_custody.note_echo_activation(born.mark(),*echo,active_echo,true));
        CHECK(echo_custody.snapshot_live(jacket_source,born.mark(),active_echo)&&!echo_custody.echo_drop_source(born.mark(),active_echo));
        CHECK(echo_custody.retire(born.mark(),active_echo)&&echo_custody.acquire(jacket_source,other.mark())==std::optional<personal::State>(active_echo)&&!echo_custody.retire(other.mark(),jacket));
        CHECK(!echo_custody.retire(other.mark(),*echo));
        CHECK(echo_custody.note_echo_activation(other.mark(),active_echo,*echo,false)&&echo_custody.retire(other.mark(),*echo));
        CHECK(echo_custody.acquire(jacket_source,born.mark())==echo&&echo_custody.echo_drop_source(born.mark(),*echo));
        auto wrong_echo=*echo_row;wrong_echo.id=43;auto replaced_echo=*echo;std::find_if(replaced_echo.items.begin(),replaced_echo.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;})->id=43;
        CHECK(!echo_custody.echo_drop_source(born.mark(),replaced_echo)&&!echo_custody.note_echo_drop(born.mark(),wrong_echo,jacket,echo_drop_receipt));
        CHECK(!echo_custody.note_echo_drop(other.mark(),*echo_row,jacket,echo_drop_receipt)&&!echo_custody.snapshot_live(jacket_source,born.mark(),jacket));
        CHECK(echo_custody.note_echo_drop(born.mark(),*echo_row,jacket,echo_drop_receipt)&&!echo_custody.note_echo_drop(born.mark(),*echo_row,jacket,echo_drop_receipt));
        CHECK(echo_custody.snapshot_live(jacket_source,born.mark(),jacket)&&echo_custody.echo_pickup_source(born.mark(),jacket));
        CHECK(echo_custody.note_echo_pickup(born.mark(),*echo,echo_receipt)&&echo_custody.retire(born.mark(),*echo));
        const auto echo_bytes=personal::encode(*managed,{state->front().expected_revision,*echo});
        const auto echo_decoded=personal::decode(*managed,echo_bytes);CHECK(echo_decoded&&echo_decoded->state==*echo);
        const auto active_bytes=personal::encode(*managed,{state->front().expected_revision,active_echo});
        const auto active_decoded=personal::decode(*managed,active_bytes);CHECK(active_decoded&&active_decoded->state==active_echo);
        // Combined later V6 native profile, not a new starter or a defaulted
        // psyche. Slot toggles and same-baseline rejoin must retain the exact
        // existing condition image alongside the same logical Echo and PM.
        auto active_v6=active_echo;active_v6.wounds=managed_wound::Snapshot{};
        active_v6.metabolism=managed_metabolism::capture(.625f,.015625f,.5f,.875f);
        active_v6.psy_health_bits=managed_metabolism::capture_psy(.421875f);
        CHECK(active_v6.metabolism&&active_v6.psy_health_bits&&pi::managed_state(active_v6));
        const auto active_v6_bytes=personal::encode(*managed,{state->front().expected_revision,active_v6});
        const auto active_v6_decoded=personal::decode(*managed,active_v6_bytes);
        CHECK(!active_v6_bytes.empty()&&active_v6_bytes[4]==6&&active_v6_decoded&&active_v6_decoded->state==active_v6);
        CHECK(personal::encode(*managed,*active_v6_decoded)==active_v6_bytes);
        auto inactive_v6=active_v6;inactive_v6.detector=0;
        CHECK(managed_supply::echo_active::project(active_v6,false)==std::optional<personal::State>(inactive_v6)&&
            managed_supply::echo_active::project(inactive_v6,true)==std::optional<personal::State>(active_v6));
        managed_supply::Handoff echo_v6_custody;auto echo_v6_source=previous;echo_v6_source.member.state=active_v6;
        lifetime::Owner echo_v6_owner,echo_v6_rejoin;
        CHECK(echo_v6_custody.acquire(echo_v6_source,echo_v6_owner.mark())==std::optional<personal::State>(active_v6));
        auto lost_psy=inactive_v6;lost_psy.psy_health_bits.reset();
        CHECK(!echo_v6_custody.snapshot_live(echo_v6_source,echo_v6_owner.mark(),lost_psy)&&!echo_v6_custody.retire(echo_v6_owner.mark(),lost_psy));
        CHECK(echo_v6_custody.note_echo_activation(echo_v6_owner.mark(),active_v6,inactive_v6,false)&&echo_v6_custody.retire(echo_v6_owner.mark(),inactive_v6));
        CHECK(echo_v6_custody.acquire(echo_v6_source,echo_v6_rejoin.mark())==std::optional<personal::State>(inactive_v6));
        CHECK(echo_v6_custody.note_echo_activation(echo_v6_rejoin.mark(),inactive_v6,active_v6,true)&&echo_v6_custody.retire(echo_v6_rejoin.mark(),active_v6));
        const auto echo_v6_checkpoint=echo_v6_custody.snapshot(echo_v6_source);
        CHECK(echo_v6_checkpoint&&echo_v6_checkpoint->members.front().state==active_v6);

        auto extra_box=loose;extra_box.items.push_back({8,personal::Kind::ammo9x18,1,1000,0});
        CHECK(!pi::managed_state(extra_box)&&!pi::legacy_state(extra_box));
        auto oversized_box=loose;oversized_box.items.back().count=65;
        CHECK(!pi::managed_state(oversized_box)&&!pi::legacy_state(oversized_box));
        auto damaged_box=loose;damaged_box.items.back().condition=999;CHECK(!pi::managed_state(damaged_box));
        auto loaded_box=loose;loaded_box.items.back().rounds=1;CHECK(!pi::managed_state(loaded_box));
        auto full_box=loose;full_box.items.front().count=60;CHECK(pi::managed_carry_units(full_box)==64&&pi::managed_state(full_box));
        full_box.items.front().count=61;CHECK(!pi::managed_state(full_box));
        auto overflow=changed;overflow.items.back().rounds=9;CHECK(!pi::managed_state(overflow));
        overflow=changed;overflow.items.back().condition=1001;CHECK(!pi::managed_state(overflow));
        overflow=changed;overflow.items.back().count=2;CHECK(!pi::managed_state(overflow));
        overflow=changed;overflow.items.front().count=61;CHECK(pi::managed_state(overflow)); // total = 64
        overflow.items.front().count=62;CHECK(!pi::managed_state(overflow));
        auto unknown=changed;unknown.money.reset();CHECK(!pi::managed_state(unknown));
        changed=loose;changed.hand=6; // exact active logical PM and box through capture/rebind/save/restore.
        const auto equipment_bytes=personal::encode(*managed,{state->front().expected_revision,changed});
        const auto equipment_decoded=personal::decode(*managed,equipment_bytes);
        CHECK(equipment_decoded&&equipment_decoded->state==changed);
        CHECK(custody.retire(born.mark(),changed));
        const auto saved=custody.snapshot(previous);CHECK(saved&&saved->members.front().state==changed);
        const managed_supply::TransportWorld old_world{profile,{{1,2},{3,4}},campaign,dir,18,71,0,9};
        auto new_transport=old_world;new_transport.epoch++;
        auto recovered=managed_supply::transport_rebind_capture(custody,old_world,new_transport,*managed);
        CHECK(recovered&&recovered->members.size()==1&&recovered->members.front().state==changed);
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,old_world,*managed)); // not a transport replacement
        auto wrong_scene=new_transport;wrong_scene.scene_birth++;
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,wrong_scene,*managed));
        auto wrong_load=new_transport;wrong_load.stock_load++;
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,wrong_load,*managed)); // same actual scene and actor ID, new stock reader
        auto unknown_history=new_transport;unknown_history.stock_load=0;
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,unknown_history,*managed));
        auto wrong_world=new_transport;wrong_world.world.graph[0]++;
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,wrong_world,*managed));
        auto wrong_actor=new_transport;wrong_actor.actor++;
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,wrong_actor,*managed));
        auto wrong_map=new_transport;wrong_map.profile.adapter="openxray16:jupiter";
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,wrong_map,*managed));
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,new_transport,*key));
        auto wrong=previous;++wrong.checkpoint.receipt;CHECK(!custody.snapshot(wrong)&&!custody.acquire(wrong,other.mark()));
        const auto joined=custody.acquire(previous,other.mark());CHECK(joined&&*joined==changed);
        CHECK(!managed_supply::transport_rebind_capture(custody,old_world,new_transport,*managed)); // still borrowed live
        CHECK(!custody.retire(born.mark(),*next)&&custody.retire(other.mark(),changed));
        const personal::CheckpointKey target{missing.level,713,900};
        CHECK(store.seal_checkpoint(profile,campaign,target,custody.snapshot(previous)->members).status==personal::Status::created);
        CHECK(store.load_checkpoint(profile,campaign,target).members.front().state==changed);
        CHECK(store.load_checkpoint(profile,campaign,missing).members.front().state==*next);
        const personal::CheckpointKey rebound{missing.level,715,900};
        CHECK(store.seal_checkpoint(profile,campaign,rebound,recovered->members).status==personal::Status::created);
        CHECK(store.load_checkpoint(profile,campaign,rebound).members.front().state==changed);
        // Same immutable exact state must be re-created only through the
        // managed native provider, not the legacy logical-only item book.
        // V7 exact owned passive jacket plus independent V6 physiology.
        // A same-stock-history transport replacement must preserve every
        // exact bit, but the same Level/actor ID after an actual QuickLoad
        // must use that newly read immutable group, not this retired bag.
        auto v7=jacket;
        CHECK(personal::exact_jacket_condition(v7.items.back(),.99983f));
        v7.wounds=managed_wound::Snapshot{};
        v7.metabolism=managed_metabolism::capture(.5f,.01f,.75f,.9f);CHECK(v7.metabolism);
        v7.psy_health_bits=managed_metabolism::capture_psy(.421875f);
        CHECK(pi::managed_state(v7)&&!pi::legacy_state(v7));
        const personal::CheckpointKey v7_key{missing.level,992,500};
        CHECK(store.seal_checkpoint(profile,campaign,v7_key,{{*managed,state->front().expected_revision,v7}}).status==personal::Status::created);
        const auto v7_group=store.load_checkpoint(profile,campaign,v7_key);CHECK(pi::exact_group(v7_group,*managed,true));
        managed_supply::Handoff v7_custody;const managed_supply::Source v7_source{profile,campaign,v7_key,v7_group.members.front()};
        lifetime::Owner v7_owner;
        CHECK(v7_custody.acquire(v7_source,v7_owner.mark())==v7);
        auto current_v7=v7;current_v7.health=733;
        CHECK(v7_custody.retire(v7_owner.mark(),current_v7));
        auto rebound_v7=managed_supply::transport_rebind_capture(v7_custody,old_world,new_transport,*managed);
        CHECK(rebound_v7&&rebound_v7->members.size()==1&&rebound_v7->members.front().state==current_v7);
        CHECK(!managed_supply::transport_rebind_capture(v7_custody,old_world,wrong_load,*managed));
        CHECK(store.load_checkpoint(profile,campaign,v7_key).members.front().state==v7); // prior durable state never rewritten
        const auto pm_group=store.load_checkpoint(profile,campaign,target);
        CHECK(pi::exact_group(pm_group,*managed,true)&&!pi::exact_group(pm_group,*managed,false));
        CHECK(!pi::prepare(store,profile,campaign,target,*managed,pi::Approval::returning,proof));
        const auto pm_return=pi::prepare(store,profile,campaign,target,*managed,pi::Approval::returning,proof,true);
        CHECK(pm_return&&pm_return->front().state==changed);
        managed_supply::Handoff restored_pm;const managed_supply::Source pm_source{profile,campaign,target,pm_return->front()};
        lifetime::Owner after_load;
        const auto actual_pm=restored_pm.acquire(pm_source,after_load.mark());
        CHECK(actual_pm&&*actual_pm==changed&&actual_pm->hand==6&&actual_pm->items[3].kind==personal::Kind::pm&&actual_pm->items[3].condition==537&&actual_pm->items[3].rounds==4);
        CHECK(actual_pm->items.back().kind==personal::Kind::ammo9x18&&actual_pm->items.back().count==64);
        auto holstered=*actual_pm;holstered.hand=0;
        CHECK(restored_pm.retire(after_load.mark(),holstered));
        const personal::CheckpointKey holster_key{missing.level,716,900};
        const auto holster=restored_pm.snapshot(pm_source);CHECK(holster&&holster->members.front().state==holstered);
        CHECK(store.seal_checkpoint(profile,campaign,holster_key,holster->members).status==personal::Status::created);
        const auto old_active=pi::prepare(store,profile,campaign,target,*managed,pi::Approval::returning,proof,true);
        const auto new_holstered=pi::prepare(store,profile,campaign,holster_key,*managed,pi::Approval::returning,proof,true);
        CHECK(old_active&&new_holstered&&old_active->front().state==changed&&new_holstered->front().state==holstered);
        CHECK(!pi::prepare(store,profile,campaign,target,*managed,pi::Approval::returning,proof));
        auto stocked=changed;stocked.items.front().count=3;
        const personal::CheckpointKey stock_key{missing.level,714,900};
        CHECK(store.seal_checkpoint(profile,campaign,stock_key,{{*managed,state->front().expected_revision,stocked}}).status==personal::Status::created);
        CHECK(!pi::prepare(store,profile,campaign,stock_key,*managed,pi::Approval::returning,proof));
        const auto stock=pi::prepare(store,profile,campaign,stock_key,*managed,pi::Approval::returning,proof,true);
        CHECK(stock&&stock->front().state==stocked);
        struct Node{unsigned short ID,ID_Parent;};
        Node parent{8,UINT16_MAX},one{19,8},two{21,8},orphan{33,0};
        std::map<unsigned short,Node*> world{{8,&parent},{19,&one},{21,&two},{33,&orphan}};
        std::vector<unsigned short> owned{19,21};
        CHECK(managed_supply::complete_server_children(world,parent.ID,owned));
        orphan.ID_Parent=8;CHECK(!managed_supply::complete_server_children(world,parent.ID,owned));
        orphan.ID_Parent=0;one.ID=20;CHECK(!managed_supply::complete_server_children(world,parent.ID,owned));
        one.ID=19;two.ID_Parent=7;CHECK(!managed_supply::complete_server_children(world,parent.ID,owned));
        CHECK(store.join(*key,personal::Arrival::returning).record->state==personal::starter());
    }
    bool changes=false,reachable=true,paired=true;ri::Point foot{1,2,3};
    lifetime::Owner socket;const resident::Link link{2,socket.mark()};
    const auto guard=[](const ri::Scope& scope){return scope.world==1&&scope.session==9;};
    auto pose=[&](const resident::Link& l)->std::optional<ri::Point>{return l.id==2&&l.socket.same(socket.mark())?std::optional<ri::Point>{foot}:std::nullopt;};
    auto reach=[&](const ri::Point&,const ri::Point&){return reachable;};
    auto visible=[&](const ri::Point& p){return reachable&&ri::nearby(foot,p,2.f);};
    ri::Book<Kit> book({profile,campaign,9,1},guard,[&](const ri::Scope&){return changes;},pose,reach,ri::Origin::returning_checkpoint);
    CHECK(book.restore_checkpoint(store,checkpoint,{*key},[&](const ri::Scope& s,personal::CheckpointKey c){return guard(s)&&ri::same_checkpoint(c,checkpoint);}));
    changes=true;auto pairing=[&](const ri::Scope&,const resident::Link& l,const personal::Binding& b){return paired&&l.socket.same(socket.mark())&&ri::same(b,*key);};
    paired=false;CHECK(!book.enroll_restored(link,*key,pairing));paired=true;auto m=book.enroll_restored(link,*key,pairing);CHECK(m&&Kit::live==1);
    auto inspect=pi::action(book,*m,Kind::inspect,visible);CHECK(inspect.result==Result::inspected&&inspect.inventory_known&&inspect.medkits==1&&observer_action::valid(Kind::inspect,inspect));
    CHECK(pi::action(book,*m,Kind::use_nearby,visible).result==Result::denied);
    auto drop=pi::action(book,*m,Kind::drop_medkit,visible);CHECK(drop.result==Result::dropped&&drop.inventory_known&&!drop.medkits&&!book.snapshot()&&observer_action::valid(Kind::drop_medkit,drop));
    CHECK(pi::action(book,*m,Kind::drop_medkit,visible).result==Result::no_target);
    foot={3.001f,2,3};CHECK(pi::action(book,*m,Kind::pickup_medkit,visible).result==Result::no_target);
    foot={3,2,3};reachable=false;CHECK(pi::action(book,*m,Kind::pickup_medkit,visible).result==Result::no_target);
    reachable=true;auto pickup=pi::action(book,*m,Kind::pickup_medkit,visible);CHECK(pickup.result==Result::picked_up&&pickup.inventory_known&&pickup.medkits==1&&observer_action::valid(Kind::pickup_medkit,pickup));
    const auto full=pi::action(book,*m,Kind::pickup_medkit,visible);CHECK(full.result==Result::denied&&full.inventory_known&&full.medkits==1);
    socket.retire();auto stale=pi::action(book,*m,Kind::inspect,visible);CHECK(stale.result==Result::denied&&!stale.inventory_known);
    changes=false;auto snap=book.snapshot();CHECK(snap);auto rows=book.checkpoint_members<personal::CheckpointMember>(*snap);
    CHECK(rows&&rows->size()==1&&rows->front().state==group->front().state&&Kit::live==1);
    std::cout<<"pending private medkit: explicit first, returning, no fallback, bounded typed actions, exact sealed state passed\n";
}
