#pragma once
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include "pending_inventory_activation.hpp"
#include "managed_pm_recipe.hpp"
#include "oxrmp/remote_native_gift.hpp"
#include <chrono>
#include <array>
#include <mutex>
#include <memory>
#include <vector>
#include <optional>
#include <algorithm>
#include <string>
#include <set>
#include <functional>

namespace oxrmp::managed_supply::world_drop {
// Local owner-frame status. Pending is NOT a successful wire/world receipt.
enum class Status{denied,pending,applied,recovery};
struct Outcome{Status status=Status::denied;std::uint8_t medkits{};bool inventory_known{};std::uint8_t bandages{};bool bandages_known{};std::uint8_t antirads{};bool antirads_known{};std::array<std::uint8_t,3> foods{};bool foods_known{};personal::Kind moved_kind{};std::uint8_t moved_before{};bool moved_drop{};bool jacket_known{},jacket_carried{};bool moved_box{};bool echo_known{},echo_carried{};bool medusa_known{},medusa_carried{};};
inline unsigned count_kind(const personal::State& s,personal::Kind k)noexcept{unsigned n=0;for(const auto& item:s.items)if(item.kind==k)n+=item.count;return n;}
inline Outcome actual_receipt(Status status,const personal::State& s)noexcept{
    const auto kits=count_kind(s,personal::Kind::medkit),bandages=count_kind(s,personal::Kind::bandage);
    const auto antirads=count_kind(s,personal::Kind::antirad);
    const auto bread=count_kind(s,personal::Kind::bread),sausage=count_kind(s,personal::Kind::sausage),tin=count_kind(s,personal::Kind::tin);
    const auto jacket=count_kind(s,personal::Kind::jacket),echo=count_kind(s,personal::Kind::echo),medusa=count_kind(s,personal::Kind::medusa);
    if(jacket>1||echo>1||medusa>1||kits>personal::capacity||bandages>personal::capacity||antirads>personal::capacity||
       bread>personal::capacity||sausage>personal::capacity||tin>personal::capacity||
       kits+bandages+antirads+bread+sausage+tin+jacket+echo+medusa>personal::capacity)return {Status::recovery};
    return {status,static_cast<std::uint8_t>(kits),true,static_cast<std::uint8_t>(bandages),true,static_cast<std::uint8_t>(antirads),true,
        {static_cast<std::uint8_t>(bread),static_cast<std::uint8_t>(sausage),static_cast<std::uint8_t>(tin)},true,{},0,false,true,jacket!=0,false,true,echo!=0,true,medusa!=0};
}
using Clock=std::chrono::steady_clock;
struct Key{
    const void* registry{};const void* entity{};std::uint16_t id{};
    lifetime::Mark birth,bag;std::array<std::int32_t,3> origin{};
    personal::Kind kind=personal::Kind::medkit;
};
// Six fixed actual pristine stock supply recipes keep their legacy world
// projection. The original direct NPC handoff uses exactly these ordinary
// consumables, not arbitrary quest items, weapons or passive equipment.
inline bool food(personal::Kind kind)noexcept{return kind==personal::Kind::bread||kind==personal::Kind::sausage||kind==personal::Kind::tin;}
inline bool supported(personal::Kind kind)noexcept{return kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind);}
inline bool reviewed_handoff(personal::Kind kind)noexcept{return kind==personal::Kind::medkit||kind==personal::Kind::bandage||kind==personal::Kind::antirad||food(kind);}
inline bool promotion_supported(personal::Kind kind)noexcept{return supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo;}
// Closed ordinary private-to-public escrow only; consumed treatments,
// quest hand-ins and equipment promotion keep their separate authorities.
// A real worn outfit and active belt never need to be removed to discard
// one ordinary pristine supply from the ruck.
inline std::optional<personal::State> project_ruck_drop(const personal::State& before,personal::Kind kind){
    if(!supported(kind)||before.detector||!pending_inventory::managed_checkpoint_state(before)||
       bool(before.outfit)!=bool(before.native_worn)||(before.belt&&!before.medusa_clock))return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& item){return item.kind==kind;});
    if(at==after.items.end()||!at->count||at->condition!=1000||at->condition_bits||at->rounds||
       at->native_weapon||at->native_outfit||at->native_ammo||at->id==before.hand||at->id==before.outfit||at->id==before.belt)return {};
    if(!--at->count)after.items.erase(at);
    return pending_inventory::managed_checkpoint_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// The existing retail factory can reliably materialize these pristine
// passive objects, not arbitrary worn/modified gear or activated detectors.
inline bool public_passive_gear(const personal::Item& row)noexcept{
    return remote_native_gift::public_gear_row(row)&&row.condition==1000&&
        personal::condition_float(row)==std::optional<float>{1.f};
}
inline std::optional<personal::State> project_passive_gear_drop(const personal::State& before,personal::Kind kind){
    if((kind!=personal::Kind::jacket&&kind!=personal::Kind::echo)||before.detector||before.native_worn||
       !pending_inventory::managed_state(before)||count_kind(before,kind)!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[&](const auto& row){return row.kind==kind;});
    if(at==after.items.end()||!public_passive_gear(*at)||at->id==before.hand||at->id==before.outfit||at->id==before.detector||at->id==before.belt)return {};
    after.items.erase(at);
    return pending_inventory::managed_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Deliberately separate from the consuming debit allowlist. Only one actual
// passive pristine jacket may be handed into normal public stock custody.
inline std::optional<personal::State> project_jacket(const personal::State& before){
    if(!pending_inventory::managed_state(before)||before.outfit||count_kind(before,personal::Kind::jacket)!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
    if(at==after.items.end()||!jacket_recipe::item(*at))return {};
    after.items.erase(at);return pending_inventory::managed_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Echo also has an independent pristine passive world promotion. It is
// never a consuming debit, detector activation, NPC handoff or box item.
inline std::optional<personal::State> project_echo(const personal::State& before){
    if(!pending_inventory::managed_state(before)||before.detector||count_kind(before,personal::Kind::echo)!=1)return {};
    auto after=before;
    const auto at=std::find_if(after.items.begin(),after.items.end(),[](const auto& row){return row.kind==personal::Kind::echo;});
    if(at==after.items.end()||!echo_recipe::item(*at))return {};
    after.items.erase(at);return pending_inventory::managed_state(after)?std::optional<personal::State>{std::move(after)}:std::nullopt;
}
// Deliberately separate from world pickup (which may later admit passive
// equipment) and the typed story NPC handoff. No new input capability here.
inline bool box_supported(personal::Kind kind)noexcept{return supported(kind);}
// Exact actual before/after count alongside the transaction's native
// full-bag postcondition. Old H/G/F/B/N/V/M retain their prior receipts.
inline Outcome movement_receipt(const personal::State& after,personal::Kind kind,unsigned before,bool drop,bool box=false)noexcept{
    auto result=actual_receipt(Status::applied,after);
    if(result.status!=Status::applied||(!promotion_supported(kind)&&!(kind==personal::Kind::medusa&&!drop&&!box))||before>personal::capacity||(box&&(drop||!box_supported(kind))))return {Status::recovery};
    const auto now=count_kind(after,kind);
    if(drop?before!=now+1u:now!=before+1u)return {Status::recovery};
    if(kind==personal::Kind::antirad||food(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa){result.moved_kind=kind;result.moved_before=std::uint8_t(before);result.moved_drop=drop;result.moved_box=box;}
    return result;
}
inline bool valid(const Key& k){return promotion_supported(k.kind)&&k.registry&&k.entity&&k.id&&k.id!=UINT16_MAX&&k.birth.alive()&&k.bag.alive()&&!k.birth.same(k.bag);}
inline bool cookie(const Key& a,const Key& b){return a.registry==b.registry&&a.entity==b.entity&&a.id==b.id;}
inline bool same(const Key& a,const Key& b){return valid(a)&&valid(b)&&cookie(a,b)&&
    a.birth.same(b.birth)&&a.bag.same(b.bag)&&a.origin==b.origin&&a.kind==b.kind;}
// Receipt owns the former private unit's lifetime, NOT the CSE object: the
// stock ALife object registry becomes its sole CSE owner at adoption.
struct Promotion{Key key;personal::State after;lifetime::Owner birth;};
class Journal final {
    enum class Phase{idle,staging,awaiting,settling,fault};
    mutable std::mutex mutex_;Phase phase_=Phase::idle;
    std::optional<Key> key_;Clock::time_point deadline_{};
public:
    bool begin(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle||!valid(key))return false;
            key_=key;deadline_=now+std::chrono::seconds(8);phase_=Phase::staging;return true;}catch(...){return false;}
    }
    bool cancel(const Key& key)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::staging||!key_||!same(*key_,key))return false;
            key_.reset();phase_=Phase::idle;return true;}catch(...){return false;}
    }
    bool adopted(const Key& key)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::staging||!key_||!same(*key_,key))return false;
            phase_=Phase::awaiting;return true;}catch(...){return false;}
    }
    bool owns_awaiting(const Key& key)const noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);return phase_==Phase::awaiting&&key_&&same(*key_,key);}catch(...){return false;}
    }
    Status pending(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(!key_||!cookie(*key_,key))return Status::denied;
            if(phase_==Phase::fault)return Status::recovery;
            if(phase_!=Phase::awaiting)return Status::denied;
            if(!same(*key_,key)||now>=deadline_){phase_=Phase::fault;return Status::recovery;}
            return Status::pending;
        }catch(...){return Status::recovery;}
    }
    bool visible(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(phase_!=Phase::awaiting||!key_||!same(*key_,key)||now>=deadline_)return false;
            key_.reset();phase_=Phase::idle;return true;
        }catch(...){return false;}
    }
    // Distinct factory-drop escrow retains the public lock across the
    // actual protected private source retirement and total bag readback.
    // Legacy same-CSE promotion uses visible() instead; that birth already
    // belongs to the world, not a second private object.
    bool begin_escrow_retirement(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(phase_!=Phase::awaiting||!key_||!same(*key_,key)||now>=deadline_)return false;
            phase_=Phase::settling;return true;
        }catch(...){return false;}
    }
    bool finish_escrow_retirement(const Key& key,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);
            if(phase_!=Phase::settling||!key_||!cookie(*key_,key)||key_->birth.alive()||key.birth.alive()||
               !key_->birth.same_retirement_origin(key.birth)||!key_->bag.same(key.bag)||key_->origin!=key.origin||
               key_->kind!=key.kind||now>=deadline_)return false;
            key_.reset();phase_=Phase::idle;return true;
        }catch(...){return false;}
    }
    // A real native ALife unregister/removal revokes a pending exact birth,
    // before memory or server ID can be reused. Our private staging rollback
    // removes its own inserted row while Phase::staging, before adoption.
    void removing(const void* registry,std::uint16_t id)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if((phase_==Phase::awaiting||phase_==Phase::settling)&&key_&&key_->registry==registry&&key_->id==id)phase_=Phase::fault;}catch(...){}
    }
    void stock_transition(const void* registry,std::uint16_t id,const void* entity)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if((phase_==Phase::awaiting||phase_==Phase::settling)&&key_&&key_->registry==registry&&key_->id==id&&key_->entity==entity)phase_=Phase::fault;}catch(...){}
    }
    void registry_gone(const void* registry)noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle&&key_&&key_->registry==registry)phase_=Phase::fault;}catch(...){}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(mutex_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    // Read-only retirement witness. Idle is harmless; a live pending
    // transaction must name the exact other private bag and stay healthy.
    std::optional<bool> retirement_activity(const lifetime::Mark& bag,Clock::time_point now)const noexcept{
        try{std::lock_guard<std::mutex> l(mutex_);if(phase_==Phase::idle)return false;
            if(phase_!=Phase::fault&&key_&&key_->bag.same(bag)&&key_->birth.alive()&&now<deadline_)return true;
            return {};}catch(...){return {};}
    }
    // A public stock birth may already be visible but still has one exact
    // private source in escrow. Refuse ordinary host/NPC server ownership
    // on only that CSE until settlement. No ID-only denial, no new take,
    // and no permanent lock after the real public receipt becomes final.
    bool locked_public_take(std::uint16_t id,const void* entity)const noexcept{
        if(!id||id==UINT16_MAX||!entity)return false;
        try{std::lock_guard<std::mutex> l(mutex_);return phase_!=Phase::idle&&key_&&key_->id==id&&key_->entity==entity;}
        catch(...){return true;}
    }
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(mutex_);return phase_!=Phase::idle;}catch(...){return true;}}
    // Only actual native world shutdown/reload, never a request timeout,
    // dropped client or someone's attempt to submit a second action.
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(mutex_);key_.reset();phase_=Phase::idle;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}
}


namespace oxrmp::managed_supply::world_pickup {
using world_drop::Clock;using world_drop::Status;
// Passive novice outfit can be acquired only from a proved ordinary loose
// stock object. Existing drop and original NPC/box policies are unchanged.
inline bool supported(personal::Kind kind)noexcept{return world_drop::supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::weapon||kind==personal::Kind::ammo;}
// Source-specific actor0 inventory menu transfer permits only reviewed
// ordinary supplies, exact pristine passive Echo/Medusa/outfits, or one
// fully proved typed stock carrier/box. None for a jacket means the
// existing novice outfit recipe, never a generic alias for other suits.
inline bool host_transfer_supported(personal::Kind kind)noexcept{return world_drop::supported(kind)||kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::jacket||kind==personal::Kind::weapon||kind==personal::Kind::ammo;}
inline bool valid_host_transfer_outfit(personal::Kind kind,std::optional<personal::OutfitSection> outfit)noexcept{
    return !outfit||(kind==personal::Kind::jacket&&*outfit==personal::OutfitSection::sunrise);
}
struct HostTransferItem {
    personal::Kind kind{};std::optional<personal::OutfitSection> outfit{};
    std::optional<personal::Item> weapon{},ammo{};
    bool operator==(const HostTransferItem& other)const noexcept{return kind==other.kind&&outfit==other.outfit&&weapon==other.weapon&&ammo==other.ammo;}
    bool operator!=(const HostTransferItem& other)const noexcept{return !(*this==other);}
};
inline bool valid_host_transfer_item(const HostTransferItem& item)noexcept{
    return host_transfer_supported(item.kind)&&valid_host_transfer_outfit(item.kind,item.outfit)&&
        bool(item.weapon)==(item.kind==personal::Kind::weapon)&&bool(item.ammo)==(item.kind==personal::Kind::ammo)&&
        (!item.weapon||(item.weapon->kind==item.kind&&item.weapon->native_weapon&&!item.weapon->native_ammo&&!item.weapon->native_outfit&&pm_recipe::item(*item.weapon)))&&
        (!item.ammo||(item.ammo->kind==item.kind&&item.ammo->id&&item.ammo->native_ammo&&!item.ammo->native_weapon&&!item.ammo->native_outfit&&native_weapon::private_cartridge_index(*item.ammo->native_ammo)&&
            item.ammo->count&&item.ammo->count<=64&&item.ammo->condition==1000&&!item.ammo->rounds&&!item.ammo->condition_bits));
}
// A distinct dead-inventory source may yield proved passive native gear.
inline bool corpse_supported(personal::Kind kind)noexcept{return world_drop::supported(kind)||kind==personal::Kind::echo||kind==personal::Kind::jacket||kind==personal::Kind::medusa||kind==personal::Kind::weapon||kind==personal::Kind::ammo;}
// Native complete-container provider extends the old six-supply UI,
// not its legacy consuming/world-drop protocol or NPC hand-off domain.
inline bool box_gear_supported(personal::Kind kind)noexcept{return kind==personal::Kind::echo||kind==personal::Kind::jacket||kind==personal::Kind::medusa;}
inline bool box_typed_supported(personal::Kind kind)noexcept{return kind==personal::Kind::weapon||kind==personal::Kind::ammo;}
inline bool native_box_supported(personal::Kind kind)noexcept{return world_drop::box_supported(kind)||box_gear_supported(kind)||box_typed_supported(kind);}

// A box source is a real, ordinary registered stock parent; it is not a
// network ID or a publicly dropped object. Keep both native identities.
// The non-target children are part of the proof, not another bag. Their
// addresses are numeric identity witnesses only, reborrowed from the real
// stock registries by the native provider before every inspection.
// These are local-only readbacks, never a request type or transferable
// personal row. Unknown native items remain in the canonical container.
struct BoxChildState {
    std::string section;std::uint64_t class_id{};std::uint32_t graph{},condition{},server_condition{};
    std::vector<std::string> local_upgrades,server_upgrades;
    std::optional<std::array<std::uint32_t,4>> stock_counts;
    bool operator==(const BoxChildState& b)const noexcept{return section==b.section&&class_id==b.class_id&&graph==b.graph&&
        condition==b.condition&&server_condition==b.server_condition&&local_upgrades==b.local_upgrades&&server_upgrades==b.server_upgrades&&stock_counts==b.stock_counts;}
};
struct BoxChild {
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t spawned{};personal::Kind kind{};
    std::optional<BoxChildState> state; // mandatory for actual box children; corpse uses its independent HostRuck
    std::optional<personal::Item> native_item;bool native_alias{}; // actual exact supported stock value, never supplied by a peer
    bool operator==(const BoxChild& b)const noexcept{return object==b.object&&entity==b.entity&&id==b.id&&spawned==b.spawned&&kind==b.kind&&state==b.state&&native_item==b.native_item&&native_alias==b.native_alias;}
};
// This is an observed world container, not the recipient's private inventory.
// Bound per-frame work independently; never truncate a real stock roster.
inline constexpr std::size_t stock_box_capacity=256;
inline bool valid_typed_child(const BoxChild& c)noexcept{
    if(!box_typed_supported(c.kind))return !c.native_item&&!c.native_alias;
    return c.native_item&&valid_host_transfer_item({c.kind,{},c.kind==personal::Kind::weapon?c.native_item:std::nullopt,c.kind==personal::Kind::ammo?c.native_item:std::nullopt});
}
struct Box {
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t graph{},spawned{};
    std::vector<BoxChild> remaining{};
};
inline bool same(const Box& a,const Box& b)noexcept{return a.object==b.object&&a.entity==b.entity&&a.id==b.id&&a.graph==b.graph&&
    a.spawned==b.spawned&&a.remaining==b.remaining;}
inline bool valid(const Box& b)noexcept{
    if(!b.object||!b.entity||!b.id||b.id==UINT16_MAX||b.object==b.entity||b.remaining.size()>=stock_box_capacity)return false;
    std::uint16_t previous{};
    // Do not allocate inside this noexcept validator. Check uniqueness across both identity domains.
    std::array<const void*,2*stock_box_capacity> identities;std::size_t used=0;
    for(const auto& c:b.remaining){
        if(!c.object||!c.entity||c.object==c.entity||c.object==b.object||c.object==b.entity||c.entity==b.object||c.entity==b.entity||c.id<=previous||c.id==UINT16_MAX||c.id==b.id||
           (c.kind!=personal::Kind{}&&!native_box_supported(c.kind))||!valid_typed_child(c)||!c.state||c.state->section.empty()||
           c.state->section.size()>127||!c.state->class_id||c.state->condition>personal::max_condition_bits||
           c.state->server_condition>personal::max_condition_bits||c.state->local_upgrades.size()>32||c.state->server_upgrades.size()>32)return false;
        for(const auto& name:c.state->local_upgrades)if(name.empty()||name.size()>127)return false;
        for(const auto& name:c.state->server_upgrades)if(name.empty()||name.size()>127)return false;
        identities[used++]=c.object;identities[used++]=c.entity;
        previous=c.id;
    }
    const auto end=identities.begin()+used;
    std::sort(identities.begin(),end,std::less<const void*>{});
    return std::adjacent_find(identities.begin(),end)==end;
}
inline bool retained(const Box& b,std::uint16_t id)noexcept{
    const auto it=std::lower_bound(b.remaining.begin(),b.remaining.end(),id,[](const auto& child,auto value){return child.id<value;});
    return it!=b.remaining.end()&&it->id==id;
}
// A stock inventory-owner removal retains the complete original carried
// roster except for the single selected unit. The raw addresses are only
// identity witnesses; never dereferenced without independent registry read.
struct HostChild {
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t spawned{},condition{},server_condition{};
    std::uint8_t place{};std::uint16_t slot{};
    // Exact local and CSE quantities in the retained actor0 roster.
    // Unknown/non-stock objects stay identity-only; no inferred item grant.
    std::optional<std::array<std::uint32_t,4>> stock_counts{};
    bool operator==(const HostChild& b)const noexcept{return object==b.object&&entity==b.entity&&id==b.id&&spawned==b.spawned&&condition==b.condition&&server_condition==b.server_condition&&place==b.place&&slot==b.slot&&stock_counts==b.stock_counts;}
};
struct HostRuck {
    const void* object{};const void* entity{};std::uint32_t spawned{},money{},server_money{};
    std::vector<HostChild> remaining;
    std::uint16_t parent{};std::uint32_t graph{}; // actor0 or independently proved ordinary corpse owner
};
inline bool same_host_ruck(const HostRuck& a,const HostRuck& b){return a.object==b.object&&a.entity==b.entity&&a.spawned==b.spawned&&a.money==b.money&&a.server_money==b.server_money&&a.parent==b.parent&&a.graph==b.graph&&a.remaining==b.remaining;}
inline bool valid_host_ruck(const HostRuck& host)noexcept{
    if(!host.object||!host.entity||host.object==host.entity||host.parent==UINT16_MAX||host.remaining.size()>1024)return false;
    std::uint16_t previous{};
    for(const auto& item:host.remaining){
        if(!item.id||item.id==UINT16_MAX||item.id==host.parent||item.id<=previous||!item.object||!item.entity||item.object==item.entity||
           item.object==host.object||item.entity==host.entity)return false;
        previous=item.id;
    }
    return true;
}
inline bool retained(const HostRuck& host,std::uint16_t id)noexcept{
    const auto at=std::lower_bound(host.remaining.begin(),host.remaining.end(),id,[](const auto& row,auto value){return row.id<value;});
    return at!=host.remaining.end()&&at->id==id;
}
// Exact original anomaly-controller roster for one loose public artefact.
// Local native identities are retained only by this removal journal, never
// serialized, supplied by a guest, or assigned to a replacement item.
struct AnomalyRow {
    std::uint16_t id{};std::uint8_t point{};std::string way;
    bool operator==(const AnomalyRow& other)const noexcept{return id==other.id&&point==other.point&&way==other.way;}
};
enum class PdaLevel:std::uint8_t {zaton=1,jupiter,pripyat};
// Exact original five scanner rows, not public markers invented from the
// artifact ID. Every enabled Jupiter row needs independent native map proof.
struct AnomalyPda {
    const void* table{};std::array<const void*,5> rows{};
    PdaLevel level{};bool scanner_reward{};std::uint8_t placed{},enabled{},desired{};
    std::array<std::uint8_t,5> order{{0,1,2,3,4}}; // observed raw stock iteration order
    bool same_layout(const AnomalyPda& b)const noexcept{return table==b.table&&rows==b.rows&&level==b.level&&scanner_reward==b.scanner_reward&&placed==b.placed&&order==b.order;}
    bool operator==(const AnomalyPda& b)const noexcept{return same_layout(b)&&enabled==b.enabled&&desired==b.desired;}
};
inline bool valid(const AnomalyPda& p)noexcept{
    if(!p.table||p.level<PdaLevel::zaton||p.level>PdaLevel::pripyat||p.placed>31||p.enabled>31||
       p.desired!=(p.enabled|(p.scanner_reward?p.placed:0u)))return false;
    unsigned seen=0;for(auto i:p.order){if(i>=5||(seen&(1u<<i)))return false;seen|=1u<<i;}
    for(std::size_t n=0;n<p.rows.size();++n){if(!p.rows[n]||p.rows[n]==p.table)return false;
        for(std::size_t j=0;j<n;++j)if(p.rows[n]==p.rows[j])return false;}
    return true;
}
struct AnomalyMarkerRow{
    const void* marker{};std::uint16_t object{};std::string type,owner;
    bool actual{},serializable{},user_defined{};
    bool operator==(const AnomalyMarkerRow& b)const noexcept{return marker==b.marker&&object==b.object&&type==b.type&&owner==b.owner&&
        actual==b.actual&&serializable==b.serializable&&user_defined==b.user_defined;}
};
struct AnomalyTaskLink{
    const void* task{};unsigned objective{};const void* marker{};
    bool operator==(const AnomalyTaskLink& b)const noexcept{return task==b.task&&objective==b.objective&&marker==b.marker;}
};
// One exact original primary-object marker, including the stock missing
// marker creation case. The complete
// native map registry and actual game task backlinks stay private to this
// stock transaction. No client names, hints, map paths or IDs are inputs.
struct AnomalyMap{
    const void* manager{};const void* registry{};const void* task_rows{};
    const void* entity{};const void* marker{};const void* recipe{};const void* story_registry{};
    std::uint16_t object{};bool serializable{};std::string hint;
    std::vector<AnomalyMarkerRow> roster;std::vector<const void*> deferred;std::vector<AnomalyTaskLink> tasks;
    bool operator==(const AnomalyMap& b)const noexcept{return manager==b.manager&&registry==b.registry&&task_rows==b.task_rows&&entity==b.entity&&marker==b.marker&&
        recipe==b.recipe&&story_registry==b.story_registry&&object==b.object&&serializable==b.serializable&&hint==b.hint&&roster==b.roster&&deferred==b.deferred&&tasks==b.tasks;}
};
inline bool valid(const AnomalyMap& m)noexcept{
    try{
        if(!m.manager||!m.registry||!m.task_rows||!m.entity||!m.recipe||!m.story_registry||!m.object||m.object==UINT16_MAX||
           m.hint.empty()||m.hint.size()>4096||m.hint.find('\0')!=std::string::npos||m.roster.size()>8192||m.deferred.size()>8192||m.tasks.size()>8192)return false;
        std::set<const void*> identities;unsigned found=0;
        for(const auto& row:m.roster){if(!row.marker||row.type.empty()||row.type.size()>128||row.owner.size()>128||!identities.insert(row.marker).second)return false;
            if((m.marker&&row.marker==m.marker)||(row.object==m.object&&row.type=="primary_object")){
                if(row.marker!=m.marker||row.object!=m.object||row.type!="primary_object"||!row.owner.empty()||!row.actual||row.user_defined||row.serializable!=m.serializable)return false;++found;}}
        for(const auto* row:m.deferred)if(!row||!identities.insert(row).second)return false;
        std::set<std::pair<const void*,unsigned>> seen;for(const auto& task:m.tasks)if(!task.task||(m.marker&&task.marker==m.marker)||!seen.emplace(task.task,task.objective).second)return false;
        return found==(m.marker?1u:0u);
    }catch(...){return false;}
}
// Each original scanner must refer to its own current anomaly binder or an
// exact absent raw db entry (the original no-artifact branch). Ordered rows
// describe the projected remaining artifacts, excluding only the selected
// public ID. Complete real native identities stay private to the journal.
struct ScannerArt {
    AnomalyRow row;const void* entity{};std::string section;
    bool operator==(const ScannerArt& b)const noexcept{return row==b.row&&entity==b.entity&&section==b.section;}
};
struct ScannerZone {
    const void* db{};std::string name;
    const void* object{};const void* entity{};const void* binder{};const void* fields{};const void* ways{};const void* points{};
    std::uint16_t zone{};std::uint32_t spawned{};std::vector<ScannerArt> remaining;
    bool operator==(const ScannerZone& b)const noexcept{return db==b.db&&name==b.name&&object==b.object&&entity==b.entity&&binder==b.binder&&fields==b.fields&&ways==b.ways&&points==b.points&&zone==b.zone&&spawned==b.spawned&&remaining==b.remaining;}
};
inline bool valid(const ScannerZone& z,std::uint16_t target)noexcept{
    try{
        if(!z.db||z.name.empty()||z.name.size()>128||z.name.find('\0')!=std::string::npos||z.remaining.size()>64)return false;
        const std::array<const void*,6> identities{z.object,z.entity,z.binder,z.fields,z.ways,z.points};
        if(!z.zone)return !z.spawned&&z.remaining.empty()&&std::none_of(identities.begin(),identities.end(),[](auto p){return p!=nullptr;});
        if(z.zone==UINT16_MAX||z.zone==target)return false;
        std::set<const void*> owner{z.db};for(auto p:identities)if(!p||!owner.insert(p).second)return false;
        std::set<std::uint16_t> ids;std::set<const void*> items;
        for(const auto& item:z.remaining){const auto& r=item.row;
            if(!item.entity||!items.insert(item.entity).second||!r.id||r.id==UINT16_MAX||r.id==z.zone||r.id==target||!ids.insert(r.id).second||
               r.way.empty()||r.way.size()>128||r.way.find('\0')!=std::string::npos||item.section.empty()||item.section.size()>128||
               item.section.find('\0')!=std::string::npos)return false;}
        return true;
    }catch(...){return false;}
}
struct AnomalyScanner {
    std::uint8_t row{};ScannerZone zone;AnomalyMap map;
    bool operator==(const AnomalyScanner& b)const noexcept{return row==b.row&&zone==b.zone&&map==b.map;}
};
inline bool same_map_roster(const AnomalyMap& a,const AnomalyMap& b)noexcept{
    return a.manager==b.manager&&a.registry==b.registry&&a.task_rows==b.task_rows&&a.recipe==b.recipe&&
        a.story_registry==b.story_registry&&a.roster==b.roster&&a.deferred==b.deferred&&a.tasks==b.tasks;
}
struct AnomalySource {
    const void* vm{};const void* zone_object{};const void* zone_entity{};const void* binder{};
    const void* global_ways{};const void* global_points{};const void* parents{};const void* fields{};
    const void* local_ways{};const void* local_points{};
    std::uint16_t zone{};std::uint32_t spawned{};std::vector<AnomalyRow> roster;std::optional<AnomalyPda> pda;std::vector<AnomalyScanner> scanners;
    bool same_owner(const AnomalySource& b)const noexcept{
        return vm==b.vm&&zone_object==b.zone_object&&zone_entity==b.zone_entity&&binder==b.binder&&global_ways==b.global_ways&&
            global_points==b.global_points&&parents==b.parents&&fields==b.fields&&local_ways==b.local_ways&&local_points==b.local_points&&zone==b.zone&&spawned==b.spawned;
    }
};
inline bool valid(const AnomalySource& source,std::uint16_t target)noexcept{
    const std::array<const void*,10> identities{source.vm,source.zone_object,source.zone_entity,source.binder,
        source.global_ways,source.global_points,source.parents,source.fields,source.local_ways,source.local_points};
    const auto need_map=source.pda&&source.pda->level==PdaLevel::jupiter?source.pda->desired:0u;
    if(source.scanners.size()>5||(!need_map&&!source.scanners.empty())||(source.pda&&!valid(*source.pda)))return false;
    unsigned scanner_seen=0,next=0,removed=0,created=0;
    for(const auto& scanner:source.scanners){
        if(!source.pda||scanner.row>=5||(scanner_seen&(1u<<scanner.row))||!(need_map&(1u<<scanner.row))||
           !valid(scanner.zone,target)||!valid(scanner.map))return false;
        while(next<5&&!(need_map&(1u<<source.pda->order[next])))++next;
        if(next>=5||source.pda->order[next++]!=scanner.row)return false;
        if(scanner.zone.zone==source.zone&&(scanner.zone.object!=source.zone_object||scanner.zone.entity!=source.zone_entity||
           scanner.zone.binder!=source.binder||scanner.zone.fields!=source.fields||scanner.zone.ways!=source.local_ways||
           scanner.zone.points!=source.local_points||scanner.zone.spawned!=source.spawned))return false;
        if(scanner.zone.zone==source.zone){
            unsigned count=0;for(const auto& row:source.roster)if(row.id!=target){
                if(std::count_if(scanner.zone.remaining.begin(),scanner.zone.remaining.end(),[&](const auto& a){return a.row==row;})!=1)return false;
                ++count;}
            if(scanner.zone.remaining.size()!=count)return false;
        }
        if(scanner.map.marker)++removed;else ++created;
        if(removed>8192-scanner.map.deferred.size()||created>8192-scanner.map.roster.size())return false;
        for(const auto& prior:source.scanners){if(&prior==&scanner)break;
            if(!same_map_roster(prior.map,scanner.map)||prior.map.object==scanner.map.object||prior.map.entity==scanner.map.entity||
               (scanner.map.marker&&prior.map.marker==scanner.map.marker)||prior.zone.db!=scanner.zone.db||prior.zone.name==scanner.zone.name||
               (scanner.zone.zone&&prior.zone.zone==scanner.zone.zone))return false;
            for(const auto& a:prior.zone.remaining)for(const auto& b:scanner.zone.remaining)
                if(a.row.id==b.row.id||a.entity==b.entity)return false;}
        scanner_seen|=1u<<scanner.row;
    }
    if(scanner_seen!=need_map)return false;
    if(!source.zone||source.zone==UINT16_MAX||source.zone==target||source.roster.size()>64||(source.pda&&!valid(*source.pda))||
       std::any_of(identities.begin(),identities.end(),[](const auto* p){return p==nullptr;}))return false;
    for(std::size_t n=0;n<identities.size();++n)for(std::size_t j=0;j<n;++j)if(identities[n]==identities[j])return false;
    std::uint16_t prior=0;unsigned found=0;
    for(const auto& row:source.roster){if(!row.id||row.id==UINT16_MAX||row.id<=prior||row.id==source.zone||row.way.empty()||row.way.size()>128||row.way.find('\0')!=std::string::npos)return false;
        prior=row.id;if(row.id==target)++found;}
    return target?found==1:true;
}
// Exact ordinary native source + private destination. No network target.
struct Key {
    const void* scene{};const void* server{};const void* registry{};
    const void* object{};const void* entity{};std::uint16_t id{};std::uint32_t graph{};
    lifetime::Mark bag;std::uint64_t serial{};personal::Kind kind=personal::Kind::medkit;
    std::optional<Box> box{};
    // Exact already-proved original CoP public gear script wrapper. Retain
    // this before the CSE disappears, not a later mutable installed class.
    bool cop_gear_alias{};
    std::shared_ptr<const HostRuck> host_ruck; // independent immutable original source roster
    std::optional<personal::Item> weapon{}; // actual loose native source value, id is a placeholder not a NETID
    std::optional<personal::OutfitSection> outfit{}; // exact closed actual native original stock section
    std::optional<personal::Item> ammo{}; // actual native loose stock box/count, not peer input
    std::shared_ptr<const AnomalySource> anomaly; // original actual loose artefact controller only
};
inline bool same(const Key& a,const Key& b)noexcept{return a.serial&&a.serial==b.serial&&a.scene==b.scene&&a.server==b.server&&
    a.registry==b.registry&&a.object==b.object&&a.entity==b.entity&&a.id==b.id&&a.graph==b.graph&&a.kind==b.kind&&a.bag.same(b.bag)&&a.cop_gear_alias==b.cop_gear_alias&&a.host_ruck==b.host_ruck&&a.anomaly==b.anomaly&&a.weapon==b.weapon&&a.ammo==b.ammo&&a.outfit==b.outfit&&bool(a.box)==bool(b.box)&&(!a.box||same(*a.box,*b.box));}
// Only a single pristine closed ordinary supply, selected by an explicit typed
// action. Stable logical stack IDs, no change to currency or health.
inline std::optional<personal::State> project(const personal::State& before,personal::Kind kind=personal::Kind::medkit,const std::optional<personal::Item>& weapon={},std::optional<personal::OutfitSection> outfit={},const std::optional<personal::Item>& ammo={}){
    if(outfit&&(kind!=personal::Kind::jacket||*outfit!=personal::OutfitSection::sunrise))return {};
    if(!supported(kind)||!pending_inventory::managed_state(before)||bool(weapon)!=(kind==personal::Kind::weapon)||bool(ammo)!=(kind==personal::Kind::ammo))return {};
    if(weapon&&(!pm_recipe::item(*weapon)||weapon->kind!=kind||!weapon->native_weapon||
       std::count_if(before.items.begin(),before.items.end(),[](const auto& row){return personal::weapon_kind(row.kind); })>=native_weapon::max_private_sidearms))return {};
    if(ammo&&(ammo->kind!=kind||!ammo->native_ammo||!native_weapon::private_cartridge_index(*ammo->native_ammo)||
       !ammo->count||ammo->count>64||ammo->condition!=1000||ammo->rounds||ammo->condition_bits||
       std::any_of(before.items.begin(),before.items.end(),[&](const auto& row){return personal::ammo_kind(row.kind)&&personal::ammo_type(row)==personal::ammo_type(*ammo);})))return {};
    const auto n=pending_inventory::managed_carry_units(before);
    if(n>=personal::capacity)return {};
    auto next=before;
    for(auto& row:next.items)if(!weapon&&!ammo&&row.kind==kind){if(kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa)return {}; ++row.count;return next;}
    for(std::uint16_t id=1;id<=personal::capacity;++id){
        auto at=std::lower_bound(next.items.begin(),next.items.end(),id,[](const auto& row,auto value){return row.id<value;});
        if(at==next.items.end()||at->id!=id){
            auto row=weapon.value_or(ammo.value_or(personal::Item{id,kind,1,1000,0}));row.id=id;
            if(outfit){row.native_outfit=outfit;if(!personal::exact_jacket_condition(row,1.f))return {};}
            next.items.insert(at,row);
            return pending_inventory::managed_state(next)?std::optional<personal::State>{next}:std::nullopt;}
    }return {};
}
inline std::optional<personal::State> project(const personal::State& before,const Key& key){return project(before,key.kind,key.weapon,key.outfit,key.ammo);}
// A separate exact native ruck-acquisition lane can preserve the equipped
// outfit and belt. Only ordinary stock supplies or one closed typed
// weapon/box may enter that ruck. The old passive projection, worn outfit,
// detector/artefact, drop and script ownership paths remain untouched.
inline bool closed_ruck_pickup(personal::Kind kind)noexcept{
    return world_drop::supported(kind)||box_typed_supported(kind);
}
inline std::optional<personal::State> project_ruck_pickup(const personal::State& before,personal::Kind kind,
        const std::optional<personal::Item>& weapon={},std::optional<personal::OutfitSection> outfit={},const std::optional<personal::Item>& ammo={}){
    if(!before.native_worn)return project(before,kind,weapon,outfit,ammo);
    if(!closed_ruck_pickup(kind)||outfit||!pending_inventory::managed_worn_checkpoint_state(before))return {};
    // The existing recipe/limit projection sees an unchanging value-only
    // bag. Copy ONLY its new item list back into the exact equipped state;
    // no disposition, physiology, money or native worn witness is reset.
    auto passive=before;passive.outfit=0;passive.native_worn.reset();passive.belt=0;
    auto projected=project(passive,kind,weapon,outfit,ammo);if(!projected)return {};
    auto result=before;result.items=std::move(projected->items);
    return pending_inventory::managed_worn_checkpoint_state(result)?std::optional<personal::State>{std::move(result)}:std::nullopt;
}
inline std::optional<personal::State> project_ruck_pickup(const personal::State& before,const Key& key){
    return project_ruck_pickup(before,key.kind,key.weapon,key.outfit,key.ammo);
}

// Private stock gifts transfer ONE complete physical child, including
// the exact entire remaining contents of a reserve box. A destination
// uses a fresh logical row (never a stack/replacement or native NETID).
inline std::optional<personal::State> project_private_stock_gift(const personal::State& before,const personal::Item& exact){
    if(!remote_native_gift::private_stock_row(exact)||!pending_inventory::managed_checkpoint_state(before)||
       pending_inventory::managed_carry_units(before)>=personal::capacity)return {};
    auto next=before;
    for(std::uint16_t id=1;id<=personal::capacity;++id){
        const auto at=std::lower_bound(next.items.begin(),next.items.end(),id,[](const auto& row,auto value){return row.id<value;});
        if(at!=next.items.end()&&at->id==id)continue;
        auto arrival=exact;arrival.id=id;next.items.insert(at,arrival);
        // Includes max carrier count, one legacy PM and no duplicate
        // physical ammo boxes of the same original cartridge section.
        return pending_inventory::managed_checkpoint_state(next)?std::optional<personal::State>{std::move(next)}:std::nullopt;
    }
    return {};
}
inline std::optional<personal::State> debit_private_stock_gift(const personal::State& before,std::uint16_t logical){
    if(!logical||!pending_inventory::managed_checkpoint_state(before)||
       logical==before.hand||logical==before.outfit||logical==before.detector||logical==before.belt)return {};
    auto out=before;const auto at=std::find_if(out.items.begin(),out.items.end(),[&](const auto& row){return row.id==logical;});
    if(at==out.items.end()||!remote_native_gift::private_stock_row(*at))return {};
    out.items.erase(at);
    return pending_inventory::managed_checkpoint_state(out)?std::optional<personal::State>{std::move(out)}:std::nullopt;
}
inline const personal::Item* received_private_stock_gift(const personal::State& before,const personal::State& after,const personal::Item& exact)noexcept{
    const personal::Item* result=nullptr;
    for(const auto& item:after.items)if(std::none_of(before.items.begin(),before.items.end(),[&](const auto& prior){return prior.id==item.id;})){
        auto restored=item;restored.id=exact.id;
        if(result||!(restored==exact))return nullptr;
        result=&item;
    }
    return result;
}
// A PRIVATE gift is an in-ruck edit between two already proven live
// owners, never a public pickup or new world item. Legitimate active slots
// need not be emptied first. The exact physiology, wallet, held/outfit/
// detector/belt rows, native worn fingerprint and belt clock stay unchanged.
inline bool private_supply_row(const personal::Item& row)noexcept{
    return row.id&&row.count&&remote_native_gift::ordinary_supply(row.kind)&&row.condition==1000&&!row.rounds&&
        !row.condition_bits&&!row.native_weapon&&!row.native_outfit&&!row.native_ammo;
}
inline bool private_gear_row(const personal::Item& row)noexcept{
    if(row.native_weapon||row.native_ammo||(row.kind!=personal::Kind::jacket&&row.native_outfit))return false;
    return row.kind==personal::Kind::jacket?jacket_recipe::owned_item(row):
        row.kind==personal::Kind::echo?echo_recipe::item(row):row.kind==personal::Kind::medusa&&medusa_recipe::item(row);
}
inline std::optional<personal::State> debit_private_gift(const personal::State& before,std::uint16_t logical){
    if(!logical||!pending_inventory::managed_checkpoint_state(before)||
       logical==before.hand||logical==before.outfit||logical==before.detector||logical==before.belt)return {};
    auto out=before;const auto at=std::find_if(out.items.begin(),out.items.end(),[&](const auto& row){return row.id==logical;});
    if(at==out.items.end())return {};
    if(remote_native_gift::private_stock_item(at->kind))return debit_private_stock_gift(before,logical);
    if(!private_supply_row(*at)&&!private_gear_row(*at))return {};
    if(!--at->count)out.items.erase(at);
    return pending_inventory::managed_checkpoint_state(out)?std::optional<personal::State>{std::move(out)}:std::nullopt;
}
inline std::optional<personal::State> project_gift(const personal::State& before,const personal::Item& exact){
    if(remote_native_gift::private_stock_item(exact.kind))return project_private_stock_gift(before,exact);
    const bool supply=private_supply_row(exact);
    if((!supply&&!private_gear_row(exact))||!pending_inventory::managed_checkpoint_state(before)||
       pending_inventory::managed_carry_units(before)>=personal::capacity)return {};
    auto next=before;
    for(auto& row:next.items)if(row.kind==exact.kind){
        if(!supply||!private_supply_row(row))return {}; // never replace an existing passive or equipped gear row
        ++row.count;
        return pending_inventory::managed_checkpoint_state(next)?std::optional<personal::State>{std::move(next)}:std::nullopt;
    }
    for(std::uint16_t id=1;id<=personal::capacity;++id){
        const auto at=std::lower_bound(next.items.begin(),next.items.end(),id,[](const auto& row,auto value){return row.id<value;});
        if(at!=next.items.end()&&at->id==id)continue;
        auto arrival=exact;arrival.id=id;arrival.count=1;
        next.items.insert(at,arrival);
        return pending_inventory::managed_checkpoint_state(next)?std::optional<personal::State>{std::move(next)}:std::nullopt;
    }
    return {};
}

// A generic weapon is a new independent physical row, NOT a stack or an
// overwrite of an existing legacy PM. Resolve the exact newly allocated ID
// solely from the proved complete before/after projection.
inline const personal::Item* acquired_weapon(const personal::State& before,const personal::State& next){
    const personal::Item* row=nullptr;
    for(const auto& item:next.items)if(item.kind==personal::Kind::weapon&&
        std::none_of(before.items.begin(),before.items.end(),[&](const auto& old){return old.id==item.id;})){
        if(row)return nullptr;row=&item;
    }
    return row;
}
inline const personal::Item* acquired_ammo(const personal::State& before,const personal::State& next){
    const personal::Item* row=nullptr;
    for(const auto& item:next.items)if(item.kind==personal::Kind::ammo&&std::none_of(before.items.begin(),before.items.end(),[&](const auto& old){return old.id==item.id;})){
        if(row)return nullptr;row=&item;}
    return row;
}
class Journal final {
    enum class Phase{idle,requesting,waiting,ready,crediting,fault};
    mutable std::mutex m_;Phase phase_=Phase::idle;Key key_{};std::uint64_t serial_{};
    Clock::time_point deadline_{};bool registry_removed_{},local_destroyed_{},box_detached_{},host_detached_{},anomaly_taken_{},anomaly_retired_{};
    bool matches(const Key& k)const noexcept{return same(key_,k);}
    bool fresh(Clock::time_point t)const noexcept{return key_.bag.alive()&&t<deadline_;}
    std::optional<Key> start(Key k,Clock::time_point t){
        if(phase_!=Phase::idle||!supported(k.kind)||(k.anomaly&&(k.kind!=personal::Kind::medusa||k.box||k.host_ruck||!k.anomaly->pda||!valid(*k.anomaly,k.id)))||(k.outfit&&(k.kind!=personal::Kind::jacket||*k.outfit!=personal::OutfitSection::sunrise))||bool(k.weapon)!=(k.kind==personal::Kind::weapon)||(k.weapon&&(!pm_recipe::item(*k.weapon)||!k.weapon->native_weapon||k.weapon->kind!=k.kind))||
           bool(k.ammo)!=(k.kind==personal::Kind::ammo)||(k.ammo&&(k.ammo->kind!=k.kind||!k.ammo->native_ammo||!native_weapon::private_cartridge_index(*k.ammo->native_ammo)||!k.ammo->count||k.ammo->count>64||k.ammo->condition!=1000||k.ammo->rounds||k.ammo->condition_bits))||
           (k.cop_gear_alias&&(k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::echo&&k.kind!=personal::Kind::weapon&&k.kind!=personal::Kind::ammo))||!k.scene||!k.server||!k.registry||!k.object||!k.entity||
           !k.id||k.id==UINT16_MAX||!k.bag.alive()||serial_==UINT64_MAX)return {};
        k.serial=++serial_;key_=k;deadline_=t+std::chrono::seconds(8);phase_=Phase::requesting;
        registry_removed_=local_destroyed_=false;box_detached_=host_detached_=anomaly_taken_=anomaly_retired_=false;return key_;
    }
public:
    std::optional<Key> begin(Key k,lifetime::Mark placement,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(k.box||k.host_ruck||!placement.alive()||k.bag.same(placement))return {};return start(k,t);}catch(...){return {};}
    }
    // The local native box provider has a parent/child proof instead of a
    // public ground placement birth. A distinct transaction is never allowed
    // to reinterpret ordinary pickup as a box extraction.
    std::optional<Key> begin_box(Key k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!native_box_supported(k.kind)||!valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})||k.host_ruck||k.anomaly||
               (k.kind==personal::Kind::jacket?k.outfit!=personal::OutfitSection::sunrise:bool(k.outfit))||
               (k.cop_gear_alias&&k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::echo&&!box_typed_supported(k.kind))||!k.box||!valid(*k.box)||k.box->id==k.id||k.box->object==k.object||k.box->entity==k.entity||retained(*k.box,k.id))return {};
            for(const auto& child:k.box->remaining)if(child.object==k.object||child.object==k.entity||child.entity==k.object||child.entity==k.entity)return {};
            return start(k,t);}catch(...){return {};}
    }
    std::optional<Key> begin_host_ruck(Key k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);
            if(!host_transfer_supported(k.kind)||(k.cop_gear_alias&&k.kind!=personal::Kind::echo&&k.kind!=personal::Kind::jacket&&k.kind!=personal::Kind::weapon&&k.kind!=personal::Kind::ammo)||
               !valid_host_transfer_outfit(k.kind,k.outfit)||!valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})||k.box||!k.host_ruck||k.host_ruck->parent||!valid_host_ruck(*k.host_ruck)||
               retained(*k.host_ruck,k.id)||k.object==k.host_ruck->object||k.entity==k.host_ruck->entity)return {};
            return start(k,t);
        }catch(...){return {};}
    }
    std::optional<Key> begin_corpse_ruck(Key k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);
            if(!corpse_supported(k.kind)||!valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})||(k.cop_gear_alias&&k.kind!=personal::Kind::echo&&k.kind!=personal::Kind::jacket&&!box_typed_supported(k.kind))||
               (k.kind==personal::Kind::jacket&&k.outfit!=personal::OutfitSection::sunrise)||k.box||!k.host_ruck||!k.host_ruck->parent||
               !valid_host_ruck(*k.host_ruck)||k.id==k.host_ruck->parent||retained(*k.host_ruck,k.id)||
               k.object==k.host_ruck->object||k.entity==k.host_ruck->entity)return {};
            return start(k,t);
        }catch(...){return {};}
    }
    bool corpse_locked(const void* scene,std::uint16_t id,const void* object)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);return phase_!=Phase::idle&&key_.host_ruck&&key_.host_ruck->parent&&
            key_.scene==scene&&key_.host_ruck->parent==id&&key_.host_ruck->object==object;}catch(...){return true;}
    }
    std::optional<Key> pending_host_ruck(const void* scene,std::uint16_t id)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.host_ruck&&key_.scene==scene&&key_.id==id)return key_;return {};}catch(...){return {};}
    }
    bool host_detach(const Key& k,bool exact,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(!key_.host_ruck||(phase_!=Phase::requesting&&phase_!=Phase::waiting)||!registry_removed_||host_detached_||!fresh(t)||!exact){phase_=Phase::fault;return false;}
            host_detached_=true;return true;
        }catch(...){return false;}
    }
    bool host_detached(const Key& k)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);return matches(k)&&key_.host_ruck&&host_detached_;}catch(...){return false;}
    }
    std::optional<Key> pending_box(const void* scene,std::uint16_t id)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.box&&key_.scene==scene&&key_.id==id)return key_;return {};}catch(...){return {};}
    }
    bool box_locked(const void* scene,std::uint16_t id,const void* object)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);return phase_!=Phase::idle&&key_.box&&key_.scene==scene&&key_.box->id==id&&key_.box->object==object;}catch(...){return true;}
    }
    // Distinct exact stock-script settlement. Actual source count/path
    // must be paid before stock native removal, then the obsolete parent
    // row is retired only after both native removal callbacks completed.
    bool anomaly_taken(const Key& k,bool exact,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(!key_.anomaly||phase_!=Phase::requesting||registry_removed_||anomaly_taken_||!fresh(t)||!exact){phase_=Phase::fault;return false;}
            anomaly_taken_=true;return true;
        }catch(...){return false;}
    }
    bool anomaly_removal_ready(const Key& k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);return matches(k)&&key_.anomaly&&phase_==Phase::waiting&&
            anomaly_taken_&&!anomaly_retired_&&registry_removed_&&local_destroyed_&&fresh(t);}
        catch(...){return false;}
    }
    bool anomaly_retired(const Key& k,bool exact,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(!key_.anomaly||phase_!=Phase::waiting||!anomaly_taken_||anomaly_retired_||!registry_removed_||!local_destroyed_||!fresh(t)||!exact){phase_=Phase::fault;return false;}
            anomaly_retired_=true;return true;
        }catch(...){return false;}
    }
    void removing(const void* registry,std::uint16_t id)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle||key_.registry!=registry)return;
            if((key_.anomaly&&key_.anomaly->zone==id)||(key_.host_ruck&&(key_.host_ruck->parent==id||retained(*key_.host_ruck,id)))||(key_.box&&(key_.box->id==id||retained(*key_.box,id)))){phase_=Phase::fault;return;}if(key_.id!=id)return;
            if(phase_!=Phase::requesting||registry_removed_||(key_.anomaly&&!anomaly_taken_))phase_=Phase::fault;else registry_removed_=true;}catch(...){}
    }
    // Called at the real CGameObject::net_Destroy edge, not its request.
    void destroying(const void* scene,std::uint16_t id,const void* object)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle||key_.scene!=scene)return;
            if((key_.anomaly&&key_.anomaly->zone==id)||(key_.host_ruck&&(key_.host_ruck->parent==id||retained(*key_.host_ruck,id)))||(key_.box&&(key_.box->id==id||retained(*key_.box,id)))){phase_=Phase::fault;return;}if(key_.id!=id)return;
            if((phase_!=Phase::requesting&&phase_!=Phase::waiting)||key_.object!=object||!registry_removed_||local_destroyed_||(key_.host_ruck&&!host_detached_)||(key_.box&&!box_detached_))phase_=Phase::fault;
            else local_destroyed_=true;}catch(...){}
    }
    // Real native parent identities, including actor0 and canonical NPC
    // owners. Even a formerly unknown item entering/leaving a locked
    // source invalidates the immutable custody audit, not just a known ID.
    void parent_changing(const void* scene,std::uint16_t id,const void* from_parent=nullptr,const void* to_parent=nullptr)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.scene==scene&&(key_.id==id||(key_.host_ruck&&
            (key_.host_ruck->parent==id||retained(*key_.host_ruck,id)||key_.host_ruck->object==from_parent||key_.host_ruck->object==to_parent))||(key_.box&&
            (key_.box->id==id||retained(*key_.box,id)||key_.box->object==from_parent||key_.box->object==to_parent))))phase_=Phase::fault;}catch(...){}
    }
    // Only the native stock just-before-destroy reject, after exact server
    // deletion and local box roster erase, can consume this one detach edge.
    bool box_detach(const Key& k,bool exact,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(!key_.box||(phase_!=Phase::requesting&&phase_!=Phase::waiting)||!registry_removed_||box_detached_||!fresh(t)||!exact){phase_=Phase::fault;return false;}
            box_detached_=true;return true;}catch(...){return false;}
    }
    bool detached(const Key& k)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);return matches(k)&&key_.box&&box_detached_;}catch(...){return false;}
    }
    void registry_gone(const void* registry)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&key_.registry==registry)phase_=Phase::fault;}catch(...){}
    }
    // Direct local CLevel::Send completes stock server destroy in the same
    // call; asynchronous server absence alone is never sufficient.
    bool server_returned(const Key& k,bool absent,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return false;
            if(phase_!=Phase::requesting||!registry_removed_||(key_.anomaly&&!anomaly_taken_)||!absent||!fresh(t)){phase_=Phase::fault;return false;}
            phase_=Phase::waiting;return true;}catch(...){return false;}
    }
    Status state(const Key& k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k))return Status::denied;
            if(!fresh(t))phase_=Phase::fault;
            return phase_==Phase::fault?Status::recovery:Status::pending;}catch(...){return Status::recovery;}
    }
    bool complete_removal(const Key& k,bool absent,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::waiting||!fresh(t)||!local_destroyed_||(key_.host_ruck&&!host_detached_)||(key_.box&&!box_detached_)||(key_.anomaly&&(!anomaly_taken_||!anomaly_retired_))||!absent)return false;
            phase_=Phase::ready;return true;}catch(...){return false;}
    }
    bool claim(const Key& k,const lifetime::Mark& bag,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::ready||!bag.same(key_.bag)||!fresh(t))return false;
            phase_=Phase::crediting;return true;}catch(...){return false;}
    }
    bool credited(const Key& k,Clock::time_point t)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(!matches(k)||phase_!=Phase::crediting||!fresh(t))return false;
            key_={};phase_=Phase::idle;return true;}catch(...){return false;}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    std::optional<bool> retirement_activity(const lifetime::Mark& bag,Clock::time_point now)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle)return false;
            if(phase_!=Phase::fault&&key_.bag.same(bag)&&fresh(now))return true;
            return {};}catch(...){return {};}
    }
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(m_);return phase_!=Phase::idle;}catch(...){return true;}}
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(m_);key_={};phase_=Phase::idle;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}
}


namespace oxrmp::managed_supply::npc_handoff {
using world_drop::Clock;using world_drop::Status;
// Exact original story recipient, independently registered stock NPC. The
// adjusted IGameObject address is used only for the native parent-change hook.
struct Receiver{const void* scene{};const void* server{};const void* registry{};
    const void* object{};const void* parent{};const void* entity{};std::uint16_t id{};std::uint32_t story{};};
inline bool same(const Receiver& a,const Receiver& b)noexcept{return a.scene==b.scene&&a.server==b.server&&a.registry==b.registry&&
    a.object==b.object&&a.parent==b.parent&&a.entity==b.entity&&a.id==b.id&&a.story==b.story;}
struct Ticket{Receiver receiver;const void* entity{};std::uint16_t id{};lifetime::Mark birth,bag;personal::Kind kind=personal::Kind::medkit;std::uint64_t serial{};};
inline bool same(const Ticket& a,const Ticket& b)noexcept{return a.serial&&a.serial==b.serial&&same(a.receiver,b.receiver)&&a.entity==b.entity&&
    a.id==b.id&&a.kind==b.kind&&a.birth.same(b.birth)&&a.bag.same(b.bag);}
struct Receipt{world_drop::Key item;std::uint16_t npc{};const void* npc_object{};const void* npc_entity{};std::uint64_t serial{};};
inline Receipt receipt(const Ticket& t,const world_drop::Key& item){return {item,t.receiver.id,t.receiver.object,t.receiver.entity,t.serial};}
inline bool same(const Receipt& a,const Receipt& b)noexcept{return a.serial&&a.serial==b.serial&&a.npc==b.npc&&a.npc_object==b.npc_object&&
    a.npc_entity==b.npc_entity&&world_drop::same(a.item,b.item);}
inline bool matches(const Ticket& t,const world_drop::Key& k)noexcept{return world_drop::valid(k)&&t.receiver.registry==k.registry&&t.entity==k.entity&&
    t.id==k.id&&t.kind==k.kind&&t.birth.same(k.birth)&&t.bag.same(k.bag);}
struct Pending{world_drop::Promotion promotion;Ticket ticket;};
struct Outcome{Status status=Status::denied;std::optional<Receipt> receipt;};
// Only the one exact pending reviewed item is affected. Ordinary stock
// takes/rejects remain byte-for-byte in their usual path.
enum class TakeDecision{ordinary,allow,reject,fault};
class Journal final{
public:enum class Phase{idle,promoting,taking,delivered,fault};
private:
    mutable std::mutex m_;Phase phase_=Phase::idle;Ticket ticket_{};std::uint64_t serial_{};
    Clock::time_point deadline_{};const void* object_{};bool attached_{},client_admitted_{},reject_expected_{};
    bool fresh(Clock::time_point now)const noexcept{return ticket_.birth.alive()&&ticket_.bag.alive()&&now<deadline_;}
public:
    std::optional<Ticket> begin(Ticket t,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(m_);const auto& r=t.receiver;
            if(phase_!=Phase::idle||!r.scene||!r.server||!r.registry||!r.object||!r.parent||!r.entity||!r.id||r.id==UINT16_MAX||
               !world_drop::reviewed_handoff(t.kind)||!t.entity||!t.id||t.id==UINT16_MAX||t.id==r.id||t.entity==r.entity||!t.birth.alive()||!t.bag.alive()||t.birth.same(t.bag)||serial_==UINT64_MAX)return {};
            t.serial=++serial_;ticket_=t;deadline_=now+std::chrono::seconds(12);phase_=Phase::promoting;object_=nullptr;attached_=client_admitted_=reject_expected_=false;return ticket_;
        }catch(...){return {};}
    }
    bool cancel(const Ticket& t)noexcept{try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::promoting||!same(ticket_,t))return false;
        ticket_={};phase_=Phase::idle;return true;}catch(...){return false;}}
    Phase phase(const Ticket& t,Clock::time_point now)noexcept{try{std::lock_guard<std::mutex> l(m_);if(!same(ticket_,t))return Phase::fault;
        if(!fresh(now))phase_=Phase::fault;return phase_;}catch(...){return Phase::fault;}}
    bool taking(const Ticket& t,const world_drop::Key& item,const void* object,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::promoting||!same(ticket_,t)||!matches(t,item)||!object||!fresh(now))return false;
            object_=object;phase_=Phase::taking;return true;}catch(...){return false;}
    }
    std::optional<Ticket> pending_client(const void* scene,std::uint16_t id)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&ticket_.receiver.scene==scene&&ticket_.id==id)return ticket_;return {};}catch(...){return {};}
    }
    // Native stock OnEvent, immediately before H_SetParent and Inventory::Take.
    // Only an exact server-side attachment may use stock rejection. An
    // unrelated/reused identity cannot be repaired with a speculative event.
    TakeDecision client_take(const Ticket& t,const void* object,bool exact_stock_attachment,bool native_takeable,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(m_);
            if(!same(ticket_,t)||(phase_!=Phase::taking&&phase_!=Phase::fault)||!object||object_!=object||attached_||client_admitted_||!exact_stock_attachment){phase_=Phase::fault;return TakeDecision::fault;}
            // A cancellation/timeout may arrive before the queued stock
            // client event. An independently exact attached but not locally
            // linked item can still follow the safe one-shot stock reject;
            // it can never run native Take after the transaction faulted.
            if(phase_==Phase::fault||!fresh(now)||!native_takeable){phase_=Phase::fault;reject_expected_=true;return TakeDecision::reject;}
            client_admitted_=true;return TakeDecision::allow;
        }catch(...){return TakeDecision::fault;}
    }
    std::optional<Ticket> expected_reject(const void* scene,std::uint16_t id,const void* npc_object)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::fault&&reject_expected_&&ticket_.receiver.scene==scene&&ticket_.id==id&&ticket_.receiver.object==npc_object)return ticket_;return {};}catch(...){return {};}
    }
    bool detached_reject(const Ticket& t,const void* object,bool exact_stock_detach)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::fault||!reject_expected_||!same(ticket_,t)||!object||object_!=object||attached_||client_admitted_||!exact_stock_detach)return false;
            reject_expected_=false;return true;}catch(...){return false;}
    }
    void changing(const void* scene,std::uint16_t id,const void* object,const void* next_parent)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle||ticket_.receiver.scene!=scene)return;
            if(id==ticket_.receiver.id){phase_=Phase::fault;return;}if(id!=ticket_.id)return;
            if(phase_!=Phase::taking||!client_admitted_||attached_||object_!=object||ticket_.receiver.parent!=next_parent)phase_=Phase::fault;
            else attached_=true;
        }catch(...){}
    }
    void destroying(const void* scene,std::uint16_t id)noexcept{try{std::lock_guard<std::mutex> l(m_);
        if(phase_!=Phase::idle&&ticket_.receiver.scene==scene&&(id==ticket_.id||id==ticket_.receiver.id))phase_=Phase::fault;}catch(...){}}
    void removing(const void* registry,std::uint16_t id)noexcept{try{std::lock_guard<std::mutex> l(m_);
        if(phase_!=Phase::idle&&ticket_.receiver.registry==registry&&(id==ticket_.receiver.id||id==ticket_.id))phase_=Phase::fault;}catch(...){}}
    void registry_gone(const void* registry)noexcept{try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle&&ticket_.receiver.registry==registry)phase_=Phase::fault;}catch(...){}}
    bool exact_object(const Ticket& t,const void* object)const noexcept{try{std::lock_guard<std::mutex> l(m_);
        return (phase_==Phase::taking||phase_==Phase::delivered)&&same(ticket_,t)&&object&&object==object_;}catch(...){return false;}}
    bool delivered(const Ticket& t,const void* object,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if((phase_!=Phase::taking&&phase_!=Phase::delivered)||!same(ticket_,t)||!fresh(now)||!attached_||object_!=object)return false;
            phase_=Phase::delivered;return true;}catch(...){return false;}
    }
    bool committed(const Ticket& t,const Receipt& receipt_value,Clock::time_point now)noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::delivered||!same(ticket_,t)||!fresh(now)||!matches(t,receipt_value.item)||!same(receipt(t,receipt_value.item),receipt_value))return false;
            phase_=Phase::idle;ticket_={};object_=nullptr;attached_=client_admitted_=reject_expected_=false;return true;}catch(...){return false;}
    }
    void fail()noexcept{try{std::lock_guard<std::mutex> l(m_);if(phase_!=Phase::idle)phase_=Phase::fault;}catch(...){}}
    std::optional<bool> retirement_activity(const lifetime::Mark& bag,Clock::time_point now)const noexcept{
        try{std::lock_guard<std::mutex> l(m_);if(phase_==Phase::idle)return false;
            if(phase_!=Phase::fault&&ticket_.bag.same(bag)&&fresh(now))return true;
            return {};}catch(...){return {};}
    }
    bool blocked()const noexcept{try{std::lock_guard<std::mutex> l(m_);return phase_!=Phase::idle;}catch(...){return true;}}
    void reset_world()noexcept{try{std::lock_guard<std::mutex> l(m_);ticket_={};phase_=Phase::idle;object_=nullptr;attached_=client_admitted_=reject_expected_=false;}catch(...){}}
};
inline Journal& journal(){static Journal j;return j;}
}
