// Included in the stock registry TU, where the save writer/lifecycle lease resides.
#include "entity_probe_hooks.hpp"
#include "entity_probe_stock_row.hpp"
#include "ai_space.h"
#include <chrono>
namespace oxrmp::stock_probe {
namespace detail {
using Clock=std::chrono::steady_clock;
struct Cache {
    std::optional<registry_origin::Bound> first;
    std::optional<Sample> sample;
    Clock::time_point sampled{};std::uint64_t issuer=0;
};
// Protected solely by origin's book mutex, including lifecycle checks. No engine
// object is ever retained; a later occupied stock slot cannot restore the lease.
inline Cache& cache(){static Cache c;return c;}
// Caller owns the current CSE, and holds the origin mutex for this short
// lookup. Graph identity AND the named level must agree with the host image.
template<class Read>
inline void capture_locked(origin::detail::Book& b,const CGameGraph& graph,const CSE_ALifeHumanStalker& npc,Read&& read){
    if(!b.authority_image||!b.owner||!b.current.valid())return;
    auto& c=cache();
    if(c.first&&!(c.first->scope==b.current))c={};
    // A new native registry traversal of the very same immutable save is
    // not the old live stock entity. Require a genuinely new host image.
    if(c.first&&c.issuer!=b.issued)return;
    const auto now=Clock::now();
    if(c.first&&(c.first->origin.server!=npc.ID||now-c.sampled<std::chrono::milliseconds(100)))return;
    // A formerly qualified record can no longer be published if any stock
    // ownership, class, graph or position invariant fails on a later update.
    if(c.first)c.sample.reset();
    if(!graph.valid_vertex_id(npc.m_tGraphID)||npc.m_story_id!=UINT32_MAX||!npc.s_name.c_str())return;
    const auto level=graph.vertex(npc.m_tGraphID)->level_id();
    const auto& levels=graph.header().levels();const auto l=levels.find(level);
    if(l==levels.end()||!l->second.name().c_str()||
       campaign_level_id(std::string("openxray16:")+l->second.name().c_str())!=b.current.base.level)return;
    const auto match=b.live.scene(b.current,npc.ID,AgentKind::stalker,npc.m_tClassID,npc.s_name.c_str());
    if(!match||match->origin.spawn!=npc.m_tSpawnID||(c.first&&!registry_origin::same_origin(*c.first,*match)))return;
    const host_stalker::Context ctx{b.current.base.epoch,b.current.base.generation,b.current.world.graph,level};
    const auto captured=read(ctx);if(!captured){if(c.first)c.sample.reset();return;}
    auto data=pack_row(*captured,*match);if(!data){if(c.first)c.sample.reset();return;}
    c.first=*match;c.issuer=b.issued;c.sampled=now;c.sample=Sample{{b.current.world,b.current.campaign,b.current.base},std::move(*data)};
}
}
void updated(xrServer& host,const xrClientData* sender,const CSE_Abstract& entity) noexcept {
    if(!origin::detail::watching.load()||!sender||sender!=host.GetServerClient()||!sender->flags.bLocal||!sender->net_Accepted)return;
    try{
        const auto* npc=smart_cast<const CSE_ALifeHumanStalker*>(&entity);if(!npc)return;
        auto& b=origin::detail::book();std::lock_guard<std::mutex> l(b.mutex);
        if(!b.authority_image)return;
        const auto* graph=ai().get_game_graph();if(!graph)return;
        detail::capture_locked(b,*graph,*npc,[&](const auto& c){return host_stalker::capture(host,*graph,*npc,c);});
    }catch(...){}
}
namespace detail {
inline std::optional<Sample> current_at(Clock::time_point now) noexcept {
    if(!origin::detail::watching.load())return {};
    try{
        auto& b=origin::detail::book();std::lock_guard<std::mutex> l(b.mutex);auto& c=detail::cache();
        if(!b.authority_image||!c.first||!c.sample||c.issuer!=b.issued||now<c.sampled||now-c.sampled>std::chrono::seconds(2)||!(b.current==c.first->scope))return {};
        const auto valid=b.live.lookup(b.current,c.first->origin.server,c.first->origin);
        if(!valid||!registry_origin::same_origin(*c.first,*valid))return {};
        return c.sample;
    }catch(...){return {};}
}
} // namespace detail
std::optional<Sample> current() noexcept {return detail::current_at(detail::Clock::now());}
}
