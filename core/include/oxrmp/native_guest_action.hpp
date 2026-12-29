#pragma once
#include "oxrmp/native_repair.hpp"
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/observer_control.hpp"
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::native_guest_action {
// OV11 is a dedicated managed participant's self-use request. There is no
// target/item ID, amount, health value, slot, stock event or script payload.
namespace nr=native_guest_role;
enum class Verb:std::uint8_t {subscribe=1,use_medkit,drop_medkit,pickup_medkit,subscribe_pickup,subscribe_supplies,drop_bandage,pickup_bandage,subscribe_boxes,take_box_medkit,take_box_bandage,subscribe_weapon,reload_pm,equip_pm,holster_pm,refresh_weapon,subscribe_combat,fire_pm,subscribe_treatment,use_bandage,subscribe_flight,fire_pm_flight,subscribe_extended,drop_antirad,pickup_antirad,drop_bread,pickup_bread,drop_sausage,pickup_sausage,drop_tin,pickup_tin,subscribe_consumption,consume_antirad,consume_bread,consume_sausage,consume_tin,subscribe_gear,pickup_jacket,subscribe_expanded_boxes,take_box_antirad,take_box_bread,take_box_sausage,take_box_tin,subscribe_jacket_drop,drop_jacket,subscribe_echo,pickup_echo,subscribe_echo_drop,drop_echo,subscribe_echo_active,activate_echo,deactivate_echo,subscribe_medusa,pickup_medusa,subscribe_jacket_active,activate_jacket,deactivate_jacket,pickup_weapon,cycle_weapon,pickup_ammo,belt_medusa,unbelt_medusa,take_corpse_echo=0x70,take_corpse_sunrise=0x71,take_corpse_medusa=0x72,cycle_weapon_mode=0x74,pickup_shared_quest=0x75,take_box_weapon=0x76,take_box_ammo=0x77,repair_passive=0x78};
// all_caps is the already deployed use/drop provider mask. Pickup needs a
// separate explicit native-provider opt-in; existing host code never gains
// its bit from a header-only update.
constexpr std::uint8_t use_medkit_cap=1,drop_medkit_cap=2,pickup_medkit_cap=4,all_caps=use_medkit_cap|drop_medkit_cap;
constexpr std::uint8_t full_caps=all_caps|pickup_medkit_cap;
constexpr std::uint8_t drop_bandage_cap=8,pickup_bandage_cap=16,supply_caps=full_caps|drop_bandage_cap|pickup_bandage_cap;
constexpr std::uint8_t take_box_medkit_cap=32,take_box_bandage_cap=64,box_caps=supply_caps|take_box_medkit_cap|take_box_bandage_cap;
using Caps=std::uint16_t;
constexpr Caps reload_pm_cap=128,equip_pm_cap=256,holster_pm_cap=512,refresh_weapon_cap=1024,weapon_caps=box_caps|reload_pm_cap|equip_pm_cap|holster_pm_cap|refresh_weapon_cap;
// Optional experimental combat vocabulary. The ordinary host enable mask
// stays weapon_caps; separate per-lease native-provider readiness is required.
constexpr Caps fire_pm_cap=2048,combat_caps=weapon_caps|fire_pm_cap;
// New separate treatment vocabulary; older op5 clients never receive the
// new bit or extra pre-debit count. A host must bind the exact native role.
constexpr Caps use_bandage_cap=4096,treatment_caps=combat_caps|use_bandage_cap;
// Exact actual source-only flight admission is different from a committed
// terminal hit. Older clients may only submit the original terminal verb.
constexpr Caps flight_pm_cap=8192,flight_caps=treatment_caps|flight_pm_cap;
// Two last explicit directional capabilities. Each kind has a separate
// fixed verb, and a four-bit actual per-owner native recipe availability
// mask. The wire never carries a section string, item ID or amount.
constexpr Caps drop_extended_cap=16384,pickup_extended_cap=32768,extended_caps=flight_caps|drop_extended_cap|pickup_extended_cap;
constexpr std::array<personal::Kind,4> extended_kinds{{personal::Kind::antirad,personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}};
constexpr bool extended_verb(Verb v){return v>=Verb::drop_antirad&&v<=Verb::pickup_tin;}
constexpr unsigned extended_index(Verb v){return extended_verb(v)?(unsigned(v)-unsigned(Verb::drop_antirad))/2u:4u;}
constexpr bool extended_drop(Verb v){return extended_verb(v)&&((unsigned(v)-unsigned(Verb::drop_antirad))%2u)==0;}
constexpr std::uint8_t extended_bit(Verb v){return extended_verb(v)?std::uint8_t(1u<<extended_index(v)):0;}
constexpr Verb extended_action(unsigned index,bool drop){return index<extended_kinds.size()?Verb(unsigned(Verb::drop_antirad)+index*2u+(drop?0u:1u)):Verb{};}
constexpr std::uint8_t extended_code(Verb v){return extended_verb(v)?std::uint8_t(unsigned(v)-unsigned(Verb::drop_antirad)+1u):0;}
constexpr Verb extended_from_code(unsigned code){return code>=1u&&code<=8u?Verb(unsigned(Verb::drop_antirad)+code-1u):Verb{};}
constexpr Verb extended_action(personal::Kind kind,bool drop){for(unsigned n=0;n<extended_kinds.size();++n)if(extended_kinds[n]==kind)return extended_action(n,drop);return Verb{};}
constexpr Caps extended_direction_caps=drop_extended_cap|pickup_extended_cap;
// Separate negotiated readiness mask. The existing 16 directional/action
// bits are already occupied; a consumption request never reuses any of them.
constexpr bool consume_verb(Verb v){return v>=Verb::consume_antirad&&v<=Verb::consume_tin;}
constexpr unsigned consume_index(Verb v){return consume_verb(v)?unsigned(v)-unsigned(Verb::consume_antirad):4u;}
constexpr std::uint8_t consume_bit(Verb v){return consume_verb(v)?std::uint8_t(1u<<consume_index(v)):0;}
constexpr Verb consume_action(unsigned n){return n<extended_kinds.size()?Verb(unsigned(Verb::consume_antirad)+n):Verb{};}
constexpr std::uint8_t consume_code(Verb v){return consume_verb(v)?std::uint8_t(consume_index(v)+1u):0;}
constexpr Verb consume_from_code(unsigned n){return n?consume_action(n-1u):Verb{};}
// Independent op10 passive outfit custody, and op11 ordinary box extraction.
// A box receipt is not a ground pickup receipt. Neither takes a remote item,
// container, amount, slot, equip intent or location from the client.
constexpr bool jacket_verb(Verb v){return v==Verb::pickup_jacket;}
constexpr bool jacket_drop_verb(Verb v){return v==Verb::drop_jacket;}
constexpr bool echo_verb(Verb v){return v==Verb::pickup_echo;}
constexpr bool echo_drop_verb(Verb v){return v==Verb::drop_echo;}
constexpr bool echo_active_verb(Verb v){return v==Verb::activate_echo||v==Verb::deactivate_echo;}
constexpr bool medusa_verb(Verb v){return v==Verb::pickup_medusa;}
constexpr bool medusa_belt_verb(Verb v){return v==Verb::belt_medusa||v==Verb::unbelt_medusa;}
constexpr bool jacket_active_verb(Verb v){return v==Verb::activate_jacket||v==Verb::deactivate_jacket;}
constexpr bool expanded_box_verb(Verb v){return v>=Verb::take_box_antirad&&v<=Verb::take_box_tin;}
constexpr unsigned expanded_box_index(Verb v){return expanded_box_verb(v)?unsigned(v)-unsigned(Verb::take_box_antirad):4u;}
constexpr std::uint8_t expanded_box_bit(Verb v){return expanded_box_verb(v)?std::uint8_t(1u<<expanded_box_index(v)):0;}
constexpr Verb expanded_box_action(unsigned n){return n<extended_kinds.size()?Verb(unsigned(Verb::take_box_antirad)+n):Verb{};}
constexpr std::uint8_t expanded_box_code(Verb v){return expanded_box_verb(v)?std::uint8_t(expanded_box_index(v)+1u):0;}
constexpr Verb expanded_box_from_code(unsigned n){return n?expanded_box_action(n-1u):Verb{};}
// OI-only exact dead-stock source, distinct from loose Echo and the
// existing six ordinary supply box operations. Legacy OV capabilities
// never advertise this bit; no request includes a native target ID.
constexpr bool corpse_echo_verb(Verb v){return v==Verb::take_corpse_echo;}
constexpr bool corpse_sunrise_verb(Verb v){return v==Verb::take_corpse_sunrise;}
constexpr bool corpse_medusa_verb(Verb v){return v==Verb::take_corpse_medusa;}
constexpr std::uint8_t corpse_echo_bit=16,corpse_echo_code=5,corpse_sunrise_bit=32,corpse_sunrise_code=6,corpse_medusa_bit=64,corpse_medusa_code=7;
constexpr bool corpse_gear_verb(Verb v){return corpse_echo_verb(v)||corpse_sunrise_verb(v)||corpse_medusa_verb(v);}
constexpr bool typed_box_weapon_verb(Verb v){return v==Verb::take_box_weapon;}
constexpr bool typed_box_ammo_verb(Verb v){return v==Verb::take_box_ammo;}
constexpr bool typed_box_verb(Verb v){return typed_box_weapon_verb(v)||typed_box_ammo_verb(v);}
constexpr std::uint8_t box_weapon_code=8,box_ammo_code=9;
constexpr bool typed_box_code(std::uint8_t code){return code==box_weapon_code||code==box_ammo_code;}
constexpr std::uint8_t loot_receipt_code(Verb v){return corpse_echo_verb(v)?corpse_echo_code:corpse_sunrise_verb(v)?corpse_sunrise_code:corpse_medusa_verb(v)?corpse_medusa_code:typed_box_weapon_verb(v)?box_weapon_code:typed_box_ammo_verb(v)?box_ammo_code:expanded_box_code(v);}
constexpr bool weapon_mode_verb(Verb v)noexcept{return v==Verb::cycle_weapon_mode;}
constexpr bool shared_quest_pickup_verb(Verb v)noexcept{return v==Verb::pickup_shared_quest;}
constexpr bool repair_verb(Verb v){return v==Verb::repair_passive;}
constexpr bool extended_provider_verb(Verb v){return repair_verb(v)||typed_box_verb(v)||shared_quest_pickup_verb(v)||weapon_mode_verb(v)||corpse_gear_verb(v)||consume_verb(v)||jacket_verb(v)||expanded_box_verb(v)||jacket_drop_verb(v)||echo_verb(v)||echo_drop_verb(v)||echo_active_verb(v)||medusa_verb(v)||medusa_belt_verb(v)||jacket_active_verb(v)||v==Verb::pickup_weapon||v==Verb::cycle_weapon||v==Verb::pickup_ammo;}


// Each older receipt vocabulary keeps its exact format/mask. The ordinal-zero
// supplies subscription negotiates an additional count, not arbitrary kinds.
// A separate boxes subscription adds two targetless native owner intents;
// it does not change receipt fields or grant access to container contents.
inline bool subscription(Verb v){return v==Verb::subscribe||v==Verb::subscribe_pickup||v==Verb::subscribe_supplies||v==Verb::subscribe_boxes||v==Verb::subscribe_weapon||v==Verb::subscribe_combat||v==Verb::subscribe_treatment||v==Verb::subscribe_flight||v==Verb::subscribe_extended||v==Verb::subscribe_consumption||v==Verb::subscribe_gear||v==Verb::subscribe_expanded_boxes||v==Verb::subscribe_jacket_drop||v==Verb::subscribe_echo||v==Verb::subscribe_echo_drop||v==Verb::subscribe_echo_active||v==Verb::subscribe_medusa||v==Verb::subscribe_jacket_active;}
inline Caps negotiated_caps(Caps caps,bool pickup_protocol,bool supply_protocol=false,bool box_protocol=false,bool weapon_protocol=false,bool combat_protocol=false,bool treatment_protocol=false,bool flight_protocol=false,bool extended_protocol=false){
    return caps&(extended_protocol?extended_caps:flight_protocol?flight_caps:treatment_protocol?treatment_caps:combat_protocol?combat_caps:weapon_protocol?weapon_caps:box_protocol?box_caps:supply_protocol?supply_caps:pickup_protocol?full_caps:all_caps);
}
inline Caps capability(Verb v){return v==Verb::use_medkit?use_medkit_cap:v==Verb::drop_medkit?drop_medkit_cap:v==Verb::pickup_medkit?pickup_medkit_cap:
    v==Verb::drop_bandage?drop_bandage_cap:v==Verb::pickup_bandage?pickup_bandage_cap:
    v==Verb::take_box_medkit?take_box_medkit_cap:v==Verb::take_box_bandage?take_box_bandage_cap:
    v==Verb::reload_pm?reload_pm_cap:v==Verb::equip_pm?equip_pm_cap:v==Verb::holster_pm?holster_pm_cap:v==Verb::refresh_weapon?refresh_weapon_cap:v==Verb::fire_pm?fire_pm_cap:v==Verb::use_bandage?use_bandage_cap:v==Verb::fire_pm_flight?flight_pm_cap:extended_verb(v)?(extended_drop(v)?drop_extended_cap:pickup_extended_cap):0;}
constexpr bool combat_verb(Verb v){return v==Verb::fire_pm||v==Verb::fire_pm_flight;}
constexpr bool bandage_treatment(Verb v){return v==Verb::use_bandage;}
constexpr bool treatment_verb(Verb v){return v==Verb::use_medkit||bandage_treatment(v); }
// Deliberate one-shot input, never a held trigger, delayed replay or a
// client-selected target. Its owner-frame admission has a much shorter
// original host-arrival lease than asynchronous custody operations.
constexpr std::uint64_t request_ttl_ms(Verb v){return combat_verb(v)?250u:1800u;}
inline bool weapon_verb(Verb v){return v==Verb::reload_pm||v==Verb::equip_pm||v==Verb::holster_pm;}
inline bool box_verb(Verb v){return v==Verb::take_box_medkit||v==Verb::take_box_bandage;}
inline bool bandage_verb(Verb v){return v==Verb::drop_bandage||v==Verb::pickup_bandage||v==Verb::take_box_bandage;}
inline bool world_verb(Verb v){return v==Verb::drop_medkit||v==Verb::pickup_medkit||bandage_verb(v)||box_verb(v)||extended_verb(v)||jacket_verb(v)||expanded_box_verb(v)||jacket_drop_verb(v)||echo_verb(v)||echo_drop_verb(v)||medusa_verb(v)||v==Verb::pickup_ammo||corpse_gear_verb(v)||typed_box_verb(v)||repair_verb(v);}
enum class Status:std::uint8_t {idle=1,applied,denied,stale,recovery,waiting,pending}; // last two are LOCAL only
// Exact native inventory readback only: no item ID, requested rounds or
// simulated weapon state. Unknown and a known empty bag are distinct.
struct WeaponState {
    bool known{},present{},hand{};std::uint8_t rounds{};std::uint16_t reserve{};
    native_weapon::Section section{};std::uint8_t capacity{}; // actual generic private native identity; absent is the unchanged legacy PM
    std::uint8_t owned{};std::uint16_t selected{}; // only multi-bank summary: stable logical row, never a native ID or request target
    bool reserves_known{};std::array<std::uint16_t,native_weapon::private_cartridges.size()> reserves{}; // V21 first three, V22 fourth, V24 fifth, V26 sixth actual stock carrier
    std::uint8_t fire_mode{}; // exact original selected mode index, V22 when not zero
};
inline unsigned weapon_count(WeaponState w){return w.owned?w.owned:unsigned(w.present);}
inline unsigned magazine_capacity(WeaponState w){return w.section==native_weapon::Section::none?8u:w.capacity;}
inline unsigned reserve_channel(WeaponState w){
    const auto* stock=native_weapon::private_spec(w.section);
    return stock?native_weapon::private_cartridge_index(stock->ammo).value_or(0):0;
}
inline auto reserve_counts(WeaponState w){
    return w.reserves_known?w.reserves:std::array<std::uint16_t,native_weapon::private_cartridges.size()>{{w.reserve,0,0}};
}
inline bool same_reserves(WeaponState a,WeaponState b){return reserve_counts(a)==reserve_counts(b);}
inline unsigned reserve_boxes(WeaponState w){const auto all=reserve_counts(w);return unsigned(std::count_if(all.begin(),all.end(),[](auto n){return n!=0;}));}
inline bool valid(WeaponState w){
    if(w.owned?(w.owned<2||w.owned>native_weapon::max_private_sidearms||!w.selected||w.selected>personal::capacity||!w.present||!w.known):bool(w.selected))return false;
    if(w.section!=native_weapon::Section::none){
        const auto* stock=native_weapon::private_spec(w.section);
        if(!stock||!w.known||!w.present||!native_weapon::private_supported({w.section,stock->family,stock->slot,
            stock->ammo,w.capacity,0,w.fire_mode,false}))return false;
    }else if(w.capacity||w.fire_mode)return false;
    if(w.reserves_known){if(!w.known||w.reserve!=w.reserves[reserve_channel(w)]||std::any_of(w.reserves.begin(),w.reserves.end(),[](auto n){return n>64;}))return false;}
    else if(std::any_of(w.reserves.begin(),w.reserves.end(),[](auto n){return n!=0;}))return false;
    return w.known?(w.rounds<=magazine_capacity(w)&&w.reserve<=4096&&(w.present||(!w.hand&&!w.rounds))):
        !w.present&&!w.hand&&!w.rounds&&!w.reserve;
}
inline std::optional<std::uint8_t> next_mode(WeaponState weapon)noexcept{
    const auto* stock=native_weapon::private_spec(weapon.section);
    if(!stock||!valid(weapon)||!weapon.hand)return {};
    return native_weapon::next_private_mode({weapon.section,stock->family,stock->slot,stock->ammo,weapon.capacity,0,weapon.fire_mode,false});
}
inline std::optional<WeaponState> weapon_state(const personal::State& state){
    if(!personal::valid(state))return {};
    WeaponState w{true};unsigned count=0;std::array<std::uint16_t,native_weapon::private_cartridges.size()> reserves{};const personal::Item* choice=nullptr;
    for(const auto& item:state.items){
        if(personal::weapon_kind(item.kind)){
            if(item.native_weapon&&!native_weapon::private_supported(*item.native_weapon))return {};
            ++count;if(!choice||item.id==state.hand)choice=&item;
        }else if(personal::ammo_kind(item.kind)){
            const auto idx=native_weapon::private_cartridge_index(personal::ammo_type(item));
            if(!idx||reserves[*idx]||item.count>64)return {};reserves[*idx]=item.count;
            if(item.native_ammo)w.reserves_known=true;
        }
    }
    if(count>native_weapon::max_private_sidearms)return {};
    if(choice){w.present=true;w.hand=choice->id==state.hand;w.rounds=choice->rounds;
        if(choice->native_weapon){w.section=choice->native_weapon->section;w.capacity=choice->native_weapon->capacity;w.fire_mode=choice->native_weapon->fire_mode;}
        if(count>1){w.owned=std::uint8_t(count);w.selected=choice->id;}}
    // A selected original carrier using a different stock item never reports
    // the legacy starter reserve as its own, even before acquiring a new box.
    if(w.section!=native_weapon::Section::none&&reserve_channel(w)!=0)w.reserves_known=true;
    if(w.reserves_known){w.reserves=reserves;w.reserve=reserves[reserve_channel(w)];}
    else w.reserve=reserves[0];return valid(w)?std::optional<WeaponState>(w):std::nullopt;
}
struct ExtendedSupplyState {
    bool known{};std::array<std::uint8_t,4> counts{};
};
inline bool valid(const ExtendedSupplyState& s){
    unsigned n=0;for(auto count:s.counts){if(count>personal::capacity||(!s.known&&count))return false;n+=count;}
    return n<=personal::capacity;
}
struct Outcome{Status status=Status::denied;std::uint8_t medkits{};bool inventory_known{};Caps capabilities{};std::uint8_t bandages{};bool bandages_known{};WeaponState weapon{};
    // Opaque native source/receiver commit serial, scoped to this
    // exact role. A detached stock draft, target probe or ammo decrement is
    // never a discharge. Noncombat and unresolved outcomes must keep zero.
    std::uint64_t native_discharge{};
    std::uint8_t native_bandage_before{}; // actual native pre-debit count, only a successful K treatment
    bool native_discharge_flight{}; // actual admitted stock projectile, no confirmed target damage
    ExtendedSupplyState extended{};
    std::uint8_t extended_mask{}; // actual available provider kinds on current exact owner
    std::uint8_t native_extended_code{},native_extended_before{}; // actual same-kind pre-count and exact direction, zero code for other effects
    std::optional<managed_metabolism::Snapshot> metabolism; // actual durable native V5 readback
    std::uint16_t metabolic_health{}; // actual persisted health projection (permille), not peer HP
    std::uint8_t consume_mask{},native_consumed_code{},native_consumed_before{};
    bool jacket_known{},jacket_carried{},jacket_pickup_available{},native_jacket_pickup{}; // actual 0->1 passive native custody, NOT equip
    std::uint8_t box_mask{},native_box_code{},native_box_before{}; // distinct actual box source, same-kind before/+1
    bool jacket_drop_available{},native_jacket_drop{}; // distinct actual carried 1->0 plus verified public stock object, NOT unequip
    bool echo_known{},echo_carried{},echo_pickup_available{},native_echo_pickup{}; // actual passive detector, never active HUD/scan
    bool echo_drop_available{},native_echo_drop{}; // actual carried 1->0 and exact public stock object, never detector activation
    bool echo_active{},echo_activation_available{},native_echo_activate{},native_echo_deactivate{}; // exact native slot+working state only, not a local scan or HUD
    bool medusa_known{},medusa_carried{},medusa_pickup_available{},native_medusa_pickup{}; // actual single passive stock artefact 0->1 custody only; no belt/effect
    bool jacket_active{},jacket_activation_available{},native_jacket_activate{},native_jacket_deactivate{}; // actual owned native slot/skin and V9 settlement
    bool weapon_pickup_available{},native_weapon_pickup{}; // bounded owner and completed public source→private native child
    bool weapon_cycle_available{},native_weapon_cycle{}; // exact real stock slot swap, never a synthetic equip
    bool ammo_pickup_available{};native_weapon::Ammo native_ammo_pickup{};std::uint16_t native_ammo_count{};
    bool medusa_belt_active{},medusa_belt_available{},native_medusa_belt{},native_medusa_unbelt{}; // actual native slot and durable receipt
    // OI-only actual stock idle mode selection, not a trigger or queue grant.
    bool weapon_mode_available{},native_weapon_mode{};
    // OI-only guest acquisition of a real active original task item into actor0.
    bool shared_quest_pickup_available{},native_shared_quest_pickup{};
    bool box_weapon_available{},box_ammo_available{}; // OI-only exact host source edition, never a loose-ground grant
    native_weapon::Section box_weapon_section{},native_box_weapon_section{};
    native_weapon::Ammo box_ammo_type{};std::uint16_t box_ammo_count{}; // one exact offered original whole box, not requested quantity
    std::optional<native_repair::Quote> repair_quote,native_repair_paid; // source-bound exact prior row/wallet/price
    std::uint32_t repair_money_after{}; // actual native local+CSE wallet, only after completed repair


};
// A known extended bag has all six ordinary supply counts. A known PM
// and nonempty native ammo box consume one physical unit each (the reserve
// itself counts cartridges, not individual carried objects).
inline unsigned extended_units(const Outcome& o){
    return unsigned(o.medkits)+o.bandages+o.extended.counts[0]+o.extended.counts[1]+o.extended.counts[2]+o.extended.counts[3]+
        (o.weapon.known?(weapon_count(o.weapon)+reserve_boxes(o.weapon)):0u)+unsigned(o.jacket_known&&o.jacket_carried)+unsigned(o.echo_known&&o.echo_carried)+unsigned(o.medusa_known&&o.medusa_carried);
}
inline bool valid(Outcome o){
    if(o.repair_quote&&(!native_repair::valid(*o.repair_quote)||!o.inventory_known||!o.weapon.known||!o.extended.known||!o.jacket_known||o.jacket_active||o.echo_active))return false;
    if(o.native_repair_paid){
        const auto& q=*o.native_repair_paid;
        if(!native_repair::valid(q)||o.status!=Status::applied||!o.inventory_known||!o.weapon.known||!o.extended.known||!o.jacket_known||o.jacket_active||o.echo_active||
           o.repair_money_after!=q.money-q.price||o.native_shared_quest_pickup||o.native_weapon_mode||o.native_weapon_cycle||
           o.native_weapon_pickup||o.native_ammo_pickup!=native_weapon::Ammo::none||o.native_discharge||o.native_discharge_flight||
           o.native_bandage_before||o.native_box_code||o.native_consumed_code||o.native_extended_code||
           o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||o.native_jacket_deactivate||
           o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||
           o.native_medusa_pickup||o.native_medusa_belt||o.native_medusa_unbelt)return false;
    }else if(o.repair_money_after)return false;
    if((o.shared_quest_pickup_available||o.native_shared_quest_pickup)&&(!o.inventory_known||!o.weapon.known))return false;
    if(o.native_shared_quest_pickup&&(o.status!=Status::applied||o.native_weapon_mode||o.native_weapon_cycle||
       o.native_weapon_pickup||o.native_ammo_pickup!=native_weapon::Ammo::none||o.native_discharge||o.native_discharge_flight||
       o.native_bandage_before||o.native_box_code||o.native_consumed_code||o.native_extended_code||
       o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||o.native_jacket_deactivate||
       o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||
       o.native_medusa_pickup||o.native_medusa_belt||o.native_medusa_unbelt))return false;
    if(o.status<Status::idle||o.status>Status::recovery||o.medkits>personal::capacity||(!o.inventory_known&&o.medkits)||(o.capabilities&~extended_caps)||!valid(o.weapon)||(o.weapon.known&&!o.inventory_known)||
       (o.bandages_known?!o.inventory_known||unsigned(o.medkits)+o.bandages>personal::capacity:bool(o.bandages)))return false;
    if(!valid(o.extended)||o.extended_mask>15||(bool(o.capabilities&extended_direction_caps)!=bool(o.extended_mask))||
       (o.extended.known&&(!o.inventory_known||!o.bandages_known||
        extended_units(o)>personal::capacity||(o.weapon.known&&o.weapon.reserve>64))))return false;
    if(o.native_extended_code){
        const auto verb=extended_from_code(o.native_extended_code);if(!extended_verb(verb)||o.status!=Status::applied||!o.extended.known||
           o.native_extended_before>personal::capacity||o.native_bandage_before||o.native_discharge)return false;
        const auto after=unsigned(o.extended.counts[extended_index(verb)]),before=unsigned(o.native_extended_before);
        const auto total=extended_units(o);
        if(extended_drop(verb)?(before!=after+1u||total+1u>personal::capacity):after!=before+1u)return false;
    }else if(o.native_extended_before)return false;
    if(o.consume_mask>15||(!o.metabolism&&(o.metabolic_health||o.consume_mask||o.native_consumed_code||o.native_consumed_before))||
       (o.metabolism&&(!managed_metabolism::valid(*o.metabolism)||!o.inventory_known||!o.extended.known||!o.weapon.known||
         !o.metabolic_health||o.metabolic_health>1000)))return false;
    if(o.native_consumed_code){
        const auto verb=consume_from_code(o.native_consumed_code);
        if(!consume_verb(verb)||o.status!=Status::applied||!o.metabolism||o.native_extended_code||o.native_discharge||o.native_bandage_before||
           o.native_consumed_before>personal::capacity||unsigned(o.extended.counts[consume_index(verb)])+1u!=o.native_consumed_before||
           extended_units(o)+1u>personal::capacity)return false;
    }else if(o.native_consumed_before)return false;
    if((!o.jacket_known&&(o.jacket_carried||o.jacket_pickup_available||o.native_jacket_pickup))||
       (o.jacket_known&&(!o.inventory_known||!o.extended.known||!o.weapon.known))||
       (o.jacket_pickup_available&&(o.jacket_carried||extended_units(o)>=personal::capacity))||
       (o.native_jacket_pickup&&(o.status!=Status::applied||!o.jacket_carried||(o.native_box_code&&o.native_box_code!=corpse_sunrise_code)||o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before)))return false;
    if((!o.jacket_known&&(o.jacket_drop_available||o.native_jacket_drop))||
       (o.jacket_drop_available&&!o.jacket_carried)||
       (o.native_jacket_drop&&(o.status!=Status::applied||o.jacket_carried||o.native_jacket_pickup||o.native_box_code||o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before||extended_units(o)+1u>personal::capacity)))return false;
    if((!o.echo_known&&(o.echo_carried||o.echo_pickup_available||o.native_echo_pickup))||
       (o.echo_known&&!o.jacket_known)||
       (o.echo_pickup_available&&(o.echo_carried||extended_units(o)>=personal::capacity))||
       (o.native_echo_pickup&&(o.status!=Status::applied||!o.echo_carried||o.native_jacket_pickup||o.native_jacket_drop||(o.native_box_code&&o.native_box_code!=corpse_echo_code)||
         o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before)))return false;
    if((!o.echo_known&&(o.echo_drop_available||o.native_echo_drop))||
       (o.echo_drop_available&&!o.echo_carried)||
       (o.native_echo_drop&&(o.status!=Status::applied||o.echo_carried||o.native_echo_pickup||
         o.native_jacket_pickup||o.native_jacket_drop||o.native_box_code||o.native_extended_code||o.native_consumed_code||
         o.native_discharge||o.native_bandage_before||extended_units(o)+1u>personal::capacity)))return false;
    // Current private actor supports one actual held slot, never a PM and
    // working detector concurrently. Activation/deactivation retains the
    // exact carried unit and cannot masquerade as pickup/drop or other effect.
    if((o.echo_active&&(!o.echo_known||!o.echo_carried||o.weapon.hand||o.echo_drop_available||o.native_echo_pickup))||
       (o.echo_activation_available&&(!o.echo_known||!o.echo_carried||o.weapon.hand))||
       (o.native_echo_activate&&o.native_echo_deactivate)||
       ((o.native_echo_activate||o.native_echo_deactivate)&&(o.status!=Status::applied||!o.echo_known||!o.echo_carried||o.weapon.hand||
           o.native_echo_pickup||o.native_echo_drop||o.native_jacket_pickup||o.native_jacket_drop||o.native_box_code||
           o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before||o.native_echo_activate!=o.echo_active)))return false;
    if((!o.medusa_known&&(o.medusa_carried||o.medusa_pickup_available||o.native_medusa_pickup))||
       (o.medusa_known&&!o.echo_known)||
       (o.medusa_pickup_available&&(o.medusa_carried||extended_units(o)>=personal::capacity))||
       (o.native_medusa_pickup&&(o.status!=Status::applied||!o.medusa_carried||o.native_echo_pickup||o.native_echo_drop||
         o.native_echo_activate||o.native_echo_deactivate||o.native_jacket_pickup||o.native_jacket_drop||(o.native_box_code&&o.native_box_code!=corpse_medusa_code)||
         o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before)))return false;
    if((o.jacket_active&&(!o.jacket_known||!o.jacket_carried||o.echo_active||o.jacket_drop_available||o.native_jacket_pickup||
           (o.capabilities&~(refresh_weapon_cap|equip_pm_cap|holster_pm_cap|use_medkit_cap|use_bandage_cap|
               pickup_medkit_cap|pickup_bandage_cap|pickup_extended_cap|take_box_medkit_cap|take_box_bandage_cap))||
           (o.box_mask&~15u)||(o.native_extended_code&&extended_drop(extended_from_code(o.native_extended_code)))||
           o.echo_activation_available||o.echo_drop_available||
           o.echo_pickup_available||o.medusa_pickup_available))||
       (o.jacket_activation_available&&(!o.jacket_known||!o.jacket_carried||o.weapon.hand||o.echo_active))||
       (o.native_jacket_activate&&o.native_jacket_deactivate)||
       ((o.native_jacket_activate||o.native_jacket_deactivate)&&(o.status!=Status::applied||!o.jacket_known||!o.jacket_carried||
           o.native_jacket_activate!=o.jacket_active||o.native_jacket_pickup||o.native_jacket_drop||o.native_echo_pickup||o.native_echo_drop||
           o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup||o.native_box_code||o.native_extended_code||
           o.native_consumed_code||o.native_discharge||o.native_bandage_before)))return false;
    if(o.medusa_belt_active&&(o.capabilities&(use_medkit_cap|use_bandage_cap)||o.native_bandage_before)&&(!o.metabolism||!o.bandages_known))return false;
    if((o.box_weapon_available||o.box_ammo_available||typed_box_code(o.native_box_code))&&
       (!o.jacket_known||!o.extended.known||!o.weapon.known))return false;
    if(o.box_weapon_available?!native_weapon::private_spec(o.box_weapon_section):o.box_weapon_section!=native_weapon::Section::none)return false;
    if(o.native_box_code==box_weapon_code?!native_weapon::private_spec(o.native_box_weapon_section):o.native_box_weapon_section!=native_weapon::Section::none)return false;
    if(o.box_ammo_available){
        const auto channel=native_weapon::private_cartridge_index(o.box_ammo_type);
        if(!channel||!o.box_ammo_count||o.box_ammo_count>64||!o.weapon.reserves_known||o.weapon.reserves[*channel])return false;
    }else if(o.box_ammo_type!=native_weapon::Ammo::none||o.box_ammo_count)return false;
    if(o.box_mask>127||(o.box_mask&&(!o.jacket_known||!o.extended.known||!o.weapon.known))||
       ((o.box_mask&corpse_medusa_bit)&&(!o.medusa_known||o.medusa_carried||o.jacket_active||extended_units(o)>=personal::capacity))||
       ((o.box_mask&corpse_sunrise_bit)&&(!o.jacket_known||o.jacket_carried||o.jacket_active||o.echo_active||extended_units(o)>=personal::capacity))||
       ((o.box_mask&corpse_echo_bit)&&(!o.echo_known||o.echo_carried||o.echo_active||o.jacket_active||extended_units(o)>=personal::capacity)))return false;
    if(o.native_box_code==corpse_echo_code){
        if(!o.native_echo_pickup||o.native_box_before||!o.echo_known||!o.echo_carried||o.echo_active)return false;
    }else if(o.native_box_code==corpse_sunrise_code){
        if(!o.native_jacket_pickup||o.native_box_before||!o.jacket_known||!o.jacket_carried||o.jacket_active)return false;
    }else if(o.native_box_code==corpse_medusa_code){
        if(!o.native_medusa_pickup||o.native_box_before||!o.medusa_known||!o.medusa_carried)return false;
    }else if(typed_box_code(o.native_box_code)){
        if(o.native_box_before||o.status!=Status::applied||
           (o.native_box_code==box_weapon_code?!o.native_weapon_pickup:o.native_ammo_pickup==native_weapon::Ammo::none))return false;
    }else if(o.native_box_code){
        const auto verb=expanded_box_from_code(o.native_box_code);
        if(!expanded_box_verb(verb)||o.status!=Status::applied||!o.jacket_known||!o.extended.known||!o.weapon.known||
           o.native_jacket_pickup||o.native_extended_code||o.native_consumed_code||o.native_discharge||o.native_bandage_before||
           o.native_box_before>=personal::capacity||unsigned(o.extended.counts[expanded_box_index(verb)])!=unsigned(o.native_box_before)+1u)return false;
    }else if(o.native_box_before)return false;
    if(o.native_bandage_before&&!(o.status==Status::applied&&o.inventory_known&&o.bandages_known&&o.weapon.known&&!o.native_discharge&&unsigned(o.bandages)+1u==o.native_bandage_before&&unsigned(o.medkits)+o.native_bandage_before<=personal::capacity))return false;
    if((o.weapon_pickup_available||o.box_weapon_available)&&(!o.inventory_known||!o.weapon.known||weapon_count(o.weapon)>=native_weapon::max_private_sidearms||o.echo_active||extended_units(o)>=personal::capacity))return false;
    if(o.native_weapon_pickup&&(o.status!=Status::applied||!o.inventory_known||!o.weapon.known||!o.weapon.present||(!o.weapon.owned&&(o.weapon.hand||o.weapon.section==native_weapon::Section::none))||o.native_weapon_cycle||o.native_discharge||o.native_bandage_before||o.native_extended_code||o.native_consumed_code||(o.native_box_code&&o.native_box_code!=box_weapon_code)||
       o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||o.native_jacket_deactivate||o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup))return false;
    if(o.weapon_cycle_available&&(!o.inventory_known||!o.weapon.owned||!o.weapon.hand||o.jacket_active||o.echo_active))return false;
    if(o.native_weapon_cycle&&(o.status!=Status::applied||!o.inventory_known||!o.weapon.owned||!o.weapon.hand||o.native_weapon_pickup||o.native_discharge||o.native_bandage_before||o.native_extended_code||o.native_consumed_code||o.native_box_code||o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||o.native_jacket_deactivate||o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup))return false;
    if((o.ammo_pickup_available||o.box_ammo_available)&&(!o.inventory_known||!o.weapon.reserves_known||reserve_boxes(o.weapon)>=native_weapon::private_cartridges.size()||o.echo_active||extended_units(o)>=personal::capacity))return false;
    if(o.native_ammo_pickup!=native_weapon::Ammo::none){
        const auto channel=native_weapon::private_cartridge_index(o.native_ammo_pickup);
        if(!channel||o.status!=Status::applied||!o.inventory_known||!o.weapon.reserves_known||!o.native_ammo_count||
           o.weapon.reserves[*channel]!=o.native_ammo_count||o.native_weapon_pickup||o.native_weapon_cycle||o.native_discharge||
           o.native_bandage_before||(o.native_box_code&&o.native_box_code!=box_ammo_code)||o.native_consumed_code||o.native_extended_code||o.native_jacket_pickup||o.native_jacket_drop||
           o.native_jacket_activate||o.native_jacket_deactivate||o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup)return false;
    }else if(o.native_ammo_count)return false;
    if((o.medusa_belt_active||o.medusa_belt_available||o.native_medusa_belt||o.native_medusa_unbelt)&&
       (!o.inventory_known||!o.medusa_known||!o.medusa_carried||!o.jacket_active||o.echo_active||o.medusa_pickup_available))return false;
    if(o.medusa_belt_active&&o.jacket_activation_available)return false;
    if(o.native_medusa_belt&&o.native_medusa_unbelt)return false;
    if((o.native_medusa_belt||o.native_medusa_unbelt)&&(o.status!=Status::applied||o.native_medusa_belt!=o.medusa_belt_active||
       o.native_ammo_pickup!=native_weapon::Ammo::none||o.native_weapon_pickup||o.native_weapon_cycle||o.native_discharge||o.native_bandage_before||
       o.native_box_code||o.native_extended_code||o.native_consumed_code||o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||
       o.native_jacket_deactivate||o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup))return false;
    if((o.weapon_mode_available||o.native_weapon_mode)&&(!o.inventory_known||!o.weapon.known||!o.weapon.hand||o.jacket_active||o.echo_active||!next_mode(o.weapon)))return false;
    if(o.native_weapon_mode&&(o.status!=Status::applied||o.native_ammo_pickup!=native_weapon::Ammo::none||o.native_weapon_pickup||o.native_weapon_cycle||o.native_discharge||o.native_bandage_before||
       o.native_box_code||o.native_consumed_code||o.native_extended_code||o.native_jacket_pickup||o.native_jacket_drop||o.native_jacket_activate||o.native_jacket_deactivate||
       o.native_echo_pickup||o.native_echo_drop||o.native_echo_activate||o.native_echo_deactivate||o.native_medusa_pickup||o.native_medusa_belt||o.native_medusa_unbelt))return false;
    if(o.native_discharge_flight&&!o.native_discharge)return false;
    if(o.native_discharge&&(o.status!=Status::applied||!o.inventory_known||!o.weapon.known||!o.weapon.present||!o.weapon.hand))return false;
    if(o.status==Status::stale||o.status==Status::recovery)return !o.inventory_known;
    if(o.status==Status::idle)return o.inventory_known;
    return o.status==Status::denied||o.inventory_known;
}
inline bool weapon_available(Verb v,const Outcome& o){
    if(weapon_mode_verb(v))return valid(o)&&o.weapon_mode_available&&bool(next_mode(o.weapon));
    if(!weapon_verb(v)&&!combat_verb(v))return true;
    if(!valid(o)||!o.inventory_known||!o.weapon.known||!o.weapon.present)return false;
    return combat_verb(v)?o.weapon.hand&&o.weapon.rounds!=0:v==Verb::reload_pm?(o.weapon.reserves_known||reserve_channel(o.weapon)==0)&&o.weapon.rounds<magazine_capacity(o.weapon)&&o.weapon.reserve!=0:v==Verb::equip_pm?!o.weapon.hand&&!o.echo_active:o.weapon.hand;
}
inline bool bandage_available(Verb v,const Outcome& o){
    return !bandage_treatment(v)||(valid(o)&&o.inventory_known&&o.bandages_known&&o.bandages>0);
}
inline bool extended_available(Verb v,const Outcome& o){
    return !extended_verb(v)||(valid(o)&&o.extended.known&&(o.extended_mask&extended_bit(v))&&
        (extended_drop(v)?o.extended.counts[extended_index(v)]>0:extended_units(o)<personal::capacity));
}
inline bool consume_available(Verb v,const Outcome& o){
    return !consume_verb(v)||(valid(o)&&o.metabolism&&o.extended.known&&(o.consume_mask&consume_bit(v))&&o.extended.counts[consume_index(v)]>0);
}
inline bool jacket_available(Verb v,const Outcome& o){
    return !jacket_verb(v)||(valid(o)&&o.jacket_known&&!o.jacket_carried&&o.jacket_pickup_available&&extended_units(o)<personal::capacity);
}
inline bool expanded_box_available(Verb v,const Outcome& o){
    return !expanded_box_verb(v)||(valid(o)&&o.jacket_known&&o.extended.known&&(o.box_mask&expanded_box_bit(v))&&extended_units(o)<personal::capacity);
}
inline bool jacket_drop_available(Verb v,const Outcome& o){
    return !jacket_drop_verb(v)||(valid(o)&&o.jacket_known&&o.jacket_carried&&o.jacket_drop_available);
}
inline bool echo_available(Verb v,const Outcome& o){
    return !echo_verb(v)||(valid(o)&&o.echo_known&&!o.echo_carried&&o.echo_pickup_available&&extended_units(o)<personal::capacity);
}
inline bool echo_drop_available(Verb v,const Outcome& o){
    return !echo_drop_verb(v)||(valid(o)&&o.echo_known&&o.echo_carried&&!o.echo_active&&o.echo_drop_available);
}
inline bool echo_active_available(Verb v,const Outcome& o){
    return !echo_active_verb(v)||(valid(o)&&o.echo_known&&o.echo_carried&&o.echo_activation_available&&!o.weapon.hand&&
        (v==Verb::activate_echo?!o.echo_active:o.echo_active));
}
inline bool jacket_active_available(Verb v,const Outcome& o){
    return !jacket_active_verb(v)||(valid(o)&&o.jacket_known&&o.jacket_carried&&o.jacket_activation_available&&!o.weapon.hand&&!o.echo_active&&
        (v==Verb::activate_jacket?!o.jacket_active:o.jacket_active));
}
inline bool medusa_available(Verb v,const Outcome& o){
    return !medusa_verb(v)||(valid(o)&&o.medusa_known&&!o.medusa_carried&&o.medusa_pickup_available&&extended_units(o)<personal::capacity);
}
inline bool medusa_belt_available(Verb v,const Outcome& o){
    return !medusa_belt_verb(v)||(valid(o)&&o.medusa_belt_available&&(v==Verb::belt_medusa?!o.medusa_belt_active:o.medusa_belt_active));
}
inline bool corpse_echo_available(Verb v,const Outcome& o){
    return !corpse_echo_verb(v)||(valid(o)&&o.echo_known&&!o.echo_carried&&(o.box_mask&corpse_echo_bit)&&extended_units(o)<personal::capacity);
}
inline bool corpse_sunrise_available(Verb v,const Outcome& o){
    return !corpse_sunrise_verb(v)||(valid(o)&&o.jacket_known&&!o.jacket_carried&&(o.box_mask&corpse_sunrise_bit)&&extended_units(o)<personal::capacity);
}
inline bool corpse_medusa_available(Verb v,const Outcome& o){
    return !corpse_medusa_verb(v)||(valid(o)&&o.medusa_known&&!o.medusa_carried&&(o.box_mask&corpse_medusa_bit)&&extended_units(o)<personal::capacity);
}
inline bool action_available(Verb v,const Outcome& o){
    return repair_verb(v)?valid(o)&&bool(o.repair_quote):typed_box_weapon_verb(v)?valid(o)&&o.box_weapon_available:typed_box_ammo_verb(v)?valid(o)&&o.box_ammo_available:shared_quest_pickup_verb(v)?valid(o)&&o.shared_quest_pickup_available:weapon_mode_verb(v)?weapon_available(v,o):corpse_medusa_verb(v)?corpse_medusa_available(v,o):corpse_sunrise_verb(v)?corpse_sunrise_available(v,o):corpse_echo_verb(v)?corpse_echo_available(v,o):medusa_belt_verb(v)?medusa_belt_available(v,o):v==Verb::pickup_ammo?(valid(o)&&o.ammo_pickup_available):v==Verb::cycle_weapon?(valid(o)&&o.weapon_cycle_available):v==Verb::pickup_weapon?(valid(o)&&o.weapon_pickup_available):consume_verb(v)?consume_available(v,o):jacket_verb(v)?jacket_available(v,o):expanded_box_verb(v)?expanded_box_available(v,o):jacket_drop_verb(v)?jacket_drop_available(v,o):echo_verb(v)?echo_available(v,o):echo_drop_verb(v)?echo_drop_available(v,o):echo_active_verb(v)?echo_active_available(v,o):medusa_verb(v)?medusa_available(v,o):jacket_active_verb(v)?jacket_active_available(v,o):bool(o.capabilities&capability(v));
}
inline bool matches_verb(Verb v,Outcome o){
    if(!valid(o)||(o.native_repair_paid&&!repair_verb(v))||(o.native_shared_quest_pickup&&!shared_quest_pickup_verb(v))||(o.native_weapon_mode&&!weapon_mode_verb(v))||(o.native_medusa_belt&&v!=Verb::belt_medusa)||(o.native_medusa_unbelt&&v!=Verb::unbelt_medusa)||(o.native_ammo_pickup!=native_weapon::Ammo::none&&v!=Verb::pickup_ammo&&!typed_box_ammo_verb(v))||(o.native_weapon_pickup&&v!=Verb::pickup_weapon&&!typed_box_weapon_verb(v))||(o.native_weapon_cycle&&v!=Verb::cycle_weapon)||(o.native_jacket_activate&&v!=Verb::activate_jacket)||(o.native_jacket_deactivate&&v!=Verb::deactivate_jacket)||(o.native_medusa_pickup&&!medusa_verb(v)&&!corpse_medusa_verb(v))||(o.native_echo_activate&&v!=Verb::activate_echo)||(o.native_echo_deactivate&&v!=Verb::deactivate_echo)||(o.native_echo_drop&&!echo_drop_verb(v))||(o.native_echo_pickup&&!echo_verb(v)&&!corpse_echo_verb(v))||(o.native_jacket_drop&&!jacket_drop_verb(v))||(o.native_jacket_pickup&&!jacket_verb(v)&&!corpse_sunrise_verb(v))||(o.native_box_code&&o.native_box_code!=loot_receipt_code(v))||(o.native_consumed_code&&o.native_consumed_code!=consume_code(v))||(o.native_extended_code&&o.native_extended_code!=extended_code(v))||(o.native_discharge&&!combat_verb(v))||(o.native_discharge_flight&&v!=Verb::fire_pm_flight)||(o.native_bandage_before&&!bandage_treatment(v)))return false;
    if(subscription(v))return o.status!=Status::applied;
    if((!capability(v)&&!extended_provider_verb(v))||o.status==Status::idle||(o.status==Status::applied&&bandage_verb(v)&&!o.bandages_known))return false;
    if(o.status==Status::applied&&medusa_belt_verb(v))return v==Verb::belt_medusa?o.native_medusa_belt:o.native_medusa_unbelt;
    if(o.status==Status::applied&&repair_verb(v))return bool(o.native_repair_paid);
    if(o.status==Status::applied&&typed_box_ammo_verb(v))return o.native_ammo_pickup!=native_weapon::Ammo::none&&o.native_box_code==box_ammo_code;
    if(o.status==Status::applied&&typed_box_weapon_verb(v))return o.native_weapon_pickup&&o.native_box_code==box_weapon_code;
    if(o.status==Status::applied&&v==Verb::pickup_ammo)return o.native_ammo_pickup!=native_weapon::Ammo::none;
    if(o.status==Status::applied&&v==Verb::pickup_weapon)return o.native_weapon_pickup;
    if(o.status==Status::applied&&v==Verb::cycle_weapon)return o.native_weapon_cycle;
    if(o.status==Status::applied&&shared_quest_pickup_verb(v))return o.native_shared_quest_pickup;
    if(o.status==Status::applied&&weapon_mode_verb(v))return o.native_weapon_mode;
    if(o.status==Status::applied&&jacket_active_verb(v))return v==Verb::activate_jacket?o.native_jacket_activate:o.native_jacket_deactivate;
    if(o.status==Status::applied&&corpse_medusa_verb(v))return o.native_medusa_pickup&&o.native_box_code==corpse_medusa_code;
    if(o.status==Status::applied&&medusa_verb(v))return o.native_medusa_pickup;
    if(o.status==Status::applied&&echo_active_verb(v))return v==Verb::activate_echo?o.native_echo_activate:o.native_echo_deactivate;
    if(o.status==Status::applied&&echo_drop_verb(v))return o.native_echo_drop;
    if(o.status==Status::applied&&corpse_echo_verb(v))return o.native_echo_pickup&&o.native_box_code==corpse_echo_code;
    if(o.status==Status::applied&&corpse_sunrise_verb(v))return o.native_jacket_pickup&&o.native_box_code==corpse_sunrise_code;
    if(o.status==Status::applied&&echo_verb(v))return o.native_echo_pickup;
    if(o.status==Status::applied&&jacket_drop_verb(v))return o.native_jacket_drop;
    if(o.status==Status::applied&&jacket_verb(v))return o.native_jacket_pickup;
    if(o.status==Status::applied&&expanded_box_verb(v))return o.native_box_code==expanded_box_code(v);
    if(o.status==Status::applied&&consume_verb(v))return o.native_consumed_code==consume_code(v);
    if(o.status==Status::applied&&extended_verb(v))return o.native_extended_code==extended_code(v);
    if(o.status==Status::applied&&bandage_treatment(v))return o.native_bandage_before!=0;
    if(o.status==Status::applied&&combat_verb(v))return o.native_discharge&&o.inventory_known&&o.weapon.known&&o.weapon.present&&o.weapon.hand;
    if(o.status==Status::applied&&v==Verb::refresh_weapon)return o.inventory_known&&o.weapon.known;
    if(o.status==Status::applied&&weapon_verb(v))return o.weapon.known&&o.weapon.present&&
        (v==Verb::reload_pm?o.weapon.rounds>0:v==Verb::equip_pm?o.weapon.hand:!o.weapon.hand);
    return true;
}
inline bool weapon_follows(Verb verb,const Outcome& before,const Outcome& after){
    if((!weapon_verb(verb)&&!combat_verb(verb)&&verb!=Verb::cycle_weapon&&!weapon_mode_verb(verb))||after.status!=Status::applied)return true;
    if(!weapon_available(verb,before)||!matches_verb(verb,after))return false;
    const auto& a=before.weapon;const auto& b=after.weapon;
    if(weapon_count(a)!=weapon_count(b))return false;
    if(verb==Verb::cycle_weapon)return before.weapon_cycle_available&&after.native_weapon_cycle&&a.hand&&b.hand&&a.selected!=b.selected&&same_reserves(a,b);
    if(weapon_mode_verb(verb)){
        const auto next=next_mode(a);
        return before.weapon_mode_available&&after.native_weapon_mode&&next&&b.fire_mode==*next&&a.hand&&b.hand&&
            a.known==b.known&&a.present==b.present&&a.section==b.section&&a.capacity==b.capacity&&a.owned==b.owned&&a.selected==b.selected&&
            a.rounds==b.rounds&&a.reserve==b.reserve&&a.reserves_known==b.reserves_known&&same_reserves(a,b);
    }
    // Holstering a second sidearm returns the summary to the first real row;
    // actual native full-bag equality is verified by the host transaction.
    if(verb==Verb::holster_pm&&a.owned)return a.hand&&!b.hand&&same_reserves(a,b);
    if(a.section!=b.section||a.capacity!=b.capacity||a.selected!=b.selected||a.fire_mode!=b.fire_mode)return false;
    if(combat_verb(verb))return a.hand&&b.hand&&unsigned(after.weapon.rounds)+1u==before.weapon.rounds&&
        same_reserves(a,b)&&after.medkits==before.medkits&&(!before.bandages_known||(after.bandages_known&&after.bandages==before.bandages))&&
        after.native_discharge>before.native_discharge;
    if(verb==Verb::reload_pm){const auto moved=(std::min)(unsigned(magazine_capacity(a)-a.rounds),unsigned(a.reserve));
        auto expected=reserve_counts(a);const auto idx=reserve_channel(a);
        if(expected[idx]<moved)return false;expected[idx]-=std::uint16_t(moved);
        return a.hand==b.hand&&b.rounds==a.rounds+moved&&b.reserve+moved==a.reserve&&expected==reserve_counts(b);}
    return a.hand!=b.hand&&a.rounds==b.rounds&&same_reserves(a,b);
}
struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};};
inline bool valid(const Request& r){return r.ack.op==nr::Op::acknowledge&&nr::valid(r.ack)&&
    ((subscription(r.verb)&&!r.ordinal)||((capability(r.verb)||consume_verb(r.verb)||jacket_verb(r.verb)||expanded_box_verb(r.verb)||jacket_drop_verb(r.verb)||echo_verb(r.verb)||echo_drop_verb(r.verb)||echo_active_verb(r.verb)||medusa_verb(r.verb)||medusa_belt_verb(r.verb)||jacket_active_verb(r.verb)||r.verb==Verb::pickup_weapon||r.verb==Verb::cycle_weapon||r.verb==Verb::pickup_ammo||corpse_gear_verb(r.verb)||typed_box_verb(r.verb)||repair_verb(r.verb)||weapon_mode_verb(r.verb)||shared_quest_pickup_verb(r.verb))&&r.ordinal));}
struct Receipt{nr::Frame ack;std::uint32_t ordinal{};Outcome value;bool supplies{},weapon{},combat{},treatment{},flight{},extended{},consumption{},gear{},expanded_boxes{},jacket_drop{},echo{},echo_drop{},echo_active{},medusa{},jacket_active{};};
inline bool valid(const Receipt& r){
    if((r.value.repair_quote||r.value.native_repair_paid)&&!r.jacket_active)return false;
    if((r.value.box_weapon_available||r.value.box_ammo_available||typed_box_code(r.value.native_box_code))&&!r.jacket_active)return false;
    if((r.value.weapon.fire_mode||r.value.weapon.reserves_known||r.value.ammo_pickup_available||r.value.native_ammo_pickup!=native_weapon::Ammo::none||r.value.weapon_mode_available||r.value.native_weapon_mode||r.value.shared_quest_pickup_available||r.value.native_shared_quest_pickup)&&!r.jacket_active)return false;
    if((r.value.weapon.section!=native_weapon::Section::none||r.value.weapon_pickup_available||r.value.native_weapon_pickup||r.value.weapon.owned||r.value.weapon_cycle_available||r.value.native_weapon_cycle)&&!r.jacket_active)return false;
    if((r.value.medusa_belt_active||r.value.medusa_belt_available||r.value.native_medusa_belt||r.value.native_medusa_unbelt)&&!r.jacket_active)return false;
    if(r.jacket_active&&!r.medusa)return false;
    if(!r.jacket_active&&(r.value.jacket_active||r.value.jacket_activation_available||r.value.native_jacket_activate||r.value.native_jacket_deactivate))return false;
    if(r.medusa&&!r.echo_active)return false;
    if(!r.medusa&&(r.value.medusa_known||r.value.medusa_carried||r.value.medusa_pickup_available||r.value.native_medusa_pickup))return false;
    if(r.echo_active&&!r.echo_drop)return false;
    if(!r.echo_active&&(r.value.echo_active||r.value.echo_activation_available||r.value.native_echo_activate||r.value.native_echo_deactivate))return false;
    if(r.echo_drop&&!r.echo)return false;
    if(!r.echo_drop&&(r.value.echo_drop_available||r.value.native_echo_drop))return false;
    if(r.echo&&!r.jacket_drop)return false;
    if(!r.echo&&(r.value.echo_known||r.value.echo_carried||r.value.echo_pickup_available||r.value.native_echo_pickup))return false;
    if(r.jacket_drop&&!r.expanded_boxes)return false;
    if(!r.jacket_drop&&(r.value.jacket_drop_available||r.value.native_jacket_drop))return false;
    if(r.expanded_boxes&&!r.gear)return false;
    if(!r.expanded_boxes&&(r.value.box_mask||r.value.native_box_code||r.value.native_box_before||r.value.box_weapon_available||r.value.box_ammo_available))return false;
    if(!r.echo&&((r.value.box_mask&corpse_echo_bit)||r.value.native_box_code==corpse_echo_code))return false;
    if(!r.jacket_active&&((r.value.box_mask&corpse_sunrise_bit)||r.value.native_box_code==corpse_sunrise_code))return false;
    if(!r.medusa&&((r.value.box_mask&corpse_medusa_bit)||r.value.native_box_code==corpse_medusa_code))return false;
    if(r.gear&&!r.consumption)return false;
    if(!r.gear&&(r.value.jacket_known||r.value.jacket_carried||r.value.jacket_pickup_available||r.value.native_jacket_pickup))return false;
    if(r.consumption&&!r.extended)return false;
    if(!r.consumption&&(r.value.metabolism||r.value.metabolic_health||r.value.consume_mask||r.value.native_consumed_code||r.value.native_consumed_before))return false;
    if(r.extended&&!r.flight)return false;
    if(!r.extended&&(r.value.extended.known||r.value.extended_mask||r.value.native_extended_code||r.value.native_extended_before||(r.value.capabilities&~flight_caps)))return false;
    if(r.flight&&!r.treatment)return false;
    if(!r.flight&&(r.value.native_discharge_flight||(r.value.capabilities&~treatment_caps)))return false;
    if(r.treatment&&!r.combat)return false;
    if(!r.treatment&&(r.value.native_bandage_before||(r.value.capabilities&~combat_caps)))return false;
    if(r.combat&&!r.weapon)return false;
    if(!r.combat&&(r.value.native_discharge||(r.value.capabilities&~weapon_caps)))return false;
    if(r.weapon&&!r.supplies)return false;
    if(!r.weapon&&(r.value.weapon.known||(r.value.capabilities&~box_caps)))return false;
    if(!r.supplies&&(r.value.bandages||r.value.bandages_known||(r.value.capabilities&~full_caps)))return false;
    return r.ack.op==nr::Op::acknowledge&&nr::valid(r.ack)&&valid(r.value)&&
        (r.ordinal?r.value.status!=Status::idle:r.value.status!=Status::applied);
    // Idle already requires known actual inventory in valid(Outcome).
    // No action capability is needed for an exact read-only snapshot.
}
// A cached ordinal-zero idle is only a disposable read-only reply, not
// an admitted gameplay action. A following exact first ordinal may replace
// it when the client already received an earlier idle snapshot.
inline bool cached_idle_disposable(std::uint32_t ordinal,const Outcome& value){
    return !ordinal&&value.status==Status::idle;
}
constexpr unsigned subscription_last_attempt=10;
constexpr Verb subscription_candidate(unsigned attempt){
    // Try the preferred current vocabulary through a few actual ACK windows
    // before older compatibility probes. A truly older host still sees its
    // original ordinal-zero request unchanged.
    return attempt<3?Verb::subscribe_extended:attempt==3?Verb::subscribe_flight:
        attempt==4?Verb::subscribe_treatment:attempt==5?Verb::subscribe_combat:attempt==6?Verb::subscribe_weapon:
        attempt==7?Verb::subscribe_boxes:attempt==8?Verb::subscribe_supplies:attempt==9?Verb::subscribe_pickup:Verb::subscribe;
}
constexpr unsigned consumption_last_attempt=subscription_last_attempt+3;
constexpr Verb consumption_candidate(unsigned attempt){return attempt<3?Verb::subscribe_consumption:subscription_candidate(attempt-3);}
constexpr unsigned gear_box_last_attempt=consumption_last_attempt+6;
constexpr Verb gear_box_candidate(unsigned attempt){return attempt<3?Verb::subscribe_expanded_boxes:attempt<6?Verb::subscribe_gear:consumption_candidate(attempt-6);}
inline Verb gear_box_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.gear?1u:previous.consumption?2u:previous.extended?3u:4u;
    switch(attempt%choices){case 0:return Verb::subscribe_expanded_boxes;case 1:return Verb::subscribe_gear;case 2:return Verb::subscribe_consumption;default:return Verb::subscribe_extended;}
}
constexpr unsigned jacket_drop_last_attempt=gear_box_last_attempt+3;
constexpr Verb jacket_drop_candidate(unsigned attempt){return attempt<3?Verb::subscribe_jacket_drop:gear_box_candidate(attempt-3);}
inline Verb jacket_drop_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.expanded_boxes?1u:previous.gear?2u:previous.consumption?3u:previous.extended?4u:5u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_jacket_drop:gear_box_upgrade_candidate(previous,pick-1);
}
constexpr unsigned echo_last_attempt=jacket_drop_last_attempt+3;
constexpr Verb echo_candidate(unsigned attempt){return attempt<3?Verb::subscribe_echo:jacket_drop_candidate(attempt-3);}
inline Verb echo_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.jacket_drop?1u:previous.expanded_boxes?2u:previous.gear?3u:previous.consumption?4u:previous.extended?5u:6u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_echo:jacket_drop_upgrade_candidate(previous,pick-1);
}
constexpr unsigned echo_drop_last_attempt=echo_last_attempt+3;
constexpr Verb echo_drop_candidate(unsigned attempt){return attempt<3?Verb::subscribe_echo_drop:echo_candidate(attempt-3);}
inline Verb echo_drop_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.echo?1u:previous.jacket_drop?2u:previous.expanded_boxes?3u:previous.gear?4u:previous.consumption?5u:previous.extended?6u:7u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_echo_drop:echo_upgrade_candidate(previous,pick-1);
}
constexpr unsigned echo_active_last_attempt=echo_drop_last_attempt+3;
constexpr Verb echo_active_candidate(unsigned attempt){return attempt<3?Verb::subscribe_echo_active:echo_drop_candidate(attempt-3);}
inline Verb echo_active_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.echo_drop?1u:previous.echo?2u:previous.jacket_drop?3u:previous.expanded_boxes?4u:previous.gear?5u:previous.consumption?6u:previous.extended?7u:8u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_echo_active:echo_drop_upgrade_candidate(previous,pick-1);
}
constexpr unsigned medusa_last_attempt=echo_active_last_attempt+3;
constexpr Verb medusa_candidate(unsigned attempt){return attempt<3?Verb::subscribe_medusa:echo_active_candidate(attempt-3);}
inline Verb medusa_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.echo_active?1u:previous.echo_drop?2u:previous.echo?3u:previous.jacket_drop?4u:previous.expanded_boxes?5u:previous.gear?6u:previous.consumption?7u:previous.extended?8u:9u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_medusa:echo_active_upgrade_candidate(previous,pick-1);
}
constexpr unsigned jacket_active_last_attempt=medusa_last_attempt+3;
constexpr Verb jacket_active_candidate(unsigned attempt){return attempt<3?Verb::subscribe_jacket_active:medusa_candidate(attempt-3);}
inline Verb jacket_active_upgrade_candidate(const Receipt& previous,unsigned attempt){
    const unsigned choices=previous.medusa?1u:previous.echo_active?2u:previous.echo_drop?3u:previous.echo?4u:previous.jacket_drop?5u:previous.expanded_boxes?6u:previous.gear?7u:previous.consumption?8u:previous.extended?9u:10u;
    const auto pick=attempt%choices;return !pick?Verb::subscribe_jacket_active:medusa_upgrade_candidate(previous,pick-1);
}
inline bool upgrades_extended_idle(const Receipt& previous,const Receipt& next){
    return valid(previous)&&valid(next)&&cached_idle_disposable(previous.ordinal,previous.value)&&cached_idle_disposable(next.ordinal,next.value)&&
        ((!previous.jacket_active&&next.jacket_active)||(!previous.medusa&&next.medusa)||(!previous.echo_active&&next.echo_active)||(!previous.echo_drop&&next.echo_drop)||(!previous.echo&&next.echo)||(!previous.jacket_drop&&next.jacket_drop)||(!previous.expanded_boxes&&next.expanded_boxes)||(!previous.gear&&next.gear)||(!previous.consumption&&next.consumption)||(!previous.extended&&next.extended))&&nr::follows(previous.ack.scope,next.ack.scope)&&previous.ack.sequence<=next.ack.sequence&&
        previous.ack.solved.role==next.ack.solved.role&&previous.ack.solved.step<=next.ack.solved.step;
}
inline Verb current_subscription(const Receipt& r){
    return r.jacket_active?Verb::subscribe_jacket_active:r.medusa?Verb::subscribe_medusa:r.echo_active?Verb::subscribe_echo_active:r.echo_drop?Verb::subscribe_echo_drop:
        r.echo?Verb::subscribe_echo:r.jacket_drop?Verb::subscribe_jacket_drop:r.expanded_boxes?Verb::subscribe_expanded_boxes:
        r.gear?Verb::subscribe_gear:r.consumption?Verb::subscribe_consumption:r.extended?Verb::subscribe_extended:
        r.flight?Verb::subscribe_flight:r.treatment?Verb::subscribe_treatment:r.combat?Verb::subscribe_combat:
        r.weapon?Verb::subscribe_weapon:(r.value.capabilities&(take_box_medkit_cap|take_box_bandage_cap))?Verb::subscribe_boxes:r.supplies?Verb::subscribe_supplies:
        (r.value.capabilities&pickup_medkit_cap)?Verb::subscribe_pickup:Verb::subscribe;
}
inline bool fresh_same_idle(const Receipt& a,const Receipt& b){
    // Only the same exact current role and newer acknowledged readback.
    // The guest separately requires no admitted or outstanding ordinal.
    return valid(a)&&valid(b)&&cached_idle_disposable(a.ordinal,a.value)&&cached_idle_disposable(b.ordinal,b.value)&&
        a.supplies==b.supplies&&a.weapon==b.weapon&&a.combat==b.combat&&a.treatment==b.treatment&&a.flight==b.flight&&
        a.extended==b.extended&&a.consumption==b.consumption&&a.gear==b.gear&&a.expanded_boxes==b.expanded_boxes&&
        a.jacket_drop==b.jacket_drop&&a.echo==b.echo&&a.echo_drop==b.echo_drop&&a.echo_active==b.echo_active&&a.medusa==b.medusa&&a.jacket_active==b.jacket_active&&
        nr::follows(a.ack.scope,b.ack.scope)&&a.ack.sequence<b.ack.sequence&&a.ack.solved.role==b.ack.solved.role&&a.ack.solved.step<=b.ack.solved.step;
}
inline bool same_ack(const nr::Frame& a,const nr::Frame& b){return a.op==nr::Op::acknowledge&&b.op==nr::Op::acknowledge&&
    nr::valid(a)&&nr::valid(b)&&a.sequence==b.sequence&&a.solved==b.solved&&native_guest_motion::exact_scope(a.scope,b.scope);}
// Compare a real sent grant copy with an incoming ACK. This is only a
// historical identity check for definite no-effect stale rejection; it does
// not turn an unacknowledged or expired grant into current action permission.
inline bool issued_ack_copy(const nr::Frame& issued,const nr::Frame& request){
    if(issued.op!=nr::Op::grant||!nr::valid(issued))return false;
    auto copy=issued;copy.op=nr::Op::acknowledge;return same_ack(copy,request);
}
// Receiver-side contract. The exact already admitted ordinal and
// owner must match; a later ACK of that same role is permitted only for the
// historical outcome. Serial high-water is per live role, never inherited by
// a successor. Only genuine native source/receiver + durable inventory commit
// can supply a serial in the explicit experimental provider.
inline bool fire_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before,std::uint64_t last_native_discharge){
    if(!valid(request)||!combat_verb(request.verb)||!valid(reply)||!reply.combat||request.ordinal!=reply.ordinal||
       !nr::follows(request.ack.scope,reply.ack.scope)||request.ack.sequence>reply.ack.sequence||
       request.ack.solved.role!=reply.ack.solved.role||request.ack.solved.step>reply.ack.solved.step||!matches_verb(request.verb,reply.value))return false;
    if(request.verb==Verb::fire_pm_flight&&!reply.flight)return false;
    return reply.value.status==Status::applied?(before.capabilities&capability(request.verb))&&weapon_follows(request.verb,before,reply.value)&&reply.value.native_discharge>last_native_discharge:!reply.value.native_discharge;
}
// A quest may legitimately change another supply after the prior UI sample.
// Hence the pre-debit count is the actual owner-frame native readback, not
// the previous guest HUD count. The provider verifies full bag conservation.
inline bool bandage_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&bandage_treatment(request.verb)&&valid(reply)&&reply.treatment&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||((before.capabilities&use_bandage_cap)&&bandage_available(request.verb,before)));
}
// A distinct actual source-count receipt (including zero before pickup).
// Compare the authoritative native before/after, not a stale HUD count.
inline bool extended_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&extended_verb(request.verb)&&valid(reply)&&reply.extended&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||((before.capabilities&capability(request.verb))&&extended_available(request.verb,before)));
}
inline bool consumption_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&consume_verb(request.verb)&&valid(reply)&&reply.consumption&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||consume_available(request.verb,before));
}
// These are historical exact native outcomes for the one already consumed
// ordinal. Box counts are actual owner-frame pre/post, never a peer HUD
// estimate. Singleton jacket custody always proves absent->carried.
inline bool jacket_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&jacket_verb(request.verb)&&valid(reply)&&reply.gear&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||jacket_available(request.verb,before));
}
inline bool expanded_box_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&expanded_box_verb(request.verb)&&valid(reply)&&reply.expanded_boxes&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||expanded_box_available(request.verb,before));
}
// A distinct completed stock promotion, never a pickup, equipped item
// change or a peer-supplied position. Exact original ordinal survives ACK.
inline bool jacket_drop_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&jacket_drop_verb(request.verb)&&valid(reply)&&reply.jacket_drop&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||jacket_drop_available(request.verb,before));
}
// Distinct completed passive stock detector credit. Only the exact native
// owner callback can prove absent -> carried; no activation, detection/map
// icon or equipment state implied by this historical readback.
inline bool echo_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&echo_verb(request.verb)&&valid(reply)&&reply.echo&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||echo_available(request.verb,before));
}
// Distinct completed passive stock detector promotion. The earlier
// carried receipt and this exact owner-frame 1->0 public stock completion
// are both required; a generic equipment update cannot stand in for it.
inline bool echo_drop_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&echo_drop_verb(request.verb)&&valid(reply)&&reply.echo_drop&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||echo_drop_available(request.verb,before));
}
inline bool echo_active_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&echo_active_verb(request.verb)&&valid(reply)&&reply.echo_active&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||echo_active_available(request.verb,before));
}
inline bool jacket_active_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&jacket_active_verb(request.verb)&&valid(reply)&&reply.jacket_active&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||jacket_active_available(request.verb,before));
}
// Exact historical passive artefact credit; no selected entity, belt slot,
// detector claim or guessed world effect, and no success from before UI alone.
inline bool medusa_receipt_follows(const Request& request,const Receipt& reply,const Outcome& before){
    return valid(request)&&medusa_verb(request.verb)&&valid(reply)&&reply.medusa&&request.ordinal==reply.ordinal&&
        nr::follows(request.ack.scope,reply.ack.scope)&&request.ack.sequence<=reply.ack.sequence&&request.ack.solved.role==reply.ack.solved.role&&
        request.ack.solved.step<=reply.ack.solved.step&&matches_verb(request.verb,reply.value)&&
        (reply.value.status!=Status::applied||medusa_available(request.verb,before));
}
// Already received on the exact live socket/ACK; only the owner thread may
// construct this token. The actual native action provider still verifies its
// own participant/custody/controller evidence before any mutation.
class Accepted final{
    friend class ::oxrmp::Endpoint;
    observer_control::Lease lease_;Request request_;std::uint64_t received_{};bool flight_{};
    Accepted(const observer_control::Lease& lease,const Request& request,std::uint64_t at,bool flight):lease_(lease),request_(request),received_(at),flight_(flight){}
public:
    const observer_control::Lease& lease()const noexcept{return lease_;}
    const Request& request()const noexcept{return request_;}
    bool allows_flight()const noexcept{return flight_&&request_.verb==Verb::fire_pm_flight;}
    bool live(std::uint64_t now)const noexcept{return lease_.alive()&&now>=received_&&now-received_<request_ttl_ms(request_.verb);}
};
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+nr::wire::size;
constexpr std::size_t receipt_size(bool supplies,bool weapon=false,bool combat=false,bool treatment=false,bool flight=false,bool extended=false,bool consumption=false,bool gear=false,bool expanded_boxes=false,bool jacket_drop=false,bool echo=false,bool echo_drop=false,bool echo_active=false,bool medusa=false,bool jacket_active=false){return header+(jacket_active?65:medusa?64:echo_active?63:echo_drop?62:echo?61:jacket_drop?60:expanded_boxes?59:gear?56:consumption?55:extended?33:flight?25:treatment?24:combat?23:weapon?15:supplies?10:8);}
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==11;}
inline Bytes start(std::uint8_t op,const nr::Frame& ack){
    const auto frame=nr::wire::encode(ack);if(frame.size()!=nr::wire::size)return {};
    Bytes b{'O','V',11,op};b.insert(b.end(),frame.begin(),frame.end());return b;
}
inline std::optional<nr::Frame> read(const std::uint8_t* d,std::size_t n,std::uint8_t op){
    if(!prefix(d,n)||n<header||d[3]!=op)return {};
    auto f=nr::wire::decode(d+4,nr::wire::size);
    return f&&f->op==nr::Op::acknowledge?f:std::nullopt;
}
inline Bytes encode(const Request& r){if(!valid(r))return {};auto b=start(1,r.ack);if(b.empty())return {};
    c::put(b,r.ordinal,4);c::put(b,std::uint8_t(r.verb),1);return b;}
inline std::optional<Request> request(const std::uint8_t* d,std::size_t n){
    const auto ack=read(d,n,1);if(!ack||n!=header+5)return {};c::Reader r{d+header,n-header};
    const auto ordinal=std::uint32_t(r.get(4));Request out{*ack,Verb(r.get(1)),ordinal};return valid(out)?std::optional<Request>(out):std::nullopt;
}
inline Bytes encode(const Receipt& r){if(!valid(r))return {};const bool belt=r.value.medusa_belt_active||r.value.medusa_belt_available||r.value.native_medusa_belt||r.value.native_medusa_unbelt;
    // OV27 is used only for the exact contained-stock source capability
    // or receipt. Legacy OV25/OV26 reserved bits remain unmodified.
    const bool repair=r.value.repair_quote||r.value.native_repair_paid;
    const auto extended_provider=[](const auto& q){return q&&native_repair::story_provider(q->provider);};
    const bool provider_repair=extended_provider(r.value.repair_quote)||extended_provider(r.value.native_repair_paid);
    const bool typed_box=r.value.box_weapon_available||r.value.box_ammo_available||typed_box_code(r.value.native_box_code)||repair;
    const bool sixth_reserve=r.value.weapon.reserves[5]!=0||typed_box;
    const bool mode_extension=r.value.weapon_mode_available||r.value.native_weapon_mode||r.value.shared_quest_pickup_available||r.value.native_shared_quest_pickup;
    const bool fifth_reserve=r.value.weapon.reserves[4]!=0;
    const bool primary_extension=belt||fifth_reserve||mode_extension||sixth_reserve||r.value.weapon.fire_mode||r.value.weapon.reserves[3];
    const bool ammo=primary_extension||r.value.weapon.reserves_known||r.value.ammo_pickup_available||r.value.native_ammo_pickup!=native_weapon::Ammo::none;
    auto b=start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22:ammo?21:r.value.weapon.owned?20:(r.value.weapon_pickup_available||r.value.native_weapon_pickup)?19:r.value.weapon.section!=native_weapon::Section::none?18:r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11:r.gear?10:r.consumption?9:r.extended?8:r.flight?7:r.treatment?6:r.combat?5:r.weapon?4:r.supplies?3:2,r.ack);if(b.empty())return {};
    c::put(b,r.ordinal,4);c::put(b,std::uint8_t(r.value.status),1);c::put(b,r.value.medkits,1);c::put(b,r.value.inventory_known?1:0,1);c::put(b,r.value.capabilities&0xffu,1);
    if(r.supplies){c::put(b,r.value.bandages,1);c::put(b,r.value.bandages_known?1:0,1);}
    if(r.weapon){const auto& w=r.value.weapon;c::put(b,r.value.capabilities>>8,1);
        c::put(b,(w.known?1u:0u)|(w.present?2u:0u)|(w.hand?4u:0u),1);c::put(b,w.rounds,1);c::put(b,w.reserve,2);}
    if(r.combat)c::put(b,r.value.native_discharge,8);
    if(r.treatment)c::put(b,r.value.native_bandage_before,1);
    if(r.flight)c::put(b,r.value.native_discharge_flight?1u:0u,1);
    if(r.extended){
        c::put(b,r.value.extended.known?1u:0u,1);for(auto count:r.value.extended.counts)c::put(b,count,1);
        c::put(b,r.value.extended_mask,1);c::put(b,r.value.native_extended_code,1);c::put(b,r.value.native_extended_before,1);
    }
    if(r.consumption){
        const auto m=r.value.metabolism.value_or(managed_metabolism::Snapshot{});
        c::put(b,r.value.metabolism?1u:0u,1);
        for(auto word:{m.satiety_bits,m.radiation_bits,m.power_bits,m.max_power_bits})c::put(b,word,4);
        c::put(b,r.value.metabolic_health,2);c::put(b,r.value.consume_mask,1);c::put(b,r.value.native_consumed_code,1);c::put(b,r.value.native_consumed_before,1);
    }
    if(r.gear)c::put(b,(r.value.jacket_known?1u:0u)|(r.value.jacket_carried?2u:0u)|(r.value.jacket_pickup_available?4u:0u)|(r.value.native_jacket_pickup?8u:0u),1);
    if(r.expanded_boxes){c::put(b,r.value.box_mask,1);c::put(b,r.value.native_box_code,1);c::put(b,r.value.native_box_before,1);}
    if(r.jacket_drop)c::put(b,(r.value.jacket_drop_available?1u:0u)|(r.value.native_jacket_drop?2u:0u),1);
    if(r.echo)c::put(b,(r.value.echo_known?1u:0u)|(r.value.echo_carried?2u:0u)|(r.value.echo_pickup_available?4u:0u)|(r.value.native_echo_pickup?8u:0u),1);
    if(r.echo_drop)c::put(b,(r.value.echo_drop_available?1u:0u)|(r.value.native_echo_drop?2u:0u),1);
    if(r.echo_active)c::put(b,(r.value.echo_active?1u:0u)|(r.value.echo_activation_available?2u:0u)|(r.value.native_echo_activate?4u:0u)|(r.value.native_echo_deactivate?8u:0u),1);
    if(r.medusa)c::put(b,(r.value.medusa_known?1u:0u)|(r.value.medusa_carried?2u:0u)|(r.value.medusa_pickup_available?4u:0u)|(r.value.native_medusa_pickup?8u:0u),1);
    if(r.jacket_active)c::put(b,(r.value.jacket_active?1u:0u)|(r.value.jacket_activation_available?2u:0u)|(r.value.native_jacket_activate?4u:0u)|(r.value.native_jacket_deactivate?8u:0u),1);
    if(ammo||r.value.weapon.section!=native_weapon::Section::none||r.value.weapon_pickup_available||r.value.native_weapon_pickup||r.value.weapon.owned){
        c::put(b,std::uint16_t(r.value.weapon.section),2);c::put(b,r.value.weapon.capacity,1);
    }
    if(ammo||r.value.weapon_pickup_available||r.value.native_weapon_pickup||r.value.weapon.owned)c::put(b,(r.value.weapon_pickup_available?1u:0u)|(r.value.native_weapon_pickup?2u:0u)|(r.value.weapon_cycle_available?4u:0u)|(r.value.native_weapon_cycle?8u:0u),1);
    if(ammo||r.value.weapon.owned){c::put(b,r.value.weapon.owned,1);c::put(b,r.value.weapon.selected,2);}
    if(ammo){c::put(b,r.value.weapon.reserves_known?1u:0u,1);for(unsigned n=0;n<3;++n)c::put(b,r.value.weapon.reserves[n],2);
        c::put(b,r.value.ammo_pickup_available?1u:0u,1);c::put(b,std::uint8_t(r.value.native_ammo_pickup),1);c::put(b,r.value.native_ammo_count,2);}
    // V22 extends the exact old three-box receipt. Last byte is reserved
    // and canonical zero until a separately reviewed native mode action.
    if(primary_extension){c::put(b,r.value.weapon.reserves[3],2);c::put(b,r.value.weapon.fire_mode,1);c::put(b,0,1);}
    if(belt||fifth_reserve||mode_extension||sixth_reserve)c::put(b,(r.value.medusa_belt_active?1u:0u)|(r.value.medusa_belt_available?2u:0u)|(r.value.native_medusa_belt?4u:0u)|(r.value.native_medusa_unbelt?8u:0u),1);
    // V24 extends the complete V23 layout. Its optional belt flags and
    // fourth reserve/mode may all be zero, but its fifth count may not.
    if(fifth_reserve||mode_extension||sixth_reserve)c::put(b,r.value.weapon.reserves[4],2);
    // V25 alone carries actual stock mode readiness/settlement. Its older
    // fifth/belt fields may be zero; no absent flags may force this edition.
    if(mode_extension||sixth_reserve)c::put(b,(r.value.weapon_mode_available?1u:0u)|(r.value.native_weapon_mode?2u:0u)|(r.value.shared_quest_pickup_available?4u:0u)|(r.value.native_shared_quest_pickup?8u:0u),1);
    // V26 retains the complete prior mode layout. This sixth actual stock
    // reserve is the only extension reason, never an empty version bump.
    if(sixth_reserve)c::put(b,r.value.weapon.reserves[5],2);
    if(typed_box){
        c::put(b,std::uint16_t(r.value.box_weapon_section),2);c::put(b,std::uint8_t(r.value.box_ammo_type),1);c::put(b,r.value.box_ammo_count,2);
        c::put(b,std::uint16_t(r.value.native_box_weapon_section),2);c::put(b,(r.value.box_weapon_available?1u:0u)|(r.value.box_ammo_available?2u:0u),1);
    }
    if(repair){
        const auto put=[&](const std::optional<native_repair::Quote>& q){const auto v=q.value_or(native_repair::Quote{});c::put(b,v.logical,2);c::put(b,v.wear,4);c::put(b,v.price,4);c::put(b,v.money,4);};
        put(r.value.repair_quote);put(r.value.native_repair_paid);c::put(b,r.value.repair_money_after,4);
        c::put(b,(r.value.repair_quote?1u:0u)|(r.value.native_repair_paid?2u:0u),1);
        // Keep OV28 byte-for-byte identical. The newer format binds each
        // offer/payment to its own service provider and stock waiver.
        if(provider_repair){
            const auto service=[&](const auto& q){c::put(b,q?(std::uint8_t(q->provider)|(q->story_free?0x80u:0u)):0u,1);};
            service(r.value.repair_quote);service(r.value.native_repair_paid);
        }
    }
    return b;}
inline std::optional<Receipt> receipt(const std::uint8_t* d,std::size_t n){
    auto ack=read(d,n,2);bool supplies=false,weapon=false,combat=false,treatment=false,flight=false,extended=false,consumption=false,gear=false,expanded_boxes=false,jacket_drop=false,echo=false,echo_drop=false,echo_active=false,medusa=false,jacket_active=false;if(!ack){ack=read(d,n,3);supplies=bool(ack);}
    if(!ack){ack=read(d,n,4);supplies=weapon=bool(ack);}
    if(!ack){ack=read(d,n,5);supplies=weapon=combat=bool(ack);}
    if(!ack){ack=read(d,n,6);supplies=weapon=combat=treatment=bool(ack);}
    if(!ack){ack=read(d,n,7);supplies=weapon=combat=treatment=flight=bool(ack);}
    if(!ack){ack=read(d,n,8);supplies=weapon=combat=treatment=flight=extended=bool(ack);}
    if(!ack){ack=read(d,n,9);supplies=weapon=combat=treatment=flight=extended=consumption=bool(ack);}
    if(!ack){ack=read(d,n,10);supplies=weapon=combat=treatment=flight=extended=consumption=gear=bool(ack);}
    if(!ack){ack=read(d,n,11);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=bool(ack);}
    if(!ack){ack=read(d,n,12);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=bool(ack);}
    if(!ack){ack=read(d,n,13);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=bool(ack);}
    if(!ack){ack=read(d,n,14);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=bool(ack);}
    if(!ack){ack=read(d,n,15);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=bool(ack);}
    if(!ack){ack=read(d,n,16);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=bool(ack);}
    if(!ack){ack=read(d,n,17);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=bool(ack);}
    bool generic_weapon=false;
    if(!ack){ack=read(d,n,18);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=bool(ack);}
    bool pickup_weapon=false;
    if(!ack){ack=read(d,n,19);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bool(ack);}
    bool bank_weapon=false;
    if(!ack){ack=read(d,n,20);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=bool(ack);}
    bool native_ammo=false;
    if(!ack){ack=read(d,n,21);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=bool(ack);}
    bool primary_extension=false;
    if(!ack){ack=read(d,n,22);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=bool(ack);}
    bool native_belt=false;
    if(!ack){ack=read(d,n,23);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=bool(ack);}
    bool fifth_reserve=false;
    if(!ack){ack=read(d,n,24);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=bool(ack);}
    bool mode_extension=false;
    if(!ack){ack=read(d,n,25);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=mode_extension=bool(ack);}
    bool sixth_reserve=false;
    if(!ack){ack=read(d,n,26);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=mode_extension=sixth_reserve=bool(ack);}
    bool typed_box=false;
    if(!ack){ack=read(d,n,27);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=mode_extension=sixth_reserve=typed_box=bool(ack);}
    bool repair=false;
    if(!ack){ack=read(d,n,28);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=mode_extension=sixth_reserve=typed_box=repair=bool(ack);}
    bool provider_repair=false;
    if(!ack){ack=read(d,n,29);supplies=weapon=combat=treatment=flight=extended=consumption=gear=expanded_boxes=jacket_drop=echo=echo_drop=echo_active=medusa=jacket_active=generic_weapon=pickup_weapon=bank_weapon=native_ammo=primary_extension=native_belt=fifth_reserve=mode_extension=sixth_reserve=typed_box=repair=provider_repair=bool(ack);}
    if(!ack||n!=receipt_size(supplies,weapon,combat,treatment,flight,extended,consumption,gear,expanded_boxes,jacket_drop,echo,echo_drop,echo_active,medusa,jacket_active)+(generic_weapon?3:0)+(pickup_weapon?1:0)+(bank_weapon?3:0)+(native_ammo?11:0)+(primary_extension?4:0)+(native_belt?1:0)+(fifth_reserve?2:0)+(mode_extension?1:0)+(sixth_reserve?2:0)+(typed_box?8:0)+(repair?33:0)+(provider_repair?2:0))return {};c::Reader r{d+header,n-header};
    const auto ordinal=std::uint32_t(r.get(4));const auto status=Status(r.get(1));const auto count=std::uint8_t(r.get(1));const auto known=r.get(1);auto caps=Caps(r.get(1));
    const auto bandages=supplies?std::uint8_t(r.get(1)):std::uint8_t{};const auto bandages_known=supplies?r.get(1):0;
    WeaponState w{};unsigned flags=0;if(weapon){caps|=Caps(r.get(1)<<8);flags=unsigned(r.get(1));
        w={bool(flags&1),bool(flags&2),bool(flags&4),std::uint8_t(r.get(1)),std::uint16_t(r.get(2))};}
    const auto discharge=combat?r.get(8):0u;
    const auto bandage_before=treatment?std::uint8_t(r.get(1)):std::uint8_t{};
    const auto source_flight=flight?r.get(1):0u;
    ExtendedSupplyState extras{};unsigned extra_known=0;std::uint8_t mask=0,code=0,extra_before=0;
    if(extended){extra_known=unsigned(r.get(1));extras.known=extra_known!=0;for(auto& x:extras.counts)x=std::uint8_t(r.get(1));
        mask=std::uint8_t(r.get(1));code=std::uint8_t(r.get(1));extra_before=std::uint8_t(r.get(1));}
    Receipt out{*ack,ordinal,{status,count,known!=0,caps,bandages,bandages_known!=0,w,discharge,bandage_before,source_flight!=0,extras,mask,code,extra_before},supplies,weapon,combat,treatment,flight,extended,consumption,gear,expanded_boxes,jacket_drop,echo,echo_drop,echo_active,medusa,jacket_active};
    if(consumption){
        const auto known_metabolism=r.get(1);managed_metabolism::Snapshot m;
        m.satiety_bits=std::uint32_t(r.get(4));m.radiation_bits=std::uint32_t(r.get(4));m.power_bits=std::uint32_t(r.get(4));m.max_power_bits=std::uint32_t(r.get(4));
        if(known_metabolism>1||(!known_metabolism&&(m.satiety_bits||m.radiation_bits||m.power_bits||m.max_power_bits)))return {};
        if(known_metabolism)out.value.metabolism=m;
        out.value.metabolic_health=std::uint16_t(r.get(2));out.value.consume_mask=std::uint8_t(r.get(1));out.value.native_consumed_code=std::uint8_t(r.get(1));out.value.native_consumed_before=std::uint8_t(r.get(1));
    }
    if(gear){const auto jflags=r.get(1);if(jflags>15)return {};
        out.value.jacket_known=bool(jflags&1u);out.value.jacket_carried=bool(jflags&2u);
        out.value.jacket_pickup_available=bool(jflags&4u);out.value.native_jacket_pickup=bool(jflags&8u);}
    if(expanded_boxes){out.value.box_mask=std::uint8_t(r.get(1));out.value.native_box_code=std::uint8_t(r.get(1));out.value.native_box_before=std::uint8_t(r.get(1));}
    if(jacket_drop){const auto dflags=r.get(1);if(dflags>3)return {};out.value.jacket_drop_available=bool(dflags&1u);out.value.native_jacket_drop=bool(dflags&2u);}
    if(echo){const auto eflags=r.get(1);if(eflags>15)return {};
        out.value.echo_known=bool(eflags&1u);out.value.echo_carried=bool(eflags&2u);
        out.value.echo_pickup_available=bool(eflags&4u);out.value.native_echo_pickup=bool(eflags&8u);}
    if(echo_drop){const auto edflags=r.get(1);if(edflags>3)return {};
        out.value.echo_drop_available=bool(edflags&1u);out.value.native_echo_drop=bool(edflags&2u);}
    if(echo_active){const auto eaflags=r.get(1);if(eaflags>15)return {};
        out.value.echo_active=bool(eaflags&1u);out.value.echo_activation_available=bool(eaflags&2u);
        out.value.native_echo_activate=bool(eaflags&4u);out.value.native_echo_deactivate=bool(eaflags&8u);}
    if(medusa){const auto mflags=r.get(1);if(mflags>15)return {};
        out.value.medusa_known=bool(mflags&1u);out.value.medusa_carried=bool(mflags&2u);
        out.value.medusa_pickup_available=bool(mflags&4u);out.value.native_medusa_pickup=bool(mflags&8u);}
    if(jacket_active){const auto jaflags=r.get(1);if(jaflags>15)return {};
        out.value.jacket_active=bool(jaflags&1u);out.value.jacket_activation_available=bool(jaflags&2u);
        out.value.native_jacket_activate=bool(jaflags&4u);out.value.native_jacket_deactivate=bool(jaflags&8u);}
    if(generic_weapon){
        out.value.weapon.section=native_weapon::Section(r.get(2));out.value.weapon.capacity=std::uint8_t(r.get(1));
        if(out.value.weapon.section==native_weapon::Section::none&&!pickup_weapon)return {};
    }
    if(pickup_weapon){const auto wflags=r.get(1);if(bank_weapon?wflags>15:(!wflags||wflags>3))return {};out.value.weapon_pickup_available=bool(wflags&1u);out.value.native_weapon_pickup=bool(wflags&2u);out.value.weapon_cycle_available=bool(wflags&4u);out.value.native_weapon_cycle=bool(wflags&8u);}
    if(bank_weapon){out.value.weapon.owned=std::uint8_t(r.get(1));out.value.weapon.selected=std::uint16_t(r.get(2));if(!out.value.weapon.owned&&!native_ammo)return {};}
    if(native_ammo){const auto known_reserves=r.get(1);if(known_reserves>1||(!known_reserves&&!primary_extension))return {};out.value.weapon.reserves_known=known_reserves!=0;
        for(unsigned n=0;n<3;++n)out.value.weapon.reserves[n]=std::uint16_t(r.get(2));
        const auto ready=r.get(1);if(ready>1)return {};out.value.ammo_pickup_available=ready!=0;
        out.value.native_ammo_pickup=native_weapon::Ammo(r.get(1));out.value.native_ammo_count=std::uint16_t(r.get(2));}
    if(primary_extension){out.value.weapon.reserves[3]=std::uint16_t(r.get(2));out.value.weapon.fire_mode=std::uint8_t(r.get(1));
        if(r.get(1)||(!native_belt&&!out.value.weapon.reserves[3]&&!out.value.weapon.fire_mode))return {};}
    if(native_belt){const auto flags=r.get(1);if((!flags&&!fifth_reserve)||flags>15)return {};
        out.value.medusa_belt_active=bool(flags&1u);out.value.medusa_belt_available=bool(flags&2u);
        out.value.native_medusa_belt=bool(flags&4u);out.value.native_medusa_unbelt=bool(flags&8u);}
    if(fifth_reserve){out.value.weapon.reserves[4]=std::uint16_t(r.get(2));if(!mode_extension&&!out.value.weapon.reserves[4])return {};}
    if(mode_extension){const auto flags=r.get(1);if((!flags&&!sixth_reserve)||flags>15)return {};out.value.weapon_mode_available=bool(flags&1u);out.value.native_weapon_mode=bool(flags&2u);out.value.shared_quest_pickup_available=bool(flags&4u);out.value.native_shared_quest_pickup=bool(flags&8u);}
    if(sixth_reserve){out.value.weapon.reserves[5]=std::uint16_t(r.get(2));if(!out.value.weapon.reserves[5]&&!typed_box)return {};}
    if(typed_box){
        out.value.box_weapon_section=native_weapon::Section(r.get(2));out.value.box_ammo_type=native_weapon::Ammo(r.get(1));out.value.box_ammo_count=std::uint16_t(r.get(2));
        out.value.native_box_weapon_section=native_weapon::Section(r.get(2));
        const auto typed_flags=r.get(1);if(typed_flags>3||(!typed_flags&&!typed_box_code(out.value.native_box_code)&&!repair))return {};
        out.value.box_weapon_available=bool(typed_flags&1u);out.value.box_ammo_available=bool(typed_flags&2u);
    }else if(typed_box_code(out.value.native_box_code))return {};
    if(repair){
        const auto get=[&](){return native_repair::Quote{std::uint16_t(r.get(2)),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),std::uint32_t(r.get(4))};};
        auto offered=get(),paid=get();out.value.repair_money_after=std::uint32_t(r.get(4));const auto repair_flags=r.get(1);
        if(provider_repair){
            const auto service=[&](native_repair::Quote& q,bool present){
                const auto tag=r.get(1);if(!present)return tag==0u;
                q.provider=native_repair::Provider(tag&0x7fu);q.story_free=(tag&0x80u)!=0;
                return q.provider==native_repair::Provider::cardan||native_repair::story_provider(q.provider);
            };
            if(!service(offered,(repair_flags&1u)!=0)||!service(paid,(repair_flags&2u)!=0)||
               (!native_repair::story_provider(offered.provider)&&!native_repair::story_provider(paid.provider)))return {};
        }
        if(!repair_flags||repair_flags>3||((repair_flags&1u)?!native_repair::valid(offered):!(offered==native_repair::Quote{}))||
           ((repair_flags&2u)?!native_repair::valid(paid):!(paid==native_repair::Quote{})))return {};
        if(repair_flags&1u)out.value.repair_quote=offered;
        if(repair_flags&2u)out.value.native_repair_paid=paid;
    }
    return extra_known<=1&&source_flight<=1&&known<=1&&bandages_known<=1&&flags<=7&&!r.n&&valid(out)?std::optional<Receipt>(out):std::nullopt;
}
}
}
