#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <tuple>

namespace oxrmp::native_weapon {
// Stable private SAVE identities for the original CoP in-game resources.
// No arbitrary data-driven factory path, model, section or weapon stats can
// be supplied by a network peer. The actual native class/config and current
// child/CSE ownership still require independent local proof.
enum class Section:std::uint16_t {none,pm,fort,pb,colt1911,desert_eagle,hpsa,beretta,usp,sig220,walther,
    abakan,ak74,ak74u,g36,groza,l85,lr300,mp5,pkm,sig550,vintorez,val,fn2000,
    bm16,toz34,protecta,spas12,wincheaster1300,svd,svu,svu_nimble,gauss,rg6,rpg7,
    ak74u_snag,desert_eagle_nimble,fn2000_nimble,fort_snag,g36_nimble,groza_nimble,groza_specops,mp5_nimble,
    pkm_zulus,pm_actor,protecta_nimble,sig220_nimble,sig550_luckygun,spas12_nimble,svd_nimble,usp_nimble,
    vintorez_nimble,wincheaster1300_trapper};
enum class Family:std::uint8_t {none,pistol,hpsa,magazined,ak74,groza,val,bm16,shotgun,svd,svu,rg6,rpg7};
enum class Ammo:std::uint8_t {none,fmj9x18,pmm9x18,fmj9x19,pbp9x19,fmj45,hydro45,fmj545,ap545,
    ss190_556,ap556,ap9x39,pab9x39,buck12,zhekan12,h1_762,pkm100,gauss,gauss_cardan,vog25,m209,og7b};
// Only these original stock cartridge sections currently have a real private
// CWeaponAmmo box/closed native carrier provider. Other catalogue data is value-only.
inline constexpr std::array<Ammo,6> private_cartridges{{Ammo::fmj9x18,Ammo::fmj9x19,Ammo::fmj45,Ammo::fmj545,Ammo::ss190_556,Ammo::h1_762}};
inline std::optional<unsigned> private_cartridge_index(Ammo id)noexcept{
    for(unsigned n=0;n<private_cartridges.size();++n)if(private_cartridges[n]==id)return n;
    return {};
}
inline const char* ammo_section(Ammo id)noexcept{
    switch(id){
    case Ammo::fmj9x18:return "ammo_9x18_fmj";case Ammo::pmm9x18:return "ammo_9x18_pmm";
    case Ammo::fmj9x19:return "ammo_9x19_fmj";case Ammo::pbp9x19:return "ammo_9x19_pbp";
    case Ammo::fmj45:return "ammo_11.43x23_fmj";case Ammo::hydro45:return "ammo_11.43x23_hydro";
    case Ammo::fmj545:return "ammo_5.45x39_fmj";case Ammo::ap545:return "ammo_5.45x39_ap";
    case Ammo::ss190_556:return "ammo_5.56x45_ss190";case Ammo::ap556:return "ammo_5.56x45_ap";
    case Ammo::ap9x39:return "ammo_9x39_ap";case Ammo::pab9x39:return "ammo_9x39_pab9";
    case Ammo::buck12:return "ammo_12x70_buck";case Ammo::zhekan12:return "ammo_12x76_zhekan";
    case Ammo::h1_762:return "ammo_7.62x54_7h1";case Ammo::pkm100:return "ammo_pkm_100";
    case Ammo::gauss:return "ammo_gauss";case Ammo::gauss_cardan:return "ammo_gauss_cardan";
    case Ammo::vog25:return "ammo_vog-25";case Ammo::m209:return "ammo_m209";case Ammo::og7b:return "ammo_og-7b";
    default:return nullptr;}
}
enum class Slot:std::uint8_t {none,sidearm,primary};
struct Entry{Section section;Family family;const char* name;};
inline constexpr Entry catalog[]{
    {Section::pm,Family::pistol,"wpn_pm"},{Section::fort,Family::pistol,"wpn_fort"},
    {Section::pb,Family::pistol,"wpn_pb"},{Section::colt1911,Family::pistol,"wpn_colt1911"},
    {Section::desert_eagle,Family::pistol,"wpn_desert_eagle"},{Section::hpsa,Family::hpsa,"wpn_hpsa"},
    {Section::beretta,Family::magazined,"wpn_beretta"},{Section::usp,Family::magazined,"wpn_usp"},
    {Section::sig220,Family::magazined,"wpn_sig220"},{Section::walther,Family::magazined,"wpn_walther"},
    {Section::abakan,Family::ak74,"wpn_abakan"},{Section::ak74,Family::ak74,"wpn_ak74"},
    {Section::ak74u,Family::ak74,"wpn_ak74u"},{Section::g36,Family::ak74,"wpn_g36"},{Section::groza,Family::ak74,"wpn_groza"},
    {Section::l85,Family::ak74,"wpn_l85"},{Section::lr300,Family::ak74,"wpn_lr300"},{Section::mp5,Family::magazined,"wpn_mp5"},
    {Section::pkm,Family::ak74,"wpn_pkm"},{Section::sig550,Family::ak74,"wpn_sig550"},{Section::vintorez,Family::ak74,"wpn_vintorez"},
    {Section::val,Family::val,"wpn_val"},{Section::fn2000,Family::groza,"wpn_fn2000"},
    {Section::bm16,Family::bm16,"wpn_bm16"},{Section::toz34,Family::bm16,"wpn_toz34"},
    {Section::protecta,Family::shotgun,"wpn_protecta"},{Section::spas12,Family::shotgun,"wpn_spas12"},
    {Section::wincheaster1300,Family::shotgun,"wpn_wincheaster1300"},
    {Section::svd,Family::svd,"wpn_svd"},{Section::svu,Family::svu,"wpn_svu"},
    {Section::svu_nimble,Family::svu,"wpn_svu_nimble"},{Section::gauss,Family::svd,"wpn_gauss"},
    {Section::rg6,Family::rg6,"wpn_rg-6"},{Section::rpg7,Family::rpg7,"wpn_rpg7"},
    {Section::ak74u_snag,Family::ak74,"wpn_ak74u_snag"},{Section::desert_eagle_nimble,Family::pistol,"wpn_desert_eagle_nimble"},
    {Section::fn2000_nimble,Family::groza,"wpn_fn2000_nimble"},{Section::fort_snag,Family::pistol,"wpn_fort_snag"},
    {Section::g36_nimble,Family::ak74,"wpn_g36_nimble"},{Section::groza_nimble,Family::ak74,"wpn_groza_nimble"},
    {Section::groza_specops,Family::ak74,"wpn_groza_specops"},{Section::mp5_nimble,Family::magazined,"wpn_mp5_nimble"},
    {Section::pkm_zulus,Family::ak74,"wpn_pkm_zulus"},{Section::pm_actor,Family::pistol,"wpn_pm_actor"},
    {Section::protecta_nimble,Family::shotgun,"wpn_protecta_nimble"},{Section::sig220_nimble,Family::magazined,"wpn_sig220_nimble"},
    {Section::sig550_luckygun,Family::ak74,"wpn_sig550_luckygun"},{Section::spas12_nimble,Family::shotgun,"wpn_spas12_nimble"},
    {Section::svd_nimble,Family::svd,"wpn_svd_nimble"},{Section::usp_nimble,Family::magazined,"wpn_usp_nimble"},
    {Section::vintorez_nimble,Family::ak74,"wpn_vintorez_nimble"},{Section::wincheaster1300_trapper,Family::shotgun,"wpn_wincheaster1300_trapper"}
};
inline const Entry* find(Section s)noexcept{for(const auto& row:catalog)if(row.section==s)return &row;return nullptr;}
inline const Entry* find(std::string_view s)noexcept{for(const auto& row:catalog)if(s==row.name)return &row;return nullptr;}
struct Record {
    Section section{};Family family{};Slot slot{};Ammo ammo{};
    std::uint8_t capacity{},addons{},fire_mode{};bool misfire{};
    bool operator==(const Record& b)const noexcept{
        return std::tie(section,family,slot,ammo,capacity,addons,fire_mode,misfire)==
            std::tie(b.section,b.family,b.slot,b.ammo,b.capacity,b.addons,b.fire_mode,b.misfire);
    }
};
inline bool valid(const Record& r)noexcept{
    const auto* stock=find(r.section);
    return stock&&stock->family==r.family&&(r.slot==Slot::sidearm||r.slot==Slot::primary)&&
        r.ammo>Ammo::none&&r.ammo<=Ammo::og7b&&r.capacity&&r.addons<=7&&r.fire_mode<=15;
}
// Closed first native family implementations. A complete catalogue value
// still does not grant factory, script, upgrade or addon authority.
// These exact original CoP sections resolve to four registered stock classes.
struct PrivateSpec{
    Section section;Family family;Ammo ammo;std::uint8_t capacity;Slot slot=Slot::sidearm;
    std::array<std::int8_t,3> modes{{1,0,0}};std::uint8_t mode_count=1;
};
inline constexpr PrivateSpec private_specs[]{
    {Section::pm,Family::pistol,Ammo::fmj9x18,8},{Section::fort,Family::pistol,Ammo::fmj9x18,12},
    {Section::colt1911,Family::pistol,Ammo::fmj45,7},{Section::desert_eagle,Family::pistol,Ammo::fmj45,8},
    {Section::hpsa,Family::hpsa,Ammo::fmj9x19,13},
    {Section::beretta,Family::magazined,Ammo::fmj9x19,15},{Section::walther,Family::magazined,Ammo::fmj9x19,16},
    {Section::sig220,Family::magazined,Ammo::fmj45,7},{Section::usp,Family::magazined,Ammo::fmj45,12},
    {Section::mp5,Family::magazined,Ammo::fmj9x19,30,Slot::primary,{{1,3,-1}},3},
    {Section::abakan,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,2,-1}},3},
    {Section::g36,Family::ak74,Ammo::ss190_556,30,Slot::primary,{{1,3,-1}},3},
    {Section::l85,Family::ak74,Ammo::ss190_556,30,Slot::primary,{{1,-1,0}},2},
    {Section::ak74u,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,-1,0}},2},
    {Section::ak74,Family::ak74,Ammo::fmj545,30,Slot::primary,{{1,-1,0}},2},
    {Section::lr300,Family::ak74,Ammo::ss190_556,30,Slot::primary,{{1,3,-1}},3},
    {Section::sig550,Family::ak74,Ammo::ss190_556,30,Slot::primary,{{1,-1,0}},2},
    {Section::svd,Family::svd,Ammo::h1_762,10,Slot::primary},
    {Section::svu,Family::svu,Ammo::h1_762,10,Slot::primary}
};
inline const PrivateSpec* private_spec(Section id)noexcept{for(const auto& row:private_specs)if(row.section==id)return &row;return nullptr;}
// Physical authored permanent optics in the closed private catalogue.
// Not an item-addon bit: the native raw flags must still be zero.
inline constexpr bool private_fixed_scope(Section s)noexcept{
    return s==Section::svd||s==Section::svu||s==Section::g36||s==Section::l85;
}
inline constexpr unsigned max_private_sidearms=4,max_private_magazine=30;
inline bool private_supported(const Record& r)noexcept{
    const auto* stock=private_spec(r.section);
    return valid(r)&&stock&&r.family==stock->family&&r.slot==stock->slot&&r.ammo==stock->ammo&&r.capacity==stock->capacity&&
        !r.addons&&r.fire_mode<stock->mode_count&&!r.misfire;
}
inline std::optional<std::uint8_t> next_private_mode(Record r,bool forward=true)noexcept{
    const auto* stock=private_spec(r.section);if(!private_supported(r)||!stock||stock->mode_count<2)return {};
    const auto n=stock->mode_count;
    return std::uint8_t((unsigned(r.fire_mode)+(forward?1u:unsigned(n)-1u))%n);
}
// Mode is a retained, observed mutable field. Knowledge about every other
// stock descriptor remains exact, including unsupported/unique variants.
inline bool retains_identity(std::optional<Record> before,std::optional<Record> after)noexcept{
    if(before==after)return true;
    if(!before||!after||!private_supported(*before)||!private_supported(*after))return false;
    before->fire_mode=after->fire_mode;return before==after;
}
}
