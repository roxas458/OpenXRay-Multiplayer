#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_zone_hooks.hpp"
#include "managed_zone_geometry.hpp"
#include "xrEngine/xr_collide_form.h"
#include "Actor.h"
#include "MosquitoBald.h"
#include "Mincer.h"
#include "HairsZone.h"
#include "RadioactiveZone.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/clsid_game.h"
#include "object_factory.h"
#include "original_surge_task_adapter_native.hpp"
#include "managed_scripted_emission.hpp"
#include "xrScriptEngine/script_engine.hpp"
#include <lua.hpp>
#include <optional>
#include <cstring>
#include <typeinfo>

namespace oxrmp::managed_zone_stock {
// Closed original stock class pairs. A visual hairs anomaly is not a
// CMosquitoBald, a generic visual/restrictor, a campfire or a moving zone.
enum class Family {common,hairs,radiation,gravity}; // radiation names the native CRadioactiveZone family
inline bool common_factory(CLASS_ID cls)noexcept{
    // Exact pinned native factories. In particular ZS_MBALD and ZS_BFUZZ
    // are registered real native client/server pairs, not guessed LTX names.
    return cls==CLSID_Z_MBALD||cls==CLSID_Z_ACIDF||cls==CLSID_Z_DEAD||cls==xray::make_clsid("ZS_MBALD");
}
inline bool hairs_factory(CLASS_ID cls)noexcept{
    return cls==CLSID_Z_BFUZZ||cls==CLSID_Z_RUSTYH||cls==xray::make_clsid("ZS_BFUZZ");
}
// Only the exact original non-radiation CoP field sections, including
// their three original intensity variants. Do not equate any arbitrary
// custom ZS_RADIO section or a moving energy/fireball zone with this lane.
inline bool cop_field_section(const char* name,ALife::EHitType type){
    if(!name)return false;
    switch(type){
    case ALife::eHitTypeTelepatic:return !std::strcmp(name,"zone_field_psychic")||!std::strcmp(name,"zone_field_psychic_weak")||
        !std::strcmp(name,"zone_field_psychic_average")||!std::strcmp(name,"zone_field_psychic_strong");
    case ALife::eHitTypeChemicalBurn:return !std::strcmp(name,"zone_field_acidic")||!std::strcmp(name,"zone_field_acidic_weak")||
        !std::strcmp(name,"zone_field_acidic_average")||!std::strcmp(name,"zone_field_acidic_strong");
    case ALife::eHitTypeLightBurn:return !std::strcmp(name,"zone_field_thermal")||!std::strcmp(name,"zone_field_thermal_weak")||
        !std::strcmp(name,"zone_field_thermal_average")||!std::strcmp(name,"zone_field_thermal_strong");
    default:return false;
    }
}
// This narrower rule applies only to actual equipped guest receipts. The
// native unarmored radiation path still supports its existing class family.
inline bool worn_cop_field(CCustomZone& zone,ALife::EHitType type){
    const auto* name=zone.cNameSect().c_str();
    if(!name||typeid(zone)!=typeid(CRadioactiveZone)||zone.GetHitType()!=type)return false;
    if(type==ALife::eHitTypeRadiation){
        if(zone.GetClassId()==CLSID_Z_RADIO)return !std::strcmp(name,"zone_radioactive")||!std::strcmp(name,"zone_radioactive_weak")||
            !std::strcmp(name,"zone_radioactive_average")||!std::strcmp(name,"zone_radioactive_strong");
        return zone.GetClassId()==xray::make_clsid("ZS_RADIO")&&(!std::strcmp(name,"zone_field_radioactive")||!std::strcmp(name,"zone_field_radioactive_weak")||
            !std::strcmp(name,"zone_field_radioactive_average")||!std::strcmp(name,"zone_field_radioactive_strong"));
    }
    return zone.GetClassId()==xray::make_clsid("ZS_RADIO")&&cop_field_section(name,type);
}
// Original CoP has no global CActor before-hit override. A verified
// private field receipt never silently skips a known modded replacement.
inline bool field_hit_hook_absent()noexcept{
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm)||!lua_checkstack(vm,4))return false;
    struct Restore{lua_State* vm;int top;~Restore(){lua_settop(vm,top);}} restore{vm,lua_gettop(vm)};
    lua_pushvalue(vm,LUA_GLOBALSINDEX);const int globals=lua_gettop(vm);
    lua_pushliteral(vm,"_G");lua_rawget(vm,globals);
    if(!lua_rawequal(vm,globals,-1))return false;
    lua_pushliteral(vm,"CActor__BeforeHitCallback");lua_rawget(vm,globals);return lua_isnil(vm,-1);
}
inline std::optional<Family> family(CCustomZone& zone){
    // Exact supplied original recipes, including their two inherited CoP
    // sections. No unrelated CMincer/GraviZone script alias is admitted.
    if(zone.GetHitType()==ALife::eHitTypeStrike){
        const auto section=zone.cNameSect();const auto* name=section.c_str();if(!name)return {};
        if(typeid(zone)==typeid(CMincer)&&
           ((zone.GetClassId()==xray::make_clsid("ZS_MINCE")&&(!std::strcmp(name,"zone_mine_gravitational_strong")||!std::strcmp(name,"zone_mine_gravitational_big")))||
            (zone.GetClassId()==xray::make_clsid("ZS_GALAN")&&(!std::strcmp(name,"zone_mine_gravitational_average")||!std::strcmp(name,"zone_gravi_zone")))))return Family::gravity;
        return typeid(zone)==typeid(CMosquitoBald)&&zone.GetClassId()==xray::make_clsid("ZS_MBALD")&&
            !std::strcmp(name,"zone_mine_gravitational_weak")?std::optional<Family>(Family::common):std::nullopt;
    }
    if(typeid(zone)==typeid(CMosquitoBald)&&common_factory(zone.GetClassId()))return Family::common;
    if(typeid(zone)==typeid(CHairsZone)&&hairs_factory(zone.GetClassId())&&
       zone.Visual()&&zone.Visual()->dcast_PKinematicsAnimated())return Family::hairs;
    if(typeid(zone)==typeid(CRadioactiveZone)&&(zone.GetClassId()==CLSID_Z_RADIO||zone.GetClassId()==xray::make_clsid("ZS_RADIO"))&&
       zone.GetHitType()==ALife::eHitTypeRadiation)return Family::radiation;
    if(typeid(zone)==typeid(CRadioactiveZone)&&zone.GetClassId()==xray::make_clsid("ZS_RADIO")&&
       cop_field_section(zone.cNameSect().c_str(),zone.GetHitType()))return Family::radiation;
    return {};
}
// Only the original mounted CoP server zone binder is supported by this
// compatibility lane. Pin metadata is derived from the privately supplied
// archive; no game script body or new Lua code is distributed/loaded.
inline constexpr original_surge_task::cop::Pin retail_zone_source{5963,
    {{0x10,0xa6,0x16,0x22,0x6d,0x30,0x9c,0x49,0x94,0xee,0x1a,0x78,0xe1,0xb0,0xd0,0x42,0x61,0x4a,0x80,0x76}},
    UINT64_C(0xfb36dd371caf5d15)};
struct RetailPinFrame {
    const void* fs{};const void* vm{};const void* scene{};
    std::uint64_t load{};u32 frame{};std::optional<bool> exact;
};
inline thread_local RetailPinFrame retail_pin_frame;
inline bool retail_zone_source_current()noexcept{
    // One immutable mounted source check per same owner frame. Never cache
    // a factory result, native registration, phase, geometry or receipt.
    auto& memo=retail_pin_frame;
    try{
        if(!xr_FS||!GEnv.ScriptEngine||!g_pGameLevel||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            memo={};return false;
        }
        const auto* vm=GEnv.ScriptEngine->lua();const auto load=managed_scripted_emission::native_load_serial();
        if(!vm||!load){memo={};return false;}
        if(memo.fs!=xr_FS.get()||memo.vm!=vm||memo.scene!=g_pGameLevel||memo.frame!=Device.dwFrame||memo.load!=load)
            memo={xr_FS.get(),vm,g_pGameLevel,load,Device.dwFrame,{}};
        if(!memo.exact)memo.exact=original_surge_task::cop_resource("$game_scripts$","se_zones.script",retail_zone_source);
        return *memo.exact&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
    }catch(...){memo={};return false;}
}
inline bool retail_zone_pair(CCustomZone& zone,const CSE_ALifeAnomalousZone& entity,
    const char* client,const char* server,const char* script,bool visual){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT) && defined(OXRMP_ZONE_WRAPPER_WITNESS_PRESENT)
    const auto* section=zone.cNameSect().c_str();
    if(!g_object_factory||!pSettings||!section||!*section||!pSettings->section_exist(section)||
       !pSettings->line_exist(section,"class")||pSettings->r_clsid(section,"class")!=zone.GetClassId()||
       !g_object_factory->OXRMP_MatchesScriptPair(zone.GetClassId(),client,server,script))return false;
    // The pinned script registrations explicitly use native-derived
    // CWrapperAbstractDynamicALife<T>. The exact wrapper is NOT a generic
    // CSE subclass match, nor the direct dedicated-server fallback type.
    if(!(visual?OXRMP_ManagedVisualZoneScriptWrapper(entity):OXRMP_ManagedAnomalyScriptWrapper(entity)))return false;
    return retail_zone_source_current();
#else
    (void)zone;(void)entity;(void)client;(void)server;(void)script;(void)visual;return false;
#endif
}
inline bool entity_matches(CCustomZone& zone,const CSE_ALifeAnomalousZone& entity){
    const auto kind=family(zone);
    if(!kind||!(entity.m_tClassID==zone.GetClassId()))return false;
    switch(zone.GetClassId()){
    case xray::make_clsid("ZS_MBALD"):
        return *kind==Family::common&&retail_zone_pair(zone,entity,"CMosquitoBald","se_zones.se_zone_anom","zone_mbald_s",false);
    case xray::make_clsid("ZS_BFUZZ"):
        return *kind==Family::hairs&&retail_zone_pair(zone,entity,"CHairsZone","se_zones.se_zone_visual","zone_bfuzz_s",true);
    case xray::make_clsid("ZS_RADIO"):
        return *kind==Family::radiation&&retail_zone_pair(zone,entity,"CRadioactiveZone","se_zones.se_zone_anom","zone_radio_s",false);
    case xray::make_clsid("ZS_MINCE"):
        return *kind==Family::gravity&&retail_zone_pair(zone,entity,"CMincer","se_zones.se_zone_anom","zone_mincer_s",false);
    case xray::make_clsid("ZS_GALAN"):
        return *kind==Family::gravity&&retail_zone_pair(zone,entity,"CMincer","se_zones.se_zone_anom","zone_galant_s",false);
    default:
        return *kind==Family::hairs?typeid(entity)==typeid(CSE_ALifeZoneVisual):typeid(entity)==typeid(CSE_ALifeAnomalousZone);
    }
}
inline bool pulse(CCustomZone& zone,u32 frame,bool secondary,managed_zone_native::StockPulse& out){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::gravity)return !secondary&&static_cast<CMincer&>(zone).OXRMP_ManagedGravityPulse(frame,out);
    if(*kind==Family::hairs)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out);
    if(*kind==Family::radiation)return !secondary&&zone.OXRMP_ManagedPrimaryPulse(frame,out);
    auto& common=static_cast<CMosquitoBald&>(zone);
    return secondary?common.OXRMP_ManagedSecondaryPulse(frame,out):common.OXRMP_ManagedBlowout(frame,out);
}
inline bool contact(CCustomZone& zone,CActor& actor,bool awaken_hairs,float actual_speed){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::hairs)return static_cast<CHairsZone&>(zone).OXRMP_ManagedHairsContact(actor,awaken_hairs,actual_speed);
    if(*kind==Family::radiation||*kind==Family::gravity)return !awaken_hairs&&zone.OXRMP_ManagedActivationReady(false)&&zone.OXRMP_ManagedTouch(actor);
    return !awaken_hairs&&static_cast<CMosquitoBald&>(zone).OXRMP_ManagedActiveContact(actor);
}
inline bool power(CCustomZone& zone,CActor& actor,bool secondary,Fvector& dir,float& value,float& impulse){
    const auto kind=family(zone);if(!kind)return false;
    if(*kind==Family::hairs)return !secondary&&static_cast<CHairsZone&>(zone).OXRMP_HairsHit(actor,dir,value,impulse);
    if(*kind==Family::gravity)return false; // distinct living pull or actual terminal explosion
    if(*kind==Family::radiation)return false; // distinct per-contact stock field recipe below
    auto& common=static_cast<CMosquitoBald&>(zone);
    return secondary?common.OXRMP_SecondaryHit(actor,dir,value,impulse):common.OXRMP_PrimaryHit(actor,dir,value,impulse);
}
inline bool gravity_plan(CCustomZone& zone,CActor& actor,Fvector& value,float& power,float& impulse,bool& pull){
    const auto kind=family(zone);
    return kind&&*kind==Family::gravity&&static_cast<CMincer&>(zone).OXRMP_ManagedGravityPlan(actor,value,power,impulse,pull);
}
inline managed_zone_geometry::Matrix matrix_value(const Fmatrix& m)noexcept{
    return {m._11,m._12,m._13,m._14,m._21,m._22,m._23,m._24,m._31,m._32,m._33,m._34,m._41,m._42,m._43,m._44};
}
inline managed_zone_geometry::Sphere sphere_value(const Fsphere& s)noexcept{return {s.P.x,s.P.y,s.P.z,s.R};}
// CSpaceRestrictor::net_Spawn copies the ordered native CSE shape list via
// add_sphere/add_box and computes the actual stock compound bounds. Match
// every live part against that actual current canonical server entity.
// No raw union bytes/padding, inferred radius or arbitrary client shape.
inline std::optional<managed_zone_geometry::Geometry> geometry(CCustomZone& zone,const CSE_ALifeAnomalousZone& entity){
    namespace geo=managed_zone_geometry;
    auto* form=dynamic_cast<CCF_Shape*>(zone.GetCForm());
    if(!form||form->Owner()!=&zone||form->Shapes().empty()||form->Shapes().size()>geo::max_parts||
       form->Shapes().size()!=entity.shapes.size())return {};
    geo::Geometry out;out.world=matrix_value(zone.XFORM());out.bounds=sphere_value(form->getSphere());
    out.radius=zone.Radius();out.count=static_cast<std::uint8_t>(form->Shapes().size());
    for(std::size_t n=0;n<out.count;++n){
        const auto& local=form->Shapes()[n];const auto& canonical=entity.shapes[n];
        if(local.type!=canonical.type)return {};
        std::optional<geo::Part> native,source;
        switch(local.type){
        case CShapeData::cfSphere:
            native=geo::sphere(sphere_value(local.data.sphere));source=geo::sphere(sphere_value(canonical.data.sphere));break;
        case CShapeData::cfBox:
            native=geo::box(matrix_value(local.data.box));source=geo::box(matrix_value(canonical.data.box));break;
        default:return {};
        }
        if(!native||!source||!(*native==*source))return {};
        out.parts[n]=*native;
    }
    const auto kind=family(zone);
    return kind&&geo::valid(out)&&(*kind!=Family::radiation||geo::radio_radius(out))?std::optional<geo::Geometry>(out):std::nullopt;
}
inline std::optional<float> radiation_power(CCustomZone& zone,const CActor& target,const managed_zone_geometry::Geometry& exact){
    const auto kind=family(zone);const auto nearest=managed_zone_geometry::radio_radius(exact);
    if(!kind||*kind!=Family::radiation||!nearest)return {};
    // Same exact stock Power helper and native per-contact radius branch;
    // the bridge independently proved the full actual ordered CCF geometry.
    return static_cast<CRadioactiveZone&>(zone).OXRMP_FieldPower(target,*nearest);
}
}
#endif
