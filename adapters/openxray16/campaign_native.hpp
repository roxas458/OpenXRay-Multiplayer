#pragma once
#include "campaign_capture.hpp"
#include "host_agent_source.hpp"
#include "ai/monsters/bloodsucker/bloodsucker.h"
#include "visual_overlay_native.hpp"
#include "stock_host_animation_native.hpp"
#include "stock_gadget_native.hpp"
#include "corpse_capture_native.hpp"
#include "native_death_capture.hpp"
#include "native_world_props_capture.hpp"
#include "oxrmp/npc_scene.hpp"
#include "shared_quest_panel.hpp"
#include "host_field.hpp"
#include "npc_community_native.hpp"
#include "registry_origin_hooks.hpp"
#include "registry_origin_lifecycle.hpp"
#include "dialogue_transport.hpp"
#include "ground_loot_transport.hpp"
#include "bridge.hpp"
#include "GameTask.h"
#include "GametaskManager.h"
#include "Actor.h"
#include "Inventory.h"
#include "entity_alive.h"
#include "Level.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "xrEngine/GameFont.h"
#include "xrEngine/IGame_Persistent.h"
#include "oxrmp/snapshot_slot.hpp"
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>

namespace oxrmp::campaign_native {
using Clock=std::chrono::steady_clock;
using Occurrence=std::pair<std::string,std::uint64_t>;
struct State {
    std::uint64_t epoch=0,level=0;
    bool initialized=false,enabled=false,panel_enabled=false,local_scan_complete=false;
    Clock::time_point next{},next_tasks{},next_view{},start{},last_error{};
    std::vector<host_identity::Local> local_stories;
    std::size_t baseline_matches=0;
    bool marker_enabled=true,russian=false;
    campaign_view::AgentSlots agents;
    corpse_pose::Settled corpse_settled;
    campaign_view::Labels sections,tasks;
    std::map<Occurrence,std::uint64_t> quest_ids;
    std::size_t xml_offset=0;
};
inline State& state() { static State s;return s; }
inline SnapshotSlot<campaign_view::Lines>& display() {
    static SnapshotSlot<campaign_view::Lines> lines;return lines;
}
inline void clear() {
    auto& s=state(); if(!s.initialized) return;
    s=State{}; display().store({}); host_field::clear();
}
// May run between observations. Never hold a game pointer or publish a packet
// from net_Destroy; flag the slot before the engine can recycle its numeric ID.
inline void destroyed(std::uint16_t local) noexcept {
    origin::scene_gone(local);
    native_world_props::forget(local);
    host_field::forget(local);
    auto& locals=state().local_stories;locals.erase(std::remove_if(locals.begin(),locals.end(),[local](const auto& l){return l.local==local;}),locals.end());
    auto& slots=state().agents.slots;
    const auto it=slots.find(local); if(it!=slots.end()) {
        it->second.life=AgentLife::retired; it->second.health=0;state().local_scan_complete=false;
    }
}
// The actual renderer may suppress a live canonical NPC. Its identity stays
// alive; only the separate render model, animation and corpse projection is
// absent. Bloodsucker uses an additional stock render predicate, not a
// guessed visibility radius or its desired (possibly not yet applied) state.
inline bool visible_model(CGameObject& obj){
    if(!obj.getVisible()||!obj.Visual())return false;
    if(auto* blood=dynamic_cast<CAI_Bloodsucker*>(&obj))return blood->OXRMP_StockModelVisible();
    return true;
}
inline void collect_agents(State& s,CActor& actor,bool host) {
    auto submit=[](const AgentState& a){native::observe_agent(a);};
    for(auto it=s.agents.slots.begin();it!=s.agents.slots.end();) {
        if(it->second.life!=AgentLife::retired) {++it;continue;}
        const auto id=it++->first; s.agents.remove(id,submit);
    }
    auto& objects=g_pGameLevel->Objects;
    s.local_stories.clear();
    const auto origin_scope=origin::current_scope();
    std::size_t origin_matches=0;
    const u32 count=objects.o_count();
    s.local_scan_complete=false;
    const bool shared=native::shared_campaign();
    if(host&&shared&&native::capture_native_world_props()){
        native_world_props::VisibleIds visible;
        const auto props=native_world_props::collect(actor,s.epoch,native::ground_generation(),native::world_props_interests(),visible);
        native::publish_native_world_props(bool(props),props?*props:native_world_props::Rows{},std::move(visible));
    }
    if(host&&shared&&native::capture_checkpoint_native_artifacts()){
        native_world_props::VisibleIds visible;
        const auto actual=native_world_props::collect(actor,s.epoch,native::ground_generation(),
            native::checkpoint_native_artifact_interests(),visible,true); // actual visible stock artifacts, loose Echo and outfit meshes only
        native::publish_checkpoint_native_artifacts(bool(actual),actual?*actual:native_world_props::Rows{},visible);
    }
    const bool remote_scene=host&&shared&&native::capture_checkpoint_native_scene();
    if(count>8192){if(host&&shared){native::publish_agent_scan(false,{});if(remote_scene)native::publish_checkpoint_native_scene(false,{},{});if(native::capture_npc_models()){native::publish_npc_models({});native::publish_npc_camera(std::nullopt);}if(native::capture_npc_host())native::publish_npc_host(std::nullopt);if(native::capture_visual_overlay())native::publish_visual_overlay({});if(native::capture_corpse_scene())native::publish_corpse_scene({});}s.corpse_settled.clear();return;}
    bool complete=true;
    agent_roster::List roster;
    const bool legacy_render_scan=host&&shared&&native::capture_npc_models();
    const bool render_scan=legacy_render_scan||remote_scene;
    std::optional<npc_scene::HostActor> remote_host;
    party_gait::HostAnimation remote_host_animation{};party_gadget::Host remote_host_gadgets{};
    std::map<std::uint64_t,std::uint64_t> models;
    native_npc_identity::Communities npc_communities;
    const auto community_catalogue=remote_scene?npc_community_native::installed_catalogue():std::nullopt;
    const bool legacy_animation_scan=host&&shared&&native::capture_visual_overlay();
    const bool animation_scan=legacy_animation_scan||(remote_scene&&native::capture_checkpoint_native_scene_details());
    std::vector<visual_overlay::Row> observed_actions;
    const bool remote_death=remote_scene&&native::capture_checkpoint_native_death();
    const bool legacy_corpse_scan=host&&shared&&native::capture_corpse_scene();
    const bool corpse_scan=legacy_corpse_scan||remote_death;
    remote_live_scene::NativeDeathSamples observed_death;
    corpse_pose::Rows settled_corpses;
    struct CorpseCandidate{std::uint16_t local{};CGameObject* object{};std::uint64_t model{};corpse_pose::Position root{};};
    std::map<std::uint64_t,CorpseCandidate> corpse_candidates;
    if(!corpse_scan)s.corpse_settled.clear();


    if(legacy_render_scan){
        // This is a read-only view of the actual story actor camera, not an
        // arbitrary peer-supplied point, freelook or independently spawned actor.
        std::optional<npc_scene::Camera> shot;
        const auto& p=Device.vCameraPosition;const auto& d=Device.vCameraDirection;
        if(Level().CurrentViewEntity()==&actor&&actor.g_Alive()&&
           Level().ObjectSpace.GetBoundingVolume().contains(p)&&p.distance_to_sqr(actor.Position())<=256.f&&
           !g_pGamePersistent->IsMainMenuActive())
            shot=npc_scene::capture_camera({p.x,p.y,p.z},{d.x,d.y,d.z});
        native::publish_npc_camera(std::move(shot));
    }
    const bool legacy_host_scan=host&&shared&&native::capture_npc_host();
    if(legacy_host_scan||remote_scene){
        // Actual native story actor visual; do not put the singleton into the
        // A-Life incarnation roster or CObjectList on the other process.
        std::optional<npc_scene::HostActor> shot;
        const auto& p=actor.Position();const auto& k=actor.XFORM().k;
        if(actor.getReady()&&!actor.getDestroy()&&actor.g_Alive()&&actor.Visual()&&
           Level().ObjectSpace.GetBoundingVolume().contains(p)&&!g_pGamePersistent->IsMainMenuActive()){
            const auto visual=actor.inventory().ItemFromSlot(OUTFIT_SLOT)?actor.cNameVisual():actor.GetDefaultVisualOutfit();
            if(visual.c_str())shot=npc_scene::capture_host(visual.c_str(),{p.x,p.y,p.z},{k.x,k.y,k.z});
        }
        if(animation_scan&&shot)if(const auto row=visual_overlay::observe(actor,{0,shot->model,0,0,shot->cm,shot->yaw},true))
            observed_actions.push_back(*row);
        if(remote_scene){remote_host=shot;if(shot){remote_host_animation=stock_host_animation::observe(actor,*shot);remote_host_gadgets=stock_gadget_native::observe(actor,*shot);}}
        if(legacy_host_scan)native::publish_npc_host(std::move(shot));
    }
    const auto source=host&&shared?HostAgentSource::bind(actor):std::nullopt;
    if(host&&shared&&!source)complete=false;
    campaign_view::HostCensus<CGameObject*> census;
    std::map<std::uint16_t,campaign_view::NativeBirth> admitted;
    auto publish=[&](CGameObject* obj,const AgentState& a){
        submit(a);
        if(shared)roster.emplace_back(a.id,a.life);
        if((render_scan||animation_scan||corpse_scan)&&visible_model(*obj)){
            auto name=obj->cNameVisual();
            if(name.c_str()){
                const auto mesh=npc_scene::model(name.c_str());const auto id=model_id(mesh);
                if(id&&render_scan&&a.life==AgentLife::alive){
                    models.emplace(a.id,id);
                    if(remote_scene&&a.kind==AgentKind::stalker&&community_catalogue){
                        const auto community=npc_community_native::capture(*obj,*community_catalogue);
                        if(community)npc_communities.emplace(a.id,community);
                    }
                }
                if(id&&animation_scan&&a.life!=AgentLife::retired){
                    // This row is derived from the exact complete native scan,
                    // never from a guest's action or attempted game input.
                    if(const auto row=visual_overlay::observe(*obj,{a.id,id,0,0,a.position,a.yaw},a.life==AgentLife::alive))
                        observed_actions.push_back(*row);
                }
                if(id&&remote_death&&a.life==AgentLife::dead)
                    if(auto sample=remote_live_scene::native_death::observe(*obj,a,id))observed_death.push_back(std::move(*sample));
                if(id&&corpse_scan&&a.life==AgentLife::dead&&corpse_pose::sleeping_shell(*obj))
                    corpse_candidates.emplace(a.id,CorpseCandidate{obj->ID(),obj,id,a.position});
            }
        }
    };
    std::set<std::uint16_t> present;
    for(u32 i=0;i<count;++i) {
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(i));
        if(!obj || obj->getDestroy() || obj==&actor) continue;
        AgentState a;
        if(obj->cast_stalker()) a.kind=AgentKind::stalker;
        else if(obj->cast_base_monster()) a.kind=AgentKind::mutant;
        else continue;
        const auto local=obj->ID();
        if(local==UINT16_MAX||objects.net_Find(local)!=obj||!present.insert(local).second){complete=false;continue;}
        if(!obj->getReady()){complete=false;continue;}
        auto* living=obj->cast_entity_alive(); if(!living){complete=false;continue;}
        a.level=s.level; a.section=s.sections.learn(obj->cNameSect().c_str()); a.story=obj->story_id();
        if(!a.section){complete=false;continue;}
        if(origin_scope && a.story==UINT32_MAX && origin::inspect(*origin_scope,*obj))++origin_matches;
        if(!host) {
            if(a.story!=UINT32_MAX) s.local_stories.push_back({local,campaign_view::story_key(a),living->g_Alive()?AgentLife::alive:AgentLife::dead});
            continue; // An independent A-Life is never overwritten by a name or coordinate.
        }
        if(a.kind==AgentKind::stalker){
            a.name=host_field::capture_name(*obj,s.russian);
            if(!a.name.empty()&&(!valid_dialogue_label(a.name,64)||a.name.find("%c[")!=std::string::npos))a.name.clear();
        }
        const auto& p=obj->Position(); const auto& k=obj->XFORM().k;
        if(!g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(p) ||
           !campaign_view::pose(p.x,p.y,p.z,k.x,k.z,living->GetfHealth(),a)){complete=false;continue;}
        a.hostile_to_host=a.life==AgentLife::alive && actor.g_Alive() && actor.monster_community && living->monster_community && living->is_relation_enemy(&actor);
        if(host&&shared) {
            const auto birth=source?source->birth(*obj,a.kind==AgentKind::stalker):std::nullopt;
            if(!birth||!admitted.emplace(local,*birth).second||!census.add(local,std::move(a),obj,birth))complete=false;
        }else if(s.agents.assign(local,a,submit))publish(obj,a);
        else complete=false;
    }
    if(host&&shared){
        // Complete means both the actual native scene and the source's
        // canonical online server/ALife membership, including exact births,
        // agree. Never retire unseen rows or allocate a prefix when the
        // original game is still processing creation/death/online switching.
        complete=complete&&source&&source->reverse_matches(admitted);
        complete=census.commit(complete,s.agents,submit,publish);
    }
    if(host&&!shared) for(auto it=s.agents.slots.begin();it!=s.agents.slots.end();) {
        const auto local=it++->first; if(!present.count(local)) s.agents.remove(local,submit);
    }
    if(s.baseline_matches!=origin_matches){
        s.baseline_matches=origin_matches;
        Msg("OXRMP: same-image provenance preflight: %u non-story agents, no AI/transform/health write",unsigned(origin_matches));
    }
    s.local_scan_complete=complete;
    const bool published=host&&shared&&native::publish_agent_scan(complete,std::move(roster));
    if(legacy_render_scan)native::publish_npc_models(models);
    if(corpse_scan){
        if(!complete){s.corpse_settled.clear();if(legacy_corpse_scan)native::publish_corpse_scene({});}
        else{
            // The complete bidirectional census proved the exact native
            // identities above. Rank cheap eligible roots for EACH current
            // actual recipient, then reborrow only that bounded union for
            // the expensive exact sleeping skeletal/physics pose readback.
            auto interests=native::corpse_scene_interests();
            if(remote_death)for(const auto& center:native::checkpoint_native_death_interests())
                if(interests.size()<bootstrap::max_guests&&std::find(interests.begin(),interests.end(),center)==interests.end())
                    interests.push_back(center);
            std::vector<corpse_pose::SourceCandidate> candidates;candidates.reserve(corpse_candidates.size());
            for(const auto& [id,c]:corpse_candidates)candidates.push_back({id,c.root});
            corpse_pose::Rows observed_corpses;
            for(const auto id:corpse_pose::source_ids(candidates,interests)){
                const auto& candidate=corpse_candidates.at(id);
                auto* obj=smart_cast<CGameObject*>(objects.net_Find(candidate.local));
                const auto current=s.agents.slots.find(candidate.local);
                if(!obj||obj!=candidate.object||!visible_model(*obj)||current==s.agents.slots.end()||
                   current->second.id!=id||current->second.life!=AgentLife::dead||current->second.position!=candidate.root)continue;
                const auto visual=obj->cNameVisual();const auto model=model_id(npc_scene::model(visual.c_str()?visual.c_str():""));
                if(model!=candidate.model)continue;
                if(auto row=corpse_pose::observe(*obj,id,model,candidate.root))observed_corpses.push_back(std::move(*row));
            }
            settled_corpses=s.corpse_settled.observe(std::move(observed_corpses),Clock::now());
            if(legacy_corpse_scan)native::publish_corpse_scene(settled_corpses);
        }
    }
    // Same exact census/pose generation for OY and finite OF death rows;
    // no stale corpse prefix is sampled after the canonical roster changes.
    if(remote_scene)native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets,npc_communities);
    if(legacy_animation_scan){
        // The old native OV9 path keeps its existing bounded projection.
        native::publish_visual_overlay(std::move(observed_actions));
    }
}
inline void collect_tasks(State& s,bool host) {
    auto& manager=Level().GameTaskManager(); // constructed for a loaded non-dedicated CLevel
    learn_xml_tasks(manager.m_gameTaskXml,s.tasks,s.xml_offset);
    auto& list=manager.GetGameTasks(); if(list.size()>4096) return;
    std::map<Occurrence,const CGameTask*> observed;
    for(const auto& item:list) {
        const auto* t=item.game_task; if(!t || !item.task_id.c_str() || item.task_id!=t->m_ID) continue;
        const auto key=s.tasks.learn(t->m_ID.c_str()); if(!host || !key) continue;
        auto ins=observed.emplace(Occurrence{t->m_ID.c_str(),t->m_ReceiveTime},t);
        if(!ins.second) ins.first->second=nullptr; // ambiguous repeat in the same game tick
    }
    // A mature save can have hundreds of historical tasks. Admit active tasks first.
    for(bool active : {true,false}) for(const auto& entry:observed) {
        if(!entry.second || !entry.second->GetObjectivesCount(false) || (entry.second->ObjectiveState(0)==eTaskStateInProgress)!=active) continue;
        QuestState q; q.task=s.tasks.learn(entry.first.first.c_str());
        if(!q.task || !read_task(*entry.second,q)) continue;
        auto it=s.quest_ids.find(entry.first);
        if(it==s.quest_ids.end()) {
            if(s.quest_ids.size()>=max_campaign_quests) continue;
            it=s.quest_ids.emplace(entry.first,s.quest_ids.size()+1).first;
        }
        q.id=it->second; native::observe_quest(q);
    }
}
inline void update(CActor& actor) {
    const auto epoch=native::connection_epoch(); const auto level=native::campaign_level(); auto& s=state();
    if(!level || !native::session_ready() || !g_pGameLevel) {clear();return;}
    if(!s.initialized || s.level!=level || s.epoch!=epoch) {
        clear(); s.initialized=true; s.level=level; s.epoch=epoch; s.start=Clock::now();
        const char* flag=std::getenv("OXRMP_CAMPAIGN_SYNC"); s.panel_enabled=flag && std::strcmp(flag,"1")==0; s.enabled=native::shared_campaign()||s.panel_enabled||native::talk_enabled();
        s.russian=dialogue_hud::russian();const char* markers=std::getenv("OXRMP_HOST_MARKERS");
        s.marker_enabled=!markers || std::strcmp(markers,"0")!=0;
    }
    const auto now=Clock::now(); if(!s.enabled&&!native::shared_campaign()) return;
    const bool host=native::is_host();
    if(now>=s.next) { collect_agents(s,actor,host); s.next=now+std::chrono::milliseconds(host?100:250); }
    if(!host && now>=s.next_view) {
        host_field::publish(s.local_stories,native::agent_snapshots(),native::agent_presentations(),level,s.russian,actor,s.marker_enabled,native::shared_campaign(),s.local_scan_complete&&native::agent_scan_verified());
        s.next_view=now+std::chrono::milliseconds(50);
    }
    if(now<s.next_tasks)return;
    const bool shared=native::shared_campaign();
    if(!shared) collect_tasks(s,host);
    s.next_tasks=now+std::chrono::milliseconds(250);
    if(!s.panel_enabled)return;
    const auto& p=actor.Position();
    if(!g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(p)) {
        display().store({}); return;
    }
    const auto page=static_cast<unsigned>(std::chrono::duration_cast<std::chrono::seconds>(now-s.start).count()/6);
    auto rows=campaign_view::panel(host,native::agent_snapshots(),shared?std::vector<QuestState>{}:native::quest_snapshots(),s.level,s.sections,s.tasks,{p.x,p.y,p.z},page,!shared);
    display().store(std::make_shared<const campaign_view::Lines>(std::move(rows)));
}
inline void draw() {
    // Render reads an immutable snapshot, not Level().Objects or the ENet endpoint.
    const auto rows=display().load(); if(!rows || rows->empty()) return;
    auto* font=UI().Font().pFontLetterica16Russian; if(!font) return;
    const auto old=font->GetColor(); font->SetColor(0xffe2e8cc);
    const float h=std::max(12.f,font->CurrentHeight_());
    float y=Device.dwHeight*0.16f; const float x=Device.dwWidth*0.50f;
    const bool ru=dialogue_hud::russian();
    auto paint=[&](const auto& lines){for(const auto& row:lines){auto printable=dialogue_view::for_font(row,font->IsMultibyte(),ru);font->Out(x,y,"%s",printable.c_str());y+=h;}};
    paint(*rows);
    if(auto quest=shared_quest_panel::local().lines())paint(*quest);
    font->SetColor(old);
}
}
