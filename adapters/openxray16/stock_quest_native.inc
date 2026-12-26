// Compiled in Level.cpp. The one SP task owner registered by pinned
// CGameTaskManager::CGameTaskManager is literal actor 0. No registry creation.
#include "stock_quest_witness.hpp"
#include "stock_quest_events.hpp"
#include "alife_graph_registry.h"
#include "alife_registry_container.h"
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include "ground_loot_transport.hpp"
#include "checkpoint_transport.hpp"
#include "ordinary_load.hpp"
#include "dropin_authority_transport.hpp"
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "native_quest_marker_capture.hpp"
#endif
namespace oxrmp::stock_quest {
thread_local bool owner_frame=false;
// The passive observer and stock dialogue witness use the same local host
// authority. No manufactured dialogue caller is needed for journal refresh.
static std::optional<Context> canonical_context(){
    if(!owner_frame||!native::session_ready()||!native::is_host()||!native::shared_campaign()||
        runtime::campaign_actions_blocked()||native::ordinary_host_pending()||!g_pGameLevel||!g_pGameLevel->bReady||!g_actor||g_actor!=Actor()||
        !g_actor->getReady()||g_actor->getDestroy()||!g_actor->g_Alive()||g_actor->ID()!=0||
        !native::ground_generation()||!g_ai_space||!ai().get_alife())return {};
    const auto* sim=ai().get_alife();const auto* actor=sim->graph().actor();const auto* graph=ai().get_game_graph();
    if(!actor||!graph||actor->ID!=g_actor->ID()||!graph->valid_vertex_id(actor->m_tGraphID)||
       !Level().Server||Level().Server->ID_to_entity(actor->ID)!=actor||sim->objects().object(actor->ID,true)!=actor||
       Level().Objects.net_Find(g_actor->ID())!=g_actor)return {};
    const auto level_id=native::campaign_level();const auto& levels=graph->header().levels();
    const auto level=levels.find(graph->vertex(actor->m_tGraphID)->level_id());
    if(level==levels.end()||level->second.name()!=g_pGameLevel->name()||!g_pGameLevel->name().size()||
        campaign_level_id(std::string("openxray16:")+g_pGameLevel->name().c_str())!=level_id)return {};
    const auto world=campaign_world::capture();const auto manifest=native::campaign_manifest();
    const auto colon=manifest.rfind(':');
    if(!world.valid()||colon==std::string::npos||party_profile::manifest(world,manifest.substr(colon+1))!=manifest)return {};
    const auto& registry=sim->registry(static_cast<CGameTaskRegistry*>(nullptr));
    Context c{world,native::connection_epoch(),level_id,native::ground_generation(),g_actor,&registry};
    return c.valid()?std::optional<Context>{c}:std::nullopt;
}
std::optional<Context> context(const Caller& who)noexcept{
    try{
        if(!who.valid())return {};
        auto c=canonical_context();if(!c||who.choice.level!=c->level)return {};
        if(who.peer!=1){
            // A guest may not invoke the stock task manager while its actor-0
            // owner is missing or while the manager still refers to its old
            // debug/no-ALife vector. Never initialize a cache for validation.
            const auto peers=native::sync_members();if(std::find(peers.begin(),peers.end(),who.peer)==peers.end())return {};
            const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
            const auto* entry=owner_rows(registry);
            if(!entry||Level().GameTaskManager().OXRMP_TaskRows()!=entry)return {};
        }
        return c;
    }catch(...){return {};}
}
std::optional<View> current(const Caller& who)noexcept{
    try{
        const auto c=context(who);if(!c)return {};
        const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
        const auto* entry=owner_rows(registry);
        auto& m=Level().GameTaskManager();
        if(m.OXRMP_TaskRows()!=entry)return {}; // rejects independent fallback, including absent actor-0 row
        return capture_registry(*c,registry,[&](const vGameTasks& rows)->std::optional<JournalBook>{
            return journal_runtime::read_book(m,rows,dialogue_hud::russian());
        });
    }catch(...){return {};}
}
bool refresh_canonical_journal()noexcept{
    // All checks happen on the current owner frame; stock postcommit hints
    // never grant authority, identify a participant, or carry a task ID.
    auto& hints=events::owner();
    const auto unavailable=[&]()noexcept{hints.clear();native::invalidate_journal_observation();return false;};
    try{
        auto c=canonical_context();const auto publication=native::canonical_journal_scope();
        if(!c||!publication||publication->connection!=c->epoch||publication->level!=c->level||publication->generation!=c->generation)return unavailable();
        const auto& registry=ai().alife().registry(static_cast<CGameTaskRegistry*>(nullptr));
        auto& m=Level().GameTaskManager();
        const auto* rows=m.OXRMP_TaskRows();
        auto book=capture_observation(registry,rows,[&](const vGameTasks& list){return journal_runtime::read_book(m,list,dialogue_hud::russian());});
        std::optional<native_quest_markers::Source> markers;
#if defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
        if(book&&rows)try{markers=capture_quest_markers(*rows,*book);}catch(...){markers.reset();}
#endif
        const auto after=canonical_context();
        if(!book||!after||!(*after==*c)||&Level().GameTaskManager()!=&m||m.OXRMP_TaskRows()!=rows||owner_rows(registry)!=rows)return unavailable();
        // This is the only gameplay route allowed to emit a staged drop-in
        // offer. The stamp was captured before reading the native registry;
        // an intervening stage/fence (even the same save) cannot use it.
        if(!native::observe_canonical_journal(*publication,std::move(*book)))return unavailable();
        native::observe_canonical_quest_markers(*publication,markers);
        hints.arm({c->epoch,c->level,c->generation,c->registry,&m});
        return true;
    }catch(...){return unavailable();}
}
bool publish(const Proof& p)noexcept{
    try{
        auto current_scope=context(p.caller);if(!current_scope||!(*current_scope==p.context))return false;
        auto matches=[&]{const auto canonical=native::journal();return canonical&&canonical->epoch==p.context.generation&&
            canonical->revision&&!canonical->omitted&&canonical->rows==p.journal.rows;};
        if(matches())return true;
        native::observe_journal(p.journal); // one complete edition; receivers swap atomically
        return matches();
    }catch(...){return false;} // never retry the stock operation

}
}
