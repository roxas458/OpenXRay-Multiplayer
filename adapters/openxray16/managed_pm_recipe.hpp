#pragma once
#include "oxrmp/personal_profile.hpp"
#include <array>
#include <optional>
#include <string_view>
namespace oxrmp::managed_supply::pm_recipe {
// This carrier domain is intentionally closed to the single stock pistol
// already represented in the durable personal profile. It is not a weapon
// action, a factory section from a peer, or a grant of any ammunition.
inline constexpr const char* section="wpn_pm";
inline constexpr const char* cartridge="ammo_9x18_fmj";
inline constexpr const char* alternate="ammo_9x18_pmm";
inline constexpr unsigned magazine_size=8;
inline bool item(const personal::Item& row)noexcept{
    return row.id&&row.kind==personal::Kind::pm&&row.count==1&&row.condition<=1000&&row.rounds<=magazine_size&&personal::condition_float(row).has_value();
}
struct AmmoCatalog {
    std::array<std::string_view,2> names{};unsigned size{},fmj_index{};
    bool operator==(const AmmoCatalog& b)const noexcept{return names==b.names&&size==b.size&&fmj_index==b.fmj_index;}
};
// Actual stock local ammo array ordering is preserved. The durable PM row
// has one cartridge type (FMJ), so its actual native index is discovered from
// the installed config, never assumed or selected by the guest. The known
// alternate may be present in the stock table but is not instantiated.
inline std::optional<AmmoCatalog> ammo(std::string_view text)noexcept{
    if(text.empty()||text.size()>128)return {};
    const auto trim=[](std::string_view s){while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
        while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);return s;};
    AmmoCatalog out;bool found=false,other=false;
    while(true){
        const auto sep=text.find(',');const auto name=trim(text.substr(0,sep));
        if(name.empty()||out.size>=out.names.size())return {};
        if(name==cartridge){if(found)return {};found=true;out.fmj_index=out.size;}
        else if(name==alternate){if(other)return {};other=true;}
        else return {};
        out.names[out.size++]=name==cartridge?std::string_view(cartridge):std::string_view(alternate);
        if(sep==std::string_view::npos)break;
        text.remove_prefix(sep+1);
    }
    return found?std::optional<AmmoCatalog>(out):std::nullopt;
}
}
