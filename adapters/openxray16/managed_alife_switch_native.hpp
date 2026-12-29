#pragma once
#include "managed_alife_proximity.hpp"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "alife_story_registry.h"
#include "ai_space.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "object_factory.h"
#include <algorithm>
#include <typeinfo>
#include "xrServerEntities/clsid_game.h"
#include "xrServerEntities/xrMessages.h"
#include "xrNetServer/NET_Messages.h"
#include "xrAICore/Navigation/game_graph.h"

namespace oxrmp::managed_alife_proximity {
// The stock ALife scheduler already owns these actual server/graph rows.
// Do not dereference captured game pointers, read peer state or consult
// the private native body on this (potentially MT ALife worker) thread.
inline Scope scope(const CALifeSimulator& sim)noexcept{
    if(!sim.initialized()||!sim.graph().actor())return {};
    return {reinterpret_cast<std::uintptr_t>(&sim),reinterpret_cast<std::uintptr_t>(sim.graph().actor()),
        managed_scripted_emission::native_load_serial(),sim.graph().level().level_id()};
}
inline bool canonical(const CSE_ALifeDynamicObject& row,const CALifeSimulator& sim,const Scope& s)noexcept{
    const auto& graph=sim.graph();
    const auto* game=ai().get_game_graph();
    return row.ID!=UINT16_MAX&&row.ID_Parent==UINT16_MAX&&row.m_bALifeControl&&
        !row.s_flags.test(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
        sim.objects().object(row.ID,true)==&row&&game&&game->valid_vertex_id(row.m_tGraphID)&&
        game->vertex(row.m_tGraphID)->level_id()==s.level&&graph.actor()&&
        (row.m_story_id==INVALID_STORY_ID||sim.story_objects().object(row.m_story_id,true)==&row)&&_valid(row.o_Position);
}
inline bool creature(const CSE_ALifeDynamicObject& row)noexcept{
    // Keep actual transient psy-dog phantoms on their original lifecycle.
    // Generic dynamic items, actors and zones are never treated as NPCs.
    return (dynamic_cast<const CSE_ALifeHumanStalker*>(&row)||dynamic_cast<const CSE_ALifeMonsterBase*>(&row))&&
        !dynamic_cast<const CSE_ALifePsyDogPhantom*>(&row)&&row.m_tClassID!=CLSID_AI_DOG_PSY_PHANTOM&&
        row.m_tClassID!=xray::make_clsid("SM_DOG_F");
}
// Parentless world carriers use the identical original stock switch
// manager already serving creatures. Extending its *distance* criterion
// avoids leaving a guest's ordinary loot/scene objects offline just because
// the story actor is elsewhere on this same map. It grants no interaction,
// creation, pickup, inventory transfer, reveal, or script authority.
enum class WorldKind : std::uint8_t {none,supply,artifact,torch,detector,outfit,helmet,pda,physics,box};
struct WorldAlias {CLASS_ID cls;WorldKind kind;const char* client;const char* server;const char* script_id;};
inline constexpr WorldAlias world_aliases[]{
    {xray::make_clsid("SCRPTART"),WorldKind::artifact,"CElectricBall","se_artefact.se_artefact","artefact_s"},
    {xray::make_clsid("TORCH_S "),WorldKind::torch,"CTorch","se_item.se_item_torch","device_torch_s"},
    {xray::make_clsid("DET_SIMP"),WorldKind::detector,"CSimpleDetector","se_item.se_detector","detector_simple_s"},
    {xray::make_clsid("DET_ADVA"),WorldKind::detector,"CAdvancedDetector","se_item.se_detector","detector_advanced_s"},
    {xray::make_clsid("DET_ELIT"),WorldKind::detector,"CEliteDetector","se_item.se_detector","detector_elite_s"},
    {xray::make_clsid("DET_SCIE"),WorldKind::detector,"CScientificDetector","se_item.se_detector","detector_scientific_s"},
    {xray::make_clsid("E_STLK  "),WorldKind::outfit,"CStalkerOutfit","se_item.se_outfit","equ_stalker_s"},
    {xray::make_clsid("E_HLMET "),WorldKind::helmet,"CHelmet","se_item.se_helmet","equ_helmet_s"},
    {xray::make_clsid("S_FOOD  "),WorldKind::supply,"CFoodItem","se_item.se_eatable","obj_food_s"},
    {xray::make_clsid("S_MEDKI "),WorldKind::supply,"CMedkit","se_item.se_eatable","obj_medkit_s"},
    {xray::make_clsid("S_BANDG "),WorldKind::supply,"CMedkit","se_item.se_eatable","obj_bandage_s"},
    {xray::make_clsid("S_ANTIR "),WorldKind::supply,"CAntirad","se_item.se_eatable","obj_antirad_s"},
    {xray::make_clsid("S_BOTTL "),WorldKind::supply,"CBottleItem","se_item.se_eatable","obj_bottle_s"},
    {xray::make_clsid("S_PDA   "),WorldKind::pda,"CPda","se_item.se_pda","obj_pda_s"},
    {xray::make_clsid("O_PHYS_S"),WorldKind::physics,"CPhysicObject","se_item.se_physic","script_phys"},
    {xray::make_clsid("O_DSTR_S"),WorldKind::physics,"CDestroyablePhysicsObject","se_item.se_physic","destrphys_s"},
    {xray::make_clsid("S_INVBOX"),WorldKind::box,"CInventoryBox","se_item.se_invbox","inventory_box_s"},
};
inline constexpr std::size_t world_alias_count=sizeof(world_aliases)/sizeof(world_aliases[0]);
static_assert(world_alias_count<=64,"one immutable proof bit per original world factory");
// Owner thread only. OXRMP_MatchesScriptPair may actualize its class table;
// the worker may never call it or retain the factory or script VM.
inline std::uint64_t capture_world_types()noexcept{
    std::uint64_t mask{};
#if defined(OXRMP_SCRIPT_PAIR_WITNESS_PRESENT)
    if(g_object_factory)for(std::size_t i=0;i<world_alias_count;++i){
        const auto& alias=world_aliases[i];
        if(g_object_factory->OXRMP_MatchesScriptPair(alias.cls,alias.client,alias.server,alias.script_id))
            mask|=UINT64_C(1)<<i;
    }
#endif
    return mask;
}
template<class T> inline bool world_type(const CSE_ALifeDynamicObject& row,bool direct)noexcept{
    // A native direct CSE has the exact stock registered server class;
    // a witnessed retail alias may have its real native-derived Lua wrapper.
    return direct?typeid(row)==typeid(T):dynamic_cast<const T*>(&row)!=nullptr;
}
inline bool world_shape(const CSE_ALifeDynamicObject& row,WorldKind kind,bool direct)noexcept{
    switch(kind){
    case WorldKind::supply:return world_type<CSE_ALifeItem>(row,direct);
    case WorldKind::artifact:return world_type<CSE_ALifeItemArtefact>(row,direct);
    case WorldKind::torch:return world_type<CSE_ALifeItemTorch>(row,direct);
    case WorldKind::detector:return world_type<CSE_ALifeItemDetector>(row,direct);
    case WorldKind::outfit:return world_type<CSE_ALifeItemCustomOutfit>(row,direct);
    // Pinned direct CHelmet registers CSE_ALifeItem, retail se_helmet
    // instead derives from CSE_ALifeItemHelmet.
    case WorldKind::helmet:return direct?world_type<CSE_ALifeItem>(row,true):world_type<CSE_ALifeItemHelmet>(row,false);
    case WorldKind::pda:return world_type<CSE_ALifeItemPDA>(row,direct);
    case WorldKind::physics:return world_type<CSE_ALifeObjectPhysic>(row,direct);
    case WorldKind::box:return world_type<CSE_ALifeInventoryBox>(row,direct);
    default:return false;
    }
}
inline WorldKind world_kind(const CSE_ALifeDynamicObject& row,std::uint64_t mask)noexcept{
    if(mask)for(std::size_t i=0;i<world_alias_count;++i){
        const auto& alias=world_aliases[i];
        if(row.m_tClassID==alias.cls)
            return (mask&(UINT64_C(1)<<i))&&world_shape(row,alias.kind,false)?alias.kind:WorldKind::none;
    }
    WorldKind kind;
    switch(row.m_tClassID){
    case CLSID_IITEM_MEDKIT:case CLSID_IITEM_BANDAGE:case CLSID_IITEM_ANTIRAD:case CLSID_IITEM_FOOD:
    case CLSID_IITEM_BOTTLE:kind=WorldKind::supply;break;
    case CLSID_AF_MERCURY_BALL:case CLSID_AF_BLACKDROPS:case CLSID_AF_NEEDLES:case CLSID_AF_BAST:
    case CLSID_AF_BLACK_GRAVI:case CLSID_AF_DUMMY:case CLSID_AF_ZUDA:case CLSID_AF_THORN:
    case CLSID_AF_FADED_BALL:case CLSID_AF_ELECTRIC_BALL:case CLSID_AF_RUSTY_HAIR:
    case CLSID_AF_GALANTINE:case CLSID_AF_GRAVI:case CLSID_ARTEFACT:kind=WorldKind::artifact;break;
    case CLSID_DEVICE_TORCH:kind=WorldKind::torch;break;
    case CLSID_DETECTOR_SIMPLE:case CLSID_DETECTOR_ADVANCED:case CLSID_DETECTOR_ELITE:
    case CLSID_DETECTOR_SCIENTIFIC:kind=WorldKind::detector;break;
    case CLSID_EQUIPMENT_STALKER:case CLSID_EQUIPMENT_SCIENTIFIC:case CLSID_EQUIPMENT_MILITARY:
    case CLSID_EQUIPMENT_EXO:kind=WorldKind::outfit;break;
    case CLSID_EQUIPMENT_HELMET:kind=WorldKind::helmet;break;
    case CLSID_DEVICE_PDA:kind=WorldKind::pda;break;
    case CLSID_OBJECT_PHYSIC:case CLSID_PHYSICS_DESTROYABLE:kind=WorldKind::physics;break;
    case CLSID_INVENTORY_BOX:kind=WorldKind::box;break;
    default:return WorldKind::none;
    }
    return world_shape(row,kind,true)?kind:WorldKind::none;
}
inline bool world_ready(const CSE_ALifeDynamicObject& row,const CALifeSimulator& sim,WorldKind kind){
    if(row.ID_Phantom!=UINT16_MAX)return false;
    if(kind!=WorldKind::box)return row.children.empty();
    // Read nothing from live client storage or an unrelated item. The
    // stock box's add_online/add_offline reuses its native child roster.
    // Only an internally consistent bounded roster may add guest distance.
    if(row.children.size()>256)return false;
    std::array<u16,256> child_ids{};std::size_t count{};
    for(const auto id:row.children){
        if(id==UINT16_MAX||id==row.ID)return false;
        const auto* child=sim.objects().object(id,true);
        if(!child||child->ID!=id||child->ID_Parent!=row.ID||child->m_bOnline!=row.m_bOnline||
           !child->m_bALifeControl||child->ID_Phantom!=UINT16_MAX||!child->children.empty()||
           child->s_flags.test(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM))return false;
        const auto* item=dynamic_cast<const CSE_ALifeInventoryItem*>(child);
        if(!item||item->base()!=child)return false;
        child_ids[count++]=id;
    }
    const auto end=child_ids.begin()+count;
    std::sort(child_ids.begin(),end);
    return std::adjacent_find(child_ids.begin(),end)==end;
}
inline bool nearby(const CSE_ALifeDynamicObject& row,float limit,bool switching_offline=false)noexcept{
    try{
        if(!active)return false;
        const bool npc=creature(row);
        const auto* squad=npc?nullptr:dynamic_cast<const CSE_ALifeOnlineOfflineGroup*>(&row);
        const auto world=!npc&&!squad?world_kind(row,active->world_classes):WorldKind::none;
        if(!npc&&!squad&&world==WorldKind::none)return false;
        const auto& sim=row.alife();const auto s=scope(sim);
        if(!current(s)||!canonical(row,sim,s))return false;
        if(npc)return distance(s,row.o_Position,limit);
        if(world!=WorldKind::none){
            // Original CoP se_artefact:can_switch_offline protects its
            // actual artifact within 150 m of actor0. The virtual stock
            // gate already ran. Retain the same protection for verified
            // guests, ONLY in the additional offline-distance comparison.
#if defined(OXRMP_ARTIFACT_WRAPPER_WITNESS_PRESENT)
            if(switching_offline&&row.m_bOnline&&world==WorldKind::artifact&&active->retail_artifact_keep&&
               row.m_tClassID==xray::make_clsid("SCRPTART")){
                const auto* artifact=dynamic_cast<const CSE_ALifeItemArtefact*>(&row);
                if(artifact&&managed_artifact_stock::OXRMP_ManagedArtefactScriptWrapper(*artifact))limit=std::max(limit,150.f);
            }
#else
            (void)switching_offline;
#endif
            return distance(s,row.o_Position,limit)&&world_ready(row,sim,world)&&current(s);
        }
        if(!squad||squad->squad_members().empty()||squad->squad_members().size()>256)return false;
        bool member_in_range=false;
        // Generic group try_switch_online rechecks its representative
        // position after a member qualified. Use the same actual complete
        // canonical squad membership for the extra guest distance only.
        for(const auto& [id,member]:squad->squad_members()){
            if(!member||member->ID!=id||member->m_group_id!=squad->ID||!member->g_Alive()||!creature(*member)||!canonical(*member,sim,s))return false;
            if(distance(s,member->o_Position,limit))member_in_range=true;
        }
        return member_in_range&&current(s);
    }catch(...){return false;}
}
}
