#pragma once
#include "oxrmp/dialogue.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace oxrmp {
// Host observations and guest mirrors last one level session. IDs are local
// content fingerprints/incarnation tokens, never remote engine object handles.
constexpr std::size_t max_campaign_agents=512, max_campaign_quests=128;
constexpr std::size_t max_campaign_objectives=32, campaign_batch_size=5, campaign_quest_batch_size=4;
// A complete online roster now fits 512 native incarnation tokens in the
// existing packet budget. Incarnations are exact monotonically issued IDs,
// NOT hashes or local native handles. At exhaustion a new birth is refused;
// do not truncate a wide token or resurrect a previous lifetime.
inline constexpr std::uint64_t max_campaign_agent_token=(UINT64_C(1)<<30)-1;
constexpr bool valid_campaign_agent_token(std::uint64_t token) noexcept {
    return token&&token<=max_campaign_agent_token;
}
// IDs are full incarnation tokens, never a reusable object handle. Within
// each bounded stream slot, a larger token supersedes all previous lifetimes.
constexpr std::size_t campaign_agent_slot(std::uint64_t token) noexcept {
    return static_cast<std::size_t>((token-1)%max_campaign_agents); // token != 0
}
inline std::uint64_t campaign_level_id(std::string_view adapter) noexcept {
    if(adapter.empty() || adapter.size()>128) return 0;
    std::uint64_t h=14695981039346656037ull;
    for(unsigned char c:adapter) {
        if(c<33 || c>126) return 0;
        h^=c;h*=1099511628211ull;
    }
    return h;
}
enum class AgentKind:std::uint8_t { stalker=1,mutant=2 };
enum class AgentLife:std::uint8_t { alive=1,dead=2,retired=3 };
// Shared life receipt layout: upper two bits hold the exact terminal state,
// lower thirty bits hold the *entire* issued incarnation. Zero and unused
// life bits are invalid, even for an otherwise structurally complete packet.
namespace packed_agent_life {
constexpr std::size_t width=4;
using Row=std::pair<std::uint64_t,AgentLife>;
inline std::optional<std::uint32_t> encode(const Row& row)noexcept{
    if(!valid_campaign_agent_token(row.first)||row.second<AgentLife::alive||row.second>AgentLife::retired)return {};
    return static_cast<std::uint32_t>(row.first)|(static_cast<std::uint32_t>(row.second)<<30);
}
inline std::optional<Row> decode(std::uint32_t packed)noexcept{
    const Row row{packed&max_campaign_agent_token,static_cast<AgentLife>(packed>>30)};
    return encode(row)?std::optional<Row>(row):std::nullopt;
}
}

struct AgentState {
    std::uint64_t id=0,section=0,level=0;
    std::uint32_t revision=0;
    AgentKind kind=AgentKind::stalker;
    AgentLife life=AgentLife::alive;
    std::array<std::int32_t,3> position{}; // centimeters
    std::int16_t yaw=0; // centidegrees
    std::uint16_t health=0; // thousandths, zero when dead/retired
    bool hostile_to_host=false; // observational: never sets guest AI disposition
    std::uint32_t story=UINT32_MAX; // optional local story ID; never a live engine handle
    std::string name{}; // actual host display name; optional, bounded plain UTF-8
};
enum class QuestPhase:std::uint8_t { active=1,completed=2,failed=3 };
struct QuestState {
    std::uint64_t id=0;
    std::uint32_t revision=0;
    QuestPhase phase=QuestPhase::active;
    std::uint64_t task=0; // stable content ID; id distinguishes repeated occurrences
    std::vector<QuestPhase> objectives{}; // stable native order; no text or scripts
};

inline bool valid_agent(const AgentState& s) noexcept {
    if(!valid_campaign_agent_token(s.id) || !s.section || !s.level || !s.revision ||
       (s.kind!=AgentKind::stalker && s.kind!=AgentKind::mutant) ||
       (s.life!=AgentLife::alive && s.life!=AgentLife::dead && s.life!=AgentLife::retired) ||
       s.health>1000 || (s.life==AgentLife::alive)!=(s.health!=0) ||
       s.yaw < -18000 || s.yaw > 18000) return false;
    if(!s.name.empty() && (!valid_dialogue_label(s.name,64) || s.name.find("%c[")!=std::string::npos)) return false;
    for(auto x:s.position) if(x < -100000000 || x > 100000000) return false;
    return true;
}
inline bool valid_phase(QuestPhase phase) noexcept {
    return phase==QuestPhase::active || phase==QuestPhase::completed || phase==QuestPhase::failed;
}
inline bool valid_quest(const QuestState& s) noexcept {
    if(!s.id || !s.task || !s.revision || !valid_phase(s.phase) || s.objectives.size()>max_campaign_objectives) return false;
    for(auto x:s.objectives) if(!valid_phase(x)) return false;
    return true;
}

class CampaignState {
    std::uint64_t level_;
    std::map<std::uint64_t,AgentState> agents_;
    std::array<std::uint64_t,max_campaign_agents> slot_tokens_{};
    std::map<std::uint64_t,QuestState> quests_;
    static bool same(const AgentState& a,const AgentState& b) {
        return std::tie(a.section,a.level,a.kind,a.story,a.life,a.position,a.yaw,a.health,a.hostile_to_host,a.name)==
               std::tie(b.section,b.level,b.kind,b.story,b.life,b.position,b.yaw,b.health,b.hostile_to_host,b.name);
    }
    static bool same(const QuestState& a,const QuestState& b) {
        return a.task==b.task && a.phase==b.phase && a.objectives==b.objectives;
    }
public:
    explicit CampaignState(std::uint64_t level=0):level_(level) {}
    std::uint64_t slot_token(std::uint64_t id) const noexcept {
        return id ? slot_tokens_[campaign_agent_slot(id)] : 0;
    }
    const auto& agents() const { return agents_; }
    const auto& quests() const { return quests_; }
    std::optional<AgentState> agent(std::uint64_t id) const {
        auto i=agents_.find(id);return i==agents_.end()?std::nullopt:std::optional<AgentState>{i->second};
    }
    std::optional<QuestState> quest(std::uint64_t id) const {
        auto i=quests_.find(id);return i==quests_.end()?std::nullopt:std::optional<QuestState>{i->second};
    }
    bool apply(const AgentState& s) {
        if(!valid_agent(s) || s.level!=level_) return false;
        auto it=agents_.find(s.id);
        if(it==agents_.end()) {
            auto& current=slot_tokens_[campaign_agent_slot(s.id)];
            // Only reliable authoritative metadata (never a motion or a
            // client request) may establish a new incarnation on the mirror.
            // A peer may not have received an intermediate retirement.
            if(s.id<=current)return false;
            agents_.emplace(s.id,s);
            if(current)agents_.erase(current);
            current=s.id;
            return true;
        }
        const auto& old=it->second;
        if(s.revision<=old.revision || s.section!=old.section || s.kind!=old.kind || s.story!=old.story ||
           old.life==AgentLife::retired || (old.life==AgentLife::dead && s.life==AgentLife::alive)) return false;
        it->second=s; return true;
    }
    bool apply(const QuestState& s) {
        if(!level_ || !valid_quest(s)) return false;
        auto it=quests_.find(s.id);
        if(it==quests_.end()) {
            if(quests_.size()>=max_campaign_quests) return false;
            quests_.emplace(s.id,s); return true;
        }
        const auto& old=it->second;
        if(s.revision<=old.revision || old.task!=s.task || old.phase!=QuestPhase::active || s.objectives.size()<old.objectives.size()) return false;
        for(std::size_t i=0;i<old.objectives.size();++i)
            if(old.objectives[i]!=QuestPhase::active && s.objectives[i]!=old.objectives[i]) return false;
        it->second=s;return true;
    }
    // Only the endpoint in host mode exposes these methods. Observe accepts
    // unversioned engine samples; a duplicate or failed operation never burns a revision.
    bool observe(AgentState s) {
        if(s.revision) return false;
        auto it=agents_.find(s.id);
        if(it==agents_.end()){
            const auto prior=agents_.find(slot_token(s.id));
            if(prior!=agents_.end() && prior->second.life!=AgentLife::retired)return false;
        }
        if(it!=agents_.end() && (same(it->second,s) || it->second.revision==UINT32_MAX)) return false;
        s.revision=it==agents_.end()?1:it->second.revision+1;return apply(s);
    }
    bool observe(QuestState s) {
        if(s.revision) return false;
        if(!s.task) s.task=s.id;
        auto it=quests_.find(s.id);
        if(it!=quests_.end() && (same(it->second,s) || it->second.revision==UINT32_MAX)) return false;
        s.revision=it==quests_.end()?1:it->second.revision+1;return apply(s);
    }
};
}
