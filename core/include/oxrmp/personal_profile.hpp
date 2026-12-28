#pragma once
#include "oxrmp/party_profile.hpp"
#include "oxrmp/managed_wound.hpp"
#include "oxrmp/managed_metabolism.hpp"
#include "oxrmp/managed_survival.hpp"
#include "oxrmp/managed_medusa_belt.hpp"
#include "oxrmp/native_weapon_catalog.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

// Personal data is NOT host world's A-Life save, party reserve, or permission to
// create an engine object. The caller must independently enroll a durable member
// in a specific campaign: neither a nickname, endpoint slot nor session nonce is one.
namespace oxrmp::personal {
using Guid=party_profile::Guid;
class Binding {
    std::string manifest_;
    Guid campaign_,player_;
    Binding(const Profile& profile,Guid campaign,Guid player)
        :manifest_(profile.manifest),campaign_(campaign),player_(player){}
    friend std::optional<Binding> bind_guest(const Profile&,Guid,Guid);
public:
    const std::string& manifest() const noexcept{return manifest_;}
    const Guid& campaign() const noexcept{return campaign_;}
    const Guid& player() const noexcept{return player_;}
};
inline std::optional<Binding> bind_guest(const Profile& profile,Guid campaign,Guid player){
    if(!party_profile::is_campaign(profile)||campaign==Guid{}||player==Guid{})return {};
    return Binding(profile,campaign,player);
}

// Closed, versioned capacity-limited inventory. IDs are local to THIS profile;
// they never identify ALife objects or authorize world/inventory transfers.
// Ammo is counted in cartridges, consumables in complete units.
enum class Kind:std::uint8_t { medkit=1,bandage,antirad,bread,sausage,tin,pm,ammo9x18,jacket,echo,medusa,weapon,ammo };
enum class OutfitSection:std::uint8_t {sunrise=1}; // exact original stalker_outfit
struct Item {
    std::uint16_t id{};
    Kind kind{};
    std::uint16_t count{},condition{}; // 0..1000 (wear); stackables must be pristine
    std::uint8_t rounds{}; // loaded PM rounds, not included in loose ammunition count
    // Actual PM or novice jacket stock wear may change by less than one displayed permille.
    // Legacy V1..V3 values are quantized and never imply exact native bits.
    std::optional<std::uint32_t> condition_bits{};
    // V10 generic original stock weapon identity. Carrier fields are
    // observed native data; the old PM row remains byte-for-byte unchanged.
    std::optional<::oxrmp::native_weapon::Record> native_weapon{};
    std::optional<OutfitSection> native_outfit{}; // V11 exact section, absent historical novice
    std::optional<::oxrmp::native_weapon::Ammo> native_ammo{}; // V12 exact original box section
};
inline bool ammo_kind(Kind k)noexcept{return k==Kind::ammo9x18||k==Kind::ammo;}
inline native_weapon::Ammo ammo_type(const Item& row)noexcept{
    return row.kind==Kind::ammo9x18?native_weapon::Ammo::fmj9x18:
        (row.kind==Kind::ammo?row.native_ammo.value_or(native_weapon::Ammo::none):native_weapon::Ammo::none);
}
inline bool weapon_kind(Kind k)noexcept{return k==Kind::pm||k==Kind::weapon;}
inline unsigned magazine_capacity(const Item& row)noexcept{
    return row.kind==Kind::pm?8u:(row.kind==Kind::weapon&&row.native_weapon?row.native_weapon->capacity:0u);
}

inline bool operator==(const Item& a,const Item& b){
    return a.id==b.id&&a.kind==b.kind&&a.count==b.count&&a.condition==b.condition&&a.rounds==b.rounds&&a.condition_bits==b.condition_bits&&a.native_weapon==b.native_weapon&&a.native_outfit==b.native_outfit&&a.native_ammo==b.native_ammo;
}
inline constexpr std::uint32_t max_condition_bits=0x3f800000u; // canonical binary32 +1.f
inline std::optional<std::uint32_t> condition_word(float actual) noexcept{
    const auto word=managed_wound::bits(actual);
    return word<=max_condition_bits?std::optional<std::uint32_t>(word):std::nullopt;
}
inline std::optional<std::uint16_t> condition_permille(std::uint32_t word) noexcept{
    if(word>max_condition_bits)return {};
    return static_cast<std::uint16_t>(std::lround(managed_wound::value(word)*1000.f));
}
// Exact known value only; absent is not a native observation. Reject a word
// inconsistent with the existing UI projection or on unsupported gear.
inline std::optional<float> condition_value(const Item& row) noexcept{
    if((!weapon_kind(row.kind)&&row.kind!=Kind::jacket)||row.count!=1||!row.condition_bits)return {};
    const auto projected=condition_permille(*row.condition_bits);
    if(!projected||*projected!=row.condition)return {};
    return managed_wound::value(*row.condition_bits);
}
// Actual restoration may intentionally use the older quantized materialization
// when no exact word was saved. This helper never upgrades absent knowledge.
inline std::optional<float> condition_float(const Item& row) noexcept{
    if(row.condition_bits)return condition_value(row);
    if(row.condition>1000)return {};
    return row.condition*.001f;
}
// Called by a separately verified native PM provider after genuine stock
// readback; not a durability or mutation permission by itself.
inline bool exact_pm_condition(Item& row,float actual) noexcept{
    if(!weapon_kind(row.kind)||row.count!=1)return false;
    const auto word=condition_word(actual);if(!word)return false;
    const auto projected=condition_permille(*word);if(!projected)return false;
    row.condition=*projected;row.condition_bits=*word;return true;
}
// The only new exact-wear catalog row: one actual native novice jacket.
// This helper does not grant, equip or repair the item.
inline bool exact_jacket_condition(Item& row,float actual) noexcept{
    if(row.kind!=Kind::jacket||row.count!=1||row.rounds)return false;
    const auto word=condition_word(actual);if(!word)return false;
    const auto projected=condition_permille(*word);if(!projected)return false;
    row.condition=*projected;row.condition_bits=*word;return true;
}
// Exact actual owner condition values. A legacy profile's absence is not
// a fabricated fresh actor or authorization for a native treatment.
using Metabolism=managed_metabolism::Snapshot;
using managed_metabolism::valid;
// V9 exact installed native worn-jacket identity, measured from the real
// owned original body and its actual alternate skin/armor table. Value
// data only: never an engine pointer, peer selector or equip authority.
struct NativeWornOutfit {
    std::uint16_t logical{};std::uint32_t condition_bits{};
    std::uint64_t base_model{},base_rig{},skin_model{},skin_rig{},armor_profile{};
    bool operator==(const NativeWornOutfit& b)const noexcept{
        return logical==b.logical&&condition_bits==b.condition_bits&&base_model==b.base_model&&base_rig==b.base_rig&&
            skin_model==b.skin_model&&skin_rig==b.skin_rig&&armor_profile==b.armor_profile;
    }
};
inline bool valid(const NativeWornOutfit& w)noexcept{
    return w.logical&&w.condition_bits<=max_condition_bits&&w.base_model&&w.base_rig&&w.skin_model&&w.skin_rig&&w.armor_profile;
}
struct State {
    std::uint16_t health{1000},hand{},outfit{},detector{}; // 0 means no item equipped
    std::vector<Item> items;
    // Legacy profiles did not record currency. Unknown is NOT zero and
    // never authorizes a debit, reward or starter money grant.
    std::optional<std::uint32_t> money{};
    // Old V1/V2 profiles never recorded actual wounds. Unknown is not
    // an empty wound list, and cannot prove that healing occurred.
    std::optional<managed_wound::Snapshot> wounds{};
    // Only the native condition owner/clock may supply this known value.
    std::optional<Metabolism> metabolism{};
    // V6 only: exact stock psychic health. Absence in V1-V5 is unknown,
    // not full psychic health or permission to apply a telepathic hit.
    std::optional<std::uint32_t> psy_health_bits{};
    // V8: actual detached owner-only INFO_DATA snapshot; unknown remains
    // unknown. A separate raw Lua counter is never inferred from the flags.
    std::optional<managed_survival::Snapshot> survival{};
    // Absent in every V1-V8 record, even if its generic outfit ID is set.
    std::optional<NativeWornOutfit> native_worn{};
    std::uint16_t belt{}; // actual exact occupied stock Medusa belt logical row
    std::optional<managed_medusa_belt::Clock> medusa_clock{}; // V13 measured effect continuation
};
inline bool operator==(const State& a,const State& b){
    return a.health==b.health&&a.hand==b.hand&&a.outfit==b.outfit&&a.detector==b.detector&&a.items==b.items&&a.money==b.money&&a.wounds==b.wounds&&a.metabolism==b.metabolism&&a.psy_health_bits==b.psy_health_bits&&a.survival==b.survival&&a.native_worn==b.native_worn&&a.belt==b.belt&&a.medusa_clock==b.medusa_clock;
}
inline bool retains_wound_knowledge(const State& before,const State& after) noexcept{return !before.wounds||after.wounds.has_value();}
inline bool retains_psy_knowledge(const State& before,const State& after) noexcept{return !before.psy_health_bits||after.psy_health_bits.has_value();}
inline bool retains_survival_knowledge(const State& before,const State& after) noexcept{
    return !before.survival||(after.survival&&(!before.survival->counter||after.survival->counter.has_value()));
}
inline bool retains_metabolism_knowledge(const State& before,const State& after) noexcept{
    return (!before.metabolism||after.metabolism.has_value())&&retains_psy_knowledge(before,after)&&retains_survival_knowledge(before,after)&&(!before.medusa_clock||after.medusa_clock.has_value());
}
inline bool has_condition_knowledge(const State& state) noexcept{
    return std::any_of(state.items.begin(),state.items.end(),[](const auto& item){return item.condition_bits.has_value();});
}
inline bool retains_condition_knowledge(const State& before,const State& after) noexcept{
    // Keeping the same claimed active outfit cannot downgrade an exact
    // measured native descriptor into an older generic outfit ID. A later
    // real unequip remains a separate native operation; this is value-only.
    if(before.native_worn&&after.outfit==before.native_worn->logical&&!after.native_worn)return false;
    for(const auto& old:before.items)if(old.condition_bits){
        const auto item=std::find_if(after.items.begin(),after.items.end(),[&](const auto& row){return row.id==old.id;});
        if(item!=after.items.end()&&(item->kind!=old.kind||!item->condition_bits||!native_weapon::retains_identity(old.native_weapon,item->native_weapon)||!(item->native_outfit==old.native_outfit)))return false;
    }
    return true; // an actually removed item has no condition to retain
}
inline constexpr unsigned capacity=64;
inline bool valid(const State& s){
    if(s.health>1000||s.items.size()>capacity||(s.wounds&&(!s.money||!managed_wound::valid(*s.wounds)))||
       (s.metabolism&&(!s.money||!s.wounds||!valid(*s.metabolism)))||
       (s.psy_health_bits&&(!s.metabolism||!managed_metabolism::valid_psy(*s.psy_health_bits)))||
       (s.survival&&(!s.psy_health_bits||!managed_survival::valid(*s.survival))))return false;
    if(s.native_worn&&(!valid(*s.native_worn)||!s.health||s.outfit!=s.native_worn->logical||s.detector||
       !s.money||!s.wounds||!s.metabolism||!s.psy_health_bits))return false;
    if(s.medusa_clock&&(!managed_medusa_belt::valid(*s.medusa_clock)||!s.metabolism||!s.psy_health_bits))return false;
    bool hand=!s.hand,outfit=!s.outfit,detector=!s.detector,worn=!s.native_worn,belt=!s.belt,sunrise=false;
    unsigned previous=0,total=0;
    for(const auto& i:s.items){
        if(i.id<=previous||i.kind<Kind::medkit||i.kind>Kind::ammo||!i.count||i.count>1024||i.condition>1000)return false;
        previous=i.id;total+=i.count;if(total>4096)return false;
        const bool single=weapon_kind(i.kind)||i.kind==Kind::jacket||i.kind==Kind::echo||i.kind==Kind::medusa;
        if(bool(i.native_weapon)!=(i.kind==Kind::weapon)||(i.native_weapon&&(!s.money||!i.condition_bits||!native_weapon::valid(*i.native_weapon))))return false;
        if((single&&i.count!=1)||(!single&&i.condition!=1000)||i.rounds>magazine_capacity(i)||(i.condition_bits&&(!s.money||!condition_value(i))))return false;
        if(bool(i.native_ammo)!=(i.kind==Kind::ammo)||(i.native_ammo&&(!s.money||!native_weapon::private_cartridge_index(*i.native_ammo))))return false;
        if(i.native_outfit&&(i.kind!=Kind::jacket||*i.native_outfit!=OutfitSection::sunrise||!i.condition_bits||!s.money))return false;
        if(i.kind==Kind::medusa&&(!s.money||i.condition!=1000||i.condition_bits))return false;
        if(i.id==s.hand)hand=weapon_kind(i.kind);
        if(i.id==s.outfit){outfit=i.kind==Kind::jacket;sunrise=outfit&&i.native_outfit==OutfitSection::sunrise;
            if(s.native_worn)worn=outfit&&i.condition_bits&&*i.condition_bits==s.native_worn->condition_bits;}

        if(i.id==s.detector)detector=i.kind==Kind::echo;
        if(i.id==s.belt)belt=i.kind==Kind::medusa;
    }
    return hand&&outfit&&detector&&worn&&belt&&(!s.belt||sunrise);
}
// OXRMP starter kit v1, a project rule rather than a copy of the stock actor.
// No host inventory (or other actor state) is an argument to enrollment.
inline State starter(){
    return {1000,1,0,0,{{1,Kind::pm,1,1000,0},{2,Kind::ammo9x18,16,1000,0},
        {3,Kind::medkit,1,1000,0},{4,Kind::bandage,2,1000,0},{5,Kind::bread,1,1000,0}}};
}
// A host explicitly creating a managed-supplies development profile gets this
// recipe only on first enrollment. Existing profiles are never converted.
inline State managed_starter(){
    return {1000,0,0,0,{{3,Kind::medkit,1,1000,0},{4,Kind::bandage,2,1000,0},{5,Kind::bread,1,1000,0}},0u};
}
// A separate explicit fresh managed development enrollment. The native
// owner must first prove the actual complete detached stock ruck. The PM
// remains carried/empty; eight cartridges form exactly one passive box.
inline State managed_armed_starter(){
    auto state=managed_starter();
    state.items.insert(state.items.begin(),{{1,Kind::pm,1,1000,0},{2,Kind::ammo9x18,8,1000,0}});
    return state;
}
struct Record{std::uint32_t revision{};State state;};
using Bytes=std::vector<std::uint8_t>;
// V1 unknown balance and V2 known balance remain byte-for-byte unchanged.
// V3 has a known balance AND known ordered wounds (including known empty):
// after item rows, one count byte, one exact bleeding flag, then per wound
// one bone byte and twelve little-endian binary32 words before the checksum.
// V4 has at least one exact PM condition word. Header byte 7 is the wound
// presence flag (0/1) in V4 only. After the item rows, a count byte and ordered
// (logical row u16, exact condition u32) pairs precede the optional unchanged
// V3 wound section. Old versions are emitted unchanged for unknown PM words.
// V5 additionally stores an exact native metabolism snapshot. It requires
// known money AND wounds (header byte 7 = 1), retains the V4 ordered
// condition extension (now permitted to contain zero words), then stores
// four binary32 words before the unchanged V3 wound block.
// V6 keeps those exact four words, adds one independent binary32 psychic
// health word before the unchanged wound block, and requires known V5 state.
// V8 requires exact V6 condition data and a known independent native info
// owner. After the psyche word, a presence mask + two u64 receive timestamps
// + independent u32 Lua counter. Unknown fields have canonical zero bytes.
// V7 keeps its original jacket-only layout; all V1-V7 bytes remain unchanged
// when the independent survival owner is unknown.
// V9 additionally carries the exact worn logical/native condition identity,
// original + worn installed model/rig hashes and actual armor table/config
// hash before the wound block. It requires known V6 physiology, exact jacket
// wear and exclusive outfit slot. Bit 3 distinguishes optional V8 survival.
// V10 alone adds a sorted weapon descriptor table before exact condition
// rows. Each closed section/family/slot/ammo record is value-only, not a
// native factory grant. Bits 0..4 select wound/metabolism/psy/survival/worn.
// V1-V9 encoding is unchanged when no generic weapon row is present.
inline constexpr std::size_t fixed_bytes=8+32+4+8+4,currency_bytes=4,row_bytes=8,
    condition_header_bytes=1,condition_row_bytes=6,metabolism_bytes=16,psy_health_bytes=4,survival_bytes=1+8+8+4,native_worn_bytes=2+4+5*8,weapon_header_bytes=1,weapon_row_bytes=11,outfit_header_bytes=1,outfit_row_bytes=3,ammo_header_bytes=1,ammo_row_bytes=3,belt_clock_bytes=10,wound_header_bytes=2,wound_row_bytes=1+4*managed_wound::hit_types,
    max_bytes=fixed_bytes+currency_bytes+128+capacity*row_bytes+condition_header_bytes+capacity*condition_row_bytes+weapon_header_bytes+capacity*weapon_row_bytes+outfit_header_bytes+capacity*outfit_row_bytes+ammo_header_bytes+capacity*ammo_row_bytes+belt_clock_bytes+metabolism_bytes+psy_health_bytes+survival_bytes+native_worn_bytes+wound_header_bytes+managed_wound::max_rows*wound_row_bytes;
static_assert(max_bytes<=UINT16_MAX); // immutable group member size is a u16
namespace detail {
inline void put(Bytes& b,std::uint64_t x,unsigned n){
    while(n--){b.push_back(static_cast<std::uint8_t>(x));x>>=8;}
}
inline std::uint64_t get(const Bytes& b,std::size_t& pos,unsigned n){
    std::uint64_t value=0;
    for(unsigned i=0;i<n;++i)value|=std::uint64_t(b[pos++])<<(8*i);
    return value;
}
// Detect accidental truncation/bit errors only. Not an authentication tag.
inline std::uint32_t check(const Bytes& b,std::size_t n){
    std::uint32_t v=2166136261u;for(std::size_t i=0;i<n;++i){v^=b[i];v*=16777619u;}return v;
}
}
inline Bytes encode(const Binding& key,const Record& r){
    if(!r.revision||!valid(r.state)||(r.state.belt&&(!r.state.medusa_clock||!r.state.native_worn))||key.manifest().empty()||key.manifest().size()>128)return {};
    const auto precise=static_cast<unsigned>(std::count_if(r.state.items.begin(),r.state.items.end(),[](const auto& i){return i.condition_bits.has_value();}));
    // V7 is required solely when exact novice-jacket wear exists. Its
    // independent physiology flags preserve unknown fields as unknown; the
    // actual same-bag pre-body witness need not invent V6 condition data.
    // All previous V1-V6 bytes remain identical for all previously valid rows.
    const bool jacket_wear=std::any_of(r.state.items.begin(),r.state.items.end(),[](const auto& i){return i.kind==Kind::jacket&&i.condition_bits.has_value();});
    const auto weapons=static_cast<unsigned>(std::count_if(r.state.items.begin(),r.state.items.end(),[](const auto& i){return i.native_weapon.has_value();}));
    const auto outfits=static_cast<unsigned>(std::count_if(r.state.items.begin(),r.state.items.end(),[](const auto& i){return i.native_outfit.has_value();}));
    // V11 retains the V10 weapon table (possibly empty) then exact outfit section rows.
    // V12 keeps both preceding tables and adds ordered exact ammo descriptors.
    const auto ammo=static_cast<unsigned>(std::count_if(r.state.items.begin(),r.state.items.end(),[](const auto& i){return i.native_ammo.has_value();}));
    const bool belt_clock=r.state.medusa_clock.has_value();
    // A long game-time skip can leave one long interval OR one product
    // pending. Normal profiles (including all existing V13) stay identical.
    const bool long_clock=belt_clock&&managed_medusa_belt::long_clock(*r.state.medusa_clock);
    const auto version=static_cast<std::uint8_t>(long_clock?14:belt_clock?13:ammo?12:outfits?11:weapons?10:r.state.native_worn?9:r.state.survival?8:jacket_wear?7:r.state.psy_health_bits?6:r.state.metabolism?5:precise?4:r.state.wounds?3:r.state.money?2:1);
    const auto flags=static_cast<std::uint8_t>((belt_clock||ammo||outfits||weapons)?((r.state.wounds?1u:0u)|(r.state.metabolism?2u:0u)|(r.state.psy_health_bits?4u:0u)|
        (r.state.survival?8u:0u)|(r.state.native_worn?16u:0u)):r.state.native_worn?(7u|(r.state.survival?8u:0u)):r.state.survival?7:jacket_wear?((r.state.wounds?1u:0u)|(r.state.metabolism?2u:0u)|(r.state.psy_health_bits?4u:0u)):
        ((precise||r.state.metabolism)&&r.state.wounds?1u:0u));
    Bytes b{'O','P','R','F',version,static_cast<std::uint8_t>(key.manifest().size()),static_cast<std::uint8_t>(r.state.items.size()),flags};
    for(const auto& id:{key.campaign(),key.player()})for(auto v:id)detail::put(b,v,8);
    b.insert(b.end(),key.manifest().begin(),key.manifest().end());
    detail::put(b,r.revision,4);
    for(auto x:{r.state.health,r.state.hand,r.state.outfit,r.state.detector})detail::put(b,x,2);
    if(r.state.money)detail::put(b,*r.state.money,currency_bytes);
    for(const auto& i:r.state.items){
        detail::put(b,i.id,2);detail::put(b,static_cast<unsigned>(i.kind),1);detail::put(b,i.count,2);
        detail::put(b,i.condition,2);detail::put(b,i.rounds,1);
    }
    if(belt_clock||ammo||outfits||weapons){
        detail::put(b,weapons,1);
        for(const auto& i:r.state.items)if(i.native_weapon){const auto& w=*i.native_weapon;
            detail::put(b,i.id,2);detail::put(b,std::uint16_t(w.section),2);detail::put(b,std::uint8_t(w.family),1);
            detail::put(b,std::uint8_t(w.slot),1);detail::put(b,std::uint8_t(w.ammo),1);detail::put(b,w.capacity,1);
            detail::put(b,w.addons,1);detail::put(b,w.fire_mode,1);detail::put(b,w.misfire?1u:0u,1);}
    }
    if(belt_clock||ammo||outfits){
        detail::put(b,outfits,1);
        for(const auto& item:r.state.items)if(item.native_outfit){detail::put(b,item.id,2);detail::put(b,std::uint8_t(*item.native_outfit),1);}
    }
    if(belt_clock||ammo){
        detail::put(b,ammo,1);
        for(const auto& item:r.state.items)if(item.native_ammo){detail::put(b,item.id,2);detail::put(b,std::uint8_t(*item.native_ammo),1);}
    }
    if(belt_clock){detail::put(b,r.state.belt,2);detail::put(b,r.state.medusa_clock->elapsed_bits,4);detail::put(b,r.state.medusa_clock->pending_bits,4);}
    if(belt_clock||ammo||outfits||weapons||precise||r.state.metabolism){
        detail::put(b,precise,1);
        for(const auto& i:r.state.items)if(i.condition_bits){detail::put(b,i.id,2);detail::put(b,*i.condition_bits,4);}
    }
    if(r.state.metabolism){
        const auto& m=*r.state.metabolism;
        for(auto word:{m.satiety_bits,m.radiation_bits,m.power_bits,m.max_power_bits})detail::put(b,word,4);
    }
    if(r.state.psy_health_bits)detail::put(b,*r.state.psy_health_bits,psy_health_bytes);
    if(r.state.survival){
        const auto& actual=*r.state.survival;
        detail::put(b,(actual.marked?1u:0u)|(actual.anabiotic?2u:0u)|(actual.counter?4u:0u),1);
        detail::put(b,actual.marked.value_or(0),8);detail::put(b,actual.anabiotic.value_or(0),8);
        detail::put(b,actual.counter.value_or(0),4);
    }
    if(r.state.native_worn){
        const auto& w=*r.state.native_worn;detail::put(b,w.logical,2);detail::put(b,w.condition_bits,4);
        for(auto word:{w.base_model,w.base_rig,w.skin_model,w.skin_rig,w.armor_profile})detail::put(b,word,8);
    }
    if(r.state.wounds){
        detail::put(b,r.state.wounds->rows.size(),1);
        detail::put(b,r.state.wounds->bleeding?1u:0u,1);
        for(const auto& row:r.state.wounds->rows){
            detail::put(b,row.bone,1);for(const auto word:row.size_bits)detail::put(b,word,4);
        }
    }
    detail::put(b,detail::check(b,b.size()),4);return b;
}
inline std::optional<Record> decode(const Binding& key,const Bytes& b){
    if(b.size()<fixed_bytes||b.size()>max_bytes||b[0]!='O'||b[1]!='P'||b[2]!='R'||b[3]!='F'||
       (b[4]!=1&&b[4]!=2&&b[4]!=3&&b[4]!=4&&b[4]!=5&&b[4]!=6&&b[4]!=7&&b[4]!=8&&b[4]!=9&&b[4]!=10&&b[4]!=11&&b[4]!=12&&b[4]!=13&&b[4]!=14)||!b[5]||b[5]>128||b[5]!=key.manifest().size()||b[6]>capacity||(b[4]<4&&b[7])||
       (b[4]<7&&(b[7]>1||(b[4]>=5&&b[7]!=1)))||(b[4]==7&&(b[7]>7||((b[7]&2)&&!(b[7]&1))||((b[7]&4)&&!(b[7]&2))))||(b[4]==8&&b[7]!=7)||(b[4]==9&&b[7]!=7&&b[7]!=15)||
       ((b[4]>=10)&&(b[7]>31||((b[7]&2)&&!(b[7]&1))||((b[7]&4)&&!(b[7]&2))||
          ((b[7]&8)&&!(b[7]&4))||((b[7]&16)&&(b[7]&7)!=7))))return {};
    const bool belt_version=b[4]==13||b[4]==14;
    const bool ammo_version=b[4]==12||belt_version,outfit_version=b[4]==11||ammo_version;
    const bool weapon_version=b[4]==10||outfit_version,jacket_version=b[4]==7,worn_version=b[4]==9||(weapon_version&&bool(b[7]&16));
    const bool survival_version=b[4]==8||((worn_version||weapon_version)&&bool(b[7]&8));
    const bool known=b[4]>=2,metabolism_known=(jacket_version||weapon_version)?bool(b[7]&2):b[4]>=5,
        psy_known=b[4]==6||((jacket_version||weapon_version)&&bool(b[7]&4))||survival_version||worn_version,precise=b[4]>=4,wound_known=b[4]==3||(precise&&bool(b[7]&1));
    std::size_t base_size=fixed_bytes+(known?currency_bytes:0)+b[5]+row_bytes*b[6];
    if(weapon_version){
        if(b.size()<base_size+weapon_header_bytes)return {};
        const auto count=b[base_size-4];if((!count&&!outfit_version)||count>b[6])return {};
        base_size+=weapon_header_bytes+count*weapon_row_bytes;
    }
    if(outfit_version){
        if(b.size()<base_size+outfit_header_bytes)return {};
        const auto count=b[base_size-4];if((!count&&!ammo_version)||count>b[6])return {};
        base_size+=outfit_header_bytes+count*outfit_row_bytes;
    }
    if(ammo_version){
        if(b.size()<base_size+ammo_header_bytes)return {};
        const auto count=b[base_size-4];if((!count&&!belt_version)||count>b[6])return {};
        base_size+=ammo_header_bytes+count*ammo_row_bytes;
    }
    if(belt_version){
        if(b.size()<base_size+belt_clock_bytes)return {};
        base_size+=belt_clock_bytes;
    }
    if(precise){
        if(b.size()<base_size+condition_header_bytes)return {};
        const auto count=b[base_size-4];if((!count&&!metabolism_known&&!weapon_version)||count>b[6])return {};
        base_size+=condition_header_bytes+count*condition_row_bytes;
    }
    if(metabolism_known){
        if(b.size()<base_size+metabolism_bytes)return {};
        base_size+=metabolism_bytes;
    }
    if(psy_known){
        if(b.size()<base_size+psy_health_bytes)return {};
        base_size+=psy_health_bytes;
    }
    if(survival_version){
        if(b.size()<base_size+survival_bytes)return {};
        base_size+=survival_bytes;
    }
    if(worn_version){if(b.size()<base_size+native_worn_bytes)return {};base_size+=native_worn_bytes;}
    if(wound_known){
        if(b.size()<base_size+wound_header_bytes)return {};
        const auto wound_pos=base_size-4;
        const auto rows=b[wound_pos];
        if(rows>managed_wound::max_rows||b[wound_pos+1]>1||b.size()!=base_size+wound_header_bytes+rows*wound_row_bytes)return {};
    }else if(b.size()!=base_size)return {};
    std::size_t tail=b.size()-4;
    const auto checksum=detail::check(b,tail);
    if(checksum!=detail::get(b,tail,4))return {};
    std::size_t pos=8;
    for(const auto& id:{key.campaign(),key.player()})for(auto v:id)if(v!=detail::get(b,pos,8))return {};
    if(!std::equal(key.manifest().begin(),key.manifest().end(),b.begin()+pos))return {};
    pos+=b[5];
    auto u16=[&](){return static_cast<std::uint16_t>(detail::get(b,pos,2));};
    Record r;r.revision=static_cast<std::uint32_t>(detail::get(b,pos,4));
    r.state.health=u16();r.state.hand=u16();r.state.outfit=u16();r.state.detector=u16();
    if(known)r.state.money=static_cast<std::uint32_t>(detail::get(b,pos,currency_bytes));
    for(unsigned i=0;i<b[6];++i){
        Item entry;entry.id=u16();entry.kind=static_cast<Kind>(detail::get(b,pos,1));entry.count=u16();
        entry.condition=u16();entry.rounds=static_cast<std::uint8_t>(detail::get(b,pos,1));r.state.items.push_back(entry);
    }
    if(weapon_version){
        const auto count=detail::get(b,pos,1);std::uint16_t previous=0;
        for(unsigned n=0;n<count;++n){
            const auto id=u16();if(id<=previous)return {};
            const auto item=std::find_if(r.state.items.begin(),r.state.items.end(),[&](const Item& row){return row.id==id;});
            if(item==r.state.items.end()||item->kind!=Kind::weapon||item->native_weapon)return {};
            native_weapon::Record w;w.section=native_weapon::Section(u16());w.family=native_weapon::Family(detail::get(b,pos,1));
            w.slot=native_weapon::Slot(detail::get(b,pos,1));w.ammo=native_weapon::Ammo(detail::get(b,pos,1));
            w.capacity=std::uint8_t(detail::get(b,pos,1));w.addons=std::uint8_t(detail::get(b,pos,1));
            w.fire_mode=std::uint8_t(detail::get(b,pos,1));const auto jam=detail::get(b,pos,1);if(jam>1)return {};
            w.misfire=jam!=0;if(!native_weapon::valid(w))return {};item->native_weapon=w;previous=id;
        }
    }
    if(outfit_version){
        const auto count=detail::get(b,pos,1);std::uint16_t prior=0;
        for(unsigned n=0;n<count;++n){
            const auto id=u16();const auto section=OutfitSection(detail::get(b,pos,1));
            if(id<=prior||section!=OutfitSection::sunrise)return {};
            const auto row=std::find_if(r.state.items.begin(),r.state.items.end(),[&](const auto& item){return item.id==id;});
            if(row==r.state.items.end()||row->kind!=Kind::jacket||row->native_outfit)return {};
            row->native_outfit=section;prior=id;
        }
    }
    if(ammo_version){
        const auto count=detail::get(b,pos,1);std::uint16_t prior=0;
        for(unsigned n=0;n<count;++n){
            const auto id=u16();const auto section=native_weapon::Ammo(detail::get(b,pos,1));
            if(id<=prior||!native_weapon::private_cartridge_index(section))return {};
            const auto row=std::find_if(r.state.items.begin(),r.state.items.end(),[&](const auto& item){return item.id==id;});
            if(row==r.state.items.end()||row->kind!=Kind::ammo||row->native_ammo)return {};
            row->native_ammo=section;prior=id;
        }
    }
    if(belt_version){
        r.state.belt=u16();managed_medusa_belt::Clock clock{std::uint32_t(detail::get(b,pos,4)),std::uint32_t(detail::get(b,pos,4))};
        if(!managed_medusa_belt::valid(clock)||managed_medusa_belt::long_clock(clock)!=(b[4]==14))return {};r.state.medusa_clock=clock;
    }
    bool jacket_wear=false;
    if(precise){
        const auto count=static_cast<unsigned>(detail::get(b,pos,1));std::uint16_t previous=0;
        for(unsigned n=0;n<count;++n){
            const auto id=u16();if(id<=previous)return {};
            const auto item=std::find_if(r.state.items.begin(),r.state.items.end(),[&](const Item& row){return row.id==id;});
            if(item==r.state.items.end()||(item->kind!=Kind::pm&&!(weapon_version&&item->kind==Kind::weapon)&&((!jacket_version&&!survival_version&&!worn_version&&!weapon_version)||item->kind!=Kind::jacket))||item->condition_bits)return {};
            if(item->kind==Kind::jacket)jacket_wear=true;
            item->condition_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));previous=id;
        }
    }
    if((!weapon_version&&!survival_version&&!worn_version&&jacket_wear!=jacket_version)||(worn_version&&!jacket_wear))return {}; // V7 only for actual jacket wear; V8 may also carry it
    if(metabolism_known){
        Metabolism m;
        m.satiety_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));m.radiation_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));
        m.power_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));m.max_power_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));
        if(!valid(m))return {};
        r.state.metabolism=m;
    }
    if(psy_known){
        const auto word=static_cast<std::uint32_t>(detail::get(b,pos,psy_health_bytes));
        if(!managed_metabolism::valid_psy(word))return {};
        r.state.psy_health_bits=word;
    }
    if(survival_version){
        const auto mask=detail::get(b,pos,1),marked=detail::get(b,pos,8),anabiotic=detail::get(b,pos,8),counter=detail::get(b,pos,4);
        if(mask>7||(!(mask&1)&&marked)||(!(mask&2)&&anabiotic)||(!(mask&4)&&counter))return {};
        managed_survival::Snapshot actual;
        if(mask&1)actual.marked=marked;
        if(mask&2)actual.anabiotic=anabiotic;
        if(mask&4)actual.counter=static_cast<std::uint32_t>(counter);
        if(!managed_survival::valid(actual))return {};
        r.state.survival=actual;
    }
    if(worn_version){
        NativeWornOutfit w;w.logical=u16();w.condition_bits=static_cast<std::uint32_t>(detail::get(b,pos,4));
        w.base_model=detail::get(b,pos,8);w.base_rig=detail::get(b,pos,8);w.skin_model=detail::get(b,pos,8);
        w.skin_rig=detail::get(b,pos,8);w.armor_profile=detail::get(b,pos,8);
        if(!valid(w))return {};r.state.native_worn=w;
    }
    if(wound_known){
        managed_wound::Snapshot wound;
        const auto rows=static_cast<unsigned>(detail::get(b,pos,1));
        wound.bleeding=detail::get(b,pos,1)!=0;wound.rows.reserve(rows);
        for(unsigned n=0;n<rows;++n){
            managed_wound::Row row;row.bone=static_cast<std::uint8_t>(detail::get(b,pos,1));
            for(auto& word:row.size_bits)word=static_cast<std::uint32_t>(detail::get(b,pos,4));
            wound.rows.push_back(row);
        }
        r.state.wounds=std::move(wound);
    }
    if(pos!=b.size()-4||!r.revision||!valid(r.state)||(r.state.belt&&(!r.state.medusa_clock||!r.state.native_worn)))return {};
    return r;
}
}
