#pragma once
#include "resident_inventory.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include "managed_jacket_recipe.hpp"
#include "managed_echo_recipe.hpp"
#include "managed_medusa_recipe.hpp"
#include <functional>
#include <utility>

namespace oxrmp::managed_supply {class Handoff;}
namespace oxrmp::native_guest {class Registry;}
namespace oxrmp::remote_live_group_save {class Capture;struct FirstBank;}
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
    return personal::ammo_kind(row.kind)?1u:row.count;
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
    if(!personal::valid(state)||!state.health||state.outfit||(state.detector&&state.hand)||state.native_worn||!state.money||
       !managed_survival::checkpointable(state.survival))return false; // transient drug continuation is not restored by a bare flag
    unsigned pm=0,legacy_pm=0,passive_jacket=0,passive_echo=0,passive_medusa=0;
    std::array<bool,native_weapon::private_cartridges.size()> passive_ammo{};
    bool matching_hand=!state.hand,matching_detector=!state.detector;
    for(const auto& item:state.items){
        if(personal::weapon_kind(item.kind)){
            if(++pm>native_weapon::max_private_sidearms||item.count!=1||(item.kind==personal::Kind::pm&&++legacy_pm>1)||
               (item.native_weapon&&!native_weapon::private_supported(*item.native_weapon)))return false;
            matching_hand=matching_hand||item.id==state.hand;
        }else if(personal::ammo_kind(item.kind)){
            const auto index=native_weapon::private_cartridge_index(personal::ammo_type(item));
            if(!index||passive_ammo[*index]||item.count>64)return false;
            passive_ammo[*index]=true;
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
// Exact V9 durable value shape; ordinary gameplay actions still use the
// separate passive predicate. Native restore must independently reproduce
// the actual original outfit, rig, child ticket and exact condition.
inline bool managed_worn_checkpoint_state(const personal::State& state){
    if(!state.native_worn||!personal::valid(state)||!state.outfit||state.detector||(state.belt&&!state.medusa_clock)||
       !state.wounds||!state.metabolism||!state.psy_health_bits)return false;
    auto passive=state;passive.outfit=0;passive.native_worn.reset();passive.belt=0;
    return managed_state(passive);
}
inline bool managed_checkpoint_state(const personal::State& state){
    return managed_state(state)||managed_worn_checkpoint_state(state);
}
// The legacy diagnostic book has no native equipment provider. Known-money
// PM/ammo/jacket/Echo rows with known money can represent an actual managed
// group, including an equipped PM, detector or future native outfit. The
// diagnostic book cannot distinguish them from logical-only gear. An
// outfit flag is NOT permission to downgrade that group. Historical
// unknown-money profiles and the one-medkit rule stay intact.
inline bool legacy_state(const personal::State& state){
    if(!personal::valid(state)||state.wounds||state.metabolism||state.survival||state.belt||state.medusa_clock||personal::has_condition_knowledge(state)||medkit_count(state)>1)return false;
    return !state.money||std::none_of(state.items.begin(),state.items.end(),[](const auto& row){return personal::weapon_kind(row.kind)||personal::ammo_kind(row.kind)||row.kind==personal::Kind::jacket||row.kind==personal::Kind::echo||row.kind==personal::Kind::medusa;});
}
using Roster=std::vector<personal::Binding>;
using Members=std::vector<personal::CheckpointMember>;
inline constexpr std::size_t managed_party_limit=bootstrap::max_managed_guests; // host + three guests
inline bool same_roster(const Roster& a,const Roster& b){
    if(a.empty()||a.size()>managed_party_limit||a.size()!=b.size())return false;
    for(const auto& key:a)
        if(std::count_if(a.begin(),a.end(),[&](const auto& k){return same(k,key);})!=1||
           std::count_if(b.begin(),b.end(),[&](const auto& k){return same(k,key);})!=1)return false;
    return true;
}
inline const personal::CheckpointMember* select_member(const Members& rows,const personal::Binding& selected){
    const personal::CheckpointMember* result=nullptr;
    for(const auto& row:rows)if(same(row.key,selected)){if(result)return nullptr;result=&row;}
    return result;
}
inline bool same_members(const Members& a,const Members& b){
    if(a.empty()||a.size()!=b.size())return false;
    for(const auto& row:a){
        const auto* l=select_member(a,row.key);const auto* r=select_member(b,row.key);
        if(l!=&row||!r||row.expected_revision!=r->expected_revision||!(row.state==r->state))return false;
    }
    return true;
}
inline bool exact_group(const personal::CheckpointResult& result,const Roster& party,bool managed=false){
    if(result.status!=personal::Status::restored||party.empty()||party.size()>managed_party_limit||
       (!managed&&party.size()!=1)||result.members.size()!=party.size())return false;
    Roster durable;durable.reserve(result.members.size());
    for(const auto& row:result.members){
        if(!row.expected_revision||!(managed?managed_checkpoint_state(row.state):legacy_state(row.state)))return false;
        durable.push_back(row.key);
    }
    return same_roster(party,durable);
}
inline bool exact_group(const personal::CheckpointResult& result,const personal::Binding& member,bool managed=false){
    return exact_group(result,Roster{member},managed);
}
using Witness=std::function<bool()>;
// An armed first cohort may be issued only by the actual host's native
// Registry after every selected member's independently allocated stock
// controller, bag, actual signed role request and exact equipment readback.
// An invitation/configured roster or logical starter value cannot mint this
// private capability. The legacy multi-member supplies path is unchanged.
class AuthenticatedFirstCohort final{
    friend class oxrmp::native_guest::Registry;
public:
    struct Row{
        personal::Binding member;
        personal::State audited;
        lifetime::Mark row,actor,controller,bag,lease;
    };
private:
    std::vector<Row> rows_;Witness witness_;
    AuthenticatedFirstCohort(std::vector<Row> rows,Witness witness):rows_(std::move(rows)),witness_(std::move(witness)){}
public:
    AuthenticatedFirstCohort(const AuthenticatedFirstCohort&)=delete;
    AuthenticatedFirstCohort& operator=(const AuthenticatedFirstCohort&)=delete;
    bool proves(const Roster& party,personal::StarterKit kit)const{
        if(!witness_||kit!=personal::StarterKit::managed_armed||rows_.empty()||rows_.size()!=party.size()||
           rows_.size()>managed_party_limit||!same_roster(party,party))return false;
        const auto recipe=personal::managed_recipe(kit);
        Roster actual;
        std::vector<lifetime::Mark> marks;
        for(const auto& row:rows_){
            if(!(row.audited==recipe)||!managed_state(row.audited))return false;
            for(const auto& mark:{row.row,row.actor,row.controller,row.bag,row.lease}){
                if(!mark.alive()||std::any_of(marks.begin(),marks.end(),[&](const auto& prior){return prior.same(mark);}))return false;
                marks.push_back(mark);
            }
            actual.push_back(row.member);
        }
        return same_roster(party,actual)&&witness_();
    }
};
// Single-use local proof of the actual first managed member creation and
// immutable group publication by prepare(). An existing/restored group can
// never produce this receipt, including on a second use of FIRST mode.
class FirstEnrollment final{
    personal::CheckpointKey key_;
    personal::CheckpointMember member_;
    bool spent_{},confirmed_{},secondary_{},authenticated_{};
    FirstEnrollment(personal::CheckpointKey key,personal::CheckpointMember member,bool secondary=false,bool authenticated=false)
        :key_(key),member_(std::move(member)),secondary_(secondary),authenticated_(authenticated){}
    friend class oxrmp::managed_supply::Handoff;
    friend class oxrmp::remote_live_group_save::Capture;
    friend struct oxrmp::remote_live_group_save::FirstBank;
    // Forward an existing, still-unused actual trial receipt only after the
    // same exact immutable row has been independently carried by a native
    // checkpoint writer/reader. This is not a second FirstEnrollment.
    bool matches_unspent(personal::CheckpointKey key,const personal::CheckpointMember& member)const noexcept{
        return !spent_&&!confirmed_&&(secondary_||authenticated_)&&resident_inventory::same_checkpoint(key_,key)&&same(member_.key,member.key)&&
            member_.expected_revision==member.expected_revision&&member_.state==member.state;
    }
    // The successful original checkpoint arm can additionally authorize
    // exactly one fresh native survival readback. A failed or unconsumed
    // FirstEnrollment receipt is not evidence that an older unknown owner
    // had no INFO_DATA, and a restored starter cannot recreate this proof.
    bool take_survival_confirmation(personal::CheckpointKey key,const personal::CheckpointMember& member) noexcept{
        return std::exchange(confirmed_,false)&&resident_inventory::same_checkpoint(key_,key)&&same(member_.key,member.key)&&
            member_.expected_revision==member.expected_revision&&member_.state==member.state;
    }
    friend std::optional<std::vector<personal::CheckpointMember>> prepare(const personal::Store&,const Profile&,
        personal::Guid,personal::CheckpointKey,const personal::Binding&,Approval,const Witness&,bool,std::optional<FirstEnrollment>*,personal::StarterKit,const Witness&,const Roster&,std::vector<std::optional<FirstEnrollment>>*,const AuthenticatedFirstCohort*);
public:
    FirstEnrollment(const FirstEnrollment&)=delete;
    FirstEnrollment& operator=(const FirstEnrollment&)=delete;
    FirstEnrollment(FirstEnrollment&& old) noexcept:key_(old.key_),member_(std::move(old.member_)),spent_(std::exchange(old.spent_,true)),
        confirmed_(std::exchange(old.confirmed_,false)),secondary_(old.secondary_),authenticated_(old.authenticated_){}
    bool secondary()const noexcept{return secondary_;}
    void invalidate()noexcept{spent_=true;confirmed_=false;}
    const personal::Binding& binding()const noexcept{return member_.key;}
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
    const Witness& first_equipment_ready={},const Roster& configured={},
    std::vector<std::optional<FirstEnrollment>>* siblings=nullptr,const AuthenticatedFirstCohort* authenticated_cohort=nullptr){
    if(initial)initial->reset();
    if(siblings)siblings->clear();
    if(!personal::managed_kit(kit)||(!managed&&kit!=personal::StarterKit::managed_supplies)||approval==Approval::off||!witness||!party_profile::is_campaign(profile)||member.manifest()!=profile.manifest||
       member.campaign()!=campaign||member.player()==personal::Guid{}||campaign==personal::Guid{}||!witness())return {};
    const Roster party=configured.empty()?Roster{member}:configured;
    if(!same_roster(party,party)||(!managed&&party.size()!=1)||
       std::none_of(party.begin(),party.end(),[&](const auto& p){return same(p,member);}))return {};
    for(const auto& p:party)if(p.manifest()!=profile.manifest||p.campaign()!=campaign||p.player()==personal::Guid{})return {};
    const auto authenticated_current=[&]{return !authenticated_cohort||
        (managed&&approval==Approval::first&&authenticated_cohort->proves(party,kit));};
    if(!authenticated_current())return {};
    auto group=store.load_checkpoint(profile,campaign,key);
    if(exact_group(group,party,managed)&&witness()&&authenticated_current())return std::move(group.members);
    if(approval!=Approval::first||group.status!=personal::Status::missing||!witness()||!authenticated_current())return {};
    // FIRST is an explicit host operator choice. A profile restored from disk
    // is never a substitute for a missing group; after a crash between these
    // two writes this path stays fenced rather than minting the starter twice.
    // Only the explicit first-armed missing-group branch can invoke the
    // actual native detached resource proof. The paired witness is checked
    // again after creation/destruction of those local stock objects.
    if(kit==personal::StarterKit::managed_armed&&(!first_equipment_ready||!first_equipment_ready()||!witness()||!authenticated_current()))return {};
    if(party.size()>1){
        // A whole locally provisioned party can receive standard managed
        // supplies once, before ANY private namespace exists. An armed
        // cohort remains refused except the actual authenticated Registry's
        // distinct per-body stock resource/equipment readback.
        std::error_code ec;
        const auto status=std::filesystem::symlink_status(store.file_for(member).parent_path(),ec);
        if((kit!=personal::StarterKit::managed_supplies&&!authenticated_cohort)||status.type()!=std::filesystem::file_type::not_found||
           (ec&&ec!=std::errc::no_such_file_or_directory)||!witness()||!authenticated_current())return {};
    }
    Members proposed;
    personal::CheckpointResult sealed{personal::Status::invalid};
    if(authenticated_cohort){
        // The individual armed enrollment API must refuse a second first
        // issuance in ANY existing namespace. Reserve the pristine cohort
        // once, rather than accidentally rejecting the second joined guest.
        const auto current=[&]{return witness()&&authenticated_current();};
        sealed=store.create_first_armed_group(profile,campaign,key,party,current);
        if(sealed.status!=personal::Status::created||sealed.members.size()!=party.size())return {};
        for(const auto& binding:party)proposed.push_back({binding,1,personal::managed_armed_starter()});
    }else{
        for(const auto& key_member:party){
            if(!witness()||!authenticated_current())return {};
            const auto created=store.join(key_member,personal::Arrival::first,managed?kit:personal::StarterKit::standard);
            // A prefix can exist after interruption; it grants no world entry.
            // Never reconstruct a missing group from such standalone rows.
            if(created.status!=personal::Status::created||!created.record||!personal::valid(created.record->state)||
               medkit_count(created.record->state)!=1||(managed&&!(created.record->state==personal::managed_recipe(kit)))||!witness()||!authenticated_current())return {};
            proposed.push_back({key_member,created.record->revision,created.record->state});
        }
        if(!witness()||!authenticated_current())return {};
        sealed=store.seal_checkpoint(profile,campaign,key,proposed);
    }
    if((sealed.status!=personal::Status::created&&sealed.status!=personal::Status::restored)||!witness()||!authenticated_current())return {};
    group=store.load_checkpoint(profile,campaign,key);
    if(!exact_group(group,party,managed)||!same_members(group.members,proposed)||!witness()||!authenticated_current())return {};
    const auto* selected=select_member(group.members,member);
    if(initial&&managed&&sealed.status==personal::Status::created&&selected&&selected->expected_revision==1&&
       selected->state==personal::managed_recipe(kit)){
        initial->emplace(FirstEnrollment(key,*selected,false,authenticated_cohort!=nullptr));
        // Sibling receipts exist only in the actual first publication call.
        // Restoring an identical looking legacy starter never produces one.
        if(siblings&&party.size()>1&&(kit==personal::StarterKit::managed_supplies||authenticated_cohort))
            for(const auto& row:group.members)if(!same(row.key,selected->key))
                siblings->emplace_back(FirstEnrollment(key,row,true,authenticated_cohort!=nullptr));
    }
    return std::move(group.members);
}
}
