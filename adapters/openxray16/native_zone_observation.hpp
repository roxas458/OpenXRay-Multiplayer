#pragma once
#include "oxrmp/native_atmosphere.hpp"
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
// Actual current host ALife custom zones only. No detector/hidden-particle
// assertion, damage event, CSE import, trigger, or raw native ID on the wire.
inline std::optional<native_atmosphere::Zones> observe_host_zones(){
    namespace ns=native_atmosphere;
    if(!g_pGameLevel||!g_actor||!Level().Server||!Level().bReady||Level().CurrentEntity()!=g_actor||
       !g_ai_space||!g_ai_space->get_alife()||!Level().name().c_str())return {};
    auto& host=*Level().Server;auto* local=host.GetServerClient();auto& sim=ai().alife();
    auto& objects=Level().Objects;const auto count=objects.o_count();const auto* graph=ai().get_game_graph();
    if(!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||!graph||count>8192)return {};
    ns::Zones result;
    for(u32 j=0;j<count;++j){
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(j));auto* zone=obj?obj->cast_custom_zone():nullptr;
        if(!zone||!obj->getReady()||obj->getDestroy())continue;
        if(obj->H_Parent()||obj->ID()==UINT16_MAX||objects.net_Find(obj->ID())!=obj||!zone->GetCForm())return {};
        const auto* cse=dynamic_cast<const CSE_ALifeCustomZone*>(host.ID_to_entity(obj->ID()));
        // Temporary/local-only zones are outside this ALife census. A live
        // ALife zone whose exact source cannot be proved makes it unknown.
        if(!cse)return {};
        if(cse->ID!=obj->ID()||cse->ID_Parent!=UINT16_MAX||cse->ID_Phantom!=UINT16_MAX||cse->owner!=local||!cse->m_bOnline||!cse->m_bALifeControl||
           sim.objects().object(cse->ID,true)!=cse||!cse->s_name.c_str()||!obj->cNameSect().c_str()||
           std::strcmp(cse->s_name.c_str(),obj->cNameSect().c_str())||!graph->valid_vertex_id(cse->m_tGraphID))return {};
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
    }
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.key()<b.key();});
    return ns::valid_zones(result,ns::source_limit)?std::optional<ns::Zones>(std::move(result)):std::nullopt;
}
}
