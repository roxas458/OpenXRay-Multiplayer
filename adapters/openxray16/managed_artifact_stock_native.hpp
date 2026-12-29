#pragma once
#include "Artefact.h"
#include "Level.h"
#include "xrServerEntities/clsid_game.h"
#include "ElectricBall.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "object_factory.h"
#include "original_surge_task_adapter_native.hpp"
#include "managed_scripted_emission.hpp"
#include <typeinfo>

namespace oxrmp::managed_artifact_stock {
// Local pin of the original CoP server artifact class; only metadata, no
// retail bytes or untrusted/generated Lua behavior.
inline constexpr original_surge_task::cop::Pin retail_artifact_source{1380,
    {{0xaa,0x64,0x16,0xee,0x00,0x69,0xe5,0xf3,0xad,0x92,0x70,0x87,0x2c,0x36,0xc7,0x3a,0xe9,0x68,0x09,0x7c}},
    UINT64_C(0xe4b704857c31d608)};
struct PinFrame{const void* filesystem{};const void* vm{};const void* scene{};std::uint64_t load{};u32 frame{};std::optional<bool> exact;};
inline thread_local PinFrame pin_frame;
inline bool retail_source_current()noexcept{
    auto& memo=pin_frame;
    try{
        const auto load=managed_scripted_emission::native_load_serial();
        if(!load||!xr_FS||!GEnv.ScriptEngine||!g_pGameLevel||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){
            memo={};return false;
        }
        const auto* vm=GEnv.ScriptEngine->lua();if(!vm){memo={};return false;}
        if(memo.filesystem!=xr_FS.get()||memo.scene!=g_pGameLevel||memo.vm!=vm||
           memo.load!=load||memo.frame!=Device.dwFrame)
            memo={xr_FS.get(),vm,g_pGameLevel,load,Device.dwFrame,{}};
        if(!memo.exact)memo.exact=original_surge_task::cop_resource("$game_scripts$","se_artefact.script",retail_artifact_source);
        return *memo.exact&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
    }catch(...){memo={};return false;}
}
// Actual stock artifact family and canonical world custody are checked
// independently at the caller; this narrows its CSE constructor identity.
inline bool entity_matches(CArtefact& artifact,const CSE_ALifeItemArtefact& entity){
    if(entity.m_tClassID!=artifact.GetClassId())return false;
    if(artifact.GetClassId()!=xray::make_clsid("SCRPTART"))return typeid(entity)==typeid(CSE_ALifeItemArtefact);
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT) && defined(OXRMP_ARTIFACT_WRAPPER_WITNESS_PRESENT)
    const auto* section=artifact.cNameSect().c_str();
    if(typeid(artifact)!=typeid(CElectricBall)||!g_object_factory||!pSettings||!section||!*section||
       !pSettings->section_exist(section)||!pSettings->line_exist(section,"class")||
       pSettings->r_clsid(section,"class")!=artifact.GetClassId()||
       !g_object_factory->OXRMP_MatchesScriptPair(artifact.GetClassId(),"CElectricBall","se_artefact.se_artefact","artefact_s")||
       !OXRMP_ManagedArtefactScriptWrapper(entity))return false;
    return retail_source_current();
#else
    return false;
#endif
}
}
