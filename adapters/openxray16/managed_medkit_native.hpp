#pragma once
#include "managed_medkit.hpp"
#include "prepared_guest_body_config.hpp"
#include "resident_medkit.hpp"
#include "ActorCondition.h"
#include "medkit.h"
#include "FoodItem.h"
#include "managed_consumable_native.hpp"
namespace oxrmp::managed_medkit {
// Read the actual installed stock medicine recipe independently of count or
// current injury. This is capability readiness only, never a paid effect.
inline std::optional<Recipe> installed_recipe(personal::Kind kind,bool durable_wounds){
    const bool bandage=kind==personal::Kind::bandage;
    if((kind!=personal::Kind::medkit&&!bandage)||(bandage&&!durable_wounds))return {};
    const auto native=resident_inventory::NativeSupply::private_recipe(kind);
    if(!native||(native->cls==resident_inventory::NativeSupply::cop_food&&
       (!durable_wounds||!managed_consumable::ordinary_script_domain())))return {};
    const auto* section=native->section;
    const shared_str actual_section(section);
    auto read=[&](const char* key)->std::optional<float>{
        if(!pSettings->line_exist(section,key))return {};
        const auto* raw=pSettings->r_string(section,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::scalar(raw);
        return v&&pSettings->r_float(section,key)==*v?v:std::nullopt;
    };
    for(auto* key:{"eat_health","eat_power","eat_satiety","eat_radiation","wounds_heal_perc"})if(!read(key))return {};
    for(auto* key:{"eat_max_power","eat_alcohol","apply_time_sec"})
        if(pSettings->line_exist(section,key)&&!read(key))return {};
    SMedicineInfluenceValues values;values.Load(actual_section);
    // Stock CActorCondition::ApplyInfluence starts a separate medicine
    // process for nonnegative apply_time_sec, even with zero direct stats.
    // Known durable treatment does not serialize that process. Preserve the
    // legacy HP-only recipe gate but do not admit a new hidden timer.
    if(values.fPower!=0||values.fSatiety!=0||values.fRadiation!=0||values.fMaxPowerUp!=0||values.fAlcohol!=0||
       !std::isfinite(values.fTimeTotal)||(values.fTimeTotal>=0&&(durable_wounds||values.fHealth!=0||values.fWoundsHeal!=0)))return {};
    const auto healing=read("wounds_heal_perc");if(!healing||!std::isfinite(values.fWoundsHeal)||values.fWoundsHeal!=(std::max)(0.f,(std::min)(1.f,*healing)))return {};
    Recipe result{values.fHealth,0,0,values.fWoundsHeal};
    for(u8 i=0;i<static_cast<u8>(eBoostMaxCount);++i){
        const auto key=ef_boosters_section_names[i];if(!pSettings->line_exist(section,key))continue;
        const auto raw=read(key),time=read("boost_time");if(!raw||!time)return {};
        SBooster booster;booster.Load(actual_section,static_cast<EBoostParams>(i));
        if(!std::isfinite(booster.fBoostValue)||booster.fBoostValue!=*raw||booster.fBoostTime!=*time||booster.fBoostValue<0)return {};
        if(booster.fBoostValue==0)continue;
        if(booster.m_type==eBoostHpRestore){result.rate=booster.fBoostValue;result.seconds=booster.fBoostTime;}
        else if(booster.m_type==eBoostBleedingRestore){result.bleeding_rate=booster.fBoostValue;result.bleeding_seconds=booster.fBoostTime;}
        else return {};
    }
    // A bandage is a treatment of genuine durable wounds, not a cheap
    // alternative to an HP-only medkit. Refuse non-wound recipes entirely.
    if(bandage&&!(result.wounds>0.f||result.bleeding_rate>0.f))return {};
    return valid(result)?std::optional<Recipe>{result}:std::nullopt;
}
// Exact original CoP S_FOOD medication families. No instant HP or
// wound healing, radiation, alcohol or arbitrary modified recipe.
inline bool belt_medicine_recipe(personal::Kind kind,const Recipe& r){
    const auto native=resident_inventory::NativeSupply::private_recipe(kind);
    return native&&native->cls==resident_inventory::NativeSupply::cop_food&&valid(r)&&
        r.immediate==0.f&&r.wounds==0.f&&r.radiation_rate==0.f&&r.bleeding_rate>0.f&&
        (kind==personal::Kind::medkit?r.rate>0.f:kind==personal::Kind::bandage&&r.rate==0.f);
}
inline CEatableItemObject* selected_medicine(CPhysicsShellHolder* object,personal::Kind kind){
    if(!object||(kind!=personal::Kind::medkit&&kind!=personal::Kind::bandage))return nullptr;
    const auto native=resident_inventory::NativeSupply::private_recipe(kind);
    if(!native||object->GetClassId()!=native->cls)return nullptr;
    return native->cls==resident_inventory::NativeSupply::cop_food
        ?static_cast<CEatableItemObject*>(smart_cast<CFoodItem*>(object))
        :static_cast<CEatableItemObject*>(smart_cast<CMedkit*>(object));
}
inline std::optional<Recipe> recipe(CEatableItemObject& item,bool durable_wounds,personal::Kind kind=personal::Kind::medkit){
    const auto native=resident_inventory::NativeSupply::private_recipe(kind);
    if(!native||item.cNameSect()!=native->section||item.GetClassId()!=native->cls||item.GetCondition()!=1.f||
       item.GetMaxUses()!=1||item.GetRemainingUses()!=1||!item.CanDelete())return {};
    return installed_recipe(kind,durable_wounds);
}
}
