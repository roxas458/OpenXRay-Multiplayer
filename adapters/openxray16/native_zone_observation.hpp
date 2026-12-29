#pragma once
#include "oxrmp/native_atmosphere.hpp"
#include "corpse_rig_native.hpp"
#include "CustomZone.h"
#include "Actor.h"
#include "Level.h"
#include "xrServer.h"
#include "ai_space.h"
#include "alife_simulator.h"
#include "alife_object_registry.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "xrAICore/Navigation/game_graph.h"
#include <cstring>

namespace oxrmp::environment_native {
// Actual current host ALife custom zones only. Read-only idle particle
// resource proof is an optional additional source, not a phase guess,
// detector assertion, damage event or raw native ID.
inline std::optional<native_atmosphere::Zones> observe_host_zones(native_atmosphere::IdleParticles* idle=nullptr,native_atmosphere::BurstParticles* bursts=nullptr){
    namespace ns=native_atmosphere;
    if(!g_pGameLevel||!g_actor||!Level().Server||!Level().bReady||Level().CurrentEntity()!=g_actor||
       !g_ai_space||!g_ai_space->get_alife()||!Level().name().c_str())return {};
    auto& host=*Level().Server;auto* local=host.GetServerClient();auto& sim=ai().alife();
    auto& objects=Level().Objects;const auto count=objects.o_count();const auto* graph=ai().get_game_graph();
    if(!sim.initialized()||!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||!graph||count>8192)return {};
    ns::Zones result;
    if(idle)idle->clear();if(bursts)bursts->clear();
    for(u32 j=0;j<count;++j){
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));auto* zone=obj?obj->cast_custom_zone():nullptr;
        if(!zone||!obj->getReady()||obj->getDestroy())continue;
        if(obj->H_Parent()||obj->ID()==UINT16_MAX||objects.net_Find(obj->ID())!=obj||!zone->GetCForm())return {};
        const auto* cse=dynamic_cast<const CSE_ALifeCustomZone*>(host.ID_to_entity(obj->ID()));
        // A genuine host-local, non-story object that the stock SP server
        // explicitly did not put under ALife control is outside this census.
        // Do not mistake a missing CSE, recycled ID or broken registration
        // for such a transient: those leave the entire sample unknown.
        if(!cse||cse->ID!=obj->ID()||cse->ID_Parent!=UINT16_MAX||cse->ID_Phantom!=UINT16_MAX||
           cse->owner!=local||cse->m_tClassID!=obj->GetClassId()||!cse->s_name.c_str()||!obj->cNameSect().c_str()||
           std::strcmp(cse->s_name.c_str(),obj->cNameSect().c_str()))return {};
        if(!cse->m_bALifeControl){
            if(!obj->Local()||!obj->is_spawned()||sim.objects().object(cse->ID,true)||
               cse->m_story_id!=INVALID_STORY_ID||obj->story_id()!=INVALID_STORY_ID)return {};
            continue;
        }
        if(!cse->m_bOnline||sim.objects().object(cse->ID,true)!=cse||!graph->valid_vertex_id(cse->m_tGraphID))return {};
        const auto& levels=graph->header().levels();const auto l=levels.find(graph->vertex(cse->m_tGraphID)->level_id());
        if(l==levels.end()||!l->second.name().c_str()||std::strcmp(l->second.name().c_str(),Level().name().c_str()))return {};
        Fvector center;zone->Center(center);const auto radius=zone->Radius();
        if(!Level().ObjectSpace.GetBoundingVolume().contains(center)||!std::isfinite(radius)||radius<.005f||radius>1000.f)return {};
        ns::Zone row;row.section=section_id(obj->cNameSect().c_str());row.radius_cm=std::uint32_t(std::llround(double(radius)*100.));
        const float xyz[]={center.x,center.y,center.z};for(unsigned k=0;k<3;++k){if(!std::isfinite(xyz[k])||std::abs(xyz[k])>1000000.f)return {};row.cm[k]=std::int32_t(std::llround(double(xyz[k])*100.));}
        switch(zone->ZoneState()){
            case CCustomZone::eZoneStateIdle:row.phase=ns::Phase::idle;break;
            case CCustomZone::eZoneStateAwaking:row.phase=ns::Phase::awaking;break;
            case CCustomZone::eZoneStateBlowout:row.phase=ns::Phase::blowout;break;
            case CCustomZone::eZoneStateAccumulate:row.phase=ns::Phase::accumulate;break;
            case CCustomZone::eZoneStateDisabled:row.phase=ns::Phase::disabled;break;
            default:return {};
        }
        if(zone->IsEnabled()!=(row.phase!=ns::Phase::disabled)||!ns::valid(row)||result.size()>=ns::source_limit)return {};
        result.push_back(row);
        if(bursts&&obj->Local()&&obj->is_spawned()&&cse->m_tClassID==obj->GetClassId()){
            for(unsigned slot=0;slot<ns::burst_slots_per_zone;++slot){
                shared_str asset;Fmatrix parent;u64 birth{};u32 duration{},age{};
                if(!zone->OXRMP_ObservedBurst(slot,asset,parent,birth,duration,age)||duration>5000||age>=duration)continue;
                const auto rotation=corpse_pose::native_rig::orientation(parent);
                const auto fingerprint=ns::idle_asset(asset.c_str()?asset.c_str():"");
                if(!rotation||!fingerprint||!Level().ObjectSpace.GetBoundingVolume().contains(parent.c))continue;
                ns::BurstParticle burst{{birth,fingerprint,{},*rotation},std::uint16_t(duration),std::uint16_t(age)};
                const float p[]={parent.c.x,parent.c.y,parent.c.z};bool good=true;
                for(unsigned k=0;k<3;++k){if(!std::isfinite(p[k])||std::abs(p[k])>1000000.f){good=false;break;}burst.particle.origin_cm[k]=std::int32_t(std::llround(double(p[k])*100.));}
                if(good&&ns::valid(burst))bursts->push_back(burst);
            }
        }
        if(idle&&obj->Local()&&obj->is_spawned()&&cse->m_tClassID==obj->GetClassId()){
            shared_str asset;Fmatrix parent;u64 birth{};
            if(zone->OXRMP_ObservedIdleParticle(asset,parent,birth)){
                const auto rotation=corpse_pose::native_rig::orientation(parent);
                const auto fingerprint=ns::idle_asset(asset.c_str()?asset.c_str():"");
                if(!rotation||!fingerprint||!Level().ObjectSpace.GetBoundingVolume().contains(parent.c))continue;
                ns::IdleParticle particle{birth,fingerprint,{},*rotation};
                const float p[]={parent.c.x,parent.c.y,parent.c.z};
                bool valid=true;
                for(unsigned k=0;k<3;++k){if(!std::isfinite(p[k])||std::abs(p[k])>1000000.f){valid=false;break;}particle.origin_cm[k]=std::int32_t(std::llround(double(p[k])*100.));}
                if(valid&&ns::valid(particle))idle->push_back(particle);
            }
        }
    }
    if(idle)std::sort(idle->begin(),idle->end(),[](const auto& a,const auto& b){return a.id<b.id;});
    if(bursts){
        std::sort(bursts->begin(),bursts->end(),[](const auto& a,const auto& b){return a.particle.id<b.particle.id;});
        // At most four native slots per admitted zone. Retain the complete
        // window: cutting by birth here hides a distant player's nearby
        // effects when many newer effects are playing elsewhere on the map.
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.key()<b.key();});
    return ns::valid_zones(result,ns::source_limit)?std::optional<ns::Zones>(std::move(result)):std::nullopt;
}
}
