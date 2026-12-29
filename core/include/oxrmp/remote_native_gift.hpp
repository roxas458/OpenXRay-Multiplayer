#pragma once
#include "oxrmp/remote_native_bag.hpp"
namespace oxrmp::remote_native_gift {
namespace nr=native_guest_role;namespace rb=remote_native_bag;namespace c=bootstrap::wire::codec;
constexpr auto ttl=std::chrono::milliseconds(750);
enum class Op:std::uint8_t {intent=1,receipt};
enum class Status:std::uint8_t {none=0,denied,applied,recovery,pending}; // pending is owner-local only
struct Target {std::uint8_t slot{};std::uint64_t birth{},role{};};
inline bool operator==(const Target& a,const Target& b){return a.slot==b.slot&&a.birth==b.birth&&a.role==b.role;}
inline bool valid(const Target& t){return t.slot==1?!t.birth&&!t.role:t.slot>=2&&t.slot<=bootstrap::max_managed_guests+1&&t.birth&&t.role;}
struct Choice {std::uint64_t basis{},edition{};std::uint16_t logical{};Target target;};
inline bool operator==(const Choice& a,const Choice& b){return a.basis==b.basis&&a.edition==b.edition&&a.logical==b.logical&&a.target==b.target;}
inline bool valid(const Choice& c){return c.basis&&c.edition&&c.logical&&valid(c.target);}
inline constexpr bool ordinary_supply(personal::Kind kind)noexcept{
    using K=personal::Kind;return kind==K::medkit||kind==K::bandage||kind==K::antirad||
        kind==K::bread||kind==K::sausage||kind==K::tin;
}
inline constexpr bool private_passive_gear(personal::Kind kind)noexcept{
    return kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::jacket;
}
// Native carrier and reserve box are each ONE physical private unit.
// A box's count is its contained stock cartridges, not independent items.
// Legacy original starter rows may be transferred with their real readback;
// unknown catalogue families, modded addons and unsupported boxes may not.
inline bool private_stock_item(personal::Kind kind)noexcept{
    return personal::weapon_kind(kind)||personal::ammo_kind(kind);
}
inline bool private_stock_row(const personal::Item& row)noexcept{
    if(!row.id||row.native_outfit)return false;
    if(personal::weapon_kind(row.kind)){
        return row.count==1&&!row.native_ammo&&personal::condition_float(row)&&
            row.rounds<=personal::magazine_capacity(row)&&
            (row.kind==personal::Kind::weapon?(row.native_weapon&&row.condition_bits&&native_weapon::private_supported(*row.native_weapon)):!row.native_weapon);
    }
    return personal::ammo_kind(row.kind)&&row.count&&row.count<=64&&row.condition==1000&&!row.condition_bits&&!row.rounds&&
        !row.native_weapon&&bool(row.native_ammo)==(row.kind==personal::Kind::ammo)&&native_weapon::private_cartridge_index(personal::ammo_type(row));
}
// Public actor0 conversion is a separate original factory/Take receipt.
// Only the exact previously observed whole stock reserve box uses it.
inline bool public_ammo_row(const personal::Item& row)noexcept{
    return personal::ammo_kind(row.kind)&&private_stock_row(row);
}
// Source may use historical starter-box identity; public actor0 has the
// canonical native box type. Quantity and pristine metadata remain exact.
inline bool matches_public_ammo(const personal::Item& wanted,const personal::Item& actual)noexcept{
    return public_ammo_row(wanted)&&public_ammo_row(actual)&&personal::ammo_type(wanted)==personal::ammo_type(actual)&&wanted.count==actual.count;
}
// Exact passive Echo or original novice/Sunrise suit. A legacy pristine
// novice may be materialized read-only; a known worn suit must retain every
// observed float condition bit. No arbitrary upgrade, artefact or firearm.
inline bool public_gear_row(const personal::Item& row)noexcept{
    if(!row.id||row.count!=1||row.rounds||row.native_weapon||row.native_ammo)return false;
    if(row.kind==personal::Kind::echo)return row.condition==1000&&!row.condition_bits&&!row.native_outfit;
    return row.kind==personal::Kind::jacket&&(!row.native_outfit||*row.native_outfit==personal::OutfitSection::sunrise)&&
        (row.condition_bits?personal::condition_float(row).has_value():!row.native_outfit&&row.condition==1000);
}
// Only a passive native game's authored initial mode can cross the
// stock spawn STATE. A different live mode is UPDATE-only (and that
// packet would quantize exact wear); never invent an alternate mode.
inline bool public_carrier_row(const personal::Item& row)noexcept{
    if(!personal::weapon_kind(row.kind)||!private_stock_row(row))return false;
    if(row.kind==personal::Kind::pm)return true; // historical stock PM
    const auto* stock=native_weapon::private_spec(row.native_weapon->section);
    return stock&&row.native_weapon->fire_mode==stock->mode_count-1;
}
inline bool matches_public_carrier(const personal::Item& wanted,const personal::Item& actual)noexcept{
    if(!public_carrier_row(wanted)||!public_carrier_row(actual)||actual.kind!=personal::Kind::weapon||
       wanted.rounds!=actual.rounds)return false;
    const auto a=personal::condition_float(wanted),b=personal::condition_value(actual);
    if(!a||!b||personal::condition_word(*a)!=personal::condition_word(*b))return false;
    if(wanted.native_weapon)return wanted.native_weapon==actual.native_weapon;
    const auto& w=*actual.native_weapon;
    return wanted.kind==personal::Kind::pm&&w.section==native_weapon::Section::pm&&w.capacity==8&&w.fire_mode==0;
}
inline bool public_equipment_row(const personal::Item& row)noexcept{
    return public_gear_row(row)||public_carrier_row(row);
}
inline bool selectable(const rb::Image& image,std::uint16_t logical){
    const auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& r){return r.id==logical;});
    if(!rb::valid(image)||row==image.rows.end())return false;
    const bool jacket=row->kind==personal::Kind::jacket;
    const bool typed=private_stock_item(row->kind);
    return (typed?private_stock_row(*row):(ordinary_supply(row->kind)||private_passive_gear(row->kind))&&row->count&&!row->native_weapon&&
        (!private_passive_gear(row->kind)||row->count==1)&&
        (jacket?personal::condition_value(*row).has_value():(row->condition==1000&&!row->condition_bits))&&!row->rounds)&&
        row->id!=image.hand&&row->id!=image.outfit&&row->id!=image.detector&&row->id!=image.belt;
}
// Exact same prior OH image. Public conversion supports one stock supply,
// a whole reserve box or exact passive equipment in a supported stock
// spawn state. Other gear still requires distinct native lifecycle proofs.
inline bool selectable_for(const rb::Image& image,std::uint16_t logical,const Target& target){
    if(!valid(target)||!selectable(image,logical))return false;
    if(target.slot!=1)return true;
    const auto row=std::find_if(image.rows.begin(),image.rows.end(),[&](const auto& r){return r.id==logical;});
    return row!=image.rows.end()&&(ordinary_supply(row->kind)||public_ammo_row(*row)||public_equipment_row(*row));
}
struct Frame{
    Op op;bootstrap::Token checkpoint;std::uint64_t request{},serial{},reply_to{};
    nr::Frame ack;Choice choice;Status status{};checkpoint_transfer::Digest tag{};
};
inline bool valid(const Frame& f){
    if(!c::token_ok(f.checkpoint)||f.checkpoint==f.ack.scope.token||!f.request||!f.serial||!nr::valid(f.ack)||
       f.ack.op!=nr::Op::acknowledge||!valid(f.choice)||
       f.choice.target.birth==f.ack.scope.identity.birth||f.choice.target.role==f.ack.solved.role)return false;
    return f.op==Op::intent?!f.reply_to&&f.status==Status::none:
        f.op==Op::receipt&&f.reply_to&&f.status>=Status::denied&&f.status<=Status::recovery;
}
struct Accepted {Frame request;rb::Source before;};
namespace wire {
constexpr std::size_t size=4+32+24+nr::wire::size+8+8+2+1+8+8+1+32;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='P'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','P',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put(b,f.request,8);c::put(b,f.serial,8);c::put(b,f.reply_to,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};b.insert(b.end(),ack.begin(),ack.end());
    c::put(b,f.choice.basis,8);c::put(b,f.choice.edition,8);c::put(b,f.choice.logical,2);b.push_back(f.choice.target.slot);
    c::put(b,f.choice.target.birth,8);c::put(b,f.choice.target.role,8);b.push_back(std::uint8_t(f.status));return b;
}
inline Bytes encode(const Frame& f){
    auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n!=size||d[3]<1||d[3]>2)return {};
    c::Reader r{d+4,n-4};Frame f{Op(d[3]),r.token(),r.get(8),r.get(8),r.get(8),{},{}};
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};f.ack=*ack;r.d+=nr::wire::size;r.n-=nr::wire::size;
    f.choice={r.get(8),r.get(8),std::uint16_t(r.get(2)),{std::uint8_t(r.get(1)),r.get(8),r.get(8)}};f.status=Status(r.get(1));
    std::copy(r.d,r.d+32,f.tag.begin());
    if(!valid(f)||!checkpoint_digest::valid(f.tag)||r.n!=32)return {};
    const auto canonical=payload(f);return canonical.size()==n-32&&std::equal(canonical.begin(),canonical.end(),d)?std::optional<Frame>{f}:std::nullopt;
}
}
}
