#pragma once
#include "resident_inventory.hpp"
#include "managed_jacket_recipe.hpp"
#include "managed_echo_recipe.hpp"
#include "managed_medusa_recipe.hpp"
#include <functional>
#include <utility>

namespace oxrmp::managed_supply {class Handoff;}
namespace oxrmp::pending_inventory {
using resident_inventory::same;
enum class Approval {off,first,returning};
inline unsigned medkit_count(const personal::State& state){
    unsigned n=0;for(const auto& item:state.items)if(item.kind==personal::Kind::medkit)n+=item.count;return n;
}
// A loose ammo row counts cartridges, but is exactly ONE admitted native
// ammo box. Ordinary supply counts are individual native stock objects.
// This helper describes physical capacity, not permission to materialize
// a row; callers must separately require managed_state and stock proof.
inline unsigned managed_unit_count(const personal::Item& row) noexcept{
    return row.kind==personal::Kind::ammo9x18?1u:row.count;
}
inline unsigned managed_carry_units(const personal::State& state) noexcept{
    unsigned units=0;for(const auto& row:state.items)units+=managed_unit_count(row);return units;
}
// Actual managed StockRuck only: ordinary supplies, at most one native PM
// one passive native ammo box and one passive novice outfit (pristine or actual exact wear). `hand` is the PM's stable personal row ID,
// never a stock network ID or a requested action. Native capture/restore
// must independently prove the exact protected stock pistol slot and item.
// This value predicate alone is not equip permission. The native provider
// must also prove the actual ammo box_size >= count, within 1..64.
inline bool managed_state(const personal::State& state) {
    if(!personal::valid(state)||!state.health||state.outfit||(state.detector&&state.hand)||!state.money||
       !managed_survival::checkpointable(state.survival))return false; // transient drug continuation is not restored by a bare flag
    unsigned pm=0,passive_ammo=0,passive_jacket=0,passive_echo=0,passive_medusa=0;
    bool matching_hand=!state.hand,matching_detector=!state.detector;
    for(const auto& item:state.items){
        if(item.kind==personal::Kind::pm){
            if(++pm>1||item.count!=1)return false;
            matching_hand=matching_hand||item.id==state.hand;
        }else if(item.kind==personal::Kind::ammo9x18){
            if(++passive_ammo>1||item.count>64)return false;
        }else if(item.kind==personal::Kind::jacket){
            if(++passive_jacket>1||!managed_supply::jacket_recipe::owned_item(item))return false;
        }else if(item.kind==personal::Kind::echo){
            if(++passive_echo>1||!managed_supply::echo_recipe::item(item))return false;
            matching_detector=matching_detector||item.id==state.detector;
        }else if(item.kind==personal::Kind::medusa){
            if(++passive_medusa>1||!managed_supply::medusa_recipe::item(item))return false;
        }else if(std::find(resident_inventory::supplies.begin(),resident_inventory::supplies.end(),item.kind)==resident_inventory::supplies.end())return false;
    }
    return matching_hand&&matching_detector&&managed_carry_units(state)<=personal::capacity;
}
// The legacy diagnostic book has no native equipment provider. Known-money
// PM/ammo/jacket/Echo rows with known money can represent an actual managed
// group, including an equipped PM, detector or future native outfit. The
// diagnostic book cannot distinguish them from logical-only gear. An
// outfit flag is NOT permission to downgrade that group. Historical
// unknown-money profiles and the one-medkit rule stay intact.
inline bool legacy_state(const personal::State& state){
    if(!personal::valid(state)||state.wounds||state.metabolism||state.survival||personal::has_condition_knowledge(state)||medkit_count(state)>1)return false;
    return !state.money||std::none_of(state.items.begin(),state.items.end(),[](const auto& row){return row.kind==personal::Kind::pm||row.kind==personal::Kind::ammo9x18||row.kind==personal::Kind::jacket||row.kind==personal::Kind::echo||row.kind==personal::Kind::medusa;});
}
inline bool exact_group(const personal::CheckpointResult& result,const personal::Binding& member,bool managed=false){
    if(result.status!=personal::Status::restored||result.members.size()!=1)return false;
    const auto& row=result.members.front();
    return same(row.key,member)&&row.expected_revision&&(managed?managed_state(row.state):legacy_state(row.state));
}
using Witness=std::function<bool()>;
// Single-use local proof of the actual first managed member creation and
// immutable group publication by prepare(). An existing/restored group can
// never produce this receipt, including on a second use of FIRST mode.
class FirstEnrollment final{
    personal::CheckpointKey key_;
    personal::CheckpointMember member_;
    bool spent_{},confirmed_{};
    FirstEnrollment(personal::CheckpointKey key,personal::CheckpointMember member):key_(key),member_(std::move(member)){}
    friend class oxrmp::managed_supply::Handoff;
    // The successful original checkpoint arm can additionally authorize
    // exactly one fresh native survival readback. A failed or unconsumed
    // FirstEnrollment receipt is not evidence that an older unknown owner
    // had no INFO_DATA, and a restored starter cannot recreate this proof.
    bool take_survival_confirmation(personal::CheckpointKey key,const personal::CheckpointMember& member) noexcept{
        return std::exchange(confirmed_,false)&&resident_inventory::same_checkpoint(key_,key)&&same(member_.key,member.key)&&
            member_.expected_revision==member.expected_revision&&member_.state==member.state;
    }
    friend std::optional<std::vector<personal::CheckpointMember>> prepare(const personal::Store&,const Profile&,
        personal::Guid,personal::CheckpointKey,const personal::Binding&,Approval,const Witness&,bool,std::optional<FirstEnrollment>*,personal::StarterKit,const Witness&);
public:
    FirstEnrollment(const FirstEnrollment&)=delete;
    FirstEnrollment& operator=(const FirstEnrollment&)=delete;
    FirstEnrollment(FirstEnrollment&& old) noexcept:key_(old.key_),member_(std::move(old.member_)),spent_(std::exchange(old.spent_,true)),
        confirmed_(std::exchange(old.confirmed_,false)){}
    bool consume(personal::CheckpointKey key,const personal::CheckpointMember& member) noexcept{
        if(std::exchange(spent_,true))return false;
        confirmed_=resident_inventory::same_checkpoint(key_,key)&&same(member_.key,member.key)&&
            member_.expected_revision==member.expected_revision&&member_.state==member.state;
        return confirmed_;
    }
};
// Checkpoint bytes and roster are supplied by the actual local host writer /
// durable pairing; a peer cannot call any of this with a claimed section,
// save path, arbitrary group contents, or selected durable member.
inline std::optional<std::vector<personal::CheckpointMember>> prepare(const personal::Store& store,
    const Profile& profile,personal::Guid campaign,personal::CheckpointKey key,
    const personal::Binding& member,Approval approval,const Witness& witness,bool managed=false,
    std::optional<FirstEnrollment>* initial=nullptr,personal::StarterKit kit=personal::StarterKit::managed_supplies,
    const Witness& first_equipment_ready={}){
    if(initial)initial->reset();
    if(!personal::managed_kit(kit)||(!managed&&kit!=personal::StarterKit::managed_supplies)||approval==Approval::off||!witness||!party_profile::is_campaign(profile)||member.manifest()!=profile.manifest||
       member.campaign()!=campaign||member.player()==personal::Guid{}||campaign==personal::Guid{}||!witness())return {};
    auto group=store.load_checkpoint(profile,campaign,key);
    if(exact_group(group,member,managed)&&witness())return std::move(group.members);
    if(approval!=Approval::first||group.status!=personal::Status::missing||!witness())return {};
    // FIRST is an explicit host operator choice. A profile restored from disk
    // is never a substitute for a missing group; after a crash between these
    // two writes this path stays fenced rather than minting the starter twice.
    // Only the explicit first-armed missing-group branch can invoke the
    // actual native detached resource proof. The paired witness is checked
    // again after creation/destruction of those local stock objects.
    if(kit==personal::StarterKit::managed_armed&&(!first_equipment_ready||!first_equipment_ready()||!witness()))return {};
    const auto created=store.join(member,personal::Arrival::first,managed?kit:personal::StarterKit::standard);
    if(created.status!=personal::Status::created||!created.record||!personal::valid(created.record->state)||
       medkit_count(created.record->state)!=1||(managed&&!(created.record->state==personal::managed_recipe(kit)))||!witness())return {};
    std::vector<personal::CheckpointMember> proposed{{member,created.record->revision,created.record->state}};
    const auto sealed=store.seal_checkpoint(profile,campaign,key,proposed);
    if((sealed.status!=personal::Status::created&&sealed.status!=personal::Status::restored)||!witness())return {};
    group=store.load_checkpoint(profile,campaign,key);
    if(!exact_group(group,member,managed)||!witness())return {};
    if(initial&&managed&&sealed.status==personal::Status::created&&group.members.front().expected_revision==1&&
       group.members.front().state==personal::managed_recipe(kit))
        initial->emplace(FirstEnrollment(key,group.members.front()));
    return std::move(group.members);
}
}
