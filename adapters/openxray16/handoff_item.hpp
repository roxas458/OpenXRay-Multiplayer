#pragma once
#include "item_script_policy.hpp"
#include "Actor.h"
#include "Inventory.h"
#include "Level.h"
#include "inventory_item.h"
#include "eatable_item.h"
#include "coop_peer_view.hpp"
#include "handoff_transport.hpp"
#include <cstring>
namespace oxrmp::handoff_item {
struct Candidate {std::uint16_t local;handoff::Section type;std::uint32_t condition;std::uint8_t remaining,maximum;};
inline std::optional<Candidate> inspect(CInventoryItem& item){
 if(!g_actor||!g_pGameLevel||g_actor!=Level().CurrentEntity()||g_actor->getDestroy()||!g_actor->getReady()||!g_actor->g_Alive())return {};
 auto& object=item.object();auto& inv=g_actor->inventory();
 const auto name=object.cNameSect();const auto* n=name.c_str();
 if(!n||!pSettings||!pSettings->section_exist(n)||!pSettings->line_exist(n,"class")||
    !object.getReady()||object.getDestroy()||object.ID()==UINT16_MAX||object.H_Parent()!=g_actor||item.m_pInventory!=&inv||
    item.CurrPlace()!=eItemPlaceRuck||std::find(inv.m_all.begin(),inv.m_all.end(),&item)==inv.m_all.end())return {};
 handoff::Facts f;f.in_own_ruck=true;f.type=handoff::section(n);if(f.type==handoff::Section::unknown)return {};
 const auto* eat=item.cast_eatable_item();const float condition=item.GetCondition();
 f.metadata_complete=eat&&eat->GetRemainingUses()>0&&eat->GetRemainingUses()<=eat->GetMaxUses()&&
   std::isfinite(condition)&&condition>=0.f&&condition<=1.f;
 f.quest=item.IsQuestItem()!=0||(pSettings->line_exist(n,"quest_item")&&pSettings->r_bool(n,"quest_item"));
 f.story=object.story_id()!=INVALID_STORY_ID;
 f.script=object.GetScriptBinderObject()!=nullptr||object.spawn_ini()!=nullptr||item_script_policy::protected_section(pSettings,n);
 const auto instance=object.cName();
 f.special=item.is_helper_item()||item.has_any_upgrades()||!instance.c_str()||!handoff::generated_name(n,instance.c_str(),object.ID());f.trading_allowed=item.CanTake()&&item.CanTrade();
 if(!handoff::previewable(f))return {};
 std::uint32_t bits=0;static_assert(sizeof(bits)==sizeof(condition),"32-bit float required");std::memcpy(&bits,&condition,sizeof bits);
 return Candidate{object.ID(),f.type,bits,eat->GetRemainingUses(),eat->GetMaxUses()};
}
inline bool target_in_range(std::uint64_t target){
 if(!g_actor||!g_pGameLevel||!g_pGameLevel->name().c_str())return false;
 auto f=peer_view::mailbox().read();if(!peer_view::current(f,g_pGameLevel->name().c_str()))return false;
 const auto a=g_actor->Position();
 for(std::size_t n=0;n<f.count;++n){if(f.peers[n].id==target)
   return peer_view::nearby({a.x,a.y,a.z},f.peers[n],peer_view::Clock::now());}
 return false;
}
inline void update(){
 auto r=native::handoff_recheck();if(!r)return;
 auto* object=r->local!=UINT16_MAX&&g_pGameLevel?Level().Objects.net_Find(r->local):nullptr;
 auto* item=object?smart_cast<CInventoryItem*>(object):nullptr;
 auto now=item?inspect(*item):std::nullopt;
 native::handoff_validate(now&&now->local==r->local&&now->type==r->p.type&&now->condition==r->p.condition&&
    now->remaining==r->p.remaining&&now->maximum==r->p.maximum&&target_in_range(r->p.target));
}
}
