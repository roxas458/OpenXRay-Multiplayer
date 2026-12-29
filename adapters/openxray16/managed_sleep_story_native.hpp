#pragma once
#include "managed_sleep_story.hpp"
#include "stock_quest_witness.hpp"
#include "bridge.hpp"
#include "Actor.h"
#include "Level.h"
#include "game_type.h"
#include "xrServer.h"
#include "NET_Queue.h"
#include "xrNetServer/NET_Shared.h"
#include "ai_space.h"
#include "alife_simulator.h"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include "alife_registry_container.h"
#include "alife_registry_wrappers.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include <typeinfo>

namespace oxrmp::managed_sleep_story {
// Local stock owner-frame read. Deliberately independent of the party
// gameplay/save fence, UI visibility, and queue state: the real sleep
// coordinator keeps that fence closed during a legitimate callback.
inline std::optional<Flags> flags()noexcept{
    try{
        if(!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||GEnv.isDedicatedServer||
           !native::is_host()||!native::shared_campaign()||!IsGameTypeSingle()||
           !g_pGameLevel||!Level().bReady||!Level().Server||!g_actor||g_actor!=Actor()||g_actor->ID()!=0||
           typeid(*g_actor)!=typeid(CActor)||!g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||
           !g_ai_space||!ai().get_alife()||!g_actor->m_known_info_registry)return {};
        const auto* scene=g_pGameLevel;auto* story=g_actor;auto* host=Level().Server;
        const auto epoch=native::connection_epoch();const auto* sim=ai().get_alife();const auto* entity=sim->graph().actor();
        const auto* local=host->GetServerClient();
        if(!epoch||!entity||entity->ID!=0||!local||!local->flags.bLocal||!local->flags.bConnected||
           host->ID_to_client(local->ID)!=local||entity->owner!=local||entity->owner->owner!=entity||
           host->ID_to_entity(entity->ID)!=entity||sim->objects().object(entity->ID,true)!=entity||
           Level().Objects.net_Find(story->ID())!=story)return {};
        const auto& registry=sim->registry(static_cast<CInfoPortionRegistry*>(nullptr));
        const auto* canonical=stock_quest::owner_rows(registry);
        const auto* installed=story->m_known_info_registry->registry().objects_ptr();
        const auto observed=managed_sleep_story::read(canonical,installed);
        if(!observed||g_pGameLevel!=scene||g_actor!=story||!native::is_host()||!native::shared_campaign()||
           native::connection_epoch()!=epoch||!g_ai_space||ai().get_alife()!=sim||Level().Server!=host||
           host->GetServerClient()!=local||host->ID_to_entity(entity->ID)!=entity||Level().Objects.net_Find(0)!=story||
           !story->m_known_info_registry||story->m_known_info_registry->registry().objects_ptr()!=installed||
           stock_quest::owner_rows(registry)!=canonical)return {};
        return observed;
    }catch(...){return {};}
}

// After the original wake/cancel callback synchronously removes its flags,
// ordinary stock TransferInfo(false) still has redundant direct-local
// echoes. A new sleep/save must wait until the actual stock queues become
// empty on a later owner frame; never consume or alter packets here.
inline bool echo_idle()noexcept{
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
    try{
        if(!flags()||!psNET_direct_connect||!Level().game_events||!Level().game_events->queue.empty())return false;
        auto& host=*Level().Server;const auto* local=host.GetServerClient();
#ifdef DEBUG
        if(host.IsPlayersMonitorLockedByMe())return false;
#endif
        unsigned recipients=0;bool foreign=false;
        auto inspect=[&](IClient* client){
            if(!client){foreign=true;return;}
            if(client->flags.bConnected&&static_cast<const xrClientData*>(client)->net_Accepted){
                ++recipients;if(client!=local)foreign=true;
            }
        };
        host.ForEachClientDo(inspect);
        return local&&!foreign&&recipients==1&&Level().OXRMP_StockReceiveIdle();
    }catch(...){return false;}
#else
    return false;
#endif
}
}
