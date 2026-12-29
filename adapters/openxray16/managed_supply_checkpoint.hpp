#pragma once
#include "oxrmp/native_repair.hpp"
#include "pending_inventory_activation.hpp"
#include "personal_checkpoint_native.hpp"
#include "managed_world_drop.hpp"
#include "managed_pm_recipe.hpp"
#include "managed_pm_hand.hpp"
#include "managed_jacket_wear_receipt.hpp"
#include "managed_echo_active.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/checkpoint_size.hpp"
#include <filesystem>
#include <string>
#include <type_traits>

namespace oxrmp::managed_supply {
// The stock parent vector alone cannot prove custody: another CSE might
// point to the actor without appearing in that vector. Called only on snapshots
// or teardown, never on a movement frame. Iterate actual registered rows, not
// the entire 16-bit ID space.
template<class Map,class IDs>
bool complete_server_children(const Map& entities,std::uint16_t parent,const IDs& owned) noexcept {
    if(!parent||parent==UINT16_MAX||owned.size()>personal::capacity)return false;
    std::array<std::uint16_t,personal::capacity> ids{};
    auto end=std::copy(owned.begin(),owned.end(),ids.begin());
    std::sort(ids.begin(),end);
    if(std::adjacent_find(ids.begin(),end)!=end)return false;
    std::size_t n=0;
    for(const auto& row:entities){
        const auto* entity=row.second;if(!entity)return false;
        if(entity->ID_Parent!=parent)continue;
        if(!row.first||row.first==UINT16_MAX||row.first==parent||entity->ID!=row.first||
           !std::binary_search(ids.begin(),end,row.first))return false;
        ++n;
    }
    return n==owned.size();
}
struct Source {
    Profile profile; personal::Guid campaign; personal::CheckpointKey checkpoint;
    personal::CheckpointMember member;
    pending_inventory::Members group{}; // immutable full base if a multi-member group
};
inline bool same(const Source& a,const Source& b){
    return a.profile.game==b.profile.game&&a.profile.manifest==b.profile.manifest&&a.profile.adapter==b.profile.adapter&&
        a.profile.protocol==b.profile.protocol&&a.campaign==b.campaign&&resident_inventory::same_checkpoint(a.checkpoint,b.checkpoint)&&
        resident_inventory::same(a.member.key,b.member.key)&&a.member.expected_revision==b.member.expected_revision&&a.member.state==b.member.state&&
        (a.group.empty()?b.group.empty():pending_inventory::same_members(a.group,b.group));
}
inline bool valid(const Source& a){
    if(!a.group.empty()){
        pending_inventory::Roster roster;
        for(const auto& row:a.group){
            if(row.key.campaign()!=a.campaign||row.key.manifest()!=a.profile.manifest)return false;
            roster.push_back(row.key);
        }
        const auto* selected=pending_inventory::select_member(a.group,a.member.key);
        if(!selected||selected->expected_revision!=a.member.expected_revision||!(selected->state==a.member.state)||
           !pending_inventory::exact_group({personal::Status::restored,a.group},roster,true))return false;
    }
    return party_profile::is_campaign(a.profile)&&a.campaign!=personal::Guid{}&&a.member.key.campaign()==a.campaign&&
        a.member.key.manifest()==a.profile.manifest&&a.member.expected_revision&&a.checkpoint.level==campaign_level_id(a.profile.adapter)&&
        a.checkpoint.receipt&&checkpoint_size::valid_image(a.checkpoint.byte_count)&&pending_inventory::managed_checkpoint_state(a.member.state);
}
// Within one admitted managed custody window, the currently reviewed
// PM operations are R/T/Y (and only a future separately admitted spend).
// They can move cartridges from the same existing box into the same PM, or
// spend/decrease actual wear; none can mint/replace that PM, create a box,
// increase cartridge reserve or improve condition. Compare with the last
// acquired audited state, not the older exported starter. A real common
// checkpoint load replaces Handoff entirely, so an intentional rollback is
// NOT subject to this same-live continuity restriction. Future acquisition,
// transfer, unloading and repair need explicit typed native custody receipts
// before extending this closed policy, not a bypass based on a claimed count.
inline bool closed_pm_continuity(const personal::State& prior,const personal::State& audited,
        const std::optional<personal::Item>* jacket_expected=nullptr,const std::optional<personal::Item>* echo_expected=nullptr) noexcept{
    const auto kind=[](const personal::State& state,personal::Kind k){
        return std::find_if(state.items.begin(),state.items.end(),[&](const auto& row){return row.kind==k;});
    };
    // Preserve the last confirmed native jacket custody. Only a separate
    // completed stock-world receipt updates it; neither a claimed absence
    // nor a changed personal ID in an arbitrary capture suffices.
    const auto old_jacket=kind(prior,personal::Kind::jacket),jacket=kind(audited,personal::Kind::jacket);
    if(jacket_expected){
        if(bool(*jacket_expected)!=(jacket!=audited.items.end())||(*jacket_expected&&!(*jacket==**jacket_expected)))return false;
    }else if(old_jacket!=prior.items.end()&&(jacket==audited.items.end()||!(*old_jacket==*jacket)))return false;
    const auto old_echo=kind(prior,personal::Kind::echo),echo=kind(audited,personal::Kind::echo);
    if(echo_expected){
        if(bool(*echo_expected)!=(echo!=audited.items.end())||(*echo_expected&&!(*echo==**echo_expected)))return false;
    }else if(old_echo!=prior.items.end()&&(echo==audited.items.end()||!(*old_echo==*echo)))return false;
    const auto weapon=[](const personal::State& state){return std::find_if(state.items.begin(),state.items.end(),[](const auto& row){return personal::weapon_kind(row.kind);});};
    const auto old_pm=weapon(prior),first=weapon(audited);
    const auto number=[](const personal::State& state){return std::count_if(state.items.begin(),state.items.end(),[](const auto& row){return personal::weapon_kind(row.kind);});};
    const auto old_count=number(prior),new_count=number(audited);
    // Historical first legacy PM confirmation still permitted, but cannot
    // silently introduce any V12 carrier or generic weapon identity.
    if(old_pm==prior.items.end()&&first!=audited.items.end()&&
       (first->kind!=personal::Kind::pm||new_count!=1))return false;
    if(old_count&&number(prior)!=number(audited))return false;
    std::array<unsigned,native_weapon::private_cartridges.size()> before_rounds{},after_rounds{},loaded_from_reserve{};
    for(auto at=prior.items.begin();at!=prior.items.end();++at)if(personal::weapon_kind(at->kind)){
        const auto pm=std::find_if(audited.items.begin(),audited.items.end(),[&](const auto& row){return row.id==at->id;});
        if(pm==audited.items.end()||pm->id!=at->id||pm->kind!=at->kind||!(pm->native_weapon==at->native_weapon))return false;
        const auto old_value=personal::condition_float(*at),value=personal::condition_float(*pm);
        const auto channel=native_weapon::private_cartridge_index(pm_recipe::loaded_ammo(*at));
        if(!old_value||!value||*value>*old_value||!channel)return false;
        before_rounds[*channel]+=at->rounds;after_rounds[*channel]+=pm->rounds;
        if(pm->rounds>at->rounds)loaded_from_reserve[*channel]+=pm->rounds-at->rounds;
    }
    for(unsigned channel=0;channel<native_weapon::private_cartridges.size();++channel){
        const auto same_ammo=[&](const personal::Item& row){return personal::ammo_kind(row.kind)&&personal::ammo_type(row)==native_weapon::private_cartridges[channel];};
        const auto old_box=std::find_if(prior.items.begin(),prior.items.end(),same_ammo),box=std::find_if(audited.items.begin(),audited.items.end(),same_ammo);
        // The narrow historical first PM confirmation above may retain its
        // legacy starter box only. New V12 objects require pickup proof.
        if(box!=audited.items.end()&&(old_box==prior.items.end()||box->id!=old_box->id||box->kind!=old_box->kind||box->native_ammo!=old_box->native_ammo||box->count>old_box->count)){
            if(old_count||!new_count||channel!=0||box->kind!=personal::Kind::ammo9x18||old_box!=prior.items.end())return false;
            continue;
        }
        const unsigned old_reserve=old_box==prior.items.end()?0u:old_box->count,new_reserve=box==audited.items.end()?0u:box->count;
        if(new_reserve>old_reserve||loaded_from_reserve[channel]>old_reserve-new_reserve||after_rounds[channel]+new_reserve>before_rounds[channel]+old_reserve)return false;
    }
    return true;
}
// In-process handoff from immutable prior host group to actual native actor,
// and back BEFORE destruction. Only a separate, verified native writer seals.
class Handoff {
    friend class native_guest::Registry;
    std::optional<Source> base_;
    std::optional<personal::State> captured_;
    lifetime::Mark open_;
    std::optional<personal::Item> jacket_expected_,echo_expected_,medusa_expected_;
    std::uint16_t detector_expected_{},belt_expected_{}; // exact native separate slots
    std::optional<personal::NativeWornOutfit> worn_expected_;
    // This local native info owner currently has a restore-only provider.
    // Neither gameplay, a role/socket replacement nor an arbitrary audited
    // capture may alter a known flag/timestamp or promote an old unknown.
    // A future real producer must settle a separate exact native receipt.
    std::optional<managed_survival::Snapshot> survival_expected_;
    bool borrowed_=false;
    // A transfer can reuse a free logical ID from an older durable
    // profile. If its previously exact gear identity conflicts, refuse
    // before native ownership changes rather than failing on final capture.
    bool gift_condition_continuity(const personal::State& after)const noexcept{
        return base_&&personal::retains_condition_knowledge(base_->member.state,after)&&
            (!captured_||personal::retains_condition_knowledge(*captured_,after));
    }
    // Registry calls this only after the actual protected child transfer and
    // both complete native bag/mark readbacks. Verify both old Handoffs and
    // exact one-unit projection before changing EITHER expectation. A private
    // gear gift is not a fabricated stock-world pickup or a generic capture.
    static bool note_private_gear_gift_pair(Handoff& source,Handoff& target,lifetime::Mark from,lifetime::Mark to,
            personal::Kind kind,std::uint16_t logical,const personal::State& before_source,const personal::State& before_target,
            const personal::State& after_source,const personal::State& after_target){
        if(&source==&target||from.same(to)||!source.base_||!target.base_||
           (kind!=personal::Kind::echo&&kind!=personal::Kind::medusa&&kind!=personal::Kind::jacket)||
           resident_inventory::same(source.base_->member.key,target.base_->member.key)||
           !resident_inventory::same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)||
           !pending_inventory::same_members(source.base_->group,target.base_->group)||
           !pending_inventory::managed_checkpoint_state(before_source)||!pending_inventory::managed_checkpoint_state(before_target)||
           !source.snapshot_live(*source.base_,from,before_source)||!target.snapshot_live(*target.base_,to,before_target))return false;
        auto& old=kind==personal::Kind::jacket?source.jacket_expected_:(kind==personal::Kind::echo?source.echo_expected_:source.medusa_expected_);
        auto& next=kind==personal::Kind::jacket?target.jacket_expected_:(kind==personal::Kind::echo?target.echo_expected_:target.medusa_expected_);
        if(!old||next||old->id!=logical||old->kind!=kind||
           (kind==personal::Kind::jacket?!jacket_recipe::owned_item(*old):(kind==personal::Kind::echo?!echo_recipe::item(*old):!medusa_recipe::item(*old))))return false;
        const auto at=std::find_if(before_source.items.begin(),before_source.items.end(),[&](const auto& row){return row.id==logical;});
        if(at==before_source.items.end()||!(*at==*old))return false;
        const auto expected_source=world_pickup::debit_private_gift(before_source,logical);
        const auto expected_target=world_pickup::project_gift(before_target,*old);
        if(!expected_source||!expected_target||
           !(after_source==*expected_source)||!(after_target==*expected_target)||
           !source.gift_condition_continuity(after_source)||!target.gift_condition_continuity(after_target))return false;
        const auto received=std::find_if(after_target.items.begin(),after_target.items.end(),[kind](const auto& row){return row.kind==kind;});
        if(received==after_target.items.end()||(kind==personal::Kind::jacket?!jacket_recipe::owned_item(*received):(kind==personal::Kind::echo?!echo_recipe::item(*received):!medusa_recipe::item(*received))))return false;
        // Both expectation edits are non-allocating and non-throwing. Any
        // later missing proof blocks the entire shared journal/recovery.
        static_assert(std::is_nothrow_copy_assignable_v<std::optional<personal::Item>>);
        const std::optional<personal::Item> value=*received;
        next=value;old.reset();return true;
    }
    // Distinct whole native stock-child transfer. Closed magazine/count
    // continuity must not mistake a genuine prior owner's loss and the
    // exact recipient's credit for an unreceipted replacement. Advance
    // BOTH snapshots only after proving the actual pair and exact projection.
    static bool note_private_stock_gift_pair(Handoff& source,Handoff& target,lifetime::Mark from,lifetime::Mark to,
            personal::Kind kind,std::uint16_t logical,const personal::State& before_source,const personal::State& before_target,
            const personal::State& after_source,const personal::State& after_target){
        if(&source==&target||from.same(to)||!source.base_||!target.base_||!remote_native_gift::private_stock_item(kind)||
           resident_inventory::same(source.base_->member.key,target.base_->member.key)||
           !resident_inventory::same_checkpoint(source.base_->checkpoint,target.base_->checkpoint)||
           !pending_inventory::same_members(source.base_->group,target.base_->group)||
           !pending_inventory::managed_checkpoint_state(before_source)||!pending_inventory::managed_checkpoint_state(before_target)||
           !source.snapshot_live(*source.base_,from,before_source)||!target.snapshot_live(*target.base_,to,before_target))return false;
        const auto selected=std::find_if(before_source.items.begin(),before_source.items.end(),[&](const auto& row){return row.id==logical;});
        if(selected==before_source.items.end()||selected->kind!=kind||!remote_native_gift::private_stock_row(*selected))return false;
        const auto expected_source=world_pickup::debit_private_stock_gift(before_source,logical);
        const auto expected_target=world_pickup::project_private_stock_gift(before_target,*selected);
        if(!expected_source||!expected_target||!(after_source==*expected_source)||!(after_target==*expected_target)||
           !source.gift_condition_continuity(after_source)||!target.gift_condition_continuity(after_target))return false;
        // Allocate both complete new values BEFORE mutating either Handoff.
        // Move assignment to each is nonthrowing; no partial expectation
        // change can escape and no future ordinary capture can mint items.
        static_assert(std::is_nothrow_move_assignable_v<std::optional<personal::State>>);
        std::optional<personal::State> next_source{after_source},next_target{after_target};
        source.captured_=std::move(next_source);target.captured_=std::move(next_target);return true;
    }
    // Actual public stock whole-box debit completed and the registry has
    // independently re-read every native bag and the new actor0 Take.
    // Close the former ammo continuity baseline; normal movement/capture
    // must not later permit the removed whole box to reappear.
    bool note_host_ammo_credit(lifetime::Mark owner,const personal::Item& row,
            const remote_native_bag::Image& before,const personal::State& audited){
        if(!owns(owner)||!base_||!remote_native_gift::public_ammo_row(row)||
           !remote_native_bag::valid(before)||before.hand==row.id||before.outfit==row.id||before.detector==row.id||before.belt==row.id||
           audited.money!=std::optional<std::uint32_t>{before.money}||audited.hand!=before.hand||
           audited.outfit!=before.outfit||audited.detector!=before.detector||audited.belt!=before.belt)return false;
        auto expected=before.rows;const auto at=std::find_if(expected.begin(),expected.end(),[&](const auto& old){return old.id==row.id;});
        if(at==expected.end()||!(*at==row))return false;
        expected.erase(at);
        if(!remote_native_bag::matches_captured_rows(expected,audited.items)||
           !gift_condition_continuity(audited)||!snapshot_live(*base_,owner,audited))return false;
        captured_=audited;return true;
    }
    // Stock actor0 public credit is already verified and the exact former
    // guest native child retired. The sender's passive expectation must
    // advance BEFORE the ordinary all-party Handoff capture, which correctly
    // rejects an unreceipted missing suit/detector.
    bool note_host_gear_credit(lifetime::Mark owner,const personal::Item& row,
            const remote_native_bag::Image& before,const personal::State& audited){
        if(!owns(owner)||!base_||!remote_native_gift::public_equipment_row(row)||
           !remote_native_bag::valid(before)||before.hand==row.id||before.outfit==row.id||before.detector==row.id||before.belt==row.id||
           audited.money!=std::optional<std::uint32_t>{before.money}||audited.hand!=before.hand||
           audited.outfit!=before.outfit||audited.detector!=before.detector||audited.belt!=before.belt)return false;
        auto expected=before.rows;const auto at=std::find_if(expected.begin(),expected.end(),[&](const auto& value){return value.id==row.id;});
        // Exact OH can publish a legacy pristine materialized wear word
        // without changing the prior private saved row.
        if(at==expected.end()||!remote_native_bag::matches_captured_rows({*at},{row}))return false;
        expected.erase(at);
        if(!remote_native_bag::matches_captured_rows(expected,audited.items)||!gift_condition_continuity(audited))return false;
        static_assert(std::is_nothrow_move_assignable_v<std::optional<personal::State>>);
        std::optional<personal::State> next{audited};
        // Whole native carrier absence is legitimate only at this exact
        // physical debit receipt. Ordinary captures otherwise retain every
        // previous carrier, even if its ammo and wear decrease.
        if(remote_native_gift::public_carrier_row(row)){
            auto previous=std::move(captured_);captured_=std::move(next);
            try{if(!snapshot_live(*base_,owner,audited)){captured_=std::move(previous);return false;}}
            catch(...){captured_=std::move(previous);throw;}
            return true;
        }
        auto& old=row.kind==personal::Kind::jacket?jacket_expected_:echo_expected_;
        if(!old||!(*old==row))return false;
        const auto previous=old;old.reset();
        try{if(!snapshot_live(*base_,owner,audited)){old=previous;return false;}}
        catch(...){old=previous;throw;}
        captured_=std::move(next);return true;
    }
    std::optional<pending_inventory::Members> carried(const Source& durable,const personal::State& audited)const{
        auto rows=durable.group.empty()?pending_inventory::Members{durable.member}:durable.group;
        for(auto& row:rows)if(resident_inventory::same(row.key,durable.member.key)){
            if(row.expected_revision!=durable.member.expected_revision||!(row.state==durable.member.state))return {};
            row.state=audited;return rows; // other party rows are byte-for-byte unchanged
        }
        return {};
    }
public:
    bool engaged()const noexcept{return bool(base_);}
    bool live()const noexcept{return borrowed_;}
    const Source* base_source()const noexcept{return base_?&*base_:nullptr;}
    // Only an actually audited retired body has a retained value. Expose
    // its immutable source identity, never an old CActor or Endpoint.
    const Source* retired_source()const noexcept{return base_&&captured_&&!borrowed_?&*base_:nullptr;}
    std::optional<personal::State> acquire(const Source& durable,lifetime::Mark owner){
        if(!valid(durable)||!owner.alive()||borrowed_||(base_&&!same(*base_,durable)))return {};
        personal::State next=captured_?*captured_:durable.member.state;
        const auto jacket=std::find_if(next.items.begin(),next.items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        jacket_expected_=jacket==next.items.end()?std::nullopt:std::optional<personal::Item>(*jacket);
        const auto echo=std::find_if(next.items.begin(),next.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;});
        echo_expected_=echo==next.items.end()?std::nullopt:std::optional<personal::Item>(*echo);
        detector_expected_=next.detector;belt_expected_=next.belt;
        const auto medusa=std::find_if(next.items.begin(),next.items.end(),[](const auto& row){return row.kind==personal::Kind::medusa;});
        medusa_expected_=medusa==next.items.end()?std::nullopt:std::optional<personal::Item>(*medusa);
        survival_expected_=next.survival;worn_expected_=next.native_worn;
        base_=durable;open_=owner;borrowed_=true;return next;
    }
    bool owns(lifetime::Mark owner)const noexcept {return borrowed_&&open_.same(owner);}
    bool survival_matches(lifetime::Mark owner,const std::optional<managed_survival::Snapshot>& readback)const noexcept{
        return owns(owner)&&readback==survival_expected_;
    }
    // The immutable first group and actual pre-body ruck have just armed
    // the initial native recovery. Record EXPECTED empty info only, not a
    // capture or a granted flag. The subsequent original native wrapper
    // bind/readback still has to observe that exact empty private vector.
    bool expect_first_survival(lifetime::Mark owner,const Source& durable,const personal::State& prebody,pending_inventory::FirstEnrollment& receipt,bool original_pstor=false){
        if(!owns(owner)||!base_||captured_||survival_expected_||!same(*base_,durable)||prebody.survival||
           !(prebody==durable.member.state)||!receipt.take_survival_confirmation(durable.checkpoint,durable.member))return false;
        survival_expected_.emplace();
        if(original_pstor)survival_expected_->counter=0; // exact installed lookup must independently reproduce it
        return true;
    }
    // Called only after the actual exclusive native world journal committed
    // its source/CSE/Level receipt and same owner full-bag postcondition.
    // Track the exact resulting logical item (or confirmed absence) for the
    // next checkpoint/retirement, including repeated drop/pick cycles.
    bool note_jacket_world(lifetime::Mark owner,const std::optional<personal::Item>& prior,const personal::State& audited,const world_drop::Outcome& receipt){
        if(!owns(owner)||!(prior==jacket_expected_)||receipt.status!=world_drop::Status::applied||receipt.moved_kind!=personal::Kind::jacket||receipt.moved_box||
           !receipt.jacket_known||!receipt.inventory_known||!pending_inventory::managed_state(audited))return false;
        const auto jacket=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        const bool carried=jacket!=audited.items.end();
        if(carried!=receipt.jacket_carried||receipt.moved_before!=unsigned(bool(jacket_expected_))||
           receipt.moved_drop!=bool(jacket_expected_)||carried==bool(jacket_expected_)||
           (carried&&!jacket_recipe::item(*jacket)))return false;
        jacket_expected_=carried?std::optional<personal::Item>(*jacket):std::nullopt;return true;
    }
    bool sunrise_pickup_source(lifetime::Mark owner,const personal::State& audited)const{
        return owns(owner)&&!jacket_expected_&&!worn_expected_&&!audited.outfit&&!audited.native_worn&&
            pending_inventory::managed_state(audited)&&!world_drop::count_kind(audited,personal::Kind::jacket);
    }
    bool note_sunrise_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!sunrise_pickup_source(owner,before)||key.kind!=personal::Kind::jacket||
           key.outfit!=personal::OutfitSection::sunrise||!key.serial||!key.bag.alive()||key.box||key.host_ruck)return false;
        const auto expected=world_pickup::project(before,key);
        if(!expected||!(*expected==audited)||!base_||!snapshot_live(*base_,owner,before))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==audited.items.end()||row->native_outfit!=key.outfit||!jacket_recipe::owned_item(*row))return false;
        jacket_expected_=*row;captured_=audited;return true;
    }
    bool note_novice_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!sunrise_pickup_source(owner,before)||key.kind!=personal::Kind::jacket||key.outfit||key.box||key.host_ruck||key.anomaly||
           !key.serial||!key.bag.alive()||!base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==audited.items.end()||!jacket_recipe::item(*row))return false;
        jacket_expected_=*row;captured_=audited;return true;
    }
    bool note_sunrise_corpse_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!sunrise_pickup_source(owner,before)||key.kind!=personal::Kind::jacket||
           key.outfit!=personal::OutfitSection::sunrise||!key.serial||!key.bag.alive()||key.box||
           !key.host_ruck||!key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==audited.items.end()||row->native_outfit!=key.outfit||!jacket_recipe::owned_item(*row))return false;
        jacket_expected_=*row;captured_=audited;return true;
    }
    // Distinct exact ordinary box source, fully settled before a single
    // real protected private child may advance this owner's bag.
    bool note_sunrise_box_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!sunrise_pickup_source(owner,before)||key.kind!=personal::Kind::jacket||
           key.outfit!=personal::OutfitSection::sunrise||!key.serial||!key.bag.alive()||!key.box||key.host_ruck||key.anomaly||!world_pickup::valid(*key.box)||world_pickup::retained(*key.box,key.id)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==audited.items.end()||row->native_outfit!=key.outfit||!jacket_recipe::owned_item(*row))return false;
        jacket_expected_=*row;captured_=audited;return true;
    }
    // Existing actor0 spare original outfit, already removed via the real
    // stock owner roster and confirmed passive guest child. No worn
    // descriptor is transferred; a later equip has its own native audit.
    bool note_host_ruck_jacket_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!sunrise_pickup_source(owner,before)||key.kind!=personal::Kind::jacket||
           !world_pickup::valid_host_transfer_outfit(key.kind,key.outfit)||!key.serial||!key.bag.alive()||key.box||
           !key.host_ruck||key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==audited.items.end()||row->native_outfit!=key.outfit||!jacket_recipe::owned_item(*row))return false;
        jacket_expected_=*row;captured_=audited;return true;
    }
    // A genuine temporary native slot/skin trial supplies both actual
    // before/after state values. Verify this exact owner's immutable base
    // and jacket custody; no group publication, slot grant or persisted
    // state is performed by this read-only audit.
    bool audit_worn_checkpoint(lifetime::Mark owner,const personal::State& passive,const personal::State& worn)const{
        if(!owns(owner)||!base_||!jacket_expected_||!pending_inventory::managed_state(passive)||
           !pending_inventory::managed_worn_checkpoint_state(worn)||passive.survival!=survival_expected_||!medusa_matches(passive)||
           !closed_pm_continuity(captured_?*captured_:base_->member.state,passive,&jacket_expected_,&echo_expected_)||
           !personal::retains_wound_knowledge(base_->member.state,passive)||!personal::retains_condition_knowledge(base_->member.state,passive)||
           !personal::retains_metabolism_knowledge(base_->member.state,passive)||
           (captured_&&(!personal::retains_wound_knowledge(*captured_,passive)||!personal::retains_condition_knowledge(*captured_,passive)||!personal::retains_metabolism_knowledge(*captured_,passive))))return false;
        auto expected=passive;
        const auto row=std::find_if(expected.items.begin(),expected.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==expected.items.end()||!(*row==*jacket_expected_)||row->id!=worn.outfit||worn.native_worn->logical!=row->id)return false;
        // Same actual native condition, not a repair or new arbitrary word.
        // An older pristine/quantized row is allowed only if readback of its
        // actual installed float exactly matches this measured descriptor.
        const auto prior=personal::condition_float(*row);
        if(!prior||personal::condition_word(*prior)!=worn.native_worn->condition_bits||!personal::exact_jacket_condition(*row,*prior))return false;
        expected.outfit=row->id;expected.native_worn=worn.native_worn;
        if(!(expected==worn))return false; // every other item/slot/condition/currency unchanged
        const auto& member=base_->member;
        const auto bytes=personal::encode(member.key,{member.expected_revision,worn});
        if(bytes.size()<8||(bytes[4]!=9&&((bytes[4]!=10&&bytes[4]!=11&&bytes[4]!=12&&bytes[4]!=13)||!(bytes[7]&16))))return false;
        const auto decoded=personal::decode(member.key,bytes);
        return decoded&&decoded->revision==member.expected_revision&&decoded->state==worn&&
            pending_inventory::managed_worn_checkpoint_state(decoded->state)&&personal::encode(member.key,*decoded)==bytes;
    }
    // A real local slot transaction is the sole source of a changed V9
    // worn descriptor. Preserve every other logical row and exact native
    // condition, including the first precise measurement of a pristine coat.
    bool jacket_activation_source(lifetime::Mark owner,const personal::State& before,bool equip)const{
        if(!owns(owner)||!jacket_expected_||before.belt||!(worn_expected_==before.native_worn))return false;
        if(!equip)return !before.hand&&pending_inventory::managed_worn_checkpoint_state(before)&&jacket_damage_source(owner,before);
        if(worn_expected_||!base_||!pending_inventory::managed_state(before)||before.hand||before.detector||
           !before.wounds||!before.metabolism||!before.psy_health_bits||before.survival!=survival_expected_||!medusa_matches(before)||
           !closed_pm_continuity(captured_?*captured_:base_->member.state,before,&jacket_expected_,&echo_expected_)||
           !personal::retains_wound_knowledge(base_->member.state,before)||!personal::retains_condition_knowledge(base_->member.state,before)||
           !personal::retains_metabolism_knowledge(base_->member.state,before))return false;
        return true;
    }
    bool worn_pm_source(lifetime::Mark owner,const personal::State& before)const{
        return owns(owner)&&base_&&pending_inventory::managed_worn_checkpoint_state(before)&&
            jacket_damage_source(owner,before)&&medusa_matches(before)&&
            closed_pm_continuity(captured_?*captured_:base_->member.state,before,&jacket_expected_,&echo_expected_)&&
            personal::retains_condition_knowledge(base_->member.state,before)&&personal::retains_metabolism_knowledge(base_->member.state,before);
    }
    bool worn_medicine_source(lifetime::Mark owner,const personal::State& before)const{
        return owns(owner)&&base_&&pending_inventory::managed_worn_checkpoint_state(before)&&!before.belt&&!before.detector&&
            snapshot_live(*base_,owner,before).has_value()&&jacket_damage_source(owner,before);
    }
    bool note_jacket_activation(lifetime::Mark owner,const personal::State& before,const personal::State& after,bool equip){
        if(!owns(owner)||!(before.native_worn==worn_expected_)||!jacket_expected_)return false;
        if(equip){
            if(worn_expected_||!audit_worn_checkpoint(owner,before,after))return false;
        }else{
            if(!worn_expected_||before.hand||!pending_inventory::managed_worn_checkpoint_state(before)||
               !pending_inventory::managed_state(after)||!jacket_damage_source(owner,before))return false;
            auto projected=before;projected.outfit=0;projected.native_worn.reset();
            if(!(projected==after))return false;
        }
        const auto row=std::find_if(after.items.begin(),after.items.end(),[](const auto& item){return item.kind==personal::Kind::jacket;});
        if(row==after.items.end()||!row->condition_bits||row->id!=jacket_expected_->id)return false;
        jacket_expected_=*row;worn_expected_=after.native_worn;return true;
    }
    // Actual private worn damage proof only, not ordinary action admission.
    // The durable V9 lane independently validates its immutable identity.
    // The projected copies check all the existing ordinary item bounds;
    // personal::valid checks that the actual active ID is the same jacket.
    static bool private_worn_readback(const personal::State& audited){
        if(!audited.outfit||!audited.wounds||!audited.metabolism||!audited.psy_health_bits||!personal::valid(audited))return false;
        auto projected=audited;projected.outfit=0;projected.native_worn.reset();projected.belt=0;
        return pending_inventory::managed_state(projected);
    }
    bool jacket_damage_source(lifetime::Mark owner,const personal::State& audited)const{
        if(audited.belt!=belt_expected_||!(audited.native_worn==worn_expected_))return false;
        if(!owns(owner)||!jacket_expected_||!private_worn_readback(audited)||audited.outfit!=jacket_expected_->id||
           audited.survival!=survival_expected_)return false;
        const auto jacket=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        return jacket!=audited.items.end()&&*jacket==*jacket_expected_;
    }
    bool note_jacket_wear(lifetime::Mark owner,const personal::State& before,const personal::State& audited,armor_wear::Receipt& receipt){
        if(!jacket_damage_source(owner,before)||!receipt.valid()||!receipt.owner_.same(owner)||!(receipt.before_==*jacket_expected_)||
           !private_worn_readback(audited)||before.outfit!=receipt.before_.id||audited.outfit!=receipt.after_.id)return false;
        auto expected=before;
        const auto jacket=std::find_if(expected.items.begin(),expected.items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        if(jacket==expected.items.end()||!(*jacket==receipt.before_))return false;
        *jacket=receipt.after_;
        if(expected.native_worn){
            if(!receipt.after_.condition_bits)return false;
            expected.native_worn->condition_bits=*receipt.after_.condition_bits;
        }
        // Actual stock FireWound/Wound, Strike and ordinary HP/power zone
        // hits may change health and power; the first two may add one exact
        // native wound. Only the separately proved original scripted
        // Telepatic receipt or original psychic field dose may reduce the actual durable psychic health.
        // No other native item, wound, dose, clock, satiety or survival row
        // may change within this one local transaction.
        if(receipt.kind_==armor_wear::Kind::radiation_field||receipt.kind_==armor_wear::Kind::radiation_material){
            // A radiation hit may raise the personal dose, not decrease it
            // and not change HP, power, psyche or the artifact's paid clock.
            if(audited.metabolism->radiation_bits<expected.metabolism->radiation_bits)return false;
            expected.metabolism->radiation_bits=audited.metabolism->radiation_bits;
        }else{
            expected.health=audited.health;
            expected.metabolism->power_bits=audited.metabolism->power_bits;
        }
        if(armor_wear::can_add_wound(receipt.kind_))expected.wounds=audited.wounds;
        if(receipt.kind_==armor_wear::Kind::scripted_telepatic||receipt.kind_==armor_wear::Kind::psychic_field){
            if(!expected.psy_health_bits||!audited.psy_health_bits||
               managed_wound::value(*audited.psy_health_bits)>managed_wound::value(*expected.psy_health_bits))return false;
            expected.psy_health_bits=audited.psy_health_bits;
        }
        if(!(expected==audited))return false;
        jacket_expected_=receipt.after_;worn_expected_=audited.native_worn;receipt.consumed_=true;return true;
    }
    // Actual public source removal plus one exact detached native detector
    // credit. Drop requires a distinct public promotion receipt, never
    // an arbitrary transfer, duplicate or active slot.
    bool echo_activation_source(lifetime::Mark owner,const personal::State& before,bool equip)const{
        if(!owns(owner)||!base_||!echo_expected_||before.detector!=detector_expected_||worn_expected_||
           !pending_inventory::managed_state(before)||before.survival!=survival_expected_||!medusa_matches(before)||
           !closed_pm_continuity(captured_?*captured_:base_->member.state,before,&jacket_expected_,&echo_expected_)||
           !personal::retains_wound_knowledge(base_->member.state,before)||!personal::retains_condition_knowledge(base_->member.state,before)||
           !personal::retains_metabolism_knowledge(base_->member.state,before))return false;
        return echo_active::project(before,equip).has_value();
    }
    bool note_echo_activation(lifetime::Mark owner,const personal::State& before,const personal::State& after,bool equip){
        if(!echo_activation_source(owner,before,equip))return false;
        const auto projected=echo_active::project(before,equip);
        if(!projected||!(*projected==after))return false; // exact native slot only, all other private fields unchanged
        detector_expected_=after.detector;return true;
    }
    bool echo_pickup_source(lifetime::Mark owner,const personal::State& audited)const{
        return owns(owner)&&!echo_expected_&&!detector_expected_&&!audited.detector&&pending_inventory::managed_state(audited)&&!world_drop::count_kind(audited,personal::Kind::echo);
    }
    bool note_echo_pickup(lifetime::Mark owner,const personal::State& audited,const world_drop::Outcome& receipt){
        if(!owns(owner)||echo_expected_||detector_expected_||audited.detector||receipt.status!=world_drop::Status::applied||receipt.moved_kind!=personal::Kind::echo||
           receipt.moved_drop||receipt.moved_box||receipt.moved_before||!receipt.echo_known||!receipt.echo_carried||
           !receipt.inventory_known||!pending_inventory::managed_state(audited))return false;
        const auto echo=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;});
        if(echo==audited.items.end()||!echo_recipe::item(*echo))return false;
        echo_expected_=*echo;return true;
    }
    // Distinct actual dead ordinary stock parent loss, plus one actual
    // detached private Echo and unchanged complete owner inventory.
    bool note_echo_corpse_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!echo_pickup_source(owner,before)||key.kind!=personal::Kind::echo||!key.serial||!key.bag.alive()||
           key.box||!key.host_ruck||!key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
        if(row==audited.items.end()||!echo_recipe::item(*row))return false;
        echo_expected_=*row;captured_=audited;return true;
    }
    // Distinct exact ordinary box source, fully settled before a single
    // real protected private child may advance this owner's bag.
    bool note_echo_box_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!echo_pickup_source(owner,before)||key.kind!=personal::Kind::echo||!key.serial||!key.bag.alive()||
           !key.box||key.host_ruck||key.anomaly||key.outfit||!world_pickup::valid(*key.box)||world_pickup::retained(*key.box,key.id)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
        if(row==audited.items.end()||!echo_recipe::item(*row))return false;
        echo_expected_=*row;captured_=audited;return true;
    }
    // Stock actor0 inventory menu -> one exact passive detector. It must
    // use an independently proved actor0 source roster, never a corpse,
    // a generic drop or an invented private child.
    bool note_echo_host_ruck_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!echo_pickup_source(owner,before)||key.kind!=personal::Kind::echo||!key.serial||!key.bag.alive()||
           key.box||!key.host_ruck||key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::echo;});
        if(row==audited.items.end()||!echo_recipe::item(*row))return false;
        echo_expected_=*row;captured_=audited;return true;
    }
    bool echo_drop_source(lifetime::Mark owner,const personal::State& audited)const{
        if(!owns(owner)||!echo_expected_||detector_expected_||audited.detector||!pending_inventory::managed_state(audited)||world_drop::count_kind(audited,personal::Kind::echo)!=1)return false;
        const auto echo=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;});
        return echo!=audited.items.end()&&*echo==*echo_expected_;
    }
    // Only the actual exclusive native public promotion and whole-bag
    // readback may clear this exact carried detector identity. A subsequent
    // real ordinary pickup may install one newly audited logical row again.
    bool note_echo_drop(lifetime::Mark owner,const std::optional<personal::Item>& prior,const personal::State& audited,const world_drop::Outcome& receipt){
        if(!owns(owner)||!echo_expected_||!(prior==echo_expected_)||receipt.status!=world_drop::Status::applied||
           receipt.moved_kind!=personal::Kind::echo||!receipt.moved_drop||receipt.moved_box||receipt.moved_before!=1||
           !receipt.echo_known||receipt.echo_carried||!receipt.inventory_known||audited.detector||!pending_inventory::managed_state(audited)||
           world_drop::count_kind(audited,personal::Kind::echo))return false;
        echo_expected_.reset();return true;
    }
    bool medusa_belt_source(lifetime::Mark owner,const personal::State& before,bool equip)const{
        if(!owns(owner)||!base_||!medusa_expected_||!worn_expected_||!jacket_expected_||
           jacket_expected_->native_outfit!=personal::OutfitSection::sunrise||before.belt!=belt_expected_||
           !pending_inventory::managed_worn_checkpoint_state(before)||!medusa_matches(before)||
           !jacket_damage_source(owner,before)||before.detector||before.survival!=survival_expected_)return false;
        return equip?!before.belt:before.belt==medusa_expected_->id;
    }
    bool belt_consumable_source(lifetime::Mark owner,const personal::State& before)const{
        return before.medusa_clock&&medusa_belt_source(owner,before,false)&&
            snapshot_live(*base_,owner,before).has_value();
    }
    bool note_medusa_belt(lifetime::Mark owner,const personal::State& before,const personal::State& after,bool equip){
        if(!medusa_belt_source(owner,before,equip))return false;
        auto projected=before;projected.belt=equip?medusa_expected_->id:0;
        if(equip&&!projected.medusa_clock)projected.medusa_clock=managed_medusa_belt::Clock{};
        if(!(projected==after)||!pending_inventory::managed_worn_checkpoint_state(after))return false;
        belt_expected_=after.belt;captured_=after;return true;
    }
    bool medusa_matches(const personal::State& audited)const{
        const auto a=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::medusa;});
        return bool(medusa_expected_)==(a!=audited.items.end())&&(!medusa_expected_||*a==*medusa_expected_);
    }
    bool medusa_pickup_source(lifetime::Mark owner,const personal::State& audited)const{
        return owns(owner)&&!medusa_expected_&&pending_inventory::managed_state(audited)&&medusa_matches(audited);
    }
    // Receipt is emitted only after the actual source is removed and the
    // newly owned real native CElectricBall/CSE plus complete bag readback.
    // No passive capture or rebind may mint or erase the retained artifact.
    bool note_medusa_pickup(lifetime::Mark owner,const personal::State& audited,const world_drop::Outcome& receipt){
        if(!owns(owner)||medusa_expected_||receipt.status!=world_drop::Status::applied||receipt.moved_kind!=personal::Kind::medusa||
           receipt.moved_drop||receipt.moved_box||receipt.moved_before||!receipt.medusa_known||!receipt.medusa_carried||
           !receipt.inventory_known||!pending_inventory::managed_state(audited))return false;
        const auto a=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& row){return row.kind==personal::Kind::medusa;});
        if(a==audited.items.end()||!medusa_recipe::item(*a))return false;
        medusa_expected_=*a;return true;
    }
    bool note_medusa_corpse_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!medusa_pickup_source(owner,before)||key.kind!=personal::Kind::medusa||!key.serial||!key.bag.alive()||
           key.box||!key.host_ruck||!key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
        if(row==audited.items.end()||!medusa_recipe::item(*row))return false;
        medusa_expected_=*row;captured_=audited;return true;
    }
    // Distinct exact ordinary box source, fully settled before a single
    // real protected private child may advance this owner's bag.
    bool note_medusa_box_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!medusa_pickup_source(owner,before)||key.kind!=personal::Kind::medusa||!key.serial||!key.bag.alive()||
           !key.box||key.host_ruck||key.anomaly||key.outfit||key.cop_gear_alias||!world_pickup::valid(*key.box)||world_pickup::retained(*key.box,key.id)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
        if(row==audited.items.end()||!medusa_recipe::item(*row))return false;
        medusa_expected_=*row;captured_=audited;return true;
    }
    // Existing ordinary host actor0 artifact in ruck, no anomaly or live
    // belt-dose ownership. The original binder is fully gone before this
    // single passive recipient child advances continuity.
    bool note_medusa_host_ruck_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!medusa_pickup_source(owner,before)||key.kind!=personal::Kind::medusa||!key.serial||!key.bag.alive()||
           key.anomaly||key.cop_gear_alias||key.box||!key.host_ruck||key.host_ruck->parent||!world_pickup::valid_host_ruck(*key.host_ruck)||
           !base_||!snapshot_live(*base_,owner,before))return false;
        const auto expected=world_pickup::project(before,key);if(!expected||!(*expected==audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[](const auto& item){return item.kind==personal::Kind::medusa;});
        if(row==audited.items.end()||!medusa_recipe::item(*row))return false;
        medusa_expected_=*row;captured_=audited;return true;
    }
    // The remote provider supplies this only AFTER exact removal journal
    // credit and actual complete native child/bag readback, not a read-only
    // snapshot. Move the continuity baseline across this single acquisition;
    // subsequent captures must retain the exact descriptor and conserve ammo.
    bool note_weapon_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!owns(owner)||!base_||key.kind!=personal::Kind::weapon||!key.weapon||!key.serial||!key.bag.alive()||
           !snapshot_live(*base_,owner,before))return false;
        const auto next=world_pickup::project_ruck_pickup(before,key);if(!next||!(*next==audited)||!gift_condition_continuity(audited))return false;
        captured_=audited;return true;
    }
    bool note_ammo_pickup(lifetime::Mark owner,const world_pickup::Key& key,const personal::State& before,const personal::State& audited){
        if(!owns(owner)||!base_||key.kind!=personal::Kind::ammo||!key.ammo||!key.serial||!key.bag.alive()||
           !snapshot_live(*base_,owner,before))return false;
        const auto next=world_pickup::project_ruck_pickup(before,key);if(!next||!(*next==audited)||!gift_condition_continuity(audited))return false;
        captured_=audited;return true;
    }
    // Only the actual native repair transaction may increase a protected
    // item's wear; ordinary capture still rejects unreconciled repairs.
    bool note_repair(lifetime::Mark owner,const personal::State& before,const native_repair::Quote& quote,const personal::State& audited){
        if(!owns(owner)||!base_||!snapshot_live(*base_,owner,before))return false;
        const auto next=native_repair::project(before,quote);if(!next||!(*next==audited)||!gift_condition_continuity(audited))return false;
        const auto row=std::find_if(audited.items.begin(),audited.items.end(),[&](const auto& item){return item.id==quote.logical;});
        if(row==audited.items.end())return false;
        if(row->kind==personal::Kind::jacket&&(!jacket_expected_||jacket_expected_->id!=row->id))return false;
        static_assert(std::is_nothrow_move_assignable_v<std::optional<personal::State>>);
        std::optional<personal::State> captured{audited};
        if(row->kind==personal::Kind::jacket)jacket_expected_=*row;
        // Only this exact quoted and paid native repair may improve the
        // retained worn condition. Projection already proved unchanged rig,
        // armor profile, active slot, belt and condition clocks.
        worn_expected_=audited.native_worn;
        captured_=std::move(captured);return true;
    }
    bool note_weapon_mode(lifetime::Mark owner,const personal::State& before,const personal::State& audited){
        if(!owns(owner)||!base_||!snapshot_live(*base_,owner,before))return false;
        const auto next=hand::project_mode(before);if(!next||!(*next==audited))return false;
        // All other immutable descriptors, condition, ammo and custody
        // remain exact. Passive readback still rejects unreceipted changes.
        captured_=audited;return true;
    }
    bool retire(lifetime::Mark owner,const personal::State& audited){
        if(!borrowed_||!open_.same(owner)||!base_||!pending_inventory::managed_checkpoint_state(audited)||audited.detector!=detector_expected_||audited.belt!=belt_expected_||!(audited.native_worn==worn_expected_)||audited.survival!=survival_expected_||!medusa_matches(audited)||
           !personal::retains_wound_knowledge(base_->member.state,audited)||!personal::retains_condition_knowledge(base_->member.state,audited)||!personal::retains_metabolism_knowledge(base_->member.state,audited)||
           !closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)||
           (captured_&&(!personal::retains_wound_knowledge(*captured_,audited)||!personal::retains_condition_knowledge(*captured_,audited)||!personal::retains_metabolism_knowledge(*captured_,audited))))return false;
        captured_=audited;open_={};borrowed_=false;return true;
    }
    std::optional<personal_checkpoint_native::Capture> snapshot_live(const Source& durable,lifetime::Mark owner,
            const personal::State& audited) const{
        using namespace personal_checkpoint_native;
        if(!owns(owner)||!base_||!valid(durable)||!same(*base_,durable)||!pending_inventory::managed_checkpoint_state(audited)||audited.detector!=detector_expected_||audited.belt!=belt_expected_||!(audited.native_worn==worn_expected_)||audited.survival!=survival_expected_||!medusa_matches(audited)||
           !personal::retains_wound_knowledge(base_->member.state,audited)||!personal::retains_condition_knowledge(base_->member.state,audited)||!personal::retains_metabolism_knowledge(base_->member.state,audited)||
           !closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)||
           (captured_&&(!personal::retains_wound_knowledge(*captured_,audited)||!personal::retains_condition_knowledge(*captured_,audited)||!personal::retains_metabolism_knowledge(*captured_,audited))))return {};
        auto rows=carried(durable,audited);
        return rows?std::optional<Capture>(Capture{CaptureState::captured,durable.profile,durable.campaign,std::move(*rows)}):std::nullopt;
    }
    std::optional<personal_checkpoint_native::Capture> snapshot(const Source& durable)const{
        using namespace personal_checkpoint_native;
        if(!base_||borrowed_||!captured_||!valid(durable)||!same(*base_,durable))return {};
        auto rows=carried(durable,*captured_);
        return rows?std::optional<Capture>(Capture{CaptureState::captured,durable.profile,durable.campaign,std::move(*rows)}):std::nullopt;
    }
};
// A host Endpoint may be replaced while its actual stock CLevel/ALife world
// continues. A new host save may carry the last audited retired private bag
// across that TRANSPORT-only change, but never across an actual stock load,
// scene birth, campaign, member, or a missing/changed durable source group.
// Value-only stock identity: no borrowed old endpoint, scene or actor pointer.
struct TransportWorld {
    Profile profile;party_profile::World world;personal::Guid campaign;
    std::filesystem::path root;
    std::uint64_t scene_birth{},epoch{};
    std::uint16_t actor=UINT16_MAX;
    std::uint64_t stock_load{}; // actual completed ALife reader/new-game, even same CLevel
    bool valid()const{
        if(!party_profile::is_campaign(profile)||!world.valid()||campaign==personal::Guid{}||!root.is_absolute()||
           !scene_birth||!epoch||actor==UINT16_MAX||!stock_load||stock_load==UINT64_MAX)return false;
        const auto label=profile.manifest.rfind(':');
        return label!=std::string::npos&&party_profile::manifest(world,profile.manifest.substr(label+1))==profile.manifest;
    }
};
inline bool same_profile(const Profile& a,const Profile& b){return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;}
inline bool same_stock_world(const TransportWorld& old,const TransportWorld& live){
    return old.valid()&&live.valid()&&same_profile(old.profile,live.profile)&&old.world==live.world&&old.campaign==live.campaign&&
        old.root==live.root&&old.scene_birth==live.scene_birth&&old.stock_load==live.stock_load&&old.actor==live.actor;
}
inline bool continued_transport_world(const TransportWorld& old,const TransportWorld& live){
    return same_stock_world(old,live)&&live.epoch>old.epoch;
}
// A separately audited native Handoff image selects exactly one row of the
// complete immutable group. Do not select one live actor as the party's
// inventory authority or allow a participant to supply other members' state.
struct MemberImage {
    Source durable;
    TransportWorld world;
    personal_checkpoint_native::Capture capture;
};
inline std::optional<personal_checkpoint_native::Capture> merge_member_images(const std::vector<MemberImage>& images){
    using namespace personal_checkpoint_native;
    using namespace pending_inventory;
    if(images.empty()||images.size()>managed_party_limit)return {};
    const auto& base=images.front().durable;
    const auto& world=images.front().world;
    if(base.group.size()<2||!valid(base)||!world.valid()||!same_profile(base.profile,world.profile)||base.campaign!=world.campaign)return {};
    auto group=base.group;
    Roster replaced;
    for(const auto& image:images){
        const auto& src=image.durable;const auto& result=image.capture;
        if(!valid(src)||!same_profile(base.profile,src.profile)||base.campaign!=src.campaign||
           !resident_inventory::same_checkpoint(base.checkpoint,src.checkpoint)||!same_members(base.group,src.group)||
           !same_stock_world(world,image.world)||world.epoch!=image.world.epoch||
           result.state!=CaptureState::captured||!same_profile(src.profile,result.profile)||src.campaign!=result.campaign||
           result.members.size()!=base.group.size()||std::any_of(replaced.begin(),replaced.end(),[&](const auto& k){return resident_inventory::same(k,src.member.key);}))return {};
        for(const auto& old:base.group){
            const auto* row=select_member(result.members,old.key);
            if(!row||row->expected_revision!=old.expected_revision||!managed_checkpoint_state(row->state)||
               (!resident_inventory::same(old.key,src.member.key)&&!(row->state==old.state)))return {};
        }
        const auto* new_row=select_member(result.members,src.member.key);
        if(!new_row)return {};
        auto target=std::find_if(group.begin(),group.end(),[&](const auto& row){return resident_inventory::same(row.key,src.member.key);});
        if(target==group.end())return {};
        target->state=new_row->state;replaced.push_back(src.member.key);
    }
    return Capture{CaptureState::captured,base.profile,base.campaign,std::move(group)};
}
// The protected native body registry still admits one active body. Keep
// each already AUDITED retired guest separately while another configured
// member occupies that native role. No body/rig, lease or native callback
// survives in the bank. Every retained bag must match the SAME immutable
// common base and completed native stock history before capture or reuse.
class RetiredBank final {
    struct Entry {Handoff custody;TransportWorld world;};
    std::array<std::optional<Entry>,pending_inventory::managed_party_limit> entries_{};
    static bool member(const Entry& e,const personal::Binding& b)noexcept{
        const auto* src=e.custody.retired_source();
        return src&&resident_inventory::same(src->member.key,b);
    }
    const Entry* find(const personal::Binding& b)const noexcept{
        for(const auto& e:entries_)if(e&&member(*e,b))return &*e;
        return nullptr;
    }
public:
    bool empty()const noexcept{return std::none_of(entries_.begin(),entries_.end(),[](const auto& e){return e.has_value();});}
    bool contains(const personal::Binding& b)const noexcept{return find(b)!=nullptr;}
    void clear()noexcept{for(auto& e:entries_)e.reset();}
    bool can_resume(const Source& exact,const TransportWorld& live)const{
        const auto* e=find(exact.member.key);
        if(!e)return true; // no earlier unsaved custody for this identity
        return same_stock_world(e->world,live)&&e->world.epoch<=live.epoch&&e->custody.snapshot(exact).has_value();
    }
    bool stash(Handoff& retired,const TransportWorld& world){
        const auto* src=retired.retired_source();
        if(!src||!valid(*src)||!world.valid()||src->group.size()<2||
           !same_profile(src->profile,world.profile)||src->campaign!=world.campaign||contains(src->member.key))return false;
        for(const auto& e:entries_)if(e&&(!same_stock_world(e->world,world)||!e->custody.retired_source()||
            !resident_inventory::same_checkpoint(e->custody.retired_source()->checkpoint,src->checkpoint)||
            !pending_inventory::same_members(e->custody.retired_source()->group,src->group)))return false;
        for(auto& slot:entries_)if(!slot){
            auto copy=world; // may allocate; do it BEFORE moving audited custody
            static_assert(std::is_nothrow_move_constructible_v<Handoff>&&std::is_nothrow_move_assignable_v<Handoff>);
            static_assert(std::is_nothrow_move_constructible_v<TransportWorld>);
            slot.emplace(Entry{std::move(retired),std::move(copy)});
            retired={};return true;
        }
        return false;
    }
    bool restore(Handoff& into,const Source& exact,const TransportWorld& live){
        if(into.engaged()||!can_resume(exact,live))return false;
        for(auto& slot:entries_)if(slot&&member(*slot,exact.member.key)){
            into=std::move(slot->custody);slot.reset();return true;
        }
        return true; // no cached state: independently restore exact durable row
    }
    std::optional<personal_checkpoint_native::Capture> compose(const Source& durable,const TransportWorld& live,
            personal_checkpoint_native::Capture actual)const{
        using namespace personal_checkpoint_native;
        if(!valid(durable)||!live.valid()||!same_profile(durable.profile,live.profile)||durable.campaign!=live.campaign||
           actual.state!=CaptureState::captured||!same_profile(actual.profile,durable.profile)||actual.campaign!=durable.campaign)return {};
        if(empty())return actual;
        if(durable.group.size()<2||actual.members.size()!=durable.group.size()||contains(durable.member.key))return {};
        // This capture was made by the current role: every other original
        // member/revision/state must still be identical before the bank
        // overlays only that member's own separately retired Handoff.
        for(const auto& base:durable.group){
            const auto* row=pending_inventory::select_member(actual.members,base.key);
            if(!row||row->expected_revision!=base.expected_revision||!pending_inventory::managed_checkpoint_state(row->state)||
               (!resident_inventory::same(base.key,durable.member.key)&&!(row->state==base.state)))return {};
        }
        for(const auto& slot:entries_)if(slot){
            const auto* source=slot->custody.retired_source();
            if(!source||!same_stock_world(slot->world,live)||slot->world.epoch>live.epoch)return {};
            const auto* base=pending_inventory::select_member(durable.group,source->member.key);
            if(!base)return {};
            const Source exact{durable.profile,durable.campaign,durable.checkpoint,*base,durable.group};
            const auto saved=slot->custody.snapshot(exact);
            const auto* row=saved?pending_inventory::select_member(saved->members,base->key):nullptr;
            if(!row||saved->members.size()!=durable.group.size()||row->expected_revision!=base->expected_revision||
               !pending_inventory::managed_checkpoint_state(row->state))return {};
            // The Handoff is the sole source of this exact audited inactive
            // owner's state. Never copy the selected actor's wallet or gear.
            auto target=std::find_if(actual.members.begin(),actual.members.end(),[&](const auto& candidate){
                return resident_inventory::same(candidate.key,base->key);});
            if(target==actual.members.end())return {};
            target->state=row->state;
        }
        return actual;
    }
};
inline std::optional<personal_checkpoint_native::Capture> transport_rebind_capture(const Handoff& custody,
        const TransportWorld& old,const TransportWorld& live,const personal::Binding& selected,
        const pending_inventory::Roster& configured={})noexcept{
    try{
        const auto* source=custody.retired_source();
        if(!source||!continued_transport_world(old,live)||!valid(*source)||!same_profile(source->profile,old.profile)||
           source->campaign!=old.campaign||!resident_inventory::same(source->member.key,selected))return {};
        // Re-read the exact original durable group, not a current standalone
        // profile, starter or newest export. The Retired Handoff verifies the
        // whole source before returning its audited in-memory private state.
        const personal::Store store(old.root);auto group=store.load_checkpoint(source->profile,source->campaign,source->checkpoint);
        const auto roster=configured.empty()?pending_inventory::Roster{selected}:configured;
        if(!pending_inventory::exact_group(group,roster,true))return {};
        const auto* member=pending_inventory::select_member(group.members,selected);
        if(!member)return {};
        return custody.snapshot({source->profile,source->campaign,source->checkpoint,*member,roster.size()>1?group.members:pending_inventory::Members{}});
    }catch(...){return {};}
}
}
