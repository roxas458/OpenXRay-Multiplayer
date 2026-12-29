#pragma once
#include "host_agent_source.hpp"
#include "campaign_native.hpp"
#include "object_factory.h"
#include "ai/stalker/ai_stalker.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "WeaponPM.h"
#include "WeaponFORT.h"
#include "WeaponHPSA.h"
#include "WeaponWalther.h"
#include "WeaponUSP45.h"
#include "WeaponLR300.h"
#include "WeaponVal.h"
#include "WeaponVintorez.h"
#include "WeaponSVD.h"
#include "WeaponSVU.h"
#include "WeaponAK74.h"
#include "WeaponGroza.h"
#include <algorithm>
#include <cstring>
#include <typeinfo>

namespace oxrmp::managed_npc_fire_stock {
// Exact local class registration only. The original CoP script factory
// often constructs an ordinary native client and native-derived server
// class via this alias. This read-only witness never instantiates it or
// invokes its script callbacks.
inline bool configured_class(CGameObject& obj,CLASS_ID cls){
    const auto section=obj.cNameSect();const auto* sect=section.c_str();
    if(!sect||!pSettings||!pSettings->section_exist(sect)||!pSettings->line_exist(sect,"class"))return false;
    const auto* raw=pSettings->r_string(sect,"class");
    return raw&&*raw&&xr_strlen(raw)<=8&&obj.GetClassId()==cls&&pSettings->r_clsid(sect,"class")==cls;
}
inline bool script_pair(CGameObject& obj,CLASS_ID cls,LPCSTR client,LPCSTR server,LPCSTR script_id){
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    return configured_class(obj,cls)&&g_object_factory&&g_object_factory->OXRMP_MatchesScriptPair(cls,client,server,script_id);
#else
    (void)obj;(void)cls;(void)client;(void)server;(void)script_id;return false;
#endif
}
// Public native NPC provenance exclusively for its stock ordinary firearm
// path and the numeric private condition receipt. Does not grant a Lua
// derived server entity generic mutation/quest/death authority.
inline std::uint64_t source_incarnation(CAI_Stalker& npc,const campaign_native::HostAgentSource& source,
    std::uint64_t epoch,std::uint64_t level){
    using campaign_native::HostAgentSource;
    const auto& scan=campaign_native::state();
    if(!epoch||!level||!scan.local_scan_complete||scan.epoch!=epoch||scan.level!=level||
       typeid(npc)!=typeid(CAI_Stalker)||!npc.g_Alive()||!npc.getReady()||npc.getDestroy()||npc.H_Parent())return 0;
    const auto birth=source.birth(npc,true);const auto row=scan.agents.slots.find(npc.ID());
    if(!birth||!scan.agents.same_birth(npc.ID(),birth)||row==scan.agents.slots.end()||!row->second.id||
       row->second.life!=AgentLife::alive||row->second.kind!=AgentKind::stalker||row->second.level!=level||
       row->second.story!=npc.story_id()||!npc.cNameSect().c_str()||row->second.section!=section_id(npc.cNameSect().c_str()))return 0;
    if(npc.GetClassId()==CLSID_AI_STALKER)return source.owns(npc,true)?row->second.id:0;
    if(!script_pair(npc,xray::make_clsid("AI_STL_S"),"CAI_Stalker","se_stalker.se_stalker","script_stalker")||
       !source.owns_checked(npc,true,true)||npc.GetScriptControl()||npc.animation_movement_controlled()||
       npc.PPhysicsShell()||!npc.getVisible()||!npc.Visual()||!npc.GetCForm()||!g_pGamePersistent)return 0;
    const auto* cse=dynamic_cast<const CSE_ALifeHumanStalker*>(source.host.ID_to_entity(npc.ID()));
    if(!cse||cse->m_tClassID!=npc.GetClassId()||!cse->m_bALifeControl||!cse->m_bOnline||!cse->g_Alive()||
       source.sim.objects().object(npc.ID(),true)!=cse||!HostAgentSource::census_entity(*cse,AgentKind::stalker))return 0;
    auto* support=npc.character_physics_support();
    auto* body=support&&support->movement()?support->movement()->PHCharacter():nullptr;
    if(!body||body->PhysicsRefObject()!=&npc||!body->CastAICharacter()||!body->b_exist||!body->get_body()||!body->dSpace()||
       body->IsFreezed()||(body->RestrictionType()!=rtStalker&&body->RestrictionType()!=rtStalkerSmall))return 0;
    const auto& spatial=body->GetSpatialData();
    if(spatial.space!=&g_pGamePersistent->SpatialSpacePhysic||!spatial.node_ptr||
       (spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_PHYSIC)return 0;
    return row->second.id;
}
struct WeaponClass {bool scripted{},rifle{};};
template<class W>inline std::optional<WeaponClass> variant(CWeaponMagazined& weapon,CLASS_ID direct,CLASS_ID alias,
    LPCSTR client,LPCSTR script_id,bool rifle=false){
    if(typeid(weapon)!=typeid(W))return {};
    if(weapon.GetClassId()==direct)return WeaponClass{false,rifle};
    if(alias&&script_pair(weapon,alias,client,rifle?"se_item.se_weapon_magazined_w_gl":"se_item.se_weapon_magazined",script_id))
        return WeaponClass{true,rifle};
    return {};
}
inline std::optional<WeaponClass> weapon_class(CWeaponMagazined& weapon){
    // Closed original native implementations. Retail CoP's section name
    // need not be the class name (e.g. original wpn_fort uses WP_PM).
    // Only the installed native client, local class and exact factory pair
    // matter, not an arbitrary section alias or string prefix.
    if(auto v=variant<CWeaponPM>(weapon,CLSID_OBJECT_W_PM,xray::make_clsid("WP_PM   "),"CWeaponPM","wpn_pm_s"))return v;
    if(auto v=variant<CWeaponFORT>(weapon,CLSID_OBJECT_W_FORT,0,"CWeaponFORT",""))return v;
    if(auto v=variant<CWeaponHPSA>(weapon,CLSID_OBJECT_W_HPSA,xray::make_clsid("WP_HPSA "),"CWeaponHPSA","wpn_hpsa_s"))return v;
    if(auto v=variant<CWeaponWalther>(weapon,CLSID_OBJECT_W_WALTHER,xray::make_clsid("WP_WALTH"),"CWeaponWalther","wpn_walther_s"))return v;
    if(auto v=variant<CWeaponUSP45>(weapon,CLSID_OBJECT_W_USP45,xray::make_clsid("WP_USP45"),"CWeaponUSP45","wpn_usp45_s"))return v;
    if(auto v=variant<CWeaponLR300>(weapon,CLSID_OBJECT_W_LR300,xray::make_clsid("WP_LR300"),"CWeaponLR300","wpn_lr300_s"))return v;
    if(auto v=variant<CWeaponVal>(weapon,CLSID_OBJECT_W_VAL,xray::make_clsid("WP_VAL  "),"CWeaponVal","wpn_val_s"))return v;
    if(auto v=variant<CWeaponVintorez>(weapon,CLSID_OBJECT_W_VINTOREZ,xray::make_clsid("WP_VINT "),"CWeaponVintorez","wpn_vintorez_s"))return v;
    if(auto v=variant<CWeaponSVD>(weapon,CLSID_OBJECT_W_SVD,xray::make_clsid("WP_SVD  "),"CWeaponSVD","wpn_svd_s"))return v;
    if(auto v=variant<CWeaponSVU>(weapon,CLSID_OBJECT_W_SVU,xray::make_clsid("WP_SVU  "),"CWeaponSVU","wpn_svu_s"))return v;
    if(auto v=variant<CWeaponAK74>(weapon,CLSID_OBJECT_W_AK74,xray::make_clsid("WP_AK74 "),"CWeaponAK74","wpn_ak74_s",true))return v;
    if(auto v=variant<CWeaponGroza>(weapon,CLSID_OBJECT_W_GROZA,xray::make_clsid("WP_GROZA"),"CWeaponGroza","wpn_groza_s",true))return v;
    if(auto v=variant<CWeaponMagazined>(weapon,CLSID_OBJECT_W_MAGAZINED,xray::make_clsid("WP_MAGAZ"),"CWeaponMagazined","wpn_magazined_s"))return v;
    return {};
}
// Normal rifle mode only. CWeaponMagazinedWGrenade::state_Fire routes this
// exact non-grenade mode into the already guarded original magazine loop.
// Do not authorize a launcher, attached rocket or secondary magazine.
inline bool ordinary_mode(CWeaponMagazined& weapon,WeaponClass cls){
    if(weapon.IsGrenadeLauncherAttached())return false;
    auto* rifle=dynamic_cast<CWeaponMagazinedWGrenade*>(&weapon);
    return cls.rifle?rifle&&!rifle->m_bGrenadeMode&&rifle->OXRMP_NoRocketCustody()&&
        rifle->m_magazine2.empty()&&!rifle->iAmmoElapsed2:!rifle;
}
inline bool weapon_source(CAI_Stalker& npc,CWeapon& item,const campaign_native::HostAgentSource& source){
    auto* weapon=dynamic_cast<CWeaponMagazined*>(&item);
    if(!weapon||!weapon->getReady()||weapon->getDestroy()||weapon->H_Parent()!=&npc||
       weapon->ID()==UINT16_MAX||Level().Objects.net_Find(weapon->ID())!=weapon||
       !weapon->Local()||weapon->m_pInventory!=&npc.inventory())return false;
    const auto cls=weapon_class(*weapon);
    if(!cls||!ordinary_mode(*weapon,*cls))return false;
    const auto* sender=source.host.ID_to_entity(npc.ID());
    const auto* stock=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(source.host.ID_to_entity(weapon->ID()));
    if(!sender||sender->owner!=&source.local||!stock||stock->m_tClassID!=weapon->GetClassId()||
       stock->ID!=weapon->ID()||stock->ID_Parent!=npc.ID()||stock->owner!=&source.local||
       std::count(sender->children.begin(),sender->children.end(),stock->ID)!=1||!stock->s_name.c_str()||
       !weapon->cNameSect().c_str()||std::strcmp(stock->s_name.c_str(),weapon->cNameSect().c_str()))return false;
    const auto* wgl=dynamic_cast<const CSE_ALifeItemWeaponMagazinedWGL*>(stock);
    if(cls->rifle?(!wgl||wgl->m_bGrenadeMode||(!cls->scripted&&typeid(*stock)!=typeid(CSE_ALifeItemWeaponMagazinedWGL))):
       (wgl||(!cls->scripted&&typeid(*stock)!=typeid(CSE_ALifeItemWeaponMagazined))))return false;
    const auto* registered=source.sim.objects().object(stock->ID,true);
    return stock->m_bALifeControl?(stock->m_bOnline&&registered==stock):registered==nullptr;
}
// Preserve the previous direct-native ordinary source receiver. Newly
// recognized script NPCs must pass the exact closed stock weapon proof;
// merely possessing a Lua-derived CSE may never admit a private impact.
inline bool receiver_weapon_source(CAI_Stalker& npc,CWeapon& item,const campaign_native::HostAgentSource& source){
    return source.owns(npc,true)||weapon_source(npc,item,source);
}
}
