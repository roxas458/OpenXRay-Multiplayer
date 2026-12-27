#pragma once
#include "pending_resident_book.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include <array>
#include <mutex>
#include <optional>
#include <thread>
namespace oxrmp::native_guest::participant_ownership {
// This claim describes an already committed Registry CSE/client row. It does
// not create an object, mint a lease, grant a role or expose a NETID.
struct Source {
    observer_control::Scope scope;
    native_guest_actor::Observation identity;
    const void* entity{};const void* native_client{};const void* story_client{};
    lifetime::Mark registry,row,client;
};
inline bool valid(const Source& s)noexcept{
    const auto& id=s.identity;
    return s.scope.active()&&native_guest_actor::valid(id)&&id.id&&id.native_client!=UINT32_MAX&&id.offer.peer>1&&
        id.world==s.scope.world&&id.offer.epoch==s.scope.session&&s.entity&&s.entity!=s.scope.story&&
        s.native_client&&s.story_client&&s.native_client!=s.story_client&&s.registry.alive()&&s.row.alive()&&s.client.alive()&&
        !s.registry.same(s.row)&&!s.registry.same(s.client)&&!s.row.same(s.client);
}
inline bool same(const Source& a,const Source& b)noexcept{
    return valid(a)&&valid(b)&&a.scope.same(b.scope)&&native_guest_actor::same_identity(a.identity,b.identity)&&
        a.entity==b.entity&&a.native_client==b.native_client&&a.story_client==b.story_client&&
        a.registry.same(b.registry)&&a.row.same(b.row)&&a.client.same(b.client);
}
template<class Owner,std::size_t Capacity=bootstrap::max_managed_guests>class Owners final {
    struct Entry {Owner* owner{};Source source;};
    std::array<std::optional<Entry>,Capacity> rows_{};
    mutable std::mutex mutex_;
    std::thread::id thread_{};
public:
    bool claim(Owner* owner,const Source& s)noexcept{
        if(!owner||!valid(s))return false;
        std::lock_guard<std::mutex> lock(mutex_);const auto caller=std::this_thread::get_id();
        if(thread_!=std::thread::id{}&&thread_!=caller)return false;
        std::optional<Entry>* available=nullptr;
        for(auto& row:rows_){
            if(!row){if(!available)available=&row;continue;}
            const auto& a=row->source;const auto& x=a.identity;const auto& y=s.identity;
            if(!valid(a)||row->owner==owner||!a.scope.same(s.scope)||!a.registry.same(s.registry)||a.story_client!=s.story_client||
               a.entity==s.entity||a.native_client==s.native_client||x.id==y.id||x.native_client==y.native_client||
               x.offer.peer==y.offer.peer||x.member==y.member||x.birth==y.birth||
               a.row.same(s.row)||a.row.same(s.client)||a.client.same(s.row)||a.client.same(s.client))return false;
        }
        if(!available)return false;
        thread_=caller;available->emplace(Entry{owner,s});return true;
    }
    bool owns_exact(const Owner* owner,const Source& s)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owner||thread_!=std::this_thread::get_id())return false;
        for(const auto& row:rows_)if(row&&row->owner==owner)return same(row->source,s);
        return false;
    }
    // Owner-thread only, used synchronously for native pointer comparison
    // and exact ObjectList census. No network callbacks under this lock.
    std::optional<std::array<Owner*,Capacity>> snapshot()const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(thread_!=std::thread::id{}&&thread_!=std::this_thread::get_id())return {};
        std::array<Owner*,Capacity> owners{};
        for(std::size_t i=0;i<rows_.size();++i)if(rows_[i])owners[i]=rows_[i]->owner;
        return owners;
    }
    // Never evict on expired weak native evidence. Only the exact local
    // owner's destructor/inverse can release its own reservation.
    bool release(const Owner* owner)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owner||thread_!=std::this_thread::get_id())return false;
        for(auto& row:rows_)if(row&&row->owner==owner){
            row.reset();for(const auto& r:rows_)if(r)return true;
            thread_={};return true;
        }
        return false;
    }
};
}
