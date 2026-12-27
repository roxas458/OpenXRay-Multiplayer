#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include "oxrmp/managed_wound.hpp"
class CCustomOutfit;
namespace oxrmp::managed_projectile {
// Preflight the exact local actor damage table before invoking the stock
// CDamageManager data loader. It extracts raw comma-separated fields into
// a fixed native buffer before trimming; count raw bytes, including spaces.
// This is ordinary asset validation, unrelated to network receipt authority.
inline bool damage_columns_fit(std::string_view text,std::size_t stock_capacity)noexcept{
    if(!stock_capacity||text.empty())return false;
    std::size_t begin=0;
    for(;;){
        const auto separator=text.find(',',begin);
        const auto width=(separator==std::string_view::npos?text.size():separator)-begin;
        if(!width||width>=stock_capacity)return false;
        if(separator==std::string_view::npos)return true;
        begin=separator+1;
    }
}
// Values copied from one actual stock ObjectHit, at the exact managed body
// step. This is purely local: no wire format, requested damage or actor pointer.
// Host-local only: the exact owned native slot and stock armor preview.
// This is constructed by Registry while it owns a live ArmorWearProof,
// never by a packet or from a serialized condition percentage.
struct ArmorImpact {const CCustomOutfit* outfit{};float effective{};bool adds_wound{};};
struct Impact {std::uint64_t serial{},step{};std::uint16_t bone{},material{};float power{},ap{};std::array<float,3> direction{};std::uint64_t order{};bool durable_wounds{},melee{};float impulse{};};
// The original loaded AA data carries Wound impulse separately from damage.
// The bounded stock values include strong ordinary boar variants; no peer
// may send an impulse, and firearms must leave this closed field at zero.
inline bool valid_melee_impulse(float value)noexcept{return std::isfinite(value)&&value>=0.f&&value<=2000.f;}
inline bool valid(const Impact& x)noexcept{
    const auto& d=x.direction;const float norm=d[0]*d[0]+d[1]*d[1]+d[2]*d[2];
    return x.serial&&x.step&&x.bone<64&&(x.melee||x.material!=UINT16_MAX)&&std::isfinite(x.power)&&x.power>0.f&&x.power<=1000.f&&
        std::isfinite(x.ap)&&x.ap>=0.f&&x.ap<=1000.f&&(x.melee?(x.durable_wounds&&x.ap==0.f&&valid_melee_impulse(x.impulse)):x.impulse==0.f)&&std::isfinite(norm)&&std::abs(norm-1.f)<=.01f;
}
// Exactly one stock AddWound may extend the target bone or append that bone
// in native vector order. No other wound kind/row/bleeding flag may change.
inline bool wound_follows(const managed_wound::Snapshot& before,const managed_wound::Snapshot& after,
        unsigned bone,unsigned type,bool created)noexcept{
    namespace w=managed_wound;
    if(!w::valid(before)||!w::valid(after)||bone>=w::max_bones||type>=w::hit_types)return false;
    if(!created)return before==after;
    if(before.bleeding!=after.bleeding)return false;
    bool found=false;
    if(after.rows.size()<before.rows.size())return false;
    for(std::size_t i=0;i<before.rows.size();++i){
        const auto& a=before.rows[i];const auto& b=after.rows[i];
        if(a.bone!=b.bone)return false;
        if(a.bone!=bone){if(a!=b)return false;continue;}
        found=true;
        if(!b.size_bits[type]||b.size_bits[type]<a.size_bits[type])return false;
        for(unsigned j=0;j<w::hit_types;++j)if(j!=type&&a.size_bits[j]!=b.size_bits[j])return false;
    }
    if(found)return after.rows.size()==before.rows.size();
    if(after.rows.size()!=before.rows.size()+1)return false;
    const auto& row=after.rows.back();if(row.bone!=bone||!row.size_bits[type])return false;
    for(unsigned j=0;j<w::hit_types;++j)if(j!=type&&row.size_bits[j])return false;
    return true;
}
constexpr std::size_t capacity=64;
struct Batch {std::array<Impact,capacity> hits{};std::size_t count{};};
class Queue final {
    Batch batch_;std::uint64_t last_{};
public:
    bool pending()const noexcept{return batch_.count!=0;}
    bool ready()const noexcept{return batch_.count<capacity;}
    void clear()noexcept{batch_.count=0;} // high-water is never reset on a gap
    bool push(const Impact& hit,std::uint64_t solved)noexcept{
        if(!ready()||!valid(hit)||hit.serial<=last_||hit.step!=solved||(pending()&&batch_.hits[0].step!=solved))return false;
        batch_.hits[batch_.count++]=hit;last_=hit.serial;return true;
    }
    std::optional<Batch> take(std::uint64_t after,std::uint64_t through)noexcept{
        if(!pending()||through<=after||batch_.hits[0].step!=after)return {};
        const auto out=batch_;clear();return out;
    }
};
}
