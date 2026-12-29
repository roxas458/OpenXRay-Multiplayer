"""Optional inline read-only native metadata, no stock data-layout change."""
def edits(engine,prior):
    root=engine/'src/xrGame';out={}
    def change(n,old,new):
        p=root/n;b=out.get(p,prior.get(p,p.read_bytes()));nl=b'\r\n' if b'\r\n' in b else b'\n'
        a=old.encode().replace(b'\n',nl);r=new.encode().replace(b'\n',nl)
        if b.count(a)!=1:raise SystemExit('Unexpected typed stock metadata boundary '+n)
        out[p]=b.replace(a,r,1)
    # Non-constructing inspection: never initialize a stock dynamic dialogue
    # (and its Lua graph) on a mere network offer or stale click.
    change('../xrServerEntities/shared_data.h','    static T* Instance()','    static const T* OXRMP_ExistingInstance() noexcept { return _self; }\n    static T* Instance()')
    change('../xrServerEntities/shared_data.h','    // Access to data','    const SHARED_TYPE* OXRMP_FindShared(const KEY_TYPE& key) const { const auto it = _shared_tab.find(key); return it == _shared_tab.end() ? nullptr : it->second; }\n    // Access to data')
    change('../xrServerEntities/shared_data.h','    // Access to data','    bool OXRMP_PublishPrepared(const KEY_TYPE& key, SHARED_TYPE* data) { return data && data->IsLoaded() && _shared_tab.emplace(key, data).second; }\n    // Access to data')
    change('PhraseDialog.h','    virtual void Load(shared_str dialog_id);','    static const SPhraseDialogData* OXRMP_ExistingShared(const shared_str& key) { const auto* pool = CSharedObj<SPhraseDialogData,shared_str>::OXRMP_ExistingInstance(); return pool ? pool->OXRMP_FindShared(key) : nullptr; }\n    static bool OXRMP_PublishHello(SPhraseDialogData* prepared) { CPhraseDialog guard; auto* pool = const_cast<CSharedObj<SPhraseDialogData,shared_str>*>(CSharedObj<SPhraseDialogData,shared_str>::OXRMP_ExistingInstance()); return pool && pool->OXRMP_PublishPrepared(shared_str("hello_dialog"),prepared); }\n    static bool OXRMP_PublishUniversal(SPhraseDialogData* prepared) { CPhraseDialog guard; auto* pool = const_cast<CSharedObj<SPhraseDialogData,shared_str>*>(CSharedObj<SPhraseDialogData,shared_str>::OXRMP_ExistingInstance()); return pool && pool->OXRMP_PublishPrepared(shared_str("dm_universal_dialog"),prepared); }\n    virtual void Load(shared_str dialog_id);')
    change('PhraseScript.h','    unsigned char OXRMP_ContextFlags() const noexcept','''    const auto& OXRMP_GiveInfos() const noexcept { return m_GiveInfo; }
    const auto& OXRMP_DisableInfos() const noexcept { return m_DisableInfo; }
    const auto& OXRMP_HasInfos() const noexcept { return m_HasInfo; }
    const auto& OXRMP_LacksInfos() const noexcept { return m_DontHasInfo; }
    unsigned char OXRMP_ContextFlags() const noexcept''')
    # Read-only exact local receive-queue state. Do not Retrieve/Release or
    # consume any queued stock packet to make a story operation admissible.
    for header,lock,unlock in (('../xrNetServer/NET_Client.h','Lock()','Unlock()'),
                               ('../xrNetServer/empty/NET_Client.h','LockQ()','UnlockQ()')):
        change(header,'    void Release();','''    void Release();
    bool OXRMP_ReadyEmpty()
    {
        '''+lock+'''; const bool empty = ready.empty(); '''+unlock+'''; return empty;
    }''')
        change(header,'    INetQueue net_Queue;','''    INetQueue net_Queue;

public:
    bool OXRMP_StockReceiveIdle() { return net_Queue.OXRMP_ReadyEmpty(); }
protected:''')
    change('GameTask.h','    SGameTaskObjective();','''    const auto& OXRMP_TypedCompleteInfos() const noexcept { return m_completeInfos; }
    const auto& OXRMP_TypedFailInfos() const noexcept { return m_failInfos; }
    const auto& OXRMP_TypedCompleteEffects() const noexcept { return m_infos_on_complete; }
    const auto& OXRMP_TypedFailEffects() const noexcept { return m_infos_on_fail; }
    // Passive observer of actual script-driven roots. No functor execution,
    // conversion into a typed predicate or callback replacement.
    const auto& OXRMP_PassiveScriptNames(unsigned n) const noexcept
    {
        switch (n) { case 0: return m_pScriptHelper.m_s_complete_lua_functions;
            case 1: return m_pScriptHelper.m_s_fail_lua_functions;
            case 2: return m_pScriptHelper.m_s_lua_functions_on_complete;
            default: return m_pScriptHelper.m_s_lua_functions_on_fail; }
    }
    size_t OXRMP_PassiveFunctorCount(unsigned n) const noexcept
    {
        switch (n) { case 0: return m_complete_lua_functions.size(); case 1: return m_fail_lua_functions.size();
            case 2: return m_lua_functions_on_complete.size(); default: return m_lua_functions_on_fail.size(); }
    }
    const void* OXRMP_PassiveFunctorStorage(unsigned n) const noexcept
    {
        switch (n) { case 0: return m_complete_lua_functions.data(); case 1: return m_fail_lua_functions.data();
            case 2: return m_lua_functions_on_complete.data(); default: return m_lua_functions_on_fail.data(); }
    }
    // Exact original terminal-info lists have their own bounded proof. All
    // actual Lua effects and predicates remain excluded.
    bool OXRMP_TypedOpaqueSideEffects() const noexcept
    {
        return !m_fail_lua_functions.empty() || !m_complete_lua_functions.empty() ||
            !m_lua_functions_on_fail.empty() || !m_lua_functions_on_complete.empty() ||
            !m_pScriptHelper.m_s_complete_lua_functions.empty() || !m_pScriptHelper.m_s_fail_lua_functions.empty() ||
            !m_pScriptHelper.m_s_lua_functions_on_complete.empty() || !m_pScriptHelper.m_s_lua_functions_on_fail.empty();
    }
    bool OXRMP_TypedSideEffects() const noexcept
    {
        return !m_infos_on_complete.empty() || !m_infos_on_fail.empty() || OXRMP_TypedOpaqueSideEffects();
    }

    SGameTaskObjective();''')
    change('GameTask.cpp','#include "map_manager.h"','#include "map_manager.h"\n#include "stock_task_marker_lookup.hpp"')
    change('GameTask.cpp','            const ALife::_STORY_ID _sid = story_id(object_story_id);','''            const auto verified_story = oxrmp::typed_stock_quest::marker::GrantLookup::resolve(id.c_str(), object_story_id);
            const ALife::_STORY_ID _sid = verified_story ? *verified_story : story_id(object_story_id);''')
    change('script_game_object_script.cpp','#include "script_game_object.h"','#include "script_game_object.h"\n#include "stock_actor_wallet_binding_native.hpp"\n#include "stock_actor_info_binding_native.hpp"\n#include "stock_faction_dialogue_binding_native.hpp"\n#include "stock_route_autosave_binding.hpp"')
    change('script_game_object_script.cpp','''        def("show_condition", &::show_condition)
    ];
}''','''        def("show_condition", &::show_condition)
    ];
    oxrmp::stock_actor_wallet_condition::capture_registered_actor_money(luaState);
    oxrmp::stock_actor_info_callback::capture_registered_actor_name(luaState);
    oxrmp::stock_faction_dialogue::capture_registered_story_relation(luaState);
    oxrmp::stock_route_autosave::cutscene_binding::capture_game(luaState);
}''')
    change('UIGameCustom_script.cpp','#include "UIGameCustom.h"','#include "UIGameCustom.h"\n#include "stock_route_autosave_binding.hpp"')
    change('UIGameCustom_script.cpp','''        def("get_hud", +[]() -> CUIGameCustom* { return CurrentGameUI(); })
    ];
}''','''        def("get_hud", +[]() -> CUIGameCustom* { return CurrentGameUI(); })
    ];
    oxrmp::stock_route_autosave::cutscene_binding::capture_hud(luaState);
}''')
    change('alife_simulator_script.cpp','#include "alife_simulator.h"','#include "alife_simulator.h"\n#include "stock_task_marker_enum_native.hpp"\n#include "stock_alife_info_binding_native.hpp"')
    change('alife_simulator_script.cpp','''    class CALifeSimulatorExporter1''','''    oxrmp::stock_alife_condition::capture_registered_alife_info(luaState);
    class CALifeSimulatorExporter1''')
    change('alife_simulator_script.cpp','''        luabind::module(luaState)[instance];
    }

    class CALifeSimulatorExporter2''','''        luabind::module(luaState)[instance];
        oxrmp::typed_stock_quest::marker_enum::capture_registered_story_enum(luaState);
    }

    class CALifeSimulatorExporter2''')
    # Root CSE exports used by original xr_gulag.get_npc_smart. Both
    # files are compiled into xrGame; no changes to native CSE ABI/layout.
    change('../xrServerEntities/xrServer_Objects_script.cpp','#include "pch_script.h"','#include "pch_script.h"\n#ifdef XRGAME_EXPORTS\n#include "stock_smart_dialogue_binding.hpp"\n#endif')
    change('../xrServerEntities/xrServer_Objects_script.cpp','''    ];
}

void CSE_Shape::script_register''','''    ];
#ifdef XRGAME_EXPORTS
    oxrmp::stock_smart_dialogue::binding::capture_stock(luaState,0);
#endif
}

void CSE_Shape::script_register''')
    change('../xrServerEntities/xrServer_Objects_ALife_Monsters_script4.cpp','#include "pch_script.h"','#include "pch_script.h"\n#ifdef XRGAME_EXPORTS\n#include "stock_smart_dialogue_binding.hpp"\n#endif')
    change('../xrServerEntities/xrServer_Objects_ALife_Monsters_script4.cpp','''    ];
}

void CSE_ALifeHumanAbstract::script_register''','''    ];
#ifdef XRGAME_EXPORTS
    oxrmp::stock_smart_dialogue::binding::capture_stock(luaState,1);
#endif
}

void CSE_ALifeHumanAbstract::script_register''')
    change('map_manager.h','    void ResetStorage() { m_locations = nullptr; }','''    const vLocations* OXRMP_MapLocationRows() const noexcept { return m_locations; }
    const auto& OXRMP_MapDeferredDestroy() const noexcept { return m_deffered_destroy_queue; }
    void ResetStorage() { m_locations = nullptr; }''')
    change('map_location.h','    u16 ObjectID() { return m_objectID; }','''    const CSE_ALifeDynamicObject* OXRMP_MapOwnerEntity() const noexcept { return m_owner_se_object; }
    // Owner-frame read of the stock map cache, including the last completed
    // threaded map update (Device waits for seqParallel before FrameMove).
    bool OXRMP_MapProjectionCurrent(u32 frame,u32 now) const noexcept
    {
        return m_cached.m_updatedFrame != u32(-1) &&
            (m_cached.m_updatedFrame == frame || (frame && m_cached.m_updatedFrame == frame-1)) &&
            m_cached.m_Actuality && !m_flags.test(ePosToActor) &&
            (!m_flags.test(eTTL) || m_actual_time >= now) && SpotEnabled() && !IsUserDefined();
    }
    bool OXRMP_MapHideOffline() const noexcept { return !!m_flags.test(eHideInOffline); }
    const CMapSpotPointer* OXRMP_MapPointer(unsigned group) const noexcept
    {
        switch (group) { case 0: return m_level_spot_pointer; case 1: return m_minimap_spot_pointer; case 2: return m_complex_spot_pointer; default: return nullptr; }
    }
    const char* OXRMP_MapBorderName(unsigned index) const noexcept { return index < 6 ? m_spot_border_names[index].c_str() : nullptr; }
    u16 ObjectID() { return m_objectID; }''')
    change('map_spot.h','    CMapLocation* MapLocation() { return m_map_location; }','''    const CMapLocation* OXRMP_MapLocationOwner() const noexcept { return m_map_location; }
    CMapLocation* MapLocation() { return m_map_location; }''')
    change('../xrScriptEngine/script_callback_ex.h','    CScriptCallbackEx() {}',
           '    const luabind::object& OXRMP_CallbackFunctor() const noexcept { return m_functor; }\n    const luabind::object& OXRMP_CallbackReceiver() const noexcept { return m_object; }\n    CScriptCallbackEx() {}')
    change('GameObject.h','    void clear_callbacks() const;',
           '    // Read-only witness; never create a callback slot to inspect one.\n    bool OXRMP_NoBoundCallback(GameObject::ECallbackType type) const noexcept;\n    bool OXRMP_StockInfoCallback() const noexcept;\n    bool OXRMP_EmptyItemDropCallback() const noexcept;\n    bool OXRMP_StockQuestPickupUseCallback() noexcept;\n    bool OXRMP_StockQuestBoxTakeCallback() noexcept;\n    bool OXRMP_OriginalMedkitTakeCallback(CLASS_ID) noexcept;\n    const CScriptGameObject* OXRMP_ExistingLuaGameObject() const noexcept { return m_lua_game_object; }\n    void clear_callbacks() const;')
    change('../xrServerEntities/character_info.h','    shared_str Profile() const;','''    const shared_str& OXRMP_SpecificCharacterId() const noexcept { return m_SpecificCharacterId; }
    shared_str Profile() const;''')
    for f,anchor in [('../xrServerEntities/xml_str_id_loader.h','    static int GetMaxIndex()'),('ini_id_loader.h','    static const T_INDEX GetMaxIndex()')]:
        change(f,anchor,'    static size_t OXRMP_IndexCount() noexcept { return m_pItemDataVector ? m_pItemDataVector->size() : 0; }\n'+anchor)
    change('../xrServerEntities/xml_str_id_loader.h','    static int GetMaxIndex()',
           '    static const void* OXRMP_IndexIdentity() noexcept { return m_pItemDataVector; }\n    static int GetMaxIndex()')
    return out
