#pragma once
#include "oxrmp/personal_profile.hpp"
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
    case A::fmj9x19:return native_weapon::ammo_section(A::pbp9x19);case A::fmj45:return native_weapon::ammo_section(A::hydro45);default:return nullptr;}
}
inline std::optional<AmmoCatalog> ammo(std::string_view text,native_weapon::Ammo selected=native_weapon::Ammo::fmj9x18)noexcept{
    const auto* primary=native_weapon::ammo_section(selected);const auto* other_ammo=alternate_for(selected);if(!primary||!other_ammo)return {};
    if(text.empty()||text.size()>128)return {};
    const auto trim=[](std::string_view s){while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
        while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);return s;};
    AmmoCatalog out;bool found=false,other=false;
    while(true){
        const auto sep=text.find(',');const auto name=trim(text.substr(0,sep));
        if(name.empty()||out.size>=out.names.size())return {};
        if(name==primary){if(found)return {};found=true;out.fmj_index=out.size;}
        else if(name==other_ammo){if(other)return {};other=true;}
        else return {};
        out.names[out.size++]=name==primary?std::string_view(primary):std::string_view(other_ammo);
        if(sep==std::string_view::npos)break;
        text.remove_prefix(sep+1);
    }
    return found?std::optional<AmmoCatalog>(out):std::nullopt;
}
}
