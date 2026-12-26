#pragma once
#include "stock_dialogue_graph.hpp"
#include "oxrmp/observer_control.hpp"
#include <array>
#include <thread>

namespace oxrmp::stock_dialogue {
// Native managed conversations are independent read/choice visits, bounded
// by the same participant limit as the bootstrap. They DO NOT own an effect
// gate: story, quest and physical handoff writes have one host owner.
class PartySessions final {
    struct Slot {
        std::optional<observer_control::Lease> lease;
        Session session;
    };
    std::array<Slot,bootstrap::max_managed_guests> slots_{};
    const std::thread::id thread_=std::this_thread::get_id();
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    void prune(typed_stock_quest::Clock::time_point now)noexcept{
        for(auto& slot:slots_)if(slot.lease){
            if(!slot.lease->alive()){slot.session.clear();slot.lease.reset();}
            else if(slot.session.expired(now))slot.session.clear();
        }
    }
public:
    // The slot and its monotone Session counter never move. Reconnecting
    // under a new body lease must not resurrect an old visit or token.
    Session* find(const observer_control::Lease& lease,typed_stock_quest::Clock::time_point now)noexcept{
        if(!owner())return nullptr;
        prune(now);
        for(auto& slot:slots_)if(slot.lease&&slot.lease->same_lifetime(lease))return &slot.session;
        return nullptr;
    }
    Session* acquire(const observer_control::Lease& lease,typed_stock_quest::Clock::time_point now){
        if(!owner()||!lease.alive())return nullptr;
        if(auto* exact=find(lease,now))return exact;
        for(const auto& slot:slots_)if(slot.lease&&slot.lease->peer()==lease.peer())return nullptr;
        for(auto& slot:slots_)if(!slot.lease){slot.session.clear();slot.lease=lease;return &slot.session;}
        return nullptr;
    }
    bool bound(const Session& visit,const typed_stock_quest::Scope& exact)const noexcept{
        if(!owner()||!typed_stock_quest::valid(exact)||!exact.managed)return false;
        for(const auto& slot:slots_)if(&slot.session==&visit&&slot.lease&&slot.lease->alive())
            return slot.lease->peer()==exact.peer&&slot.lease->session()==exact.context.epoch&&
                slot.lease->world()==exact.context.generation&&slot.lease->body_lifetime().same(exact.lease);
        return false;
    }
    void invalidate_after_write()noexcept{
        if(!owner())return;
        // Never allow an outstanding earlier shared-story offer to settle
        // a second reward, even if its own visible caption did not change.
        // Preserve the live lease-to-slot assignment so even after a
        // canonical invalidation that lease's token never moves backwards.
        for(auto& slot:slots_)slot.session.clear();
    }
    bool occupied(const typed_stock_quest::Scope& contact,const Session* except)noexcept{
        if(!owner())return true;
        prune(typed_stock_quest::Clock::now());
        for(const auto& slot:slots_)if(slot.lease&& &slot.session!=except){
            const auto* f=slot.session.frame();
            // The one actual NPC cannot be held by two visitors. Do not
            // match a nickname or section; compare its canonical identity.
            if(f&&f->scope.context==contact.context&&
               (f->scope.npc==contact.npc||f->scope.agent==contact.agent||f->scope.contact==contact.contact))return true;
        }
        return false;
    }
    bool active(typed_stock_quest::Clock::time_point now)noexcept{
        if(!owner())return false;
        prune(now);
        for(const auto& slot:slots_)if(slot.lease&&slot.session.active())return true;
        return false;
    }
    void cancel(const observer_control::Lease& lease)noexcept{
        if(!owner())return;
        prune(typed_stock_quest::Clock::now());
        for(auto& slot:slots_)if(slot.lease&&slot.lease->same_lifetime(lease)){
            slot.session.clear();return;
        }
    }
};
}
