#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <cstdint>
#include <mutex>
#include <optional>
#include <thread>

namespace oxrmp::native_guest_transport {
// An independent local borrow fence for the actual Endpoint owner. Registry
// borrows Endpoint&, so all endpoint reset/replacement/shutdown paths must
// retire the exact native owner synchronously BEFORE the bridge deletes that
// Endpoint or changes its epoch. No packet or asynchronous engine callback.
class Fence final {
public:
    using Retire=bool(*)(void*,const void* endpoint,std::uint64_t epoch);
    class Ticket final {
        friend class Fence;
        const Fence* fence_;const void* endpoint_;std::uint64_t epoch_,serial_;
        Ticket(const Fence* fence,const void* endpoint,std::uint64_t epoch,std::uint64_t serial)
            :fence_(fence),endpoint_(endpoint),epoch_(epoch),serial_(serial){}
    };
private:
    struct Entry {Ticket ticket;lifetime::Mark owner;std::thread::id thread;void* context;Retire retire;};
    mutable std::mutex mutex_;
    std::optional<Entry> entry_;
    std::uint64_t serial_{};
    bool closing_=false,fault_=false;
    bool matches(const Ticket& ticket,const lifetime::Mark& mark,const void* endpoint,std::uint64_t epoch)const noexcept{
        return entry_&&ticket.fence_==this&&ticket.serial_==entry_->ticket.serial_&&ticket.endpoint_==endpoint&&ticket.epoch_==epoch&&
            entry_->ticket.endpoint_==endpoint&&entry_->ticket.epoch_==epoch&&entry_->thread==std::this_thread::get_id()&&entry_->owner.same(mark);
    }
public:
    Fence()=default;Fence(const Fence&)=delete;Fence& operator=(const Fence&)=delete;
    bool idle()const noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);return !entry_&&!closing_&&!fault_;}catch(...){return false;}
    }
    std::optional<Ticket> attach(const void* endpoint,std::uint64_t epoch,lifetime::Mark owner,void* context,Retire retire)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(entry_||closing_||fault_||!endpoint||!epoch||!owner.alive()||!context||!retire||serial_==UINT64_MAX)return {};
            Ticket ticket(this,endpoint,epoch,++serial_);
            entry_=Entry{ticket,owner,std::this_thread::get_id(),context,retire};return ticket;
        }catch(...){return {};}
    }
    bool current(const Ticket& t,const lifetime::Mark& mark,const void* endpoint,std::uint64_t epoch)const noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);return matches(t,mark,endpoint,epoch)&&!closing_&&!fault_;}
        catch(...){return false;}
    }
    // Call only AFTER the actual Registry/owner has closed and its native
    // references to Endpoint are gone. The independent borrow owner mark must
    // still be live; a stale callback cannot release a replacement endpoint.
    bool release(const Ticket& t,const lifetime::Mark& mark,const void* endpoint,std::uint64_t epoch)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!matches(t,mark,endpoint,epoch))return false;
            entry_.reset();if(!closing_)fault_=false;return true;
        }catch(...){return false;}
    }
    bool before_reset(const void* endpoint,std::uint64_t epoch)noexcept{
        try{
            std::unique_lock<std::mutex> lock(mutex_);
            if(closing_||fault_)return false;
            if(!entry_)return true;
            if(entry_->ticket.endpoint_!=endpoint||entry_->ticket.epoch_!=epoch||entry_->thread!=std::this_thread::get_id()||
               !entry_->owner.alive()||!entry_->context||!entry_->retire)return false;
            auto* context=entry_->context;const auto retire=entry_->retire;closing_=true;
            lock.unlock();bool ok=false;try{ok=retire(context,endpoint,epoch);}catch(...){}
            lock.lock();closing_=false;
            if(ok&&!entry_)return true; // explicit release receipt, not callback claim alone
            fault_=true;return false;
        }catch(...){return false;}
    }
};
}
