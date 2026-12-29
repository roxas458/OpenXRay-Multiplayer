#pragma once
#include "oxrmp/personal_profile.hpp"
#include "prepared_guest_body_config.hpp"
#include <array>
#include <optional>
#include <string_view>
namespace oxrmp::managed_supply::pm_recipe {
// Native carrier domain is closed to the independently reviewed stock
// CWeaponPM family and exact installed FMJ table. A catalogue value alone
// is not a factory path from a peer or a grant of any ammunition.
inline constexpr const char* section="wpn_pm";
inline constexpr const char* cartridge="ammo_9x18_fmj";
inline constexpr const char* alternate="ammo_9x18_pmm";
inline constexpr unsigned magazine_size=8,max_private_magazine=native_weapon::max_private_magazine;
inline const char* section_for(const personal::Item& row)noexcept{
    if(row.kind==personal::Kind::pm&&!row.native_weapon)return section;
    if(row.kind==personal::Kind::weapon&&row.native_weapon&&native_weapon::private_supported(*row.native_weapon)){
        const auto* stock=native_weapon::find(row.native_weapon->section);return stock?stock->name:nullptr;
    }
    return nullptr;
}
inline native_weapon::Slot slot_for(const personal::Item& row)noexcept{
    const auto* stock=row.native_weapon?native_weapon::private_spec(row.native_weapon->section):nullptr;
    return stock?stock->slot:native_weapon::Slot::sidearm;
}
struct ModeTable {
    std::array<std::int8_t,3> values{{1,0,0}};unsigned count=1;bool explicit_modes{};
    bool operator==(const ModeTable& b)const noexcept{return values==b.values&&count==b.count&&explicit_modes==b.explicit_modes;}
};
inline unsigned mode_index(const personal::Item& row)noexcept{return row.native_weapon?row.native_weapon->fire_mode:0u;}
// Exact known original stock local fire-mode vocabulary only. Do not infer
// a new queue mode from a peer, unknown section or changed installed list.
inline std::optional<ModeTable> installed_modes(const native_weapon::PrivateSpec& stock,unsigned selected,
        std::optional<std::string_view> text)noexcept{
    ModeTable result;result.values=stock.modes;result.count=stock.mode_count;
    if(!result.count||result.count>result.values.size()||selected>=result.count)return {};
    if(!text)return result.count==1?std::optional<ModeTable>(result):std::nullopt;
    if(text->empty()||text->size()>32)return {};
    result.explicit_modes=true;
    auto list=*text;unsigned n=0;
    for(;;){
        const auto sep=list.find(',');auto token=list.substr(0,sep);
        while(!token.empty()&&(token.front()==' '||token.front()=='\t'))token.remove_prefix(1);
        while(!token.empty()&&(token.back()==' '||token.back()=='\t'))token.remove_suffix(1);
        if(n>=result.count)return {};
        const auto wanted=result.values[n]==1?std::string_view("1"):result.values[n]==2?std::string_view("2"):result.values[n]==3?std::string_view("3"):std::string_view("-1");
        if(token!=wanted)return {}; ++n;
        if(sep==std::string_view::npos)break;list.remove_prefix(sep+1);
    }
    return n==result.count?std::optional<ModeTable>(result):std::nullopt;
}
inline std::optional<ModeTable> modes(const personal::Item& row,std::optional<std::string_view> text)noexcept{
    if(!section_for(row))return {};
    const auto* stock=native_weapon::private_spec(row.native_weapon?row.native_weapon->section:native_weapon::Section::pm);
    return stock?installed_modes(*stock,mode_index(row),text):std::nullopt;
}
// Stock CInifile r_float uses atof; original CoP appends a lowercase
// f to this particular native field in eight closed stock sections.
// Do not relax the general scalar parser or accept arbitrary suffixes.
inline std::optional<float> control_inertion_text(std::string_view raw){
    if(raw.empty()||raw.size()>32)return {};
    if(raw.back()=='f')raw.remove_suffix(1);
    const auto value=guest_actor::body_config::detail::scalar(raw);
    return value&&*value>=.01f&&*value<=100.f?value:std::nullopt;
}
// Public stock CSE constructor default remains 90 in its legacy
// a_current field. Native stock net_Spawn does NOT materialize it.
// Private CSE readback remains zero in its separate checked provider.
inline constexpr bool public_auxiliary_default(unsigned value)noexcept{return value==0||value==90;}
inline unsigned capacity_for(const personal::Item& row)noexcept{return section_for(row)?personal::magazine_capacity(row):0;}
inline native_weapon::Ammo loaded_ammo(const personal::Item& row)noexcept{return row.native_weapon?row.native_weapon->ammo:native_weapon::Ammo::fmj9x18;}
inline bool legacy_reserve_matches(const personal::Item& row)noexcept{return loaded_ammo(row)==native_weapon::Ammo::fmj9x18;}
inline bool item(const personal::Item& row)noexcept{
    return row.id&&section_for(row)&&row.count==1&&row.condition<=1000&&(!row.native_weapon||row.condition_bits)&&row.rounds<=capacity_for(row)&&personal::condition_float(row).has_value();
}
struct AmmoCatalog {
    std::array<std::string_view,2> names{};unsigned size{},fmj_index{};
    bool operator==(const AmmoCatalog& b)const noexcept{return names==b.names&&size==b.size&&fmj_index==b.fmj_index;}
};
// Actual stock local ammo array ordering is preserved. The durable PM row
// has one cartridge type (FMJ), so its actual native index is discovered from
// the installed config, never assumed or selected by the guest. The known
// alternate may be present in the stock table but is not instantiated.
inline const char* alternate_for(native_weapon::Ammo selected)noexcept{
    using A=native_weapon::Ammo;switch(selected){case A::fmj9x18:return alternate;
    case A::fmj9x19:return native_weapon::ammo_section(A::pbp9x19);case A::fmj45:return native_weapon::ammo_section(A::hydro45);case A::fmj545:return native_weapon::ammo_section(A::ap545);
    case A::ss190_556:return native_weapon::ammo_section(A::ap556);default:return nullptr;}
}
inline std::optional<AmmoCatalog> ammo(std::string_view text,native_weapon::Ammo selected=native_weapon::Ammo::fmj9x18)noexcept{
    const auto* primary=native_weapon::ammo_section(selected);const auto* other_ammo=alternate_for(selected);
    // Some original stock classes have exactly one authored ammo section.
    // Do not manufacture an alternate or accept an unknown/modded section.
    if(!primary||!native_weapon::private_cartridge_index(selected))return {};
    if(text.empty()||text.size()>128)return {};
    const auto trim=[](std::string_view s){while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
        while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);return s;};
    AmmoCatalog out;bool found=false,other=false;
    while(true){
        const auto sep=text.find(',');const auto name=trim(text.substr(0,sep));
        if(name.empty()||out.size>=out.names.size())return {};
        if(name==primary){if(found)return {};found=true;out.fmj_index=out.size;}
        else if(other_ammo&&name==other_ammo){if(other)return {};other=true;}
        else return {};
        out.names[out.size++]=name==primary?std::string_view(primary):std::string_view(other_ammo);
        if(sep==std::string_view::npos)break;
        text.remove_prefix(sep+1);
    }
    return found?std::optional<AmmoCatalog>(out):std::nullopt;
}
}
