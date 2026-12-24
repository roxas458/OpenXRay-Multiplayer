// Compiled in Level.cpp. The one SP task owner registered by pinned
// CGameTaskManager::CGameTaskManager is literal actor 0. No registry creation.
#include "stock_quest_witness.hpp"
#include "alife_graph_registry.h"
#include "alife_registry_container.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "ground_loot_transport.hpp"
#include "checkpoint_transport.hpp"
namespace oxrmp::stock_quest {
thread_local bool owner_frame=false;
static bool same_owner(const Caller& who){
    if(!owner_frame||!who.valid()||!native::session_ready()||!native::is_host()||!native::shared_campaign()||
        runtime::campaign_actions_blocked()||!g_pGameLevel||!g_pGameLevel->bReady||!g_actor||g_actor!=Actor()||
        !g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||g_actor->ID()!=0||
        who.choice.level!=native::campaign_level()||!ai().get_alife()||!native::ground_generation())return false;
    if(who.peer!=1){const auto peers=native::sync_members();if(std::find(peers.begin(),peers.end(),who.peer)==peers.end())return false;}
    return true;
}
std::optional<Context> context(const Caller& who)noexcept{
    try{
        if(!same_owner(who))return {};
        const auto* sim=ai().get_alife();const auto* actor=sim->graph().actor();const auto* graph=ai().get_game_graph();
        if(!actor||!graph||actor->ID!=g_actor->ID()||!graph->valid_vertex_id(actor->m_tGraphID))return {};
        const auto& levels=graph->header().levels();const auto level=levels.find(graph->vertex(actor->m_tGraphID)->level_id());
        if(level==levels.end()||level->second.name()!=g_pGameLevel->name()||!g_pGameLevel->name().size()||
            campaign_level_id(std::string("openxray16:")+g_pGameLevel->name().c_str())!=who.choice.level)return {};
        const auto world=campaign_world::capture();const auto manifest=native::campaign_manifest();
        const auto colon=manifest.rfind(':');
        if(!world.valid()||colon==std::string::npos||party_profile::manifest(world,manifest.substr(colon+1))!=manifest)return {};
        const auto& registry=sim->registry(static_cast<CGameTaskRegistry*>(nullptr));
        if(who.peer!=1){
            // A guest may not invoke the stock task manager while its actor-0
            // owner is missing or while the manager still refers to its old
            // debug/no-ALife vector. Wait for ordinary host initialization.
            const auto& owners=registry.objects();const auto entry=owners.find(0);
            if(entry==owners.end()||&Level().GameTaskManager().GetGameTasks()!=&entry->second||
               !Level().Server||Level().Server->ID_to_entity(actor->ID)!=actor||sim->objects().object(actor->ID,true)!=actor||
               Level().Objects.net_Find(g_actor->ID())!=g_actor)return {};
        }
        Context c{world,native::connection_epoch(),who.choice.level,native::ground_generation(),g_actor,&registry};
        return c.valid()?std::optional<Context>{c}:std::nullopt;
    }catch(...){return {};}
}
std::optional<View> current(const Caller& who)noexcept{
    try{
        const auto c=context(who);if(!c)return {};
        const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
        return capture_registry(*c,registry,[](const vGameTasks& rows)->std::optional<JournalBook>{
            auto& m=Level().GameTaskManager();
            if(&m.GetGameTasks()!=&rows)return {}; // rejects independent fallback registry
            return journal_runtime::read_book(m,rows,dialogue_hud::russian());
        });
    }catch(...){return {};}
}
bool publish(const Proof& p)noexcept{
    try{
        if(!same_owner(p.caller)||g_actor!=p.context.actor||native::connection_epoch()!=p.context.epoch||
            native::ground_generation()!=p.context.generation||
            &ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr))!=p.context.registry)return false;
        auto matches=[&]{const auto canonical=native::journal();return canonical&&canonical->epoch==p.context.generation&&
            canonical->revision&&!canonical->omitted&&canonical->rows==p.journal.rows;};
        if(matches())return true;
        native::observe_journal(p.journal); // one complete edition; receivers swap atomically
        return matches();
    }catch(...){return false;} // never retry the stock operation

}
}
