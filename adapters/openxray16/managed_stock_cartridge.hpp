#pragma once
#include "managed_pm_recipe.hpp"
#include "managed_jacket_recipe.hpp"
#include "managed_echo_recipe.hpp"
#include "prepared_guest_body_config.hpp"
#include "item_script_policy.hpp"
#include "WeaponAmmo.h"
#include "ShootingObject.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrServerEntities/clsid_game.h"
#include "object_factory.h"
#include <charconv>
#include <cstring>
namespace oxrmp::managed_supply::cartridge_recipe {
// Strict preflight before reading native stock constructor/CCartridge data.
// Local asset values only. All effects remain dormant until an actual owner
// action is implemented; this is not shooting authorization or a wire type.
struct Reader {
    const CInifile* ini{pSettings};
    const char* text(const char* section,const char* key)const{
        return ini&&ini->section_exist(section)&&ini->line_exist(section,key)?ini->r_string(section,key):nullptr;
    }
    bool present(const char* section,const char* key)const{return ini&&ini->section_exist(section)&&ini->line_exist(section,key);}
    std::optional<float> number(const char* section,const char* key,float lo,float hi)const{
        const auto* raw=text(section,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::scalar(raw);
        if(!v||*v<lo||*v>hi||ini->r_float(section,key)!=*v)return {};
        return v;
    }
    std::optional<u32> natural(const char* section,const char* key,u32 lo,u32 hi)const{
        const auto* raw=text(section,key);if(!raw||!*raw||xr_strlen(raw)>32)return {};
        const auto* start=guest_actor::body_config::detail::space(raw);u32 value{};
        const auto parsed=std::from_chars(start,raw+xr_strlen(raw),value);
        if(parsed.ec!=std::errc{}||*guest_actor::body_config::detail::space(parsed.ptr)||value<lo||value>hi||value>INT32_MAX||
           ini->r_u32(section,key)!=value)return {};
        return value;
    }
    std::optional<bool> flag(const char* section,const char* key,std::optional<bool> absent={})const{
        if(!present(section,key))return absent;
        const auto* raw=text(section,key);if(!raw||!*raw||xr_strlen(raw)>5)return {};
        std::string v(raw);for(auto& c:v)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
        const bool yes=v=="on"||v=="yes"||v=="true"||v=="1";
        const bool no=v=="off"||v=="no"||v=="false"||v=="0";
        return (yes||no)&&ini->r_bool(section,key)==yes?std::optional<bool>(yes):std::nullopt;
    }
    bool expected(const char* section,const char* key,bool value,bool absent)const{
        const auto b=flag(section,key,absent);return b&&*b==value;
    }
    bool cls(const char* section,CLASS_ID expected)const{
        const auto* raw=text(section,"class");return raw&&*raw&&xr_strlen(raw)<=8&&ini->r_clsid(section,"class")==expected;
    }
    // Retail CS/CoP may register an ordinary native base via a script pair.
    // Only the exact installed registration is evidence for the private C++
    // child; never instantiate the Lua factory or trust a section name alone.
    std::optional<CLASS_ID> stock_class(const char* section,CLASS_ID native,CLASS_ID alias,
        LPCSTR client,LPCSTR server,LPCSTR script_id)const{
        if(cls(section,native))return native;
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
        if(cls(section,alias)&&g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(alias,client,server,script_id))return alias;
#endif
        return {};
    }
};
// The two fixed CoP private equipment sections may use the actual stock
// native class or the exact registered script pair. No other section,
// shape, type, or registration tuple is admitted. Public stock spawning
// requires its own separate direct-native class proof.
inline std::optional<CLASS_ID> jacket_class(const Reader& r,std::optional<personal::OutfitSection> value={}){
    const auto* s=jacket_recipe::section_for(value);if(!s)return {};
    if(!r.ini||!g_object_factory||item_script_policy::protected_section(r.ini,s))return {};
    return r.stock_class(s,CLSID_EQUIPMENT_STALKER,xray::make_clsid("E_STLK  "),"CStalkerOutfit","se_item.se_outfit","equ_stalker_s");
}
inline std::optional<CLASS_ID> echo_class(const Reader& r){
    const auto* s=echo_recipe::section;
    if(!r.ini||!g_object_factory||item_script_policy::protected_section(r.ini,s))return {};
    return r.stock_class(s,CLSID_DETECTOR_SIMPLE,xray::make_clsid("DET_SIMP"),"CSimpleDetector","se_item.se_detector","detector_simple_s");
}
// Cross-slot checks cannot substitute a native-only constant for a local
// alias. The full actual C++ object/CSE/provider proof remains in StockRuck.
inline bool matches_jacket(const CInventoryItem& item){
    const auto* actual=item.object().cNameSect().c_str();if(!actual)return false;
    const auto value=std::strcmp(actual,jacket_recipe::sunrise_section)==0?std::optional<personal::OutfitSection>{personal::OutfitSection::sunrise}:std::nullopt;
    const auto cls=jacket_class(Reader{},value);
    return cls&&item.object().GetClassId()==*cls&&jacket_recipe::section_for(value)&&
        !std::strcmp(actual,jacket_recipe::section_for(value));
}
inline bool matches_echo(const CInventoryItem& item){
    const auto cls=echo_class(Reader{});
    return cls&&item.object().GetClassId()==*cls&&item.object().cNameSect().c_str()&&
        !std::strcmp(item.object().cNameSect().c_str(),echo_recipe::section);
}
inline bool same_params(const SCartridgeParam& a,const SCartridgeParam& b)noexcept{
    return a.kDist==b.kDist&&a.kDisp==b.kDisp&&a.kHit==b.kHit&&a.kImpulse==b.kImpulse&&a.kPierce==b.kPierce&&
        a.kAP==b.kAP&&a.kAirRes==b.kAirRes&&a.buckShot==b.buckShot&&a.impair==b.impair&&a.fWallmarkSize==b.fWallmarkSize&&a.u8ColorID==b.u8ColorID;
}
struct Recipe {
    CLASS_ID class_id{};native_weapon::Ammo loaded=native_weapon::Ammo::fmj9x18;u16 box_size{},material{};float box_weight{};u32 box_cost{};SCartridgeParam params;u8 flags{};
    bool operator==(const Recipe& b)const noexcept{return class_id==b.class_id&&loaded==b.loaded&&box_size==b.box_size&&material==b.material&&box_weight==b.box_weight&&
        box_cost==b.box_cost&&flags==b.flags&&same_params(params,b.params);}
};
inline std::optional<Recipe> read(native_weapon::Ammo selected=native_weapon::Ammo::fmj9x18){
    const Reader r;const auto* s=native_weapon::ammo_section(selected);if(!native_weapon::private_cartridge_index(selected)||!s)return {};
    const auto cls=r.stock_class(s,CLSID_OBJECT_AMMO,xray::make_clsid("AMMO_S  "),"CWeaponAmmo","se_item.se_ammo","wpn_ammo_s");
    if(!r.ini||item_script_policy::protected_section(r.ini,s)||!cls||
       !r.expected(s,"quest_item",false,false)||!r.expected(s,"can_take",true,true)||!r.expected(s,"can_trade",true,true)||
       !r.expected(s,"explosive",false,false)||!r.expected(s,"magnetic_beam_shot",false,false)||
       GMLib.GetLibraryVersion()<GAMEMTL_VERSION_CS||!GMLib.GetMaterial(WEAPON_MATERIAL_NAME))return {};
    Recipe out;out.class_id=*cls;out.loaded=selected;out.material=GMLib.GetMaterialIdx(WEAPON_MATERIAL_NAME);
    if(out.material==UINT16_MAX||out.material>=GMLib.CountMaterial())return {};
    const auto box=r.natural(s,"box_size",1,1024),cost=r.natural(s,"cost",1,10000000);
    const auto weight=r.number(s,"inv_weight",.00001f,35.f),cost_as_float=r.number(s,"cost",1.f,10000000.f);
    if(!box||!cost||!weight||!cost_as_float||*cost_as_float!=float(*cost)||r.ini->r_float(s,"box_size")!=float(*box))return {};
    out.box_size=u16(*box);out.box_weight=*weight;out.box_cost=*cost;
    auto load=[&](const char* key,float& field,float lower=0.f,float upper=1000.f){const auto v=r.number(s,key,lower,upper);if(!v)return false;field=*v;return true;};
    auto& p=out.params;
    if(!load("k_dist",p.kDist)||!load("k_disp",p.kDisp)||!load("k_hit",p.kHit)||!load("k_impulse",p.kImpulse)||
       !load("k_ap",p.kAP)||!load("impair",p.impair)||!load("wm_size",p.fWallmarkSize,.00001f))return {};
    const auto air=r.present(s,"k_air_resistance")?r.number(s,"k_air_resistance",0.f,1000.f):r.number("bullet_manager","air_resistance_k",0.f,1000.f);
    const auto buck=r.natural(s,"buck_shot",1,1);
    const auto color=r.present(s,"tracer_color_ID")?r.natural(s,"tracer_color_ID",0,255):std::optional<u32>(0);
    const auto tracer=r.flag(s,"tracer"),ricochet=r.flag(s,"allow_ricochet",true),unlimited=r.flag(s,"can_be_unlimited",true),four=r.flag(s,"4to1_tracer",false);
    if(!air||!buck||!color||!tracer||!ricochet||!unlimited||!four)return {};
    p.kAirRes=*air;p.buckShot=int(*buck);p.u8ColorID=u8(*color);
    out.flags=u8((*tracer?CCartridge::cfTracer:0)|(*ricochet?CCartridge::cfRicochet:0)|(*unlimited?CCartridge::cfCanBeUnlimited:0)|(*four?CCartridge::cf4to1Tracer:0));
    return out;
}
inline bool matches(const CCartridge& actual,const Recipe& recipe,u8 local_index)noexcept{
    const auto* expected=native_weapon::ammo_section(recipe.loaded);
    return expected&&actual.m_ammoSect.c_str()&&!std::strcmp(actual.m_ammoSect.c_str(),expected)&&
        actual.m_LocalAmmoType==local_index&&actual.bullet_material_idx==recipe.material&&actual.m_flags.get()==recipe.flags&&same_params(actual.param_s,recipe.params);
}
inline bool same_cartridge(const CCartridge& a,const CCartridge& b)noexcept{
    return a.m_ammoSect==b.m_ammoSect&&a.m_LocalAmmoType==b.m_LocalAmmoType&&a.bullet_material_idx==b.bullet_material_idx&&
        a.m_flags.get()==b.m_flags.get()&&same_params(a.param_s,b.param_s);
}
}
