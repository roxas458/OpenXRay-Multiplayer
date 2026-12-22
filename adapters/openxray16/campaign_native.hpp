#pragma once
#include "campaign_capture.hpp"
#include "bridge.hpp"
#include "GameTask.h"
#include "GametaskManager.h"
#include "Actor.h"
#include "entity_alive.h"
#include "Level.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "xrEngine/GameFont.h"
#include <atomic>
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
    bool initialized=false,enabled=false;
    Clock::time_point next{},start{};
    campaign_view::AgentSlots agents;
    campaign_view::Labels sections,tasks;
    std::map<Occurrence,std::uint64_t> quest_ids;
    std::size_t xml_offset=0;
};
inline State& state() { static State s;return s; }
inline std::shared_ptr<const campaign_view::Lines>& display() {
    static std::shared_ptr<const campaign_view::Lines> lines;return lines;
}
inline void clear() {
    auto& s=state(); if(!s.initialized) return;
    s=State{}; std::atomic_store(&display(),std::shared_ptr<const campaign_view::Lines>{});
}
// May run between observations. Never hold a game pointer or publish a packet
// from net_Destroy; flag the slot before the engine can recycle its numeric ID.
inline void destroyed(std::uint16_t local) noexcept {
    auto& slots=state().agents.slots;
    const auto it=slots.find(local); if(it!=slots.end()) { it->second.life=AgentLife::retired; it->second.health=0; }
}
using StoryLabels=std::map<campaign_view::StoryKey,std::string>;
inline void collect_agents(State& s,CActor& actor,bool host,StoryLabels& stories) {
    auto submit=[](const AgentState& a){native::observe_agent(a);};
    for(auto it=s.agents.slots.begin();it!=s.agents.slots.end();) {
        if(it->second.life!=AgentLife::retired) {++it;continue;}
        const auto id=it++->first; s.agents.remove(id,submit);
    }
    auto& objects=g_pGameLevel->Objects;
    const u32 count=objects.o_count();
    if(count>8192) return; // incomplete scans must not infer mass retirement
    std::set<std::uint16_t> present;
    for(u32 i=0;i<count;++i) {
        auto* obj=smart_cast<CGameObject*>(objects.o_get_by_iterator(i));
        if(!obj || obj->getDestroy() || obj==&actor) continue;
        AgentState a;
        if(obj->cast_stalker()) a.kind=AgentKind::stalker;
        else if(obj->cast_base_monster()) a.kind=AgentKind::mutant;
        else continue;
        const auto local=obj->ID(); present.insert(local);
        if(!obj->getReady()) continue;
        auto* living=obj->cast_entity_alive(); if(!living) continue;
        a.level=s.level; a.section=s.sections.learn(obj->cNameSect().c_str()); a.story=obj->story_id();
        if(!a.section) continue;
        if(a.story!=UINT32_MAX) {
            const auto name=obj->cName(); const char* text=name.c_str();
            // Require one local object matching level, story, kind and section;
            // an ambiguous duplicate cannot contribute a display name.
            const auto key=campaign_view::story_key(a);
            auto ins=stories.emplace(key,(text && section_id(text))?std::string(text).substr(0,42):std::string{});
            if(!ins.second) ins.first->second.clear();
        }
        if(!host) continue; // NO receiver-side AI writes, damage or simulation
        const auto& p=obj->Position(); const auto& k=obj->XFORM().k;
        if(!g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(p) ||
           !campaign_view::pose(p.x,p.y,p.z,k.x,k.z,living->GetfHealth(),a)) continue;
        a.hostile_to_host=a.life==AgentLife::alive && actor.g_Alive() && actor.monster_community && living->monster_community && living->is_relation_enemy(&actor);
        if(s.agents.assign(local,a,submit)) submit(a);
    }
    if(host) for(auto it=s.agents.slots.begin();it!=s.agents.slots.end();) {
        const auto local=it++->first; if(!present.count(local)) s.agents.remove(local,submit);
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
        const char* flag=std::getenv("OXRMP_CAMPAIGN_SYNC"); s.enabled=flag && std::strcmp(flag,"1")==0;
    }
    const auto now=Clock::now(); if(!s.enabled || now<s.next) return;
    s.next=now+std::chrono::milliseconds(250);
    const bool host=native::is_host(); StoryLabels stories; collect_agents(s,actor,host,stories); collect_tasks(s,host);
    const auto& p=actor.Position();
    if(!g_pGameLevel->ObjectSpace.GetBoundingVolume().contains(p)) {
        std::atomic_store(&display(),std::shared_ptr<const campaign_view::Lines>{}); return;
    }
    const auto page=static_cast<unsigned>(std::chrono::duration_cast<std::chrono::seconds>(now-s.start).count()/6);
    auto rows=campaign_view::panel(host,native::agent_snapshots(),native::quest_snapshots(),s.level,s.sections,s.tasks,stories,{p.x,p.y,p.z},page);
    auto output=std::make_shared<const campaign_view::Lines>(std::move(rows)); std::atomic_store(&display(),output);
}
inline void draw() {
    // Render reads an immutable snapshot, not Level().Objects or the ENet endpoint.
    const auto rows=std::atomic_load(&display()); if(!rows || rows->empty()) return;
    auto* font=UI().Font().pFontLetterica16Russian; if(!font) return;
    const auto old=font->GetColor(); font->SetColor(0xffe2e8cc);
    const float h=std::max(12.f,font->CurrentHeight_());
    float y=Device.dwHeight*0.16f; const float x=Device.dwWidth*0.50f;
    for(const auto& row:*rows) {font->Out(x,y,"%s",row.c_str()); y+=h;}
    font->SetColor(old);
}
}
