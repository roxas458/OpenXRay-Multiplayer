#pragma once
#include "oxrmp/ranked_prefix.hpp"
// Owner-thread native bookkeeping; never serialize a campaign object pointer or its local u16 ID.
#include "oxrmp/campaign.hpp"
#include "oxrmp/equipment.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace oxrmp::campaign_view {
using Lines=std::vector<std::string>;
// Owner-local numeric identity only. Never dereference these values or put
// them on a wire. The ordinary net_Destroy hook independently retires a
// reused same-frame address; the actual native spawn frame distinguishes a
// new scene object from an unchanged live CSE.
struct NativeBirth {
    std::uintptr_t object{},entity{};std::uint64_t factory{};std::uint32_t spawned{};
    bool valid()const noexcept{return object&&entity&&factory;}
    bool operator==(const NativeBirth& b)const noexcept{return object==b.object&&entity==b.entity&&factory==b.factory&&spawned==b.spawned;}
};
struct AgentSlots {
    std::map<std::uint16_t,AgentState> slots;
    std::map<std::uint16_t,NativeBirth> births;
    std::uint64_t issued=0;
    std::array<bool,max_campaign_agents> occupied{};
    template<class Retire> void remove(std::uint16_t local,Retire retire) {
        auto it=slots.find(local); if(it==slots.end()) return;
        auto final=it->second; final.life=AgentLife::retired; final.health=0;
        retire(final); occupied[campaign_agent_slot(final.id)]=false; births.erase(local);slots.erase(it);
    }
    static bool same_lifetime(const AgentState& old,const AgentState& current) {
        return old.life!=AgentLife::retired&&old.section==current.section&&old.kind==current.kind&&
            old.story==current.story&&old.level==current.level&&!(old.life==AgentLife::dead&&current.life==AgentLife::alive);
    }
    bool same_birth(std::uint16_t local,const std::optional<NativeBirth>& witness)const {
        const auto i=births.find(local);
        return witness?i!=births.end()&&i->second==*witness:i==births.end();
    }
    template<class Retire> bool assign(std::uint16_t local,AgentState& sample,Retire retire,std::optional<NativeBirth> birth={}) {
        if(birth&&!birth->valid())return false;
        auto it=slots.find(local);
        const bool replacing=it!=slots.end()&&(!same_lifetime(it->second,sample)||!same_birth(local,birth));
        if(it!=slots.end()&&!replacing) sample.id=it->second.id;
        else {
            if(!replacing&&slots.size()>=max_campaign_agents)return false;
            // Allocate fully before retirement. If this level session ever
            // exhausts its packed token domain, keep prior native identity
            // and its slot intact; a partial cohort cannot claim completeness.
            const auto replace_slot=replacing?campaign_agent_slot(it->second.id):max_campaign_agents;
            auto next=issued;
            do {
                if(next>=max_campaign_agent_token)return false;
                ++next;
            } while(occupied[campaign_agent_slot(next)]&&campaign_agent_slot(next)!=replace_slot);
            if(replacing)remove(local,retire);
            issued=next;sample.id=next;occupied[campaign_agent_slot(next)]=true;
        }
        slots[local]=sample;if(birth)births[local]=*birth; return true;
    }
};
// A single owner-thread traversal. Native objects in Source are borrowed only
// until commit returns, never retained in AgentSlots or a network payload.
// A partially streamed/spawning object cannot manufacture a complete roster.
template<class Source> class HostCensus {
    struct Entry {AgentState sample;Source source;std::optional<NativeBirth> birth;};
    std::map<std::uint16_t,Entry> rows_;
    std::set<std::uint32_t> story_ids_; // native story registry permits exactly one CSE per valid story ID
    bool valid_=true;
public:
    bool add(std::uint16_t local,AgentState sample,Source source,std::optional<NativeBirth> birth={}) {
        if(!valid_||local==UINT16_MAX||rows_.size()>=max_campaign_agents||
           sample.id||sample.revision||sample.life==AgentLife::retired||(birth&&!birth->valid()))return valid_=false;
        // The lifetime allocator owns both numbers; validate the captured
        // fields before either one is issued or any observer is notified.
        sample.id=sample.revision=1;
        if(!valid_agent(sample))return valid_=false;
        sample.id=sample.revision=0;
        // Reject named duplicates across different local IDs, sections or
        // life states before committing any prefix. Anonymous NPCs retain
        // independent incarnation identities; the invalid story ID is not a key.
        if(sample.story!=UINT32_MAX&&!story_ids_.insert(sample.story).second)return valid_=false;
        if(!rows_.emplace(local,Entry{std::move(sample),source,birth}).second)return valid_=false;
        return true;
    }
    template<class Retire,class Sample> bool commit(bool full,AgentSlots& owner,Retire retire,Sample publish) {
        if(!full||!valid_)return false;
        bool same=rows_.size()==owner.slots.size();
        if(same)for(const auto& [id,r]:rows_){
            const auto prior=owner.slots.find(id);
            if(prior==owner.slots.end()||(!AgentSlots::same_lifetime(prior->second,r.sample)||!owner.same_birth(id,r.birth))){same=false;break;}
        }
        if(!same){
            // Only a birth, retirement or lifetime change needs a copy.
            // Free departed slots first even when all online slots are occupied.
            auto next=owner;std::vector<AgentState> retired;
            auto stage=[&](const AgentState& a){retired.push_back(a);};
            for(auto it=next.slots.begin();it!=next.slots.end();){
                const auto local=it++->first;
                if(!rows_.count(local))next.remove(local,stage);
            }
            for(auto& [id,r]:rows_)if(!next.assign(id,r.sample,stage,r.birth))return false;
            owner=std::move(next);for(const auto& a:retired)retire(a);
        } else {
            for(auto& [id,r]:rows_){auto& old=owner.slots.at(id);r.sample.id=old.id;old=r.sample;}
        }
        // Unchanged actual positions are still real liveness observations.
        for(const auto& kv:rows_)publish(kv.second.source,kv.second.sample);
        return true;
    }
};
// Content labels come only from this installation. Never bind two spellings to
// the same hash, even if a mod uses case-sensitive native quest identifiers.
class Labels {
    std::map<std::uint64_t,std::string> labels_;
public:
    std::uint64_t learn(const char* raw) {
        if(!raw) return 0;
        const auto key=section_id(raw); if(!key) return 0;
        auto it=labels_.find(key);
        if(it==labels_.end()) { if(labels_.size()<2048) labels_.emplace(key,raw); else return 0; }
        else if(it->second!=raw) { it->second.clear(); return 0; }
        return key;
    }
    std::string get(std::uint64_t key) const {
        auto it=labels_.find(key); return it==labels_.end()?std::string{}:it->second.substr(0,42);
    }
};
inline bool pose(float x,float y,float z,float forward_x,float forward_z,float health,AgentState& out) {
    const float p[]={x,y,z};
    if(!std::isfinite(health) || !std::isfinite(forward_x) || !std::isfinite(forward_z)) return false;
    for(std::size_t i=0;i<3;++i) {
        if(!std::isfinite(p[i]) || std::abs(p[i])>1000000.f) return false;
        out.position[i]=static_cast<std::int32_t>(std::lround(static_cast<double>(p[i])*100.));
    }
    out.yaw=static_cast<std::int16_t>(std::lround(std::atan2(double(forward_x),double(forward_z))*18000./3.14159265358979323846));
    out.life=health>0.f?AgentLife::alive:AgentLife::dead;
    out.health=health>0.f?static_cast<std::uint16_t>(std::max(1L,std::lround(std::min(1.f,health)*1000.f))):0;
    return true;
}
inline const char* phase(QuestPhase s) { return s==QuestPhase::active?"active":s==QuestPhase::completed?"done":"failed"; }
using StoryKey=std::tuple<std::uint64_t,std::uint32_t,AgentKind,std::uint64_t>;
inline StoryKey story_key(const AgentState& a) { return {a.level,a.story,a.kind,a.section}; }
inline Lines panel(bool host,const std::vector<AgentState>& agents,const std::vector<QuestState>& quests,
                   std::uint64_t level,const Labels& sections,const Labels& tasks,
                   const std::array<float,3>& viewer,unsigned page,bool legacy_tasks=true) {
    if(legacy_tasks && !host && agents.empty() && quests.empty()) return {"OXRMP | HOST CAMPAIGN (read-only)","No host records received. Enable -CampaignSync on host."};
    using Near=std::pair<double,const AgentState*>;
    std::vector<Near> nearby;
    unsigned stalkers=0,mutants=0,enemies=0;
    for(const auto& a:agents) {
        if(a.level!=level || a.life==AgentLife::retired) continue;
        double sq=0; for(unsigned i=0;i<3;++i) { const double d=double(a.position[i])*0.01-viewer[i]; sq+=d*d; }
        nearby.emplace_back(sq,&a);
        (a.kind==AgentKind::stalker?stalkers:mutants)++; if(a.life==AgentLife::alive && a.hostile_to_host) ++enemies;
    }
    ranked_prefix(nearby,3,[](const Near& a,const Near& b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
    Lines out={host?"OXRMP | HOST CAMPAIGN":"OXRMP | HOST CAMPAIGN (read-only)",
        "Observed: Stalkers "+std::to_string(stalkers)+"  Mutants "+std::to_string(mutants)+"  Hostile "+std::to_string(enemies)};
    for(std::size_t i=0;i<nearby.size() && i<3;++i) {
        const auto& a=*nearby[i].second; auto name=a.name.empty()?sections.get(a.section):a.name;
        if(name.empty()) name=a.kind==AgentKind::stalker?"Stalker":"Mutant";
        const auto state=a.life==AgentLife::dead?"dead":(a.hostile_to_host?"hostile":"alive");
        out.push_back(name+" #"+std::to_string(a.id)+"  "+state+"  "+std::to_string(a.life==AgentLife::alive?std::max(1,(a.health+5)/10):0)+"%  "+std::to_string(std::lround(std::sqrt(nearby[i].first)))+" m");
    }
    if(!legacy_tasks)return out; // Shared Campaign appends a live journal projection instead.
    if(quests.empty()) {out.push_back("Tasks: no host records"); return out;}
    std::vector<const QuestState*> sorted; for(const auto& q:quests) sorted.push_back(&q);
    std::sort(sorted.begin(),sorted.end(),[](const QuestState* a,const QuestState* b){ return std::tie(a->phase,a->id)<std::tie(b->phase,b->id); });
    const auto pages=(sorted.size()+1)/2, first=(page%pages)*2;
    out.push_back("Tasks "+std::to_string(quests.size())+"  ["+std::to_string(first/2+1)+"/"+std::to_string(pages)+"]");
    for(auto i=first;i<std::min(first+2,sorted.size());++i) {
        const auto& q=*sorted[i]; auto name=tasks.get(q.task);
        if(name.empty()) name="Task #"+std::to_string(q.id);
        std::string row=name+": "+phase(q.phase);
        if(!q.objectives.empty()) { row+=" ["; for(auto objective:q.objectives) row+=objective==QuestPhase::active?'o':objective==QuestPhase::completed?'+':'x'; row+=']'; }
        out.push_back(std::move(row));
    }
    return out;
}
}
