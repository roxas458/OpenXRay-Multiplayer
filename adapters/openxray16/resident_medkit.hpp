#pragma once
#include "item_script_policy.hpp"
#include "resident_inventory.hpp"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "object_factory.h"
#include <cstring>

namespace oxrmp::resident_inventory {
// Actual stock CSE_ALifeItem, but privately held. No F_entity_Create, spawn
// packets, shared ID allocator, owning server client, game-object or Lua.
// This object is a native private resource, NOT a drawable/pickup CInventoryItem.
// Composition matters: stock init() cross-casts sibling public CSE bases;
// deriving privately from CSE_ALifeItem would break that stock dynamic cast.
class NativeMedkit final {
    CSE_ALifeItem item_;
    static inline std::atomic<std::uint64_t> created_{0},live_{0};
    const CInifile* settings_=pSettings;
    explicit NativeMedkit():item_("medkit"){
        item_.init();item_.m_bALifeControl=false;item_.m_bDirectControl=false;
        item_.m_flags.set(item_.flCanSave|item_.flInteractive|item_.flUsefulForAI|item_.flVisibleForAI,false);
        item_.s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
        ++created_;++live_;
    }
public:
    ~NativeMedkit(){--live_;}
    // Read-only counters for the owner-thread native lifecycle test; never a
    // stock object identifier or a way to resolve an item.
    static std::uint64_t creations()noexcept{return created_.load();}
    static std::uint64_t living()noexcept{return live_.load();}
    NativeMedkit(const NativeMedkit&)=delete;
    NativeMedkit& operator=(const NativeMedkit&)=delete;
    static bool config(){
        constexpr const char* s="medkit";auto* c=pSettings;
        if(!g_object_factory||item_script_policy::protected_section(c,s)||
           !c->line_exist(s,"class")||c->r_clsid(s,"class")!=CLSID_IITEM_MEDKIT||
           !c->line_exist(s,"inv_weight")||!c->line_exist(s,"cost"))return false;
        auto boolean=[&](const char* name,bool expected){return !c->line_exist(s,name)||c->r_bool(s,name)==expected;};
        const auto weight=c->r_float(s,"inv_weight");
        return std::isfinite(weight)&&weight>0.f&&weight<=35.f&&c->r_u32(s,"cost")>0&&
            boolean("quest_item",false)&&boolean("can_take",true)&&boolean("can_trade",true)&&
            boolean("remove_after_use",true)&&(!c->line_exist(s,"max_uses")||c->r_u32(s,"max_uses")==1)&&
            (!c->line_exist(s,"condition")||c->r_float(s,"condition")==1.f);
    }
    bool detached() const {
        const auto& k=item_;
        return settings_==pSettings&&k.m_tClassID==CLSID_IITEM_MEDKIT&&k.s_name.c_str()&&!std::strcmp(k.s_name.c_str(),"medkit")&&k.m_self==&k&&
            k.m_fCondition==1.f&&std::isfinite(k.m_fMass)&&k.m_fMass>0.f&&k.m_dwCost>0&&k.m_upgrades.empty()&&!k.m_ini_file&&
            (!k.m_ini_string.c_str()||!*k.m_ini_string.c_str())&&k.client_data.empty()&&
            !k.owner&&!k.net_Ready&&!k.m_alife_simulator&&!k.m_bOnline&&!k.m_bALifeControl&&!k.m_bDirectControl&&!k.can_save()&&
            !k.m_flags.is(k.flCanSave)&&!k.s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
            k.ID==u16(-1)&&k.ID_Parent==u16(-1)&&k.ID_Phantom==u16(-1)&&k.children.empty()&&!k.RespawnTime&&
            k.m_story_id==INVALID_STORY_ID&&k.m_spawn_story_id==INVALID_SPAWN_STORY_ID&&k.m_tSpawnID==ALife::_SPAWN_ID(-1);
    }
    static std::unique_ptr<NativeMedkit> create(){
        if(!config())return {};
        auto item=std::unique_ptr<NativeMedkit>(new NativeMedkit());
        return item->detached()?std::move(item):nullptr;
    }
    void place(const Point& p)noexcept{item_.o_Position.set(p[0],p[1],p[2]);item_.State.position=item_.o_Position;}
    Point position()const noexcept{return {item_.o_Position.x,item_.o_Position.y,item_.o_Position.z};}
};
using NativeBook=Book<NativeMedkit>;
}
