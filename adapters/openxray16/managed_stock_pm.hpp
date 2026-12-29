#pragma once
#include "managed_stock_local.hpp"
#include "managed_stock_medusa.hpp"
#include "managed_stock_cartridge.hpp"
#include "stock_weapon_animation.hpp"
#include "oxrmp/appearance.hpp"
#include "WeaponPM.h"
#include "WeaponHPSA.h"
#include "WeaponLR300.h"
#include "WeaponAK74.h"
#include "WeaponSVD.h"
#include "WeaponSVU.h"
#include "Actor.h"
#include "Inventory.h"
#include "game_cl_single.h"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "Level_Bullet_Manager.h"
#include "managed_projectile_stamp.hpp"
#include "managed_projectile_receipt.hpp"
extern void random_dir(Fvector&,const Fvector&,float); // actual pinned WeaponFire.cpp stock RNG
#endif
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "xrServerEntities/inventory_space.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "xrCore/Animation/Bone.hpp"
#include "xrEngine/Render.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/IGame_Level.h"
#include "object_factory.h"
#include <memory>
#include <exception>
#include <typeinfo>
#include <type_traits>
#include <thread>
#include <tuple>
#include <vector>
extern ENGINE_API bool g_bRendering;
namespace oxrmp::managed_supply {
class StockRuck;
namespace pm_native {
using cartridge_recipe::Reader;
struct Config {
    CLASS_ID class_id{};native_weapon::Family family=native_weapon::Family::pistol;bool explicit_mode{};pm_recipe::ModeTable modes;std::string section,model,hud;unsigned capacity{};pm_recipe::AmmoCatalog ammo;cartridge_recipe::Recipe cartridge;
    guest_actor::body_config::Vec3 position{},orientation{};
    std::array<u32,3> statuses{};u32 native_slot{},animation_slot{},cost{},ef_main{UINT32_MAX},ef_weapon{UINT32_MAX};
    float weight{},hit_power{},control_inertion{1.f};bool sprint_allowed{},default_to_ruck{};
    bool operator==(const Config& b)const noexcept{
        return std::tie(class_id,family,explicit_mode,modes,section,model,hud,capacity,ammo,cartridge,position,orientation,statuses,native_slot,animation_slot,cost,ef_main,ef_weapon,weight,hit_power,control_inertion,sprint_allowed,default_to_ruck)==
            std::tie(b.class_id,b.family,b.explicit_mode,b.modes,b.section,b.model,b.hud,b.capacity,b.ammo,b.cartridge,b.position,b.orientation,b.statuses,b.native_slot,b.animation_slot,b.cost,b.ef_main,b.ef_weapon,b.weight,b.hit_power,b.control_inertion,b.sprint_allowed,b.default_to_ruck);
    }
};
// Actual stock CSE constructor uses the first float in hit_power. Validate
// its entire bounded local list before that ordinary native data read.
inline std::optional<float> hit_power(const Reader& r,const char* s){
    const auto* raw=r.text(s,"hit_power");if(!raw||!*raw||xr_strlen(raw)>128)return {};
    std::string_view text(raw);unsigned n=0;float first{};
    for(;;){
        const auto sep=text.find(',');const auto v=guest_actor::body_config::detail::scalar(text.substr(0,sep));
        if(!v||*v<0.f||*v>1000.f||n==4)return {};
        if(!n++)first=*v;
        if(sep==std::string_view::npos)break;
        text.remove_prefix(sep+1);
    }
    return r.ini->r_float(s,"hit_power")==first?std::optional<float>(first):std::nullopt;
}
inline CLASS_ID direct_class(native_weapon::Family family)noexcept{
    switch(family){case native_weapon::Family::pistol:return CLSID_OBJECT_W_PM;case native_weapon::Family::hpsa:return CLSID_OBJECT_W_HPSA;
    case native_weapon::Family::magazined:return CLSID_OBJECT_W_LR300;case native_weapon::Family::ak74:return CLSID_OBJECT_W_AK74;
    case native_weapon::Family::svd:return CLSID_OBJECT_W_SVD;case native_weapon::Family::svu:return CLSID_OBJECT_W_SVU;default:return 0;}
}
inline std::optional<CLASS_ID> weapon_class(const Reader& r,const char* s,native_weapon::Family family){
    switch(family){
    case native_weapon::Family::pistol:return r.stock_class(s,CLSID_OBJECT_W_PM,xray::make_clsid("WP_PM   "),"CWeaponPM","se_item.se_weapon_magazined","wpn_pm_s");
    case native_weapon::Family::hpsa:return r.stock_class(s,CLSID_OBJECT_W_HPSA,xray::make_clsid("WP_HPSA "),"CWeaponHPSA","se_item.se_weapon_magazined","wpn_hpsa_s");
    case native_weapon::Family::magazined:return r.stock_class(s,CLSID_OBJECT_W_LR300,xray::make_clsid("WP_LR300"),"CWeaponLR300","se_item.se_weapon_magazined","wpn_lr300_s");
    case native_weapon::Family::ak74:return r.stock_class(s,CLSID_OBJECT_W_AK74,xray::make_clsid("WP_AK74 "),"CWeaponAK74","se_item.se_weapon_magazined_w_gl","wpn_ak74_s");
    case native_weapon::Family::svd:return r.stock_class(s,CLSID_OBJECT_W_SVD,xray::make_clsid("WP_SVD  "),"CWeaponSVD","se_item.se_weapon_magazined","wpn_svd_s");
    case native_weapon::Family::svu:return r.stock_class(s,CLSID_OBJECT_W_SVU,xray::make_clsid("WP_SVU  "),"CWeaponSVU","se_item.se_weapon_magazined","wpn_svu_s");
    default:return {};}
}
inline bool class_exact(const CWeaponMagazined& weapon,native_weapon::Family family)noexcept{
    switch(family){case native_weapon::Family::pistol:return typeid(weapon)==typeid(CWeaponPM);
    case native_weapon::Family::hpsa:return typeid(weapon)==typeid(CWeaponHPSA);
    case native_weapon::Family::magazined:return typeid(weapon)==typeid(CWeaponLR300);
    case native_weapon::Family::ak74:return typeid(weapon)==typeid(CWeaponAK74);
    case native_weapon::Family::svd:return typeid(weapon)==typeid(CWeaponSVD);
    case native_weapon::Family::svu:return typeid(weapon)==typeid(CWeaponSVU);default:return false;}
}
// Original WGL-family rows retain the stock WGL CSE subclass. Its
// installed config may provide an attachable addon slot, but no actual
// extra item, secondary magazine or attached visual is admitted. Distinguish
// the genuine unmodified original game configs instead of treating an
// attachable slot as an attached object or rewriting its status to disabled.
inline bool empty_wgl_statuses(native_weapon::Section section,const std::array<u32,3>& actual)noexcept{
    const auto disabled=u32(ALife::eAddonDisabled),attachable=u32(ALife::eAddonAttachable),permanent=u32(ALife::eAddonPermanent);
    switch(section){
    case native_weapon::Section::abakan:return actual==std::array<u32,3>{{attachable,disabled,disabled}};
    case native_weapon::Section::g36:case native_weapon::Section::l85:return actual==std::array<u32,3>{{permanent,disabled,disabled}};
    case native_weapon::Section::ak74u:return actual==std::array<u32,3>{{disabled,disabled,disabled}};
    case native_weapon::Section::ak74:return actual==std::array<u32,3>{{disabled,disabled,attachable}};
    case native_weapon::Section::sig550:return actual==std::array<u32,3>{{disabled,disabled,attachable}};
    case native_weapon::Section::lr300:return actual==std::array<u32,3>{{attachable,attachable,attachable}};
    default:return false;}
}
inline bool fixed_stock_scope(native_weapon::Family family,std::string_view section)noexcept{
    const auto* stock=native_weapon::find(section);
    return stock&&stock->family==family&&native_weapon::private_fixed_scope(stock->section);
}
inline bool exact_unattached(const CWeaponMagazined& weapon,const Config& expected)noexcept{
    // A real permanent original model scope is not an addon inventory row.
    // Preserve its authored presence. All mutable attached addons remain
    // refused, including any permanent part on an unreviewed class.
    return !weapon.GetAddonsState()&&weapon.IsScopeAttached()==fixed_stock_scope(expected.family,expected.section)&&!weapon.IsSilencerAttached()&&!weapon.IsGrenadeLauncherAttached()&&
        u32(weapon.get_ScopeStatus())==expected.statuses[0]&&u32(weapon.get_SilencerStatus())==expected.statuses[1]&&
        u32(weapon.get_GrenadeLauncherStatus())==expected.statuses[2];
}
// Do not substitute a base magazine CSE or admit a live second weapon.
inline bool entity_family(const CSE_ALifeItemWeaponMagazined& e,native_weapon::Family family,bool native_exact)noexcept{
    const auto* wgl=dynamic_cast<const CSE_ALifeItemWeaponMagazinedWGL*>(&e);
    if(family==native_weapon::Family::ak74)return wgl&&!wgl->m_bGrenadeMode&&(!native_exact||typeid(e)==typeid(CSE_ALifeItemWeaponMagazinedWGL));
    return !wgl&&(!native_exact||typeid(e)==typeid(CSE_ALifeItemWeaponMagazined));
}
// The installed owner's original LTX string and native r_float result
// must consist of the same bounded number (optional stock literal suffix).
inline std::optional<float> control_inertion(const Reader& r,const char* s){
    if(!r.present(s,"control_inertion_factor"))return 1.f;
    const auto* raw=r.text(s,"control_inertion_factor");if(!raw)return {};
    const auto value=pm_recipe::control_inertion_text(raw);
    return value&&r.ini->r_float(s,"control_inertion_factor")==*value?value:std::nullopt;
}
inline std::optional<Config> config(const personal::Item& row){
    const Reader r;const auto* s=pm_recipe::section_for(row);if(!s)return {};
    if(!r.ini||!g_object_factory||item_script_policy::protected_section(r.ini,s))return {};
    const auto family=row.native_weapon?row.native_weapon->family:native_weapon::Family::pistol;
    const auto cls=weapon_class(r,s,family);
    if(!cls||
       !r.expected(s,"quest_item",false,false)||!r.expected(s,"can_take",true,true)||!r.expected(s,"can_trade",true,true)||
       !r.expected(s,"belt",false,false)||!r.expected(s,"use_condition",true,true))return {};
    Config c;c.class_id=*cls;c.family=family;c.explicit_mode=r.present(s,"fire_modes");
    const auto* mode_text=c.explicit_mode?r.text(s,"fire_modes"):nullptr;
    if(c.explicit_mode&&!mode_text)return {};
    const auto modes=pm_recipe::modes(row,mode_text?std::optional<std::string_view>(mode_text):std::nullopt);
    if(!modes)return {};c.modes=*modes;
    if(r.present(s,"preffered_fire_mode")){const auto* preferred=r.text(s,"preffered_fire_mode");if(!preferred||std::strcmp(preferred,"-1"))return {};}
    c.section=s;c.capacity=pm_recipe::capacity_for(row);const auto* mesh=r.text(s,"visual"),*hud=r.text(s,"hud"),*ammo=r.text(s,"ammo_class");
    if(!mesh||!hud||!*hud||xr_strlen(hud)>128||!r.ini->section_exist(hud)||!ammo)return {};
    c.model=normalize_model(mesh);c.hud=hud;if(c.model.empty())return {};
    const auto selected=pm_recipe::loaded_ammo(row);const auto catalog=pm_recipe::ammo(ammo,selected);const auto loaded=cartridge_recipe::read(selected);if(!catalog||!loaded)return {};
    c.ammo=*catalog;c.cartridge=*loaded;
    const auto weight=r.number(s,"inv_weight",.001f,35.f);const auto cost=r.natural(s,"cost",1,10000000);
    const auto expected_slot=pm_recipe::slot_for(row)==native_weapon::Slot::primary?INV_SLOT_3:INV_SLOT_2;
    const auto slot=r.natural(s,"slot",expected_slot-1,expected_slot-1),anim=r.natural(s,"animation_slot",1,13);
    const auto capacity=r.natural(s,"ammo_mag_size",c.capacity,c.capacity);
    const auto hand=r.natural(s,"hand_dependence",hd1Hand,hd1Hand);
    const auto sprint=r.flag(s,"sprint_allowed",true),ruck=r.flag(s,"default_to_ruck",true);
    const auto control=control_inertion(r,s);
    if(!weight||!cost||!slot||!anim||!capacity||!hand||!sprint||!ruck||!control)return {};
    c.weight=*weight;c.cost=*cost;c.native_slot=expected_slot;c.animation_slot=*anim;c.sprint_allowed=*sprint;c.default_to_ruck=*ruck;c.control_inertion=*control;
    constexpr const char* status_keys[]{"scope_status","silencer_status","grenade_launcher_status"};
    for(unsigned i=0;i<3;++i){const auto v=r.natural(s,status_keys[i],0,2);if(!v||(*v==ALife::eAddonPermanent&&!(i==0&&fixed_stock_scope(family,c.section))))return {};c.statuses[i]=*v;}
    if(fixed_stock_scope(family,c.section)&&c.statuses!=std::array<u32,3>{{ALife::eAddonPermanent,ALife::eAddonDisabled,ALife::eAddonDisabled}})return {};
    if(family==native_weapon::Family::ak74&&(!row.native_weapon||!empty_wgl_statuses(row.native_weapon->section,c.statuses)))return {};
    auto vector=[&](const char* key)->std::optional<guest_actor::body_config::Vec3>{
        const auto* raw=r.text(s,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::vector(raw);if(!v)return {};
        const auto actual=r.ini->r_fvector3(s,key);
        if(actual.x!=(*v)[0]||actual.y!=(*v)[1]||actual.z!=(*v)[2])return {};
        for(auto f:*v)if(std::abs(f)>1000.f)return {};
        return v;
    };
    const auto position=vector("position"),orientation=vector("orientation");if(!position||!orientation)return {};
    c.position=*position;c.orientation=*orientation;
    const auto hp=hit_power(r,s);const auto* hit=r.text(s,"hit_type");
    if(!hp||!hit||std::strcmp(hit,"fire_wound"))return {};c.hit_power=*hp;
    if(r.present(s,"condition")&&!r.number(s,"condition",0.f,1.f))return {};
    for(const char* key:{"health_value","food_value"})if(r.present(s,key)&&!r.natural(s,key,0,0))return {};
    if(r.present(s,"ef_main_weapon_type")){const auto x=r.natural(s,"ef_main_weapon_type",0,INT32_MAX);if(!x)return {};c.ef_main=*x;}
    if(r.present(s,"ef_weapon_type")){const auto x=r.natural(s,"ef_weapon_type",0,INT32_MAX);if(!x)return {};c.ef_weapon=*x;}
    return c;
}
// Optional real stock shooting-resource readiness. An unsupported installed
// PM remains an ordinary passive/held item; this never admits a trigger.
struct FireConfig {
    std::array<float,4> power{},critical{};std::array<float,5> pdm{};
    guest_actor::body_config::Vec3 muzzle{},muzzle2{};
    float rpm{},mode_rpm{},base{},impulse{},distance{},speed{},air{},aim_time{},condition_disp{},shot_wear{},queue_wear{};
    float mis_start{},mis_end{},mis_start_prob{},mis_end_prob{},mis_probability{},mis_condition{};
    bool aim{},old_misfire{},tracers{};u8 tracer_color{UINT8_MAX};
    bool operator==(const FireConfig& b)const{
        return std::tie(power,critical,pdm,muzzle,muzzle2,rpm,mode_rpm,base,impulse,distance,speed,air,aim_time,condition_disp,shot_wear,queue_wear,mis_start,mis_end,mis_start_prob,mis_end_prob,mis_probability,mis_condition,aim,old_misfire,tracers,tracer_color)==
            std::tie(b.power,b.critical,b.pdm,b.muzzle,b.muzzle2,b.rpm,b.mode_rpm,b.base,b.impulse,b.distance,b.speed,b.air,b.aim_time,b.condition_disp,b.shot_wear,b.queue_wear,b.mis_start,b.mis_end,b.mis_start_prob,b.mis_end_prob,b.mis_probability,b.mis_condition,b.aim,b.old_misfire,b.tracers,b.tracer_color);
    }
};
// CShootingObject::LoadFireParams reads a string32 token with the stock
// _GetItem helper. Bound EACH actual unquoted token before calling it, and
// check the difficulty array in the same native enum order afterwards.
inline std::optional<std::array<float,4>> difficulty_power(const Reader& r,const char* section,const char* key){
    const auto* raw=r.text(section,key);if(!raw||!*raw||xr_strlen(raw)>128)return {};
    const auto stock=r.ini->r_string_wb(section,key);if(!stock.c_str())return {};
    std::string_view text(stock.c_str());std::array<float,4> out{};
    unsigned n=0;
    for(;;){
        const auto sep=text.find(',');const auto item=text.substr(0,sep);
        if(item.empty()||item.size()>=32||n>=4)return {};
        const auto v=guest_actor::body_config::detail::scalar(item);if(!v||*v<0.f||*v>1000.f)return {};
        if(n==0)out.fill(*v);
        out[egdMaster-n++]=*v;
        if(sep==std::string_view::npos)break;
        text.remove_prefix(sep+1);
    }
    return out;
}
inline std::optional<FireConfig> read_fire_config(const personal::Item& row){
    const Reader r;const auto* s=pm_recipe::section_for(row);FireConfig c;
    if(!s)return {};
    if(!r.ini||!r.expected(s,"cycle_down",false,false)||
       (r.present(s,"base_dispersioned_bullets_count")&&!r.natural(s,"base_dispersioned_bullets_count",0,0))||
       !pm_recipe::modes(row,r.present(s,"fire_modes")?std::optional<std::string_view>(r.text(s,"fire_modes")?r.text(s,"fire_modes"):""):std::nullopt))return {};
    const auto normal=difficulty_power(r,s,"hit_power");if(!normal)return {};
    const auto critical=r.present(s,"hit_power_critical")?difficulty_power(r,s,"hit_power_critical"):normal;
    if(!critical)return {};c.power=*normal;c.critical=*critical;
    auto number=[&](float& out,const char* key,float lo,float hi,std::optional<float> missing={}){
        const auto v=r.present(s,key)?r.number(s,key,lo,hi):missing;
        if(!v||!std::isfinite(*v)||*v<lo||*v>hi)return false;out=*v;return true;
    };
    if(!number(c.rpm,"rpm",1.f,100000.f)||!number(c.mode_rpm,"rpm_mode_2",1.f,100000.f,c.rpm)||
       !number(c.base,"fire_dispersion_base",0.f,180.f)||!number(c.impulse,"hit_impulse",0.f,100000.f)||
       !number(c.distance,"fire_distance",.001f,100000.f)||!number(c.speed,"bullet_speed",.001f,100000.f)||
       !number(c.air,"air_resistance_factor",0.f,1000.f,1.f)||!number(c.condition_disp,"fire_dispersion_condition_factor",0.f,1000.f)||
       !number(c.shot_wear,"condition_shot_dec",0.f,1.f)||!number(c.queue_wear,"condition_queue_shot_dec",0.f,1.f,c.shot_wear))return {};
    const auto aim=r.flag(s,"use_aim_bullet"),tracers=r.flag(s,"tracers",true);if(!aim||!tracers)return {};
    c.aim=*aim;c.tracers=*tracers;if(c.aim&&!number(c.aim_time,"time_to_aim",0.f,100000.f))return {};
    if(r.present(s,"tracers_color_ID")){const auto x=r.natural(s,"tracers_color_ID",0,UINT8_MAX);if(!x)return {};c.tracer_color=u8(*x);}
    constexpr const char* pdm[]{"PDM_disp_base","PDM_disp_vel_factor","PDM_disp_accel_factor","PDM_disp_crouch","PDM_disp_crouch_no_acc"};
    for(unsigned n=0;n<5;++n)if(!number(c.pdm[n],pdm[n],0.f,1000.f,1.f))return {};
    const auto modern=r.present(s,"misfire_start_condition")||r.present(s,"misfire_end_condition")||
        r.present(s,"misfire_start_prob")||r.present(s,"misfire_end_prob");
    c.old_misfire=!modern;
    if(modern){
        if(!number(c.mis_start,"misfire_start_condition",.0001f,1.f)||!number(c.mis_end,"misfire_end_condition",0.f,1.f)||
           c.mis_end>c.mis_start||!number(c.mis_start_prob,"misfire_start_prob",0.f,1.f)||
           !number(c.mis_end_prob,"misfire_end_prob",0.f,1.f)||c.mis_start_prob>c.mis_end_prob)return {};
    }else{
        if(!number(c.mis_probability,"misfire_probability",0.f,1.f)||!number(c.mis_condition,"misfire_condition_k",0.f,3.f,1.f))return {};
        c.mis_start=.95f;c.mis_end=0.f;c.mis_start_prob=c.mis_probability;c.mis_end_prob=(c.mis_probability+c.mis_condition)*.25f;
    }
    auto vector=[&](const char* key)->std::optional<guest_actor::body_config::Vec3>{
        const auto* raw=r.text(s,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::vector(raw);if(!v)return {};
        const auto actual=r.ini->r_fvector3(s,key);
        if(actual.x!=(*v)[0]||actual.y!=(*v)[1]||actual.z!=(*v)[2])return {};
        for(auto f:*v)if(std::abs(f)>10.f)return {};
        return v;
    };
    const auto muzzle=vector("fire_point");if(!muzzle)return {};
    const auto muzzle2=r.present(s,"fire_point2")?vector("fire_point2"):muzzle;if(!muzzle2)return {};
    c.muzzle=*muzzle;c.muzzle2=*muzzle2;return c;
}
inline bool context()noexcept{
    return g_pGamePersistent&&g_pGameLevel&&GEnv.Render&&!g_bRendering&&!GEnv.isDedicatedServer;
}
constexpr const char* addon_bones[]{"wpn_scope","wpn_silencer","wpn_launcher","wpn_grenade_launcher"};
inline bool model_intact(IKinematics& k,IKinematicsAnimated* anim,const Config& cfg,const std::optional<bool>& scope_authored){
    if(!k.LL_BoneCount()||k.LL_BoneCount()>64||k.LL_GetBoneRoot()>=k.LL_BoneCount()||k.GetUpdateCallback()||k.GetUpdateCallbackParam()||
       (anim&&(anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback())))return false;
    for(u16 i=0;i<k.LL_BoneCount();++i){auto& b=k.LL_GetBoneInstance(i);if(b.callback()||b.callback_param())return false;}
    if(!fixed_stock_scope(cfg.family,cfg.section)&&scope_authored)return false;
    for(const auto* bone:addon_bones){const auto i=k.LL_BoneID(bone);
        if(i!=BI_NONE&&(i>=k.LL_BoneCount()||i==k.LL_GetBoneRoot()))return false;
        if(fixed_stock_scope(cfg.family,cfg.section)&&!std::strcmp(bone,"wpn_scope")){
            // Weapon.cpp leaves permanent world-model geometry authored.
            // Never fabricate a separate scope bone, detach it, or guess its
            // visibility from config or network data after model creation.
            if((i==BI_NONE)!=!scope_authored||(i!=BI_NONE&&bool(k.LL_GetBoneVisible(i))!=*scope_authored))return false;
        }else if(i!=BI_NONE&&k.LL_GetBoneVisible(i))return false;
    }
    return k.LL_GetBoneVisible(k.LL_GetBoneRoot())!=FALSE;
}
inline bool finite_rig(IKinematics& k){
    for(u16 i=0;i<k.LL_BoneCount();++i){const auto& m=k.LL_GetTransform(i);
        for(auto v:{m.i.x,m.i.y,m.i.z,m.j.x,m.j.y,m.j.z,m.k.x,m.k.y,m.k.z,m.c.x,m.c.y,m.c.z})if(!std::isfinite(v))return false;
    }
    return true;
}
// A real native idle slot is only admitted when this actual private actor
// rig can hold the installed stock PM. Read-only preflight of the ordinary
// standing/crouched hold cycles on the actor's existing torso partition;
// optional sprint uses the already-supported run fallback. No animation
// is started here and no weapon rig/asset is synthesized.
inline bool actor_hold_rig(const CActor& actor,unsigned animation_slot){
    auto* visual=actor.Visual();auto* k=visual?visual->dcast_PKinematics():nullptr;
    auto* anim=visual?visual->dcast_PKinematicsAnimated():nullptr;
    if(!k||!anim||!k->LL_BoneCount()||k->LL_BoneCount()>64||anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback())return false;
    auto partition=[&](const std::string& name)->std::optional<u16>{
        const auto id=anim->ID_Cycle_Safe(name.c_str());if(!id.valid())return {};
        auto* def=anim->LL_GetMotionDef(id);if(!def||def->StopAtEnd()||def->bone_or_part>=MAX_PARTS)return {};
        const auto part=def->bone_or_part;const auto& bones=anim->partitions().part(part);
        if(!bones.Name.size()||bones.bones.empty()||bones.bones.size()>k->LL_BoneCount())return {};
        for(const auto b:bones.bones)if(b>=k->LL_BoneCount())return {};
        return part;
    };
    namespace wa=stock_weapon_animation;
    const auto standing=partition("norm_torso_0_aim_0"),crouch=partition("cr_torso_0_aim_0");
    if(!standing||!crouch||standing!=crouch)return false;
    for(bool low:{false,true}){
        const wa::State state{animation_slot,low,false,false,true,wa::Phase::idle};
        for(auto gait:{wa::HoldMotion::idle,wa::HoldMotion::walk,wa::HoldMotion::run}){
            const auto part=partition(wa::hold_name(state,gait));if(part!=standing)return false;
        }
    }
    if(anim->LL_PartBlendsCount(*standing)>64)return false;
    for(u32 n=0;n<anim->LL_PartBlendsCount(*standing);++n){
        const auto* blend=anim->LL_PartBlend(*standing,n);if(!blend||blend->Callback||blend->CallbackParam)return false;
    }
    return true;
}

}
// Actual private stock CWeaponPM, never a recipe or a fabricated held prop.
// The only admitted active state is its exact private native pistol slot.
// No ordinary weapon Load (HUD/sound/shot setup), net spawn, Ready, processing,
// physics shell, world registration, player_hud or firing state transition.
// StockRuck separately owns the exact private CSE ID/child/parent/inverse.
// Local owner interface to a concrete, original native CWeaponMagazined
// subclass. No generic stock network spawn: only the closed class-specific
// factory below constructs an inert private owner child. The shared receipt
// and bag use this interface, never the identity of a different prototype.
class LocalPM:public LocalUnit {
    friend class StockRuck;
public:
    struct StockPop {
        personal::Item prior;
        u32 condition_before{},condition_after{},frame{};
        u16 native{};
        const LocalPM* object{};
        const CSE_ALifeItem* entity{};
        const IGameObject* parent{};
        const xrClientData* client{};
        std::vector<CCartridge> magazine;
    };
    virtual CWeaponMagazined& stock_weapon()noexcept=0;
    virtual const CWeaponMagazined& stock_weapon()const noexcept=0;
    virtual bool equipped_native()const noexcept=0;
    virtual u16 native_weapon_slot()const noexcept=0;
    static std::unique_ptr<LocalUnit> create(const personal::Item& row);
    virtual std::optional<personal::Item> exact(const CSE_ALifeItem&,u16 logical)=0;
    virtual const std::optional<native_weapon::Record>& native_identity()const noexcept=0;
    virtual bool held_exact(const CSE_ALifeItem&)const=0;
    virtual bool native_muzzle_ready(const CActor&,const CSE_ALifeItem&)const=0;
protected:
    virtual void rekey_after_private_gift(u16 logical)noexcept=0;
    virtual std::optional<StockPop> prepare_stock_pop(const CSE_ALifeItem&)=0;
    virtual bool mode_ready(const CSE_ALifeItem&,const personal::Item&)const=0;
    virtual bool set_mode(CSE_ALifeItem&,const personal::Item&,bool)=0;
    virtual bool set_rounds(CSE_ALifeItem&,const personal::Item&,u8)=0;
    virtual bool set_repair_condition(CSE_ALifeItem&,const personal::Item&,const personal::Item&)=0;
    virtual bool set_hand(CInventory&,CSE_ALifeItem&,const personal::Item&,bool,std::size_t,std::size_t)=0;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
public:
    struct StockProjectileDraft {managed_projectile::GuestBirth source;SBullet bullet;float dispersion;};
    static std::optional<personal::Item> loose_record(CWeaponMagazined&,const CSE_ALifeItemWeaponMagazined&);
    virtual std::optional<StockProjectileDraft> inspect_stock_projectile(const CActor&,const CSE_ALifeItem&,const managed_projectile::GuestBirth&,float)const=0;
protected:
    struct ActualStockProjectile {StockProjectileDraft draft; Fvector sampled; float at{},prior{};};
    virtual bool stock_pop_ready(const CSE_ALifeItem&,const StockPop&)=0;
    virtual std::optional<ActualStockProjectile> actual_stock_projectile(const CActor&,const CSE_ALifeItem&,const managed_projectile::GuestBirth&,float,const StockPop&)=0;
    virtual std::optional<personal::Item> commit_stock_pop(CSE_ALifeItem&,const StockPop&,const SBullet&,const Fvector&,float,float)=0;
#endif
};
template<class Native> class LocalStock final:public Native,public LocalPM {
    friend class StockRuck; // only the native bag may apply an exact cartridge transaction/inverse
    const CInifile* settings_{pSettings};const IGame_Persistent* persistent_{g_pGamePersistent};
    const std::thread::id thread_{std::this_thread::get_id()};
    pm_native::Config config_;personal::Item row_;
    std::optional<pm_native::FireConfig> fire_;
    IRender* renderer_{};IRenderVisual* model_{};
    std::optional<bool> scope_authored_{}; // actual local installed fixed world-model bone, if any
    bool prepared_{},equipped_{};
    u16 flags()const noexcept{return u16(CInventoryItem::FCanTake|CInventoryItem::FCanTrade|CInventoryItem::Fruck|CInventoryItem::FUsingCondition|(config_.default_to_ruck?CInventoryItem::FRuckDefault:0)|(config_.sprint_allowed?CInventoryItem::FAllowSprint:0));}
    bool owner_context()const noexcept{return thread_==std::this_thread::get_id()&&settings_==pSettings&&persistent_==g_pGamePersistent&&pm_native::context();}
    LocalStock(pm_native::Config cfg,const personal::Item& row):config_(std::move(cfg)),row_(row){}
    // Actual stock base fire parameters are loaded by the pinned implementation,
    // not copied from a wire payload. The remaining exact native fields are
    // initialized as in CWeapon/CShootingObject::Load without their global
    // UI, sound, renderer-light, scheduler or shooting callbacks.
    bool secondary_empty()const noexcept{
        if constexpr(std::is_same_v<Native,CWeaponAK74>){
            return config_.family==native_weapon::Family::ak74&&!this->m_bGrenadeMode&&!this->iAmmoElapsed2&&!this->m_ammoType2&&
                this->iMagazineSize2==int(config_.capacity)&&this->m_magazine2.empty()&&this->m_ammoTypes2.empty()&&
                this->m_rockets.empty()&&this->m_launched_rockets.empty()&&row_.native_weapon&&
                pm_native::empty_wgl_statuses(row_.native_weapon->section,config_.statuses)&&pm_native::exact_unattached(*this,config_);
        }
        return config_.family!=native_weapon::Family::ak74;
    }
    bool stock_mode_exact()const noexcept{
        const auto selected=pm_recipe::mode_index(row_);const auto& modes=config_.modes;
        if(selected>=modes.count||this->m_iCurFireMode!=int(selected)||this->m_iQueueSize!=modes.values[selected]||
           this->m_bHasDifferentFireModes!=config_.explicit_mode||this->m_iPrefferedFireMode!=-1)return false;
        if(!config_.explicit_mode)return modes.count==1&&this->m_aFireModes.empty();
        return this->m_aFireModes.size()==modes.count&&std::equal(this->m_aFireModes.begin(),this->m_aFireModes.end(),modes.values.begin());
    }
    bool fire_resources_intact()const {
        if(!fire_||!owner_context()||!stock_mode_exact()||!secondary_empty())return false;
        const auto live=pm_native::read_fire_config(row_);if(!live||!(*live==*fire_))return false;
        const auto& c=*fire_;
        for(unsigned n=0;n<4;++n)if(this->fvHitPower[n]!=c.power[n]||this->fvHitPowerCritical[n]!=c.critical[n])return false;
        const auto vector=[](const Fvector& v,const guest_actor::body_config::Vec3& a){return v.x==a[0]&&v.y==a[1]&&v.z==a[2];};
        const auto& k=this->cur_silencer_koef;
        const auto jam=this->GetConditionMisfireProbability();
        return this->fOneShotTime==60.f/c.rpm&&this->fModeShotTime==60.f/c.mode_rpm&&!this->bCycleDown&&
            this->fireDispersionBase==deg2rad(c.base)&&this->fHitImpulse==c.impulse&&this->fireDistance==c.distance&&
            this->m_fStartBulletSpeed==c.speed&&this->m_air_resistance_factor==c.air&&this->m_bUseAimBullet==c.aim&&this->m_fTimeToAim==c.aim_time&&
            this->fireDispersionConditionFactor==c.condition_disp&&this->conditionDecreasePerShot==c.shot_wear&&this->conditionDecreasePerQueueShot==c.queue_wear&&
            this->misfireUseOldFormula==c.old_misfire&&this->misfireStartCondition==c.mis_start&&this->misfireEndCondition==c.mis_end&&
            this->misfireStartProbability==c.mis_start_prob&&this->misfireEndProbability==c.mis_end_prob&&
            this->misfireProbability==c.mis_probability&&this->misfireConditionK==c.mis_condition&&std::isfinite(jam)&&jam>=0.f&&jam<=1.f&&!this->bMisfire&&
            this->m_bHasTracers==c.tracers&&this->m_u8TracerColorID==c.tracer_color&&
            this->m_pdm.m_fPDM_disp_base==c.pdm[0]&&this->m_pdm.m_fPDM_disp_vel_factor==c.pdm[1]&&this->m_pdm.m_fPDM_disp_accel_factor==c.pdm[2]&&
            this->m_pdm.m_fPDM_disp_crouch==c.pdm[3]&&this->m_pdm.m_fPDM_disp_crouch_no_acc==c.pdm[4]&&
            vector(this->vLoadedFirePoint,c.muzzle)&&vector(this->vLoadedFirePoint2,c.muzzle2)&&!this->m_iBaseDispersionedBulletsCount&&
            k.hit_power==1.f&&k.hit_impulse==1.f&&k.bullet_speed==1.f&&k.fire_dispersion==1.f&&k.cam_dispersion==1.f&&k.cam_disper_inc==1.f;
    }
    void prepare_fire_resources(){
        auto c=pm_native::read_fire_config(row_);if(!c)return;
        this->CShootingObject::LoadFireParams(config_.section.c_str());
        this->fOneShotTime=60.f/c->rpm;this->fModeShotTime=60.f/c->mode_rpm;this->bCycleDown=false;
        this->m_air_resistance_factor=c->air;this->fireDispersionConditionFactor=c->condition_disp;
        this->conditionDecreasePerShot=c->shot_wear;this->conditionDecreasePerQueueShot=c->queue_wear;
        this->misfireUseOldFormula=c->old_misfire;this->misfireStartCondition=c->mis_start;this->misfireEndCondition=c->mis_end;
        this->misfireStartProbability=c->mis_start_prob;this->misfireEndProbability=c->mis_end_prob;
        this->misfireProbability=c->mis_probability;this->misfireConditionK=c->mis_condition;
        this->m_bHasTracers=c->tracers;this->m_u8TracerColorID=c->tracer_color;
        this->m_pdm.m_fPDM_disp_base=c->pdm[0];this->m_pdm.m_fPDM_disp_vel_factor=c->pdm[1];this->m_pdm.m_fPDM_disp_accel_factor=c->pdm[2];
        this->m_pdm.m_fPDM_disp_crouch=c->pdm[3];this->m_pdm.m_fPDM_disp_crouch_no_acc=c->pdm[4];
        this->vLoadedFirePoint.set(c->muzzle[0],c->muzzle[1],c->muzzle[2]);this->vLoadedFirePoint2.set(c->muzzle2[0],c->muzzle2[1],c->muzzle2[2]);
        this->m_iBaseDispersionedBulletsCount=0;this->cur_silencer_koef.Reset();
        this->m_fTimeToAim=c->aim_time;this->m_fPredBulletTime=0.f;
        fire_=std::move(c);if(!fire_resources_intact())fire_.reset();
    }
    bool prepare(){
        if(!owner_context()||prepared_||model_||this->Visual()||this->H_Parent()||this->m_pInventory||this->getReady())return false;
        this->GetClassId()=config_.class_id;this->setID(UINT16_MAX);
        this->cName_set(config_.section.c_str());this->cNameSect_set(config_.section.c_str());
        // Real stock inventory/object/HUD cross-casts only. No ordinary
        // loaded actor, scheduler, model or stock script callback is entered.
        this->CHudItemObject::_construct();this->m_section_id=config_.section.c_str();this->m_ready_to_destroy=false;
        this->CInventoryItem::m_flags.assign(flags());this->m_can_trade=true;
        const auto wear=personal::condition_float(row_);if(!wear)return false;
        this->m_weight=config_.weight;this->m_cost=config_.cost;this->SetCondition(*wear); // exact native binary32 when present
        this->m_ItemCurrPlace.base_slot_id=config_.native_slot;this->m_fControlInertionFactor=config_.control_inertion;
        this->m_animation_slot=config_.animation_slot;this->hud_sect=config_.hud.c_str();this->RenderHud(FALSE);
        this->eHandDependence=hd1Hand;this->m_flagsAddOnState=0;
        this->m_eScopeStatus=static_cast<ALife::EWeaponAddonStatus>(config_.statuses[0]);
        this->m_eSilencerStatus=static_cast<ALife::EWeaponAddonStatus>(config_.statuses[1]);
        this->m_eGrenadeLauncherStatus=static_cast<ALife::EWeaponAddonStatus>(config_.statuses[2]);
        if constexpr(std::is_same_v<Native,CWeaponAK74>){
            // Actual native WGL subclass remains in its ordinary primary
            // magazine mode. No secondary inventory, projectile or resource
            // provider is created: the actual stock launcher slot is either
            // disabled or attachable with no addon attached.
            this->m_bGrenadeMode=false;this->m_ammoType2=0;this->iAmmoElapsed2=0;
            this->iMagazineSize2=int(config_.capacity);this->m_magazine2.clear();this->m_ammoTypes2.clear();
            if(!this->m_rockets.empty()||!this->m_launched_rockets.empty())return false;
            this->m_fLaunchSpeed=0.f;
            if(!secondary_empty())return false;
        }
        this->m_zoom_params.m_bZoomEnabled=false;this->m_zoom_params.m_bIsZoomModeNow=false;
        this->m_bLightShotEnabled=false;this->bWorking=false;this->m_iCurFireMode=int(pm_recipe::mode_index(row_));this->m_bHasDifferentFireModes=config_.explicit_mode;
        this->m_aFireModes.clear();if(config_.explicit_mode)for(unsigned n=0;n<config_.modes.count;++n)this->m_aFireModes.push_back(config_.modes.values[n]);
        this->SetQueueSize(config_.modes.values[pm_recipe::mode_index(row_)]);this->m_iPrefferedFireMode=-1;
        this->m_ef_main_weapon_type=config_.ef_main;this->m_ef_weapon_type=config_.ef_weapon;
        Fvector pos,angles;pos.set(config_.position[0],config_.position[1],config_.position[2]);
        angles.set(config_.orientation[0],config_.orientation[1],config_.orientation[2]);angles.mul(PI/180.f);
        this->m_Offset.setHPB(angles.x,angles.y,angles.z);this->m_Offset.translate_over(pos);this->m_StrapOffset=this->m_Offset;
        for(unsigned n=0;n<config_.ammo.size;++n)this->m_ammoTypes.push_back(config_.ammo.names[n].data());
        this->m_ammoType=u8(config_.ammo.fmj_index);this->iMagazineSize=config_.capacity;
        this->m_DefaultCartridge.Load(native_weapon::ammo_section(config_.cartridge.loaded),this->m_ammoType);
        if(!cartridge_recipe::matches(this->m_DefaultCartridge,config_.cartridge,this->m_ammoType))return false;
        this->m_magazine.reserve(config_.capacity);this->SetAmmoElapsed(row_.rounds);
        this->m_fCurrentCartirdgeDisp=this->m_DefaultCartridge.param_s.kDisp;
        prepare_fire_resources();
        this->SetState(CHUDState::eHidden);this->SetNextState(CHUDState::eHidden);this->SetPending(FALSE);
        // Renderer owns the genuine installed local weapon skin, never a
        // remote path or synthetic held mesh. Keep it entirely private.
        if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
        string_path file;if(!FS.exist(file,"$game_meshes$",(config_.model+".ogf").c_str()))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(config_.model.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        auto* k=visual?visual->dcast_PKinematics():nullptr;auto* anim=visual?visual->dcast_PKinematicsAnimated():nullptr;
        if(!k||!k->LL_BoneCount()||k->LL_BoneCount()>64||k->GetUpdateCallback()||k->GetUpdateCallbackParam()||
           (anim&&(anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback())))return false;
        for(u16 n=0;n<k->LL_BoneCount();++n){auto& b=k->LL_GetBoneInstance(n);if(b.callback()||b.callback_param())return false;}
        // Independently apply the closed no-addons visibility rule on only
        // this owned native skin (ordinary UpdateAddonsVisibility first
        // enters global HUD code, which is not an allowed private route).
        for(const auto* name:pm_native::addon_bones){const auto n=k->LL_BoneID(name);if(n==BI_NONE)continue;
            if(n>=k->LL_BoneCount()||n==k->LL_GetBoneRoot())return false;
            if(pm_native::fixed_stock_scope(config_.family,config_.section)&&!std::strcmp(name,"wpn_scope")){
                scope_authored_=bool(k->LL_GetBoneVisible(n));continue;
            }
            if(k->LL_GetBoneVisible(n))k->LL_SetBoneVisible(n,FALSE,TRUE);}
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
        if(!pm_native::model_intact(*k,anim,config_,scope_authored_)||!pm_native::finite_rig(*k)||!owner_context()||renderer!=GEnv.Render)return false;
        const shared_str native_name(config_.model.c_str());renderer_=renderer;model_=visual;visual=nullptr;
        this->renderable.visual=model_;this->renderable.invisible=true;this->NameVisual=native_name;
        prepared_=true;return true;
    }
    // Actual CInventory membership, not a logical equipment declaration.
    // During resource preparation/escrow this is still the detached object.
    bool slot_exact() const {
        const auto* self=static_cast<const CInventoryItem*>(this);
        auto* inv=this->m_pInventory;
        if(!inv)return !equipped_&&!this->H_Parent()&&this->CurrPlace()==eItemPlaceUndefined&&this->CurrSlot()==NO_ACTIVE_SLOT;
        const auto* actor=dynamic_cast<const CActor*>(this->H_Parent());
        if(!actor||actor==g_actor||actor->ID()==0||actor->ID()==UINT16_MAX||&actor->inventory()!=inv||
           inv->GetOwner()!=static_cast<const CInventoryOwner*>(actor)||inv->m_slots.empty()||
           inv->m_slots.size()!=std::size_t(inv->LastSlot())+1u||!private_medusa_belt_rate(actor)||!inv->m_activ_last_items.empty()||
           inv->GetPrevActiveSlot()!=NO_ACTIVE_SLOT||std::count(inv->m_all.begin(),inv->m_all.end(),self)!=1)return false;
        const auto target=equipped_?config_.native_slot:NO_ACTIVE_SLOT;
        const auto active=inv->GetActiveSlot();
        if((active!=NO_ACTIVE_SLOT&&active!=INV_SLOT_2&&active!=INV_SLOT_3)||(active!=NO_ACTIVE_SLOT&&inv->LastSlot()<active)||inv->GetNextActiveSlot()!=active)return false;
        const auto* held=active!=NO_ACTIVE_SLOT?dynamic_cast<const LocalPM*>(inv->ItemFromSlot(active)):nullptr;
        if((active!=NO_ACTIVE_SLOT&&!held)||(equipped_?(held!=this||active!=config_.native_slot):(held==this)))return false;
        const auto* held_item=held?static_cast<const CInventoryItem*>(&held->stock_weapon()):nullptr;
        // Independent passive weapon can coexist with the exact same-owner
        // private active weapon; full StockRuck census proves each actual
        // CSE/child separately, without treating another slot as this item.
        if(held&&(!held->equipped_native()||held_item->m_pInventory!=inv||held_item->object().H_Parent()!=actor||
           held_item->CurrPlace()!=eItemPlaceSlot||held_item->CurrSlot()!=active||held_item->BaseSlot()!=active||held->native_weapon_slot()!=active||
           std::count(inv->m_all.begin(),inv->m_all.end(),held_item)!=1||
           std::count(inv->m_ruck.begin(),inv->m_ruck.end(),held_item)))return false;
        if(held&&(inv->LastSlot()<active||!inv->m_slots[active].CanBeActivated()||!inv->IsSlotsUseful()||
           inv->m_blocked_slots.size()!=inv->m_slots.size()||inv->IsSlotBlocked(active)))return false;
        // The independent outfit slot is locally checked here and receives
        // its full exact native identity/table proof from StockRuck. PM and
        // offhand Echo remain mutually exclusive.
        const CInventoryItem* detector=!held&&inv->LastSlot()>=DETECTOR_SLOT?inv->ItemFromSlot(DETECTOR_SLOT):nullptr;
        if(detector&&(!cartridge_recipe::matches_echo(*detector)||detector->m_pInventory!=inv||
           detector->object().H_Parent()!=actor||detector->CurrPlace()!=eItemPlaceSlot||detector->CurrSlot()!=DETECTOR_SLOT||
           std::count(inv->m_all.begin(),inv->m_all.end(),detector)!=1||std::count(inv->m_ruck.begin(),inv->m_ruck.end(),detector)))return false;
        const CInventoryItem* outfit=inv->LastSlot()>=OUTFIT_SLOT?inv->ItemFromSlot(OUTFIT_SLOT):nullptr;
        if(outfit&&(!cartridge_recipe::matches_jacket(*outfit)||outfit->m_pInventory!=inv||outfit->object().H_Parent()!=actor||
           outfit->CurrPlace()!=eItemPlaceSlot||outfit->CurrSlot()!=OUTFIT_SLOT||std::count(inv->m_all.begin(),inv->m_all.end(),outfit)!=1||
           std::count(inv->m_ruck.begin(),inv->m_ruck.end(),outfit)))return false;
        for(std::size_t n=0;n<inv->m_slots.size();++n)
            if(inv->m_slots[n].m_pIItem!=(n==active&&held?held_item:n==DETECTOR_SLOT?detector:n==OUTFIT_SLOT?outfit:nullptr))return false;
        return this->CurrPlace()==(equipped_?eItemPlaceSlot:eItemPlaceRuck)&&this->CurrSlot()==target&&
            std::count(inv->m_ruck.begin(),inv->m_ruck.end(),self)==(equipped_?0:1)&&
            inv->m_ruck.size()+(held||detector?1u:0u)+(outfit?1u:0u)==inv->m_all.size();
    }
    struct Muzzle {Fmatrix weapon;Fvector position,direction;};
    // Read only the current native protected actor's already calculated
    // stock hand matrices + actual PM offset and installed fire point.
    // No global Cameras()/HUD state, UpdateCL, reposed proxy or remote ray.
    std::optional<Muzzle> fire_muzzle(CActor& actor,const CSE_ALifeItem& base){
        if(!equipped_||!actor.g_Alive()||this->H_Parent()!=&actor||!row_.rounds||!fire_resources_intact()||!exact(base,row_.id))return {};
        auto* visual=actor.Visual();auto* rig=visual?visual->dcast_PKinematics():nullptr;
        if(!rig||!rig->LL_BoneCount()||rig->LL_BoneCount()>64)return {};
        int left=-1,right=-1,support=-1;actor.g_WeaponBones(left,right,support);
        // Stock one-hand PM selects the actual right support-finger anchor.
        if(right<0||support<0||right==support||right>=rig->LL_BoneCount()||support>=rig->LL_BoneCount()||
           !rig->LL_GetBoneVisible(u16(right))||!rig->LL_GetBoneVisible(u16(support)))return {};
        const auto& r=rig->LL_GetTransform(u16(right));const auto& other=rig->LL_GetTransform(u16(support));
        const auto finite=[](const Fvector& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);};
        if(!finite(r.c)||!finite(r.j)||!finite(other.c))return {};
        Fvector direction,side,up;direction.sub(other.c,r.c);if(!finite(direction)||direction.square_magnitude()<EPS_L*EPS_L)return {};
        direction.normalize();side.crossproduct(r.j,direction);up.crossproduct(direction,side);
        if(!finite(side)||!finite(up)||up.square_magnitude()<EPS_L*EPS_L)return {};
        up.normalize();Fmatrix local,grip;local.set(side,up,direction,r.c);grip.mul_43(actor.XFORM(),local);
        Muzzle out;out.weapon.mul_43(grip,this->m_Offset);
        out.weapon.transform_tiny(out.position,this->vLoadedFirePoint);out.direction.set(0.f,0.f,1.f);out.weapon.transform_dir(out.direction);
        if(!finite(out.weapon.i)||!finite(out.weapon.j)||!finite(out.weapon.k)||!finite(out.weapon.c)||!finite(out.position)||
           !finite(out.direction)||out.direction.square_magnitude()<EPS_L*EPS_L)return {};
        return out; // actual 3P native muzzle spatial readiness, not a shot direction grant
    }
    // Actual stock pop reconciliation is not a discharge. A trusted owner
    // must independently admit and receipt a real stock projectile. Only
    // StockRuck may hold this before-image across that exclusive owner frame.
    void rekey_after_private_gift(u16 logical)noexcept override{
        // StockRuck already proved the exact passive row and destination.
        // Never reconstruct native state, condition or carried contents.
        if(!logical||equipped_)std::terminate();
        row_.id=logical;
    }
    bool set_repair_condition(CSE_ALifeItem& base,const personal::Item& prior,const personal::Item& target)override{
        const auto wear=personal::condition_float(target),old=personal::condition_float(prior);
        // The original upgrade menu can repair the exact equipped cell.
        // exact() proves idle held/hidden state, slot and magazine before
        // either condition write; no equip/holster or ammo mutation here.
        if(!wear||!old||!prior.condition_bits||!target.condition_bits||!(row_==prior)||
           !exact(base,prior.id))return false;
        auto expected=prior;if(!personal::exact_pm_condition(expected,*wear)||!(expected==target))return false;
        // Exact original inventory menu SetCondition operation, on THIS
        // protected stock object, followed by its actual CSE mirror.
        this->SetCondition(*wear);base.m_fCondition=this->GetCondition();row_=target;
        try{const auto audited=exact(base,target.id);if(audited&&*audited==target)return true;}catch(...){}
        this->SetCondition(*old);base.m_fCondition=this->GetCondition();row_=prior;return false;
    }
    std::optional<StockPop> prepare_stock_pop(const CSE_ALifeItem& base)override{
        if(!equipped_||!row_.rounds||!this->H_Parent()||!this->m_pInventory||!base.owner||
           base.ID_Parent!=this->H_Parent()->ID()||!fire_resources_intact()||!exact(base,row_.id)||
           !stock_mode_exact()||this->m_magazine.empty())return {};
        const auto wear=observed_condition_word(base);if(!wear)return {};
        // Pinned first-shot stock sequence increments m_iShotNum before
        // FireTrace; GetWeaponDeterioration then reads conditionDecreasePerShot.
        // Project wear for validation only. Never apply it here or infer
        // the actual post-stock condition from this predicted value.
        const auto& round=this->m_magazine.back();
        const float delta=-this->conditionDecreasePerShot*round.param_s.impair;
        if(!std::isfinite(delta)||delta>0.f||round.param_s.buckShot!=1||
           round.m_flags.test(CCartridge::cfExplosive|CCartridge::cfMagneticBeam))return {};
        float expected=this->GetCondition();expected+=delta;clamp(expected,0.f,1.f);
        const auto after=personal::condition_word(expected);if(!after||*after>*wear)return {};
        return StockPop{row_,*wear,*after,Device.dwFrame,this->ID(),this,&base,this->H_Parent(),base.owner,
            {this->m_magazine.begin(),this->m_magazine.end()}};
    }
    std::optional<personal::Item> mirror_stock_pop(CSE_ALifeItem& base,const StockPop& proof){
        // The real local count and wear have ALREADY changed in the separate
        // stock operation. The old server/profile mirrors must still be
        // untouched. Same object/owner/frame, one exact pop, no ammo grant.
        if(!owner_context()||!equipped_||!slot_exact()||proof.frame!=Device.dwFrame||proof.object!=this||proof.entity!=&base||
           proof.native!=this->ID()||base.ID!=proof.native||proof.parent!=this->H_Parent()||!proof.parent||!base.owner||proof.client!=base.owner||
           base.ID_Parent!=proof.parent->ID()||!(proof.prior==row_)||!row_.rounds||proof.magazine.size()!=row_.rounds||
           !fire_resources_intact()||this->m_iShotNum!=1||this->GetWeaponDeterioration()!=this->conditionDecreasePerShot||
           this->GetAmmoElapsed()!=int(row_.rounds)-1||this->m_magazine.size()+1u!=proof.magazine.size())return {};
        const auto actual_wear=personal::condition_word(this->GetCondition());
        if(!actual_wear||*actual_wear!=proof.condition_after||*actual_wear>proof.condition_before||
           personal::condition_word(base.m_fCondition)!=std::optional<u32>(proof.condition_before))return {};
        auto* entity=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(&base);
        if(!entity||!pm_native::entity_family(*entity,config_.family,true)||entity->a_elapsed!=row_.rounds)return {};
        for(std::size_t n=0;n<this->m_magazine.size();++n)
            if(!cartridge_recipe::same_cartridge(this->m_magazine[n],proof.magazine[n]))return {};
        auto observed=row_;observed.rounds=u8(this->GetAmmoElapsed());
        // Promote the exact ACTUAL condition even when the previous stored
        // value was legacy/unknown. Sub-permille wear must not be lost.
        if(!personal::exact_pm_condition(observed,this->GetCondition()))return {};
        const auto old=row_;const auto old_wear=entity->m_fCondition;
        // Only mirror fields. Never debit the already popped cartridge
        // again, set local condition, recreate a cartridge, or fake a shot.
        entity->a_elapsed=observed.rounds;entity->m_fCondition=this->GetCondition();row_=observed;
        try{const auto audited=exact(base,old.id);if(audited&&*audited==observed)return audited;}catch(...){ }
        // Incoherent post-read: restore only redundant mirror fields, not
        // the real native pop/wear. Caller leaves the recovery fence latched.
        row_=old;entity->a_elapsed=old.rounds;entity->m_fCondition=old_wear;
        return {};
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Real stock single-cartridge settlement after a separately receipted
    // native projectile effect. NO generic FireTrace/FireStart, AddBullet,
    // HUD, audio, particles, global actor control or stock hit attribution.
    // StockRuck is the sole caller and must claim the sealed receiver token
    // before invoking this exact same native item operation.
    bool stock_pop_ready(const CSE_ALifeItem& base,const StockPop& proof)override{
        if(!equipped_||proof.frame!=Device.dwFrame||proof.object!=this||proof.entity!=&base||
           proof.native!=this->ID()||proof.parent!=this->H_Parent()||proof.client!=base.owner||
           !(proof.prior==row_)||!row_.rounds||!fire_resources_intact()||!exact(base,row_.id)||
           !stock_mode_exact()||this->GetConditionMisfireProbability()!=0.f||
           proof.magazine.size()!=this->m_magazine.size()||observed_condition_word(base)!=std::optional<u32>(proof.condition_before))return false;
        // A nonzero stock misfire chance requires a separate durable jam
        // lifecycle. Do not silently force a successful discharge or enter
        // ordinary CheckForMisfire (which invokes FireEnd/SwitchState).
        for(std::size_t n=0;n<proof.magazine.size();++n)
            if(!cartridge_recipe::same_cartridge(this->m_magazine[n],proof.magazine[n]))return false;
        return true;
    }
    bool stock_shot_clock_ready(float at,float prior)const noexcept{
        return std::isfinite(at)&&std::isfinite(prior)&&std::isfinite(this->fOneShotTime)&&this->fOneShotTime>0.f&&
            at>0.f&&prior>=0.f&&prior==this->m_fPredBulletTime&&at==Device.fTimeGlobal&&
            (prior==0.f||(at>=prior&&at-prior>=this->fOneShotTime));
    }
    std::optional<personal::Item> commit_stock_pop(CSE_ALifeItem& base,const StockPop& proof,const SBullet& shot,
                                                const Fvector& sampled,float at,float prior)override{
        if(!stock_pop_ready(base,proof)||!stock_shot_clock_ready(at,prior)||shot.init_frame_num!=Device.dwFrame||
           shot.parent_id!=base.ID_Parent||shot.weapon_id!=base.ID||shot.flags.allow_sendhit||shot.flags.explosive||shot.flags.magnetic_beam||
           !_valid(sampled)||!_valid(shot.start_position)||std::abs(sampled.square_magnitude()-1.f)>.002f)return {};
        // Same private native first-shot counter as the stock sequence.
        // Every admitted remote input remains an isolated edge, even when
        // the original selected mode is burst/automatic. Never simulate a queue.
        // The extracted actual stock routines are also used by ordinary
        // CWeapon::FireTrace, with its original flags/wear and final pop.
        this->m_iShotNum=0;++this->m_iShotNum;
        this->OXRMP_StockTracePrepare(this->m_magazine.back());
        this->OXRMP_StockTracePop();
        // Stock CShootingObject::FireBullet's exact private source state;
        // advance only after the actual receiver token was consumed. No
        // stock HUD, effect, sound, event or ordinary projectile insertion.
        this->m_vCurrentShootDir=sampled;this->m_vCurrentShootPos=shot.start_position;
        this->m_iCurrentParentID=shot.parent_id;this->m_fPredBulletTime=at;
        return mirror_stock_pop(base,proof);
    }
#endif
    // Real pinned stock mode selection only. OnNextFireMode/OnPrevFireMode
    // touch the local selected index and authored queue size in eIdle;
    // neither starts a firing state nor calls global HUD/sound/event code.
    bool mode_ready(const CSE_ALifeItem& base,const personal::Item& expected)const override{
        if(!equipped_||!row_.native_weapon||!config_.explicit_mode||config_.modes.count<2||!(expected==row_)||
           !owner_context()||!this->H_Parent()||!this->m_pInventory||!base.owner||base.ID_Parent!=this->H_Parent()->ID())return false;
        try{return bool(const_cast<LocalStock*>(this)->exact(base,row_.id))&&stock_mode_exact();}catch(...){return false;}
    }
    bool set_mode(CSE_ALifeItem& base,const personal::Item& expected,bool forward)override{
        if(!mode_ready(base,expected))return false;
        auto* entity=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(&base);
        const auto next=native_weapon::next_private_mode(*row_.native_weapon,forward);
        if(!entity||!next)return false;
        auto updated=row_;updated.native_weapon->fire_mode=*next;
        const auto original=row_;
        const auto transition=[&](bool advance,const personal::Item& observed){
            if(advance)this->OnNextFireMode();else this->OnPrevFireMode();
            const auto index=pm_recipe::mode_index(observed);
            if(this->m_iCurFireMode!=int(index)||this->m_iQueueSize!=config_.modes.values[index])return false;
            entity->m_u8CurFireMode=u8(index);row_=observed;
            return bool(exact(base,observed.id));
        };
        try{if(transition(forward,updated))return true;}catch(...){ }
        // If the original stock call never moved, retain the exact original
        // row. Otherwise the real opposite idle action must restore it.
        try{
            if(this->m_iCurFireMode==int(pm_recipe::mode_index(original))&&row_==original&&exact(base,original.id))return false;
            if(this->m_iCurFireMode==int(*next)&&transition(!forward,original))return false;
        }catch(...){ }
        std::terminate();
    }
    // StockRuck must prove the current owned bag and paired actual cartridge
    // debit before calling this private credit (or its exact inverse). The
    // weapon alone is not permission to load ammo or a remotely callable
    // action. The same real magazine and CSE must remain in custody.
    bool set_rounds(CSE_ALifeItem& base,const personal::Item& expected,u8 rounds)override{
        if(rounds>config_.capacity||!(expected==row_)||!this->m_pInventory||!this->H_Parent()||
           this->ID()==UINT16_MAX||!base.owner||base.ID_Parent!=this->H_Parent()->ID()||
           this->m_magazine.capacity()<config_.capacity)return false;
        try{if(!exact(base,expected.id))return false;}catch(...){return false;}
        auto* entity=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(&base);if(!entity)return false;
        const u8 old=row_.rounds;if(rounds==old)return true;
        auto set=[&](u8 count){
            this->SetAmmoElapsed(count); // genuine stock count AND CCartridge magazine, pre-reserved
            entity->a_elapsed=count;row_.rounds=count;
        };
        try{set(rounds);if(exact(base,expected.id))return true;}
        catch(...){/* actual native count may already have changed; inverse below */}
        // Both failure during stock load and failed final proof restore the
        // same real object/count. Never return false after keeping a credit.
        try{set(old);if(exact(base,expected.id))return false;}catch(...){ }
        std::terminate();
    }
    // Exclusive owner frame, or the exact link/unlink inverse. StockRuck
    // prechecks child ticket, row, whole bag, life and current action scope.
    // Native Slot/Activate/OnItemSlot would enter the global HUD, scheduler
    // and callbacks. Change only the real private inventory members and
    // checked passive/idle native item fields, never a shooting state.
    bool set_hand(CInventory& inv,CSE_ALifeItem& base,const personal::Item& expected,bool equip,std::size_t all_index,std::size_t ruck_index)override{
        if(!(expected==row_)||this->m_pInventory!=&inv||!this->H_Parent()||this->ID()==UINT16_MAX||
           !base.owner||base.ID_Parent!=this->H_Parent()->ID())return false;
        auto* actor=dynamic_cast<CActor*>(this->H_Parent());
        if(!actor||actor==g_actor||&actor->inventory()!=&inv||(equip&&!actor->g_Alive()))return false;
        try{if(!exact(base,expected.id)||(equip&&!pm_native::actor_hold_rig(*actor,config_.animation_slot)))return false;}catch(...){return false;}
        auto* entity=dynamic_cast<CSE_ALifeItemWeaponMagazined*>(&base);if(!entity)return false;
        if(equip==equipped_)return true;
        auto* self=static_cast<CInventoryItem*>(this);
        if(all_index>=inv.m_all.size()||inv.m_all[all_index]!=self||inv.LastSlot()<config_.native_slot||
           inv.m_slots.size()!=std::size_t(inv.LastSlot())+1u||inv.m_ruck.capacity()<inv.m_all.size())return false;
        // Holster is the exact inverse even when the actor is no longer alive.
        if(equip&&(!inv.IsSlotsUseful()||!inv.m_slots[config_.native_slot].CanBeActivated()||
           inv.m_blocked_slots.size()!=inv.m_slots.size()||inv.IsSlotBlocked(config_.native_slot)||
           ruck_index>=inv.m_ruck.size()||inv.m_ruck[ruck_index]!=self))return false;
        if(!equip&&ruck_index>inv.m_ruck.size())return false;
        auto set=[&](bool held){
            if(held)inv.m_ruck.erase(inv.m_ruck.begin()+ruck_index);
            else inv.m_ruck.insert(inv.m_ruck.begin()+ruck_index,self); // capacity reserved before mutation
            inv.m_slots[config_.native_slot].m_pIItem=held?self:nullptr;
            this->m_ItemCurrPlace.type=held?eItemPlaceSlot:eItemPlaceRuck;
            this->m_ItemCurrPlace.slot_id=held?config_.native_slot:NO_ACTIVE_SLOT;
            inv.SetActiveSlot(held?config_.native_slot:NO_ACTIVE_SLOT);
            inv.SetPrevActiveSlot(NO_ACTIVE_SLOT);
            const auto state=held?CHUDState::eIdle:CHUDState::eHidden;
            this->SetState(state);this->SetNextState(state);entity->wpn_state=state;
            equipped_=held;
            inv.CalcTotalWeight();inv.InvalidateState();
        };
        // Only pointer-vector moves within reserved capacity and stock field
        // setters. No allocation/callback before the complete state is linked.
        set(equip);
        try{if(exact(base,expected.id))return true;}catch(...){ }
        // Refusal must retain the exact original native bag and item/CSE.
        set(!equip);
        try{if(exact(base,expected.id))return false;}catch(...){ }
        std::terminate();
    }
public:
    ~LocalStock()override{
        // Actual CSE/parent/ruck inverse happens first in StockRuck; the
        // exact local visual is removed before the CGameObject destructor.
        if(equipped_||this->m_pInventory||this->H_Parent()||this->getReady()||this->is_spawned()||this->processing_enabled())std::terminate();
        if(model_){
            if(!owner_context()||renderer_!=GEnv.Render||this->Visual()!=model_||this->cNameVisual()!=config_.model.c_str())std::terminate();
            auto* k=model_->dcast_PKinematics();auto* anim=model_->dcast_PKinematicsAnimated();
            if(!k||!pm_native::model_intact(*k,anim,config_,scope_authored_))std::terminate();
            renderer_->model_Delete(this->renderable.visual);if(this->renderable.visual)std::terminate();
            this->NameVisual=nullptr;model_=nullptr;
        }
        this->m_magazine.clear(); // genuine cartridge resources, no stock net_Destroy
    }
    LocalStock(const LocalStock&)=delete;LocalStock& operator=(const LocalStock&)=delete;
    CInventoryItem& item()override{return *this;}
    CGameObject& object()override{return static_cast<CGameObject&>(*this);}
    bool ordinary_flags()const override{return this->CInventoryItem::m_flags.get()==flags();}
    void parent(IGameObject* p)override{this->Parent=p;}
    static std::unique_ptr<LocalUnit> create_native(pm_native::Config cfg,const personal::Item& row){
        auto local=std::unique_ptr<LocalStock>(new LocalStock(std::move(cfg),row));
        if(!local->prepare())return {};
        return std::unique_ptr<LocalUnit>(std::move(local));
    }
    CWeaponMagazined& stock_weapon()noexcept override{return *this;}
    const CWeaponMagazined& stock_weapon()const noexcept override{return *this;}
    bool equipped_native()const noexcept override{return equipped_;}
    u16 native_weapon_slot()const noexcept override{return u16(config_.native_slot);}
    std::optional<personal::Item> exact(const CSE_ALifeItem& base,u16 logical)override{
        const auto native_state=equipped_?CHUDState::eIdle:CHUDState::eHidden;
        const auto materialized=personal::condition_float(row_);const auto actual_wear=personal::condition_word(this->GetCondition());
        if(!materialized||!actual_wear||actual_wear!=personal::condition_word(*materialized))return {};
        const auto display=personal::condition_permille(*actual_wear);if(!display||*display!=row_.condition)return {};
        if(!slot_exact()||!stock_mode_exact()||!secondary_empty()||!prepared_||!model_||!owner_context()||renderer_!=GEnv.Render||this->Visual()!=model_||!this->renderable.invisible||this->cNameVisual()!=config_.model.c_str()||
           logical!=row_.id||this->ID()!=base.ID||this->cNameSect()!=config_.section.c_str()||this->getReady()||this->is_spawned()||this->processing_enabled()||this->GetCForm()||this->physics_shell()||this->spatial.node_ptr||
           this->GetState()!=native_state||this->GetNextState()!=native_state||this->IsPending()||this->IsWorking()||this->IsZoomed()||!pm_native::exact_unattached(*this,config_)||
           !ordinary_flags()||this->BaseSlot()!=config_.native_slot||this->m_animation_slot!=config_.animation_slot||this->hud_sect!=config_.hud.c_str()||
           this->eHandDependence!=hd1Hand||this->GetAmmoElapsed()!=row_.rounds||this->GetAmmoMagSize()!=int(config_.capacity)||
           this->m_magazine.size()!=row_.rounds||this->m_ammoType!=config_.ammo.fmj_index||this->m_ammoTypes.size()!=config_.ammo.size)return {};
        const auto* native=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(&base);
        if(!native||!pm_native::entity_family(*native,config_.family,true))return {};
        const auto& e=*native;const auto now=pm_native::config(row_);
        if(!now||!(*now==config_)||e.m_tClassID!=config_.class_id||this->GetClassId()!=config_.class_id||!e.s_name.c_str()||std::strcmp(e.s_name.c_str(),config_.section.c_str())||
           !e.get_visual()||normalize_model(e.get_visual())!=config_.model||personal::condition_word(e.m_fCondition)!=actual_wear||e.a_elapsed!=this->GetAmmoElapsed()||e.a_current||
           e.ammo_type!=this->m_ammoType||e.wpn_state!=native_state||e.wpn_flags||e.m_bZoom||e.m_addon_flags.get()||e.a_elapsed_grenades.grenades_count||
           e.m_scope_status!=this->get_ScopeStatus()||e.m_silencer_status!=this->get_SilencerStatus()||e.m_grenade_launcher_status!=this->get_GrenadeLauncherStatus()||
           e.m_fMass!=this->CInventoryItem::Weight()||e.m_dwCost!=this->CInventoryItem::Cost()||e.m_fHitPower!=config_.hit_power||e.m_tHitType!=ALife::eHitTypeFireWound||
           e.m_ef_main_weapon_type!=config_.ef_main||e.m_ef_weapon_type!=config_.ef_weapon||e.m_u8CurFireMode!=pm_recipe::mode_index(row_)||e.m_dwAmmoAvailable||
           e.a_elapsed_grenades.grenades_type||!e.m_caAmmoSections)return {};
        const auto catalog=pm_recipe::ammo(e.m_caAmmoSections,config_.cartridge.loaded);if(!catalog||!(*catalog==config_.ammo))return {};
        for(unsigned n=0;n<config_.ammo.size;++n)if(this->m_ammoTypes[n]!=config_.ammo.names[n].data())return {};
        if(!cartridge_recipe::matches(this->m_DefaultCartridge,config_.cartridge,this->m_ammoType)||
           this->m_fCurrentCartirdgeDisp!=this->m_DefaultCartridge.param_s.kDisp)return {};
        float rounds_weight=0.f;
        for(const auto& round:this->m_magazine){if(!cartridge_recipe::same_cartridge(round,this->m_DefaultCartridge))return {};
            rounds_weight+=round.Weight();}
        const float expected_weight=config_.weight+rounds_weight;
        const u32 expected_cost=config_.cost+u32(std::floor(float(config_.cartridge.box_cost)*(float(row_.rounds)/float(config_.cartridge.box_size))));
        if(this->Weight()!=expected_weight||this->Cost()!=expected_cost)return {};
        auto* k=model_->dcast_PKinematics();auto* anim=model_->dcast_PKinematicsAnimated();
        if(!k||!pm_native::model_intact(*k,anim,config_,scope_authored_))return {};
        // Actual native local magazine and exact condition word must agree
        // with the stock CSE. A legacy row is materialized at its old
        // permille condition, retaining unknown precision until an actual
        // new wear transition is separately proved. Known precise rows
        // retain their actual binary32 bits through reload/hand/capture.
        personal::Item observed{logical,row_.kind,1,*display,u8(this->GetAmmoElapsed())};observed.native_weapon=row_.native_weapon;
        if(row_.condition_bits&&!personal::exact_pm_condition(observed,this->GetCondition()))return {};
        return observed==row_?std::optional<personal::Item>(observed):std::nullopt;
    }
    // Actual native condition evidence for a future separately admitted
    // shot. Even a legacy/fresh PM with absent saved precision can expose
    // the real current word. This observation does not upgrade the durable
    // row, apply wear, change ammunition or authorize a discharge.
    std::optional<std::uint32_t> observed_condition_word(const CSE_ALifeItem& entity)const noexcept{
        try{
            if(!const_cast<LocalStock*>(this)->exact(entity,row_.id))return {};
            const auto word=personal::condition_word(this->GetCondition());
            return word&&personal::condition_word(entity.m_fCondition)==word?word:std::nullopt;
        }catch(...){return {};}
    }
    // Reading the same private native slot/item/real CSE is a presentation
    // proof only. No public equip or generic gameplay authority.
    const std::optional<native_weapon::Record>& native_identity()const noexcept override{return row_.native_weapon;}
    bool held_exact(const CSE_ALifeItem& entity) const override {
        try{return equipped_&&bool(const_cast<LocalStock*>(this)->exact(entity,row_.id));}catch(...){return false;}
    }

    // Owner-frame diagnostics only, reborrow the exact actual private slot.
    // This does not expose a shot callback or authorize any hit/event.
    bool native_muzzle_ready(const CActor& actor,const CSE_ALifeItem& entity) const override {
        try{return bool(const_cast<LocalStock*>(this)->fire_muzzle(const_cast<CActor&>(actor),entity));}catch(...){return false;}
    }

#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Detached real stock SBullet preparation, not a discharge. The exact
    // private role/child source accompanies the native value; it is never
    // inserted into the stock bullet manager or charged a cartridge here.
    // Only the owner Registry can supply the actual current child witness.
    // Read an ACTUAL ordinary loose original native weapon. Called only by
    // the public CSE/ALife/Level source audit, not by a network request. This
    // captures the same installed class/config and exact magazine before the
    // stock world removal; unsupported mixed/addon/jam/upgrade state refuses.
    std::optional<StockProjectileDraft> inspect_stock_projectile(const CActor& owner,const CSE_ALifeItem& base,
        const managed_projectile::GuestBirth& source,float current_accuracy) const override {
        if(!source.valid()||!(source.weapon_record==row_.native_weapon)||source.actor_id!=owner.ID()||source.weapon_id!=this->ID()||source.weapon_id!=base.ID||
           source.scene!=reinterpret_cast<std::uintptr_t>(g_pGameLevel)||source.actor!=reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(&owner))||
           source.weapon!=reinterpret_cast<std::uintptr_t>(static_cast<const CGameObject*>(this))||
           source.weapon_entity!=reinterpret_cast<std::uintptr_t>(static_cast<const CSE_Abstract*>(&base))||
           !base.owner||base.ID_Parent!=owner.ID()||this->H_Parent()!=&owner||!std::isfinite(current_accuracy)||current_accuracy<0.f||current_accuracy>PI)return {};
        auto& self=*const_cast<LocalStock*>(this);auto& actor=const_cast<CActor&>(owner);
        const auto muzzle=self.fire_muzzle(actor,base);if(!muzzle||owner.GetWeaponAccuracy()!=current_accuracy||
           self.m_magazine.empty()||self.m_magazine.size()!=row_.rounds||g_SingleGameDifficulty<egdNovice||g_SingleGameDifficulty>egdMaster)return {};
        // Actual native last cartridge; the closed stock FMJ recipe is
        // homogeneous and single-projectile. A copy gets the exact stock
        // tracer/color settings, leaving the real magazine untouched.
        CCartridge round=self.m_magazine.back();
        if(!cartridge_recipe::matches(round,config_.cartridge,self.m_ammoType)||round.param_s.buckShot!=1||
           round.m_flags.test(CCartridge::cfExplosive|CCartridge::cfMagneticBeam))return {};
        round.m_flags.set(CCartridge::cfTracer,self.m_bHasTracers&&round.m_flags.test(CCartridge::cfTracer));
        if(self.m_u8TracerColorID!=UINT8_MAX)round.param_s.u8ColorID=self.m_u8TracerColorID;
        // Original stock FireTrace decreases condition BEFORE calculating
        // dispersion. Preview both values through the actual shared native
        // stock base dispersion routine, never mutate the private PM to
        // prepare a trial projectile or guess a coefficient from a packet.
        const auto wear=self.prepare_stock_pop(base);
        if(!wear||!self.stock_pop_ready(base,*wear))return {};
        const auto current_dispersion=self.GetFireDispersion(round.param_s.kDisp,false);
        if(current_dispersion!=self.OXRMP_StockBaseDispersionAt(round.param_s.kDisp,self.GetCondition())+current_accuracy)return {};
        const auto dispersion=self.OXRMP_StockBaseDispersionAt(round.param_s.kDisp,managed_wound::value(wear->condition_after))+current_accuracy;
        const auto direction=actor.cam_FirstEye()->Direction();
        if(!std::isfinite(dispersion)||dispersion<0.f||dispersion>PI||!_valid(direction)||std::abs(direction.magnitude()-1.f)>.001f)return {};
        const auto power=self.fvHitPower[g_SingleGameDifficulty];
        // The real pinned constructor applies the loaded cartridge's stock
        // parameters. This diagnostic trial has no RNG, SendHit or world
        // insertion; actual shot admission must use fresh stock randomness
        // and a one-shot exact source/target owner transaction.
        SBullet bullet(muzzle->position,direction,self.m_fStartBulletSpeed,power,self.fHitImpulse,
            source.actor_id,source.weapon_id,ALife::eHitTypeFireWound,self.fireDistance,round,self.m_air_resistance_factor,false,1);
        if(bullet.parent_id!=source.actor_id||bullet.weapon_id!=source.weapon_id||bullet.flags.allow_sendhit||bullet.flags.explosive||bullet.flags.magnetic_beam||
           bullet.hit_type!=ALife::eHitTypeFireWound||bullet.bullet_material_idx!=round.bullet_material_idx||
           bullet.hit_param.power!=power*round.param_s.kHit||bullet.hit_param.impulse!=self.fHitImpulse*round.param_s.kImpulse||
           bullet.max_dist!=self.fireDistance*round.param_s.kDist||bullet.speed!=self.m_fStartBulletSpeed||
           !std::isfinite(bullet.hit_param.power)||bullet.hit_param.power<=0.f||!std::isfinite(bullet.max_dist)||bullet.max_dist<=0.f||
           !source.child.alive()||!source.role.alive()||!self.exact(base,row_.id))return {};
        return StockProjectileDraft{source,std::move(bullet),dispersion};
    }
private:
    // Called exactly once from a live source transaction after the accepted
    // owner input. The public diagnostic still never consumes stock RNG.
    std::optional<ActualStockProjectile> actual_stock_projectile(const CActor& owner,const CSE_ALifeItem& base,
        const managed_projectile::GuestBirth& source,float current_accuracy,const StockPop& proof)override{
        auto preview=inspect_stock_projectile(owner,base,source,current_accuracy);
        const float at=Device.fTimeGlobal,prior=this->m_fPredBulletTime;
        if(!preview||!stock_pop_ready(base,proof)||!stock_shot_clock_ready(at,prior)||GameID()!=eGameIDSingle||!IsGameTypeSingle())return {};
        // Pinned native CheckForMisfire draws once before FireTrace. This
        // bounded provider admits only actual zero probability; invoking the
        // ordinary callback would enter global FireEnd and SwitchState.
        const float probability=this->GetConditionMisfireProbability();if(probability!=0.f)return {};
        const auto misfire_roll=::Random.randF(0.f,1.f);
        if(!std::isfinite(misfire_roll)||misfire_roll<0.f||misfire_roll>1.f||misfire_roll<probability)return {};
        Fvector direction;const auto initial=const_cast<CActor&>(owner).cam_FirstEye()->Direction();
        ::random_dir(direction,initial,preview->dispersion);
        if(!_valid(direction)||std::abs(direction.square_magnitude()-1.f)>.002f)return {};
        CCartridge round=this->m_magazine.back();
        if(!cartridge_recipe::matches(round,config_.cartridge,this->m_ammoType))return {};
        round.m_flags.set(CCartridge::cfTracer,this->m_bHasTracers&&round.m_flags.test(CCartridge::cfTracer));
        if(this->m_u8TracerColorID!=UINT8_MAX)round.param_s.u8ColorID=this->m_u8TracerColorID;
        // Same native stock SP aim-bullet timing and constructor parameters.
        // FireTrace passes the actual pre-pop loaded count as iShotNum.
        const bool aimed=this->m_bUseAimBullet&&this->ParentMayHaveAimBullet()&&
            (prior==0.f||at-prior>=this->m_fTimeToAim);
        const auto power=this->fvHitPower[g_SingleGameDifficulty];
        SBullet bullet(preview->bullet.start_position,direction,this->m_fStartBulletSpeed,power,this->fHitImpulse,
            source.actor_id,source.weapon_id,ALife::eHitTypeFireWound,this->fireDistance,round,this->m_air_resistance_factor,false,proof.prior.rounds);
        bullet.flags.aim_bullet=aimed;
        const auto& initial_bullet=preview->bullet;
        if(bullet.parent_id!=source.actor_id||bullet.weapon_id!=source.weapon_id||bullet.flags.allow_sendhit||bullet.flags.explosive||bullet.flags.magnetic_beam||
           bullet.init_frame_num!=proof.frame||bullet.hit_param.power!=initial_bullet.hit_param.power||bullet.hit_param.impulse!=initial_bullet.hit_param.impulse||
           bullet.speed!=initial_bullet.speed||bullet.max_dist!=initial_bullet.max_dist||bullet.air_resistance!=initial_bullet.air_resistance||
           bullet.armor_piercing!=initial_bullet.armor_piercing||bullet.bullet_material_idx!=initial_bullet.bullet_material_idx||
           !source.valid()||!stock_pop_ready(base,proof)||!stock_shot_clock_ready(at,prior))return {};
        return ActualStockProjectile{{source,std::move(bullet),preview->dispersion},direction,at,prior};
    }
#endif

};
inline std::unique_ptr<LocalUnit> LocalPM::create(const personal::Item& row){
    if(!pm_recipe::item(row)||!pm_native::context())return {};
    const auto cfg=pm_native::config(row);if(!cfg)return {};
    switch(cfg->family){
    case native_weapon::Family::pistol:return LocalStock<CWeaponPM>::create_native(*cfg,row);
    case native_weapon::Family::hpsa:return LocalStock<CWeaponHPSA>::create_native(*cfg,row);
    case native_weapon::Family::magazined:return LocalStock<CWeaponLR300>::create_native(*cfg,row);
    case native_weapon::Family::ak74:return LocalStock<CWeaponAK74>::create_native(*cfg,row);
    case native_weapon::Family::svd:return LocalStock<CWeaponSVD>::create_native(*cfg,row);
    case native_weapon::Family::svu:return LocalStock<CWeaponSVU>::create_native(*cfg,row);
    default:return {};}
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    inline std::optional<personal::Item> LocalPM::loose_record(CWeaponMagazined& weapon,const CSE_ALifeItemWeaponMagazined& e){
        if(!weapon.cNameSect().c_str())return {};
        const auto* entry=native_weapon::find(weapon.cNameSect().c_str());if(!entry)return {};
        const auto* stock=native_weapon::private_spec(entry->section);if(!stock||!pm_native::class_exact(weapon,stock->family)||!pm_native::entity_family(e,stock->family,false))return {};
        if(stock->family==native_weapon::Family::ak74){
            const auto* wgl=dynamic_cast<const CWeaponAK74*>(&weapon);
            if(!wgl||wgl->m_bGrenadeMode||wgl->iAmmoElapsed2||wgl->m_ammoType2||!wgl->m_magazine2.empty()||
               !wgl->m_rockets.empty()||!wgl->m_launched_rockets.empty()||wgl->IsGrenadeLauncherAttached())return {};
        }
        const auto elapsed=weapon.GetAmmoElapsed(),capacity=weapon.GetAmmoMagSize();
        if(capacity<=0||capacity>UINT8_MAX||elapsed<0||elapsed>capacity)return {};
        const int selected=weapon.HasFireModes()?weapon.m_iCurFireMode:0;
        if(selected<0||selected>=stock->mode_count)return {};
        personal::Item row{1,personal::Kind::weapon,1,0,u8(elapsed)};
        row.native_weapon=native_weapon::Record{stock->section,stock->family,stock->slot,
            stock->ammo,u8(capacity),weapon.GetAddonsState(),u8(selected),bool(weapon.IsMisfire())};
        if(!personal::exact_pm_condition(row,weapon.GetCondition())||!pm_recipe::item(row))return {};
        const auto cfg=pm_native::config(row);if(!cfg||!pm_native::exact_unattached(weapon,*cfg)||weapon.GetClassId()!=cfg->class_id||e.m_tClassID!=cfg->class_id||
           !e.s_name.c_str()||std::strcmp(e.s_name.c_str(),cfg->section.c_str())||!weapon.cNameVisual().c_str()||
           normalize_model(weapon.cNameVisual().c_str())!=cfg->model||!e.get_visual()||normalize_model(e.get_visual())!=cfg->model||
           weapon.BaseSlot()!=cfg->native_slot||weapon.IsPending()||weapon.IsWorking()||weapon.IsZoomed()||weapon.HasFireModes()!=cfg->explicit_mode||
           weapon.m_ammoType!=cfg->ammo.fmj_index||weapon.m_ammoTypes.size()!=cfg->ammo.size||weapon.m_magazine.size()!=row.rounds||
           e.ammo_type!=weapon.m_ammoType||e.a_elapsed!=row.rounds||!pm_recipe::public_auxiliary_default(e.a_current)||e.wpn_flags||e.m_bZoom||e.m_addon_flags.get()||
           e.a_elapsed_grenades.grenades_count||e.a_elapsed_grenades.grenades_type||
           personal::condition_word(e.m_fCondition)!=row.condition_bits||e.m_fMass!=cfg->weight||e.m_dwCost!=cfg->cost||
           e.m_scope_status!=weapon.get_ScopeStatus()||e.m_silencer_status!=weapon.get_SilencerStatus()||e.m_grenade_launcher_status!=weapon.get_GrenadeLauncherStatus())return {};
        // Stock Load selects the last authored mode while a fresh world CSE
        // initializes its mode mirror to zero. The actual host local mode
        // is authoritative in this one documented spawn-default case.
        if(cfg->explicit_mode){
            if(weapon.m_aFireModes.size()!=cfg->modes.count||!std::equal(weapon.m_aFireModes.begin(),weapon.m_aFireModes.end(),cfg->modes.values.begin())||
               weapon.GetCurrentFireMode()!=cfg->modes.values[selected]||weapon.m_iPrefferedFireMode!=-1)return {};
        }else if(!weapon.m_aFireModes.empty()||selected)return {};
        if(e.m_u8CurFireMode!=selected&&!(cfg->modes.count>1&&selected==int(cfg->modes.count-1)&&e.m_u8CurFireMode==0))return {};
        const auto source_table=e.m_caAmmoSections?pm_recipe::ammo(e.m_caAmmoSections,cfg->cartridge.loaded):std::nullopt;
        if(!source_table||!(*source_table==cfg->ammo))return {};
        for(unsigned n=0;n<cfg->ammo.size;++n)if(weapon.m_ammoTypes[n]!=cfg->ammo.names[n].data())return {};
        for(const auto& cart:weapon.m_magazine)if(!cartridge_recipe::matches(cart,cfg->cartridge,weapon.m_ammoType))return {};
        return row;
    }
#endif
inline std::unique_ptr<LocalUnit> create_pm_local(const personal::Item& row){return LocalPM::create(row);}
inline CSE_ALifeItem* create_pm_entity(const personal::Item& row){
    if(!pm_recipe::item(row)||!pm_native::context())return nullptr;
    const auto wear=personal::condition_float(row);if(!wear)return nullptr;
    const auto cfg=pm_native::config(row);if(!cfg)return nullptr;
    struct Delete{void operator()(CSE_ALifeItemWeaponMagazined* p)const noexcept{xr_delete(p);}};
    std::unique_ptr<CSE_ALifeItemWeaponMagazined,Delete> entity(cfg->family==native_weapon::Family::ak74?
        static_cast<CSE_ALifeItemWeaponMagazined*>(xr_new<CSE_ALifeItemWeaponMagazinedWGL>(cfg->section.c_str())):
        xr_new<CSE_ALifeItemWeaponMagazined>(cfg->section.c_str()));
    if(!entity||!pm_native::entity_family(*entity,cfg->family,true))return nullptr;
    entity->init(); // actual stock CSE cross-cast; StockRuck performs shared protected identity flags
    if(entity->m_tClassID!=cfg->class_id)return nullptr;
    entity->a_current=0;entity->a_elapsed=row.rounds;entity->m_fCondition=*wear;
    entity->ammo_type=u8(cfg->ammo.fmj_index);entity->wpn_state=CHUDState::eHidden;entity->wpn_flags=0;entity->m_bZoom=0;
    entity->m_addon_flags.zero();entity->a_elapsed_grenades.grenades_count=0;entity->a_elapsed_grenades.grenades_type=0;
    entity->timestamp=0;entity->m_dwAmmoAvailable=0;entity->m_u8CurFireMode=u8(pm_recipe::mode_index(row));
    return entity.release();
}
inline std::optional<personal::Item> pm_exact(const LocalUnit& local,const CSE_ALifeItem& entity,u16 logical){
    // Some stock resource queries are non-const accessors; the exact audit
    // does not mutate the item, CSE, inventory, model or cartridge.
    const auto* native=dynamic_cast<const LocalPM*>(&local);return native?const_cast<LocalPM*>(native)->exact(entity,logical):std::nullopt;
}
}
