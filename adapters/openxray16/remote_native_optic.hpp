#pragma once
#include "remote_private_bag_display.hpp"
#include "prepared_guest_body_config.hpp"
#include <cmath>

namespace oxrmp::remote_native_optic {
// This is ONLY local first-eye presentation for the original stock CoP
// virtual item. It does not call CWeapon::OnZoomIn/Out, modify actor/weapon
// zoom state, aim input, physics, the source item, or send an action.
inline std::optional<bool> installed_flag(const char* section,const char* key,bool absent){
    if(!pSettings||!pSettings->section_exist(section))return {};
    if(!pSettings->line_exist(section,key))return absent;
    const auto text=remote_bag_display::installed_value(section,key);if(!text)return {};
    const bool yes=*text=="true"||*text=="on"||*text=="yes"||*text=="1";
    const bool no=*text=="false"||*text=="off"||*text=="no"||*text=="0";
    return (yes||no)&&pSettings->r_bool(section,key)==yes?std::optional<bool>{yes}:std::nullopt;
}
// Closed original UI identities. Only the exact installed held section
// can select one of these native texture roots, never a peer-supplied path.
enum class ScopeStyle:std::uint8_t {none,classic,l85,g36};
inline constexpr ScopeStyle scope_style(native_weapon::Section section)noexcept{
    using S=native_weapon::Section;
    if(!native_weapon::private_fixed_scope(section))return ScopeStyle::none;
    switch(section){case S::svd:case S::svu:return ScopeStyle::classic;
    case S::l85:return ScopeStyle::l85;case S::g36:return ScopeStyle::g36;default:return ScopeStyle::none;}
}
inline constexpr const char* scope_tag(ScopeStyle style)noexcept{
    switch(style){case ScopeStyle::classic:return "wpn_crosshair";case ScopeStyle::l85:return "wpn_crosshair_l85";
    case ScopeStyle::g36:return "wpn_crosshair_g36";default:return nullptr;}
}
inline std::optional<float> installed_fov(const native_guest_action::WeaponState& actual,float normal){
    namespace nw=native_weapon;namespace bag=remote_bag_display;
    if(!native_guest_action::valid(actual)||!actual.known||!actual.present||!actual.hand||
       !std::isfinite(normal)||normal<10.f||normal>160.f)return {};
    const auto section=actual.section==nw::Section::none?nw::Section::pm:actual.section;
    const auto* stock=nw::private_spec(section);const auto* catalog=nw::find(section);
    if(!stock||!catalog||stock->family!=catalog->family||native_guest_action::magazine_capacity(actual)!=stock->capacity)return {};
    const auto* name=catalog->name;const auto* ammo=nw::ammo_section(stock->ammo);
    const auto cls=bag::installed_value(name,"class"),ammunition=bag::installed_value(name,"ammo_class");
    const auto slot=bag::installed_number(name,"slot"),capacity=bag::installed_number(name,"ammo_mag_size");
    const auto scope=bag::installed_number(name,"scope_status");
    if(!cls||*cls!=bag::stock_family(stock->family)||!slot||*slot!=std::uint8_t(stock->slot)||
       !capacity||*capacity!=stock->capacity||!ammo||!ammunition||!bag::listed_ammo(*ammunition,ammo)||!scope||*scope>2u)return {};
    // The closed actual game inventory currently represents either an
    // original fixed scope or no installed addon. Never infer an attached,
    // dynamic, night vision or detector optic from local configuration alone.
    const bool fixed=nw::private_fixed_scope(section);const auto style=scope_style(section);
    if(fixed?*scope!=1u:*scope==1u)return {};
    if(fixed){const auto texture=bag::installed_value(name,"scope_texture");if(style==ScopeStyle::none||!texture||*texture!=scope_tag(style))return {};}
    const auto enabled=installed_flag(name,"zoom_enabled",false),dynamic=installed_flag(name,"scope_dynamic_zoom",false);
    if(!enabled||!*enabled||!dynamic||*dynamic||pSettings->line_exist(name,"scope_nightvision")||pSettings->line_exist(name,"scope_alive_detector"))return {};
    // Stock CWeaponMagazined::InitAddons and CActor::currentFOV use the
    // installed original config scalar, not a value supplied by a peer.
    // Fixed scope texture/HUD remains a separate native UI integration.
    const auto raw=bag::installed_value(name,"scope_zoom_factor");if(!raw)return {};
    const auto original=guest_actor::body_config::detail::scalar(*raw);
    if(!original||pSettings->r_float(name,"scope_zoom_factor")!=*original)return {};
    const float fov=*original*0.75f;
    return std::isfinite(fov)&&fov>=1.f&&fov<normal?std::optional<float>{fov}:std::nullopt;
}
}
