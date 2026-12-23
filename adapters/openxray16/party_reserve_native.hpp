#pragma once
#include "bridge.hpp"
#include "party_reserve_bridge.hpp"
#include "handoff_item.hpp"
#include "oxrmp/party_reserve_store.hpp"
#include <chrono>
namespace oxrmp::reserve_native {
inline std::optional<reserve::Item> inspect(CInventoryItem& item){
    const auto c=handoff_item::inspect(item);
    if(!c)return {};
    return reserve::Item{c->local,c->type,c->condition,c->remaining,c->maximum};
}
inline std::optional<reserve::Item> actual(std::uint16_t id){
    auto* o=g_pGameLevel?Level().Objects.net_Find(id):nullptr;
    auto* item=o?smart_cast<CInventoryItem*>(o):nullptr;
    return item?inspect(*item):std::nullopt;
}
inline void update(bool force=false){
    if(!native::is_host()||!native::shared_campaign()||!g_actor||!g_actor->getReady()||!g_actor->g_Alive())return;
    using Clock=std::chrono::steady_clock;
    static Clock::time_point next{};static std::uint64_t seen=0;
    auto& store=reserve::local_store();const auto gen=store.generation();const auto now=Clock::now();
    if(!force && now<next && gen==seen)return;
    next=now+std::chrono::milliseconds(200);
    auto counts=store.refresh(native::campaign_manifest(),actual);seen=store.generation();
    native::publish_reserve(counts);
}
inline std::optional<JournalKey> tracked(){
    auto book=native::journal();if(!book)return {};
    std::optional<JournalKey> result;
    for(const auto& row:book->rows){
        if(row.objective||row.phase!=QuestPhase::active||!row.selected)continue;
        if(result)return {}; // two active native trackers: don't guess
        result=row.key;
    }
    return result;
}
}
