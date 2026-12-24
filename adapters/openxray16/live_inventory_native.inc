// Actual stock CActor, CInventory and server CSE/ALife mirror; optional matched
// native role build only. A complete audit is not a mutation or a live grant.
#include "live_inventory_native.hpp"
#include "personal_native.hpp"
#include "xrServer_Objects_ALife_Items.h"
#include "alife_object_registry.h"
#include "alife_simulator.h"
namespace oxrmp::live_inventory::native {
namespace {
using Scope=guest_story::Scope;
using R=personal_apply::Row;
using K=personal::Kind;
bool entity_item(CSE_Abstract& e,CGameObject& object,const R& row,CSE_ALifeCreatureActor& actor,xrServer& server,const CALifeSimulator& sim){
    const auto kind=personal_apply::kind(row.section);if(!kind)return false;
    auto* al=smart_cast<CSE_ALifeObject*>(&e);auto* item=smart_cast<CSE_ALifeInventoryItem*>(&e);
    if(!al||!item||item->base()!=&e||item->m_self!=al||e.ID!=row.local||e.ID_Parent!=actor.ID||e.ID_Phantom!=UINT16_MAX||!e.children.empty()||
       !e.owner||e.owner!=actor.owner||server.ID_to_client(e.owner->ID)!=e.owner||!e.owner->flags.bConnected||
       e.m_bALifeControl||sim.objects().object(e.ID,true)||e.m_tSpawnID!=ALife::_SPAWN_ID(-1)||al->m_story_id!=INVALID_STORY_ID||
       al->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||e.m_ini_string.size()||e.m_ini_file||!item->m_upgrades.empty()||
       e.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||e.s_flags.is(M_SPAWN_OBJECT_PHANTOM)||e.m_tClassID!=object.CLS_ID||
       !e.s_name.c_str()||row.section!=e.s_name.c_str()||!std::isfinite(item->m_fCondition)||item->m_fCondition<0.f||item->m_fCondition>1.f||
       std::lround(1000.*item->m_fCondition)!=row.condition)return false;
    // Stock CSE can omit replacement name for an ordinary generated item;
    // an explicit non-generated name is not allowed into personal custody.
    const auto* name=e.name_replace();if(name&&*name&&!handoff::generated_name(e.s_name.c_str(),name,e.ID))return false;
    switch(*kind){
    case K::pm:{
        auto* p=smart_cast<CWeaponPM*>(&object);const auto* w=smart_cast<CSE_ALifeItemWeaponMagazined*>(&e);
        return p&&w&&typeid(*w)==typeid(CSE_ALifeItemWeaponMagazined)&&w->a_elapsed==row.rounds&&
            w->ammo_type==p->GetAmmoType()&&!w->m_addon_flags.get()&&!w->a_elapsed_grenades.grenades_count;
    }
    case K::ammo9x18:{const auto* a=smart_cast<CSE_ALifeItemAmmo*>(&e);return a&&typeid(*a)==typeid(CSE_ALifeItemAmmo)&&a->a_elapsed==row.units&&a->a_elapsed<=a->m_boxSize;}
    case K::jacket:return typeid(e)==typeid(CSE_ALifeItemCustomOutfit);
    case K::echo:return typeid(e)==typeid(CSE_ALifeItemDetector);
    default:return typeid(e)==typeid(CSE_ALifeItem)&&row.units==1;
    }
}
std::optional<personal::State> inspect(const Scope& s,const Map& map){
    if(!host(s)||!g_pGameLevel||s.scene!=&Level()||!Level().Server||!g_ai_space||!ai().get_alife()||
       !map.actor.same(s.actor_life)||map.children.size()>personal::capacity)return {};
    auto* actor=smart_cast<CActor*>(Level().Objects.net_Find(s.native_actor));
    if(!actor||actor!=s.actor||actor==g_actor||actor->ID()!=s.native_actor||!actor->g_Alive())return {};
    auto* owner=smart_cast<CInventoryOwner*>(actor);auto& server=*Level().Server;auto& sim=ai().alife();
    auto* companion=smart_cast<CSE_ALifeCreatureActor*>(server.ID_to_entity(s.native_actor));
    if(!owner||owner!=s.info_owner||&owner->inventory()!=s.inventory||!companion||companion->owner!=s.native_owner||
       companion->children.size()!=map.children.size()||companion->m_bALifeControl||sim.objects().object(companion->ID,true))return {};
    std::vector<Row> rows;rows.reserve(map.children.size());
    const auto local=personal_native::inspect_bag(actor,owner,[&](const R& r,CGameObject& object){
        auto* entity=server.ID_to_entity(r.local);const auto kind=personal_apply::kind(r.section);
        if(!entity||!kind||!entity_item(*entity,object,r,*companion,server,sim))return false;
        rows.push_back({r.local,*kind,r.place,r.units,r.condition,r.rounds,&object,entity});return true;
    });
    if(local.issue!=personal_apply::Issue::none||rows.size()!=map.children.size())return {};
    const float hp=companion->get_health();if(!std::isfinite(hp)||hp<=0.f||hp>1.f||
       (std::max)(1l,std::lround(1000.*hp))!=local.observation.health)return {};
    std::set<u16> ids,children;
    for(const auto& row:rows)if(!ids.insert(row.id).second)return {};
    for(const auto id:companion->children)if(!children.insert(id).second)return {};
    if(ids!=children)return {};
    // Check BOTH directions, not just companion.children: a stray stock
    // parent assignment or independently attached local object is not custody.
    std::set<u16> server_children,local_children;
    for(u32 id=0;id<UINT16_MAX;++id){
        const auto* entity=server.ID_to_entity(static_cast<u16>(id));
        if(entity&&entity->ID_Parent==s.native_actor){if(entity->ID!=id||!server_children.insert(static_cast<u16>(id)).second)return {};}
    }
    const auto n=Level().Objects.o_count();if(n>UINT16_MAX)return {};
    for(u32 i=0;i<n;++i){const auto* object=Level().Objects.o_get_by_iterator(i);
        if(object&&object->H_Parent()==actor){if(!local_children.insert(object->ID()).second||Level().Objects.net_Find(object->ID())!=object)return {};}
    }
    if(ids!=server_children||ids!=local_children)return {};
    auto audited=assemble(s,map,rows,local.observation.health);
    // Native local owner and actual independent canonical CSE must agree.
    // A v1 profile has UNKNOWN currency; never infer a money grant from it.
    if(!audited||owner->get_money()!=companion->m_dwMoney)return {};
    audited->money=owner->get_money();return audited;
}
bool accepted(const Proof& witness,const Scope& s){return witness&&witness(s)&&host(s);}
}
std::optional<Snapshot> sample(const guest_story::Book::Ticket& ticket,const Proof& admission,const Map& map)noexcept{
    try{
        Events::Watch events;
        const auto before=guest_story::native::verified_scope(ticket,admission);
        if(!before||!host(*before)||!events.current())return {};
        const auto first=inspect(*before,map);if(!first||!events.current())return {};
        const auto current=guest_story::native::verified_scope(ticket,admission);
        if(!current||!same_scope(*before,*current)||!events.current())return {};
        auto second=inspect(*current,map);if(!second||!(*first==*second)||!events.current())return {};
        // No callback between final item read and returning this sample. Its
        // caller must again prove/freeze native ownership before any mutation.
        if(!host(*current))return {};
        return Snapshot{*current,std::move(*second)};
    }catch(...){return {};}
}
std::optional<Restored> verify_restored(const guest_story::Book::Ticket& ticket,const Proof& admission,const Map& map,const personal::Store& store,
                     personal::CheckpointKey key,const Proof& checkpoint)noexcept{
    try{
        Events::Watch events;const auto before=guest_story::native::verified_scope(ticket,admission);
        if(!before||!accepted(checkpoint,*before)||!events.current())return {};
        const auto source=load_single(store,*before,key);if(!source)return {};
        const auto actual=sample(ticket,admission,map);
        if(!actual||!same_scope(actual->owner,*before)||!exact_restored(*source,actual->owner,actual->state)||!accepted(checkpoint,actual->owner)||!events.current())return {};
        const auto again=sample(ticket,admission,map);
        if(!again||!same_scope(again->owner,actual->owner)||!(again->state==actual->state)||!events.current())return {};
        return Restored(again->owner,map,*source);
    }catch(...){return {};}
}
std::optional<personal_checkpoint_native::Capture> stage_checkpoint(const guest_story::Book::Ticket& ticket,const Proof& admission,const Map& map,const Restored& restored,
    const personal::Store& store,personal::CheckpointKey key,const Proof& frozen)noexcept{
    try{
        Events::Watch events;const auto before=guest_story::native::verified_scope(ticket,admission);
        if(!before||!accepted(frozen,*before)||!events.current())return {};
        const auto source=load_single(store,*before,key);if(!source||!restored.matches(*before,map,*source))return {};
        const auto actual=sample(ticket,admission,map);
        if(!actual||!same_scope(actual->owner,*before)||!accepted(frozen,actual->owner)||!events.current())return {};
        const auto again=sample(ticket,admission,map);
        if(!again||!same_scope(again->owner,actual->owner)||!(again->state==actual->state)||!events.current())return {};
        return captured_single(*source,again->owner,again->state);
    }catch(...){return {};}
}
}
