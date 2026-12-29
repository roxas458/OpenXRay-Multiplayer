#pragma once
// Native xrGame owner-thread include, after the pinned engine's StdAfx.h.
// This acquires no world/actor resource, calls no gameplay callback and changes
// no state. The body/world transaction independently verifies the host receipt.
#include "prepared_guest_body_config.hpp"
#include "xrCore/xr_ini.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include "xrServerEntities/clsid_game.h"
#include "object_factory.h"
#include <thread>
#include <utility>

// Stock ActorCameras.cpp owns the actual value used by CActor::set_box.
extern float cammera_into_collision_shift;

namespace oxrmp::guest_actor::body_config {
struct NativeConfig {
    Config value;
    u16 actor_material{},default_material{};
    const CInifile* settings{};
    const void* material_table{};
    const SGameMtl* actor_material_object{};
    const SGameMtl* default_material_object{};
    std::size_t material_count{};
    u32 material_crc{};
    std::thread::id thread;
};
inline std::optional<NativeConfig> capture_local(){
    const auto* settings=pSettings;
    if(!settings||!settings->section_exist("actor")||!settings->line_exist("actor","class"))return {};
    const auto* class_name=settings->r_string("actor","class");
    if(!class_name)return {};
    const std::string_view configured(class_name);
    const auto cls=settings->r_clsid("actor","class");
    const bool native=(configured=="O_ACTOR"||configured=="O_ACTOR ")&&cls==CLSID_OBJECT_ACTOR;
    bool original_cop=false;
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    // Retail CoP maps its actual actor config to CActor via the original
    // registered two-sided script factory. Only read the body recipe here;
    // the prepared guest object remains the internally owned native CActor.
    original_cop=(configured=="S_ACTOR"||configured=="S_ACTOR ")&&cls==xray::make_clsid("S_ACTOR ")&&
        g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(cls,"CActor","se_actor.se_actor","script_actor");
#endif
    if(!native&&!original_cop)return {};
    const float shift=cammera_into_collision_shift;
    auto read=[settings](std::string_view key)->std::optional<std::string_view>{
        const std::string name(key);
        if(!settings->line_exist("actor",name.c_str()))return {};
        const auto* value=settings->r_string("actor",name.c_str());
        return value?std::optional<std::string_view>(value):std::optional<std::string_view>(std::string_view{});
    };
    auto parsed=read_actor(read,shift);if(!parsed)return {};
    // Strict lexical checks above precede the pinned stock sscanf/atof reads.
    // Read back every actual box and scalar using the native CInifile API,
    // then reproduce CActor::set_box exactly, including stock camera shift.
    constexpr const char* centers[]={"ph_box0_center","ph_box1_center","ph_box2_center"};
    constexpr const char* sizes[]={"ph_box0_size","ph_box1_size","ph_box2_size"};
    auto vec=[](const Fvector& v){return Vec3{v.x,v.y,v.z};};
    for(std::size_t n=0;n<parsed->boxes.size();++n){
        const auto center=settings->r_fvector3("actor",centers[n]);auto half=settings->r_fvector3("actor",sizes[n]);
        const auto& b=parsed->boxes[n];if(vec(center)!=b.center||vec(half)!=b.half)return {};
        half.y+=shift/2.f;
        Fbox box;box.set(center,center);box.grow(half);
        if(vec(box.vMin)!=b.minimum||vec(box.vMax)!=b.maximum)return {};
    }
    auto matches=[settings](const char* key,float value){return settings->line_exist("actor",key)&&settings->r_float("actor",key)==value;};
    auto optional_matches=[settings,&matches](const char* key,const std::optional<float>& value){return value?matches(key,*value):!settings->line_exist("actor",key);};
    if(!matches("ph_mass",parsed->mass)||!matches("ph_crash_speed_min",parsed->crash_min)||!matches("ph_crash_speed_max",parsed->crash_max)||
       !matches("air_control_param",parsed->air_control)||!matches("jump_speed",parsed->jump_speed)||
       !optional_matches("ph_collision_damage_factor",parsed->collision_damage_factor))return {};
    constexpr const char* restrictors[]={"stalker_restrictor_radius","stalker_small_restrictor_radius","medium_monster_restrictor_radius"};
    for(std::size_t n=0;n<parsed->restrictor_radius.size();++n)if(!optional_matches(restrictors[n],parsed->restrictor_radius[n]))return {};
    if(settings->line_exist("actor","actor_restrictor")&&xr_stricmp(settings->r_string("actor","actor_restrictor"),"actor"))return {};
    const auto count=GMLib.CountMaterial();const auto crc=GMLib.GetLibraryCrc32();
    const auto* table=GMLib.Materials().data();
    if(!count||count>16384u||!crc||!table||GMLib.GetLibraryVersion()!=GAMEMTL_VERSION_COP||
       parsed->material_name!=settings->r_string("actor","material"))return {};
    for(const auto* material:GMLib.Materials())if(!material)return {};
    // Never call stock GetMaterialIdx on a missing material (VERIFY is not
    // a production guard). Resolve exact installed local material entries.
    const auto actor=GMLib.GetMaterialIt(parsed->material_name.c_str()),def=GMLib.GetMaterialIt("default");
    if(actor==GMLib.LastMaterial()||def==GMLib.LastMaterial())return {};
    const auto actor_index=static_cast<u16>(actor-GMLib.FirstMaterial()),def_index=static_cast<u16>(def-GMLib.FirstMaterial());
    if(actor_index>=count||def_index>=count||GMLib.GetMaterialByIdx(actor_index)!=*actor||GMLib.GetMaterialByIdx(def_index)!=*def)return {};
    if(settings!=pSettings||shift!=cammera_into_collision_shift||table!=GMLib.Materials().data()||
       count!=GMLib.CountMaterial()||crc!=GMLib.GetLibraryCrc32())return {};
    return NativeConfig{std::move(*parsed),actor_index,def_index,settings,table,*actor,*def,count,crc,std::this_thread::get_id()};
}
inline bool current_local(const NativeConfig& proof){
    if(proof.thread!=std::this_thread::get_id()||proof.settings!=pSettings)return false;
    const auto fresh=capture_local();
    return fresh&&fresh->value==proof.value&&fresh->actor_material==proof.actor_material&&fresh->default_material==proof.default_material&&
        fresh->material_table==proof.material_table&&fresh->actor_material_object==proof.actor_material_object&&
        fresh->default_material_object==proof.default_material_object&&fresh->material_count==proof.material_count&&fresh->material_crc==proof.material_crc;
}
}
