#pragma once
#include "quest_actor_stock.hpp"
#include "quest_actor_dispatch.hpp"
#include "party_quest_member_native.hpp"
#include "quest_actor_owners.hpp"
#include "alife_graph_registry.h"
namespace oxrmp::quest_actor_condition {
namespace detail {
// Always in the host owner-thread call stack. There is no API here accepting a
// claimed item count, remote item IDs, a Lua name or a replacement for Actor().
inline std::optional<Sample> read_member(xrServer& host,const companion::Lease& lease,const personal::Binding& binding,
    std::uint64_t actual_peer,std::uint16_t actor,std::uint16_t npc,
    const party_quest::Request& req,const party_quest::Rule& rule,bool count){
    if(!actual_peer||actual_peer==1||!actor||actor==UINT16_MAX||!req.revision||!req.sequence||
       (req.action!=party_quest::Action::take&&req.action!=party_quest::Action::turn_in)||
       (count&&req.action!=party_quest::Action::turn_in))return {};
    const auto v=party_quest_native::observe(host,lease,binding,actual_peer,actor,npc,req,rule);
    if(!v||!(v->scope==req.scope)||v->member!=binding.player()||v->peer!=actual_peer||
       v->actor!=actor||v->npc!=npc||v->token!=req.npc_token||
       v->story!=rule.story||v->section!=rule.section)return {};
    auto* story=ai().alife().graph().actor();
    const auto* member=dynamic_cast<const companion_native::TransientActor*>(host.ID_to_entity(actor));
    if(!story||host.ID_to_entity(0)!=story||!g_actor||g_actor->ID()!=0||
       !distinct_children(story,member))return {};
    return Sample{count,count?v->eligible_medkits:0u};
}
}
// Only for rules authored in host C++, NEVER as a substitute for a retail
// predicate chosen by Lua/XML. A satisfied result is ephemeral information,
// not permission to change inventory, to choose a dialogue or to grant a task.
inline Verdict dispatch_native(Query query,xrServer& host,const companion::Lease& lease,const personal::Binding& binding,
    std::uint64_t actual_peer,std::uint16_t actor,std::uint16_t npc,
    const party_quest::Request& req,const party_quest::Rule& rule)noexcept{
    if(req.action!=party_quest::Action::take&&req.action!=party_quest::Action::turn_in)return Verdict::unavailable;
    return detail::dispatch(query,req.action==party_quest::Action::take?Intent::take:Intent::turn_in,
        [&](bool count){return detail::read_member(host,lease,binding,actual_peer,actor,npc,req,rule,count);});
}
inline Report inspect(xrServer& host,const companion::Lease& lease,const personal::Binding& binding,
    std::uint64_t actual_peer,std::uint16_t actor,std::uint16_t npc,
    const party_quest::Request& req,const party_quest::Rule& rule,
    const CPhraseDialog* dialog,const shared_str& phrase_id)noexcept {
    const auto flags=graph_dependencies(dialog,phrase_id);
    try{
        const auto read=detail::read_member(host,lease,binding,actual_peer,actor,npc,req,rule,true);
        return result(flags,read?std::optional<unsigned>{read->eligible}:std::nullopt);
    }catch(...){return result(flags,{});}
}
}
