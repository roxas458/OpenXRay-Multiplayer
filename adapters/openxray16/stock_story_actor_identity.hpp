#pragma once
#include "Actor.h"
#include "xrCore/xr_ini.h"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "object_factory.h"
#include <cstring>
#include <string_view>
#include <typeinfo>

namespace oxrmp::stock_story_actor_identity {
// CoP retail registers exactly CActor / se_actor.se_actor / S_ACTOR /
// script_actor. The C++ CSE is the real original Luabind wrapper, distinct
// from the direct O_ACTOR constructor used by the private test fixture.
inline constexpr CLASS_ID retail_clsid=xray::make_clsid("S_ACTOR ");
inline bool retail_factory()noexcept{
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT) && defined(OXRMP_RETAIL_ACTOR_WRAPPER_WITNESS_PRESENT)
    try{return g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(retail_clsid,"CActor","se_actor.se_actor","script_actor");}
    catch(...){return false;}
#else
    return false;
#endif
}
inline bool class_supported(const CInifile& settings)noexcept{
    try{
        if(!settings.section_exist("actor")||!settings.line_exist("actor","class"))return false;
        const auto* raw=settings.r_string("actor","class");if(!raw)return false;
        const std::string_view text(raw);const auto cls=settings.r_clsid("actor","class");
        if(cls==CLSID_OBJECT_ACTOR)return text=="O_ACTOR"||text=="O_ACTOR ";
        return cls==retail_clsid&&(text=="S_ACTOR"||text=="S_ACTOR ")&&retail_factory();
    }catch(...){return false;}
}
// Caller retains its existing actual local client/server/registry/graph,
// health, save scope and lifecycle proof. This function only replaces the
// incorrect factory-class predicate for canonical actor zero. Never use
// this alias path for the independently constructed private guest body.
inline bool exact(const CActor& local,const CSE_ALifeCreatureActor& story)noexcept{
    try{
        if(local.ID()!=0||story.ID!=0||typeid(local)!=typeid(CActor)||local.CLS_ID!=story.m_tClassID)return false;
        if(story.m_tClassID==CLSID_OBJECT_ACTOR)return typeid(story)==typeid(CSE_ALifeCreatureActor);
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT) && defined(OXRMP_RETAIL_ACTOR_WRAPPER_WITNESS_PRESENT)
        if(story.m_tClassID!=retail_clsid||!pSettings||!class_supported(*pSettings)||pSettings->r_clsid("actor","class")!=retail_clsid||!OXRMP_RetailActorScriptWrapper(story))return false;
        const auto actual_section=local.cNameSect();const auto* server_section=story.s_name.c_str();
        return actual_section.c_str()&&server_section&&std::string_view(actual_section.c_str())=="actor"&&std::string_view(server_section)=="actor";
#else
        return false;
#endif
    }catch(...){return false;}
}
}
