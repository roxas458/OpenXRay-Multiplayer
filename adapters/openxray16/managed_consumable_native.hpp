#pragma once
#include "prepared_guest_body_config.hpp"
#include "resident_medkit.hpp"
#include "managed_medkit.hpp"
#include "ActorCondition.h"
#include "FoodItem.h"
#include "antirad.h"
#include "xrScriptEngine/script_engine.hpp"
#include <lua.hpp>
#include <luajit.h>
#include <algorithm>
#include <cmath>

namespace oxrmp::managed_consumable {
struct Recipe { personal::Kind kind; SMedicineInfluenceValues values; shared_str section; std::optional<managed_medkit::Recipe> timed; };
inline bool supported(personal::Kind kind)noexcept{
    return kind==personal::Kind::antirad||kind==personal::Kind::bread||kind==personal::Kind::sausage||kind==personal::Kind::tin;
}
inline bool instant(const SMedicineInfluenceValues& v)noexcept{
    auto signed_unit=[](float x){return std::isfinite(x)&&x>=-1.f&&x<=1.f;};
    // All nonzero effects must have a durable native representation. A
    // stock medicine duration, alcohol or harmful HP callback is a separate provider.
    return std::isfinite(v.fTimeTotal)&&v.fTimeTotal<0.f&&v.fTimeCurrent==-1.f&&v.fAlcohol==0.f&&
        signed_unit(v.fHealth)&&v.fHealth>=0.f&&signed_unit(v.fPower)&&signed_unit(v.fSatiety)&&
        signed_unit(v.fRadiation)&&signed_unit(v.fMaxPowerUp)&&signed_unit(v.fWoundsHeal)&&v.fWoundsHeal>=0.f;
}
// Only the original food family: positive instant satiety and a positive
// HP-only timed booster. Never merge competing radiation/wound restoration.
inline bool belt_food_values(const SMedicineInfluenceValues& v)noexcept{
    return instant(v)&&v.fHealth==0.f&&v.fRadiation==0.f&&v.fPower==0.f&&v.fMaxPowerUp==0.f&&v.fWoundsHeal==0.f&&v.fSatiety>0.f;
}
inline bool belt_food_recipe(const Recipe& r)noexcept{
    return (r.kind==personal::Kind::bread||r.kind==personal::Kind::sausage||r.kind==personal::Kind::tin)&&belt_food_values(r.values)&&
        r.timed&&managed_medkit::valid(*r.timed)&&r.timed->rate>0.f&&r.timed->radiation_rate==0.f&&r.timed->bleeding_rate==0.f&&r.timed->immediate==0.f&&r.timed->wounds==0.f;
}
// The exact original anti-rad has no immediate condition change; its
// positive timed radiation restore is a rate, not an instant artifact delta.
inline bool belt_antirad_values(const SMedicineInfluenceValues& v)noexcept{
    return instant(v)&&v.fHealth==0.f&&v.fRadiation==0.f&&v.fPower==0.f&&v.fMaxPowerUp==0.f&&v.fWoundsHeal==0.f&&v.fSatiety==0.f;
}
inline bool belt_antirad_recipe(const Recipe& r)noexcept{
    return r.kind==personal::Kind::antirad&&belt_antirad_values(r.values)&&r.timed&&managed_medkit::valid(*r.timed)&&
        r.timed->radiation_rate>0.f&&r.timed->rate==0.f&&r.timed->bleeding_rate==0.f&&r.timed->immediate==0.f&&r.timed->wounds==0.f;
}
inline bool belt_consumable_recipe(const Recipe& r)noexcept{return belt_food_recipe(r)||belt_antirad_recipe(r);}
// Stock CInventory::Eat may invoke a mod's global inventory callback. Raw
// inspection only; no executing a hook, auto-loading a script or Lua lookup
// with a metatable. Unverified custom consumption must remain unavailable.
inline int unhooked_read(lua_State* vm){
    auto* clear=static_cast<bool*>(lua_touserdata(vm,1));
    if(!clear||!lua_checkstack(vm,4))return 0;
    lua_pushvalue(vm,LUA_GLOBALSINDEX);
    // Stock CScriptEngine::function_object skips autoload for _G;
    // namespace_loaded uses rawget and object() enumerates the real table.
    // The pinned global autoload metatable does not change this predicate.
    if(!lua_istable(vm,-1))return 0;
    lua_pushliteral(vm,"_G");lua_rawget(vm,-2);
    if(!lua_rawequal(vm,-1,-2))return 0;
    lua_pop(vm,1);lua_pushliteral(vm,"CInventory__eat");lua_rawget(vm,-2);
    *clear=lua_isnil(vm,-1);return 0;
}
inline bool ordinary_script_domain(){
    if(!GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread())return false;
    auto* vm=GEnv.ScriptEngine->lua();if(!vm||lua_gethook(vm))return false;
    const auto top=lua_gettop(vm);const bool running=lua_gc(vm,LUA_GCISRUNNING,0)!=0;
    lua_gc(vm,LUA_GCSTOP,0);bool clear=false;const auto code=lua_cpcall(vm,unhooked_read,&clear);
    lua_settop(vm,top);if(running)lua_gc(vm,LUA_GCRESTART,0);
    return !code&&clear;
}
inline std::optional<Recipe> installed_recipe(personal::Kind kind){
    const auto stock=resident_inventory::NativeSupply::private_recipe(kind);
    if(!supported(kind)||!stock||!ordinary_script_domain())return {};
    const auto* section=stock->section;const shared_str name(section);
    auto read=[&](const char* key)->std::optional<float>{
        if(!pSettings->line_exist(section,key))return {};
        const auto* raw=pSettings->r_string(section,key);if(!raw)return {};
        const auto value=guest_actor::body_config::detail::scalar(raw);
        return value&&std::isfinite(*value)&&pSettings->r_float(section,key)==*value?value:std::nullopt;
    };
    for(auto* key:{"eat_health","eat_power","eat_satiety","eat_radiation","wounds_heal_perc"})if(!read(key))return {};
    for(auto* key:{"eat_max_power","eat_alcohol","apply_time_sec"})if(pSettings->line_exist(section,key)&&!read(key))return {};
    SMedicineInfluenceValues values;values.Load(name);
    if(!instant(values))return {};
    // CEatableItem::UseBy calls every present stock booster. Do not ignore
    // any positive/negative configured value or a malformed timer field.
    // The paid host timer below supports only the matched original rate family.
    std::optional<managed_medkit::Recipe> timed;
    for(u8 i=0;i<static_cast<u8>(eBoostMaxCount);++i){
        const auto* key=ef_boosters_section_names[i];if(!pSettings->line_exist(section,key))continue;
        const auto value=read(key),time=read("boost_time");if(!value||!time)return {};
        SBooster booster;booster.Load(name,static_cast<EBoostParams>(i));
        if(booster.fBoostValue!=*value||booster.fBoostTime!=*time)return {};
        if(booster.fBoostValue==0.f)continue;
        // Only the ordinary original CoP S_FOOD path has a matched timed provider.
        if(timed||stock->cls!=resident_inventory::NativeSupply::cop_food)return {};
        managed_medkit::Recipe effect{};
        if(kind==personal::Kind::antirad&&booster.m_type==eBoostRadiationRestore){
            effect.radiation_rate=booster.fBoostValue;effect.radiation_seconds=booster.fBoostTime;
        }else if(kind!=personal::Kind::antirad&&booster.m_type==eBoostHpRestore){
            effect.rate=booster.fBoostValue;effect.seconds=booster.fBoostTime;
        }else return {};
        if(!managed_medkit::valid(effect))return {};
        timed=effect;
    }
    if(kind==personal::Kind::antirad?(values.fRadiation>0.f||(!timed&&values.fRadiation>=0.f)):values.fSatiety<=0.f)return {};
    return Recipe{kind,values,name,timed};
}
inline std::optional<Recipe> selected_recipe(CPhysicsShellHolder& object,personal::Kind kind){
    const auto stock=resident_inventory::NativeSupply::private_recipe(kind);
    if(!stock)return {};
    auto* concrete=kind==personal::Kind::antirad&&stock->cls!=resident_inventory::NativeSupply::cop_food?static_cast<CEatableItemObject*>(smart_cast<CAntirad*>(&object)):
        static_cast<CEatableItemObject*>(smart_cast<CFoodItem*>(&object));
    if(!supported(kind)||!concrete||&concrete->CInventoryItem::object()!=&object||
       concrete->cNameSect()!=stock->section||concrete->GetClassId()!=stock->cls||concrete->GetCondition()!=1.f||
       concrete->GetMaxUses()!=1||concrete->GetRemainingUses()!=1||!concrete->CanDelete())return {};
    return installed_recipe(kind);
}
}
