#pragma once
#include "item_script_policy.hpp"
#include "oxrmp/party_quest.hpp"
#include "companion_native.hpp"
#include "runtime_api.hpp"
#include "dialogue_transport.hpp"
#include "Inventory.h"
#include "InventoryOwner.h"
#include "inventory_item.h"
#include "eatable_item.h"
#include "medkit.h"
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "alife_story_registry.h"
#include "xrAICore/Navigation/game_graph.h"
#include "oxrmp/equipment.hpp"
#include "oxrmp/handoff.hpp"
#include <cmath>

namespace oxrmp::party_quest_native {
// Read-only, on the host game thread. No raw gameplay packets, Lua, dialog
// commits, scripted tasks, save edits, NPC possession or inventory changes.
inline std::optional<unsigned> medkits(xrServer& host,const companion_native::TransientActor& se,CActor& actor){
    auto& inv=actor.inventory();
    if(inv.m_all.size()>personal::capacity||inv.m_ruck.size()>personal::capacity||
       se.children.size()>personal::capacity)return {};
    unsigned n=0;
    for(const auto item:inv.m_ruck){
        if(!item)return {};
        auto& o=item->object();const auto section=o.cNameSect();
        if(!section.c_str())return {};
        if(std::strcmp(section.c_str(),"medkit"))continue;
        if(!o.getReady()||o.getDestroy()||o.ID()==UINT16_MAX||Level().Objects.net_Find(o.ID())!=&o||
           o.H_Parent()!=&actor||item->m_pInventory!=&inv||item->CurrPlace()!=eItemPlaceRuck||
           std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1||std::count(inv.m_ruck.begin(),inv.m_ruck.end(),item)!=1)return {};
        const auto stored=host.ID_to_entity(o.ID());
        // A story/ALife item can never serve as a transient guest payment.
        if(!stored||typeid(*stored)!=typeid(CSE_ALifeItem)||stored->m_tClassID!=CLSID_IITEM_MEDKIT||
           typeid(o)!=typeid(CMedkit)||o.GetClassId()!=CLSID_IITEM_MEDKIT||stored->ID!=o.ID()||stored->ID_Parent!=se.ID||stored->owner!=se.owner||
           ai().alife().objects().object(o.ID(),true)||std::count(se.children.begin(),se.children.end(),o.ID())!=1||
           !stored->s_name.c_str()||std::strcmp(stored->s_name.c_str(),"medkit"))return {};
        const auto* eat=item->cast_eatable_item();const auto label=o.cName();
        if(!pSettings||!pSettings->section_exist("medkit")||!pSettings->line_exist("medkit","class")||
           pSettings->r_clsid("medkit","class")!=CLSID_IITEM_MEDKIT||
           !eat||eat->GetRemainingUses()!=1||eat->GetMaxUses()!=1||item->GetCondition()!=1.f||
           item->IsQuestItem()||(pSettings->line_exist("medkit","quest_item")&&pSettings->r_bool("medkit","quest_item"))||
           o.story_id()!=INVALID_STORY_ID||o.GetScriptBinderObject()||o.spawn_ini()||item_script_policy::protected_section(pSettings,"medkit")||
           item->is_helper_item()||item->has_any_upgrades()||!label.c_str()||!handoff::generated_name("medkit",label.c_str(),o.ID())||
           !item->CanTake()||!item->CanTrade())return {};
        ++n;
    }
    return n;
}
// The member's identity alone must be checked before recording any request
// nonce, even if the actor is subsequently found too far away or lacking stock.
inline bool bound(xrServer& host,const companion::Lease& lease,const personal::Binding& binding,
    std::uint64_t actual_peer,std::uint16_t actor_id,const party_quest::Scope& scope){
    const auto a=native::companion_authority();
    if(!a.open()||a.session!=scope.session||a.world!=scope.epoch||native::campaign_level()!=scope.level||
       binding.campaign()!=scope.campaign||runtime::campaign_actions_blocked())return false;
    const auto e=companion_native::Inspect::observe(host,actor_id);
    return e&&native::companion_member_matches(lease,actual_peer,*e,binding);
}
inline std::optional<party_quest::Contact> observe(xrServer& host,const companion::Lease& lease,const personal::Binding& binding,
    std::uint64_t actual_peer,std::uint16_t actor_id,std::uint16_t npc_id,const party_quest::Request& req,const party_quest::Rule& rule){
    if(!bound(host,lease,binding,actual_peer,actor_id,req.scope)||actor_id==npc_id||npc_id==UINT16_MAX||
       !req.npc_token||runtime::talk_agent(npc_id)!=req.npc_token)return {};
    auto* actor=smart_cast<CActor*>(Level().Objects.net_Find(actor_id));
    auto* actor_se=dynamic_cast<const companion_native::TransientActor*>(host.ID_to_entity(actor_id));
    auto* npc=smart_cast<CGameObject*>(Level().Objects.net_Find(npc_id));
    auto* ns=dynamic_cast<CSE_ALifeHumanStalker*>(host.ID_to_entity(npc_id));
    if(!actor_se||!actor||actor==g_actor||actor->ID()!=actor_id||actor->getDestroy()||!actor->getReady()||!actor->g_Alive()||actor->Holder()||
       !npc||!ns||ns->ID!=npc_id||ns->owner!=host.GetServerClient()||!ns->m_bOnline||!ns->m_bALifeControl||
       ns->ID_Parent!=UINT16_MAX||ns->ID_Phantom!=UINT16_MAX||!ns->g_Alive()||!ns->s_name.c_str()||
       ns->m_story_id!=rule.story||ai().alife().story_objects().object(rule.story,true)!=ns||ai().alife().objects().object(npc_id,true)!=ns||
       npc->ID()!=npc_id||npc->getDestroy()||!npc->getReady()||!npc->cast_stalker()||!npc->cast_entity_alive()||
       !npc->cast_entity_alive()->g_Alive()||npc->story_id()!=rule.story||!npc->cNameSect().c_str()||
       std::strcmp(ns->s_name.c_str(),npc->cNameSect().c_str())||section_id(npc->cNameSect().c_str())!=rule.section)return {};
    auto* person=smart_cast<CInventoryOwner*>(npc);const auto* graph=ai().get_game_graph();
    if(!graph||!graph->valid_vertex_id(ns->m_tGraphID)||!graph->valid_vertex_id(actor_se->m_tGraphID)||
       graph->vertex(ns->m_tGraphID)->level_id()!=graph->vertex(actor_se->m_tGraphID)->level_id()||!person||
       person->IsTalking()||actor->IsTalking()||!person->IsTalkEnabled()||!actor->IsTalkEnabled()||
       !(actor->Position().distance_to_sqr(npc->Position())<=4.f)||
       !(actor_se->o_Position.distance_to_sqr(ns->o_Position)<=4.f)||
       !(actor_se->o_Position.distance_to_sqr(actor->Position())<=1.f)||
       !(ns->o_Position.distance_to_sqr(npc->Position())<=1.f))return {};
    auto& objects=Level().Objects;
    if(objects.o_count()>8192)return {};
    unsigned matches=0;
    for(u32 j=0;j<objects.o_count();++j){
        auto* candidate=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));
        if(candidate&&candidate->getReady()&&!candidate->getDestroy()&&candidate->story_id()==rule.story)++matches;
    }
    if(matches!=1)return {};
    const auto& levels=graph->header().levels();const auto level=levels.find(graph->vertex(ns->m_tGraphID)->level_id());
    if(level==levels.end()||!level->second.name().c_str()||!g_pGameLevel->name().c_str()||
       std::strcmp(level->second.name().c_str(),g_pGameLevel->name().c_str())||
       campaign_level_id(std::string("openxray16:")+level->second.name().c_str())!=req.scope.level)return {};
    const auto relation=npc->cast_entity_alive()->tfGetRelationType(actor);
    if(relation!=ALife::eRelationTypeFriend&&relation!=ALife::eRelationTypeNeutral)return {};
    Fvector eye,to,dir;actor->Center(eye);npc->Center(to);dir.sub(to,eye);
    const float range=dir.magnitude();if(!std::isfinite(range)||range<.001f)return {};
    dir.mul(1.f/range);collide::rq_result obstruction{};
    if(Level().ObjectSpace.RayPick(eye,dir,range,collide::rqtBoth,obstruction,actor)&&obstruction.O!=npc)return {};
    const auto n=req.action==party_quest::Action::turn_in?medkits(host,*actor_se,*actor):std::optional<unsigned>{0};
    if(!n)return {};
    return party_quest::Contact{req.scope,binding.player(),actual_peer,req.npc_token,actor_id,npc_id,rule.story,rule.section,*n};
}
}
