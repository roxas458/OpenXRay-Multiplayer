#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <optional>
#include <thread>
#include <type_traits>

namespace oxrmp::native_guest_host_owner {
// A transient failed feedback send must not permanently retire a live native
// grant on ordinary 50ms scheduling jitter. But a previously verified sample
// can only permit a short read-only delay, never refresh/publish native pose.
class Freshness final {
    std::optional<std::uint64_t> sampled_;
public:
    bool remember(std::uint64_t sample,std::uint64_t now)noexcept{
        if(now<sample||now-sample>=150||(sampled_&&sample<*sampled_))return false;
        sampled_=sample;return true;
    }
    bool same_sample(std::uint64_t sample)const noexcept{return sampled_&&*sampled_==sample;}
    bool defer(std::uint64_t now)const noexcept{return sampled_&&now>=*sampled_&&now-*sampled_<150;}
    void clear()noexcept{sampled_.reset();}
};
// One explicitly opted-in fixture owner. The native Registry holds borrowed
// stock references and Endpoint&, so stock rows/Registry must be retired and
// destroyed before the independent transport ticket and owner mark. Actual
// Registry destructor is never used as a fallback for an unsafe native row.
template<class Registry,class Borrow>class Slot final {
    std::optional<lifetime::Owner> life_;
    std::optional<Borrow> borrow_;
    std::unique_ptr<Registry> registry_;
    std::thread::id thread_{};
    bool driving_=false,closing_=false;
    bool owner()const noexcept{return life_&&life_->mark().alive()&&thread_==std::this_thread::get_id();}
public:
    Slot()=default;Slot(const Slot&)=delete;Slot& operator=(const Slot&)=delete;
    ~Slot(){
        // Fixture invariant: never invoke a game-owner callback or destroy a
        // borrowed Registry after its Level/Endpoint may already be gone.
        if(registry_||borrow_)std::abort();
    }
    bool idle()const noexcept{return !life_&&!borrow_&&!registry_&&!driving_&&!closing_;}
    bool owner_thread()const noexcept{return idle()||owner();}
    bool needs_anchor()const noexcept{
        return !idle()&&(!owner()||(registry_&&registry_->has_prepared_native_state()));
    }
    lifetime::Mark begin()noexcept{
        try{if(!idle())return {};life_.emplace();thread_=std::this_thread::get_id();return life_->mark();}catch(...){return {};}
    }
    lifetime::Mark mark()const noexcept{return owner()?life_->mark():lifetime::Mark{};}
    bool adopt(Borrow borrow)noexcept{
        static_assert(std::is_nothrow_move_constructible_v<Borrow>);
        if(!owner()||borrow_||registry_||closing_||driving_)return false;
        borrow_.emplace(std::move(borrow));return true;
    }
    bool install(std::unique_ptr<Registry>& registry)noexcept{
        if(!registry||!owner()||!borrow_||registry_||closing_||driving_)return false;
        registry_=std::move(registry);return true;
    }
    Registry* registry()noexcept{return owner()&&!closing_&&!driving_?registry_.get():nullptr;}
    const Borrow* borrow()const noexcept{return owner()&&borrow_?&*borrow_:nullptr;}
    template<class Frame>bool frame(Frame&& step)noexcept{
        if(!owner()||!registry_||!borrow_||closing_||driving_)return false;
        struct End{bool& flag;~End(){flag=false;}} end{driving_};driving_=true;
        try{return step(*registry_,*borrow_);}catch(...){return false;}
    }
    template<class Release>bool close(bool stock_anchor_intact,Release&& release)noexcept{
        if(idle())return true;
        if(!owner()||closing_||driving_)return false; // no deletion on a reentrant Registry frame
        struct End{bool& flag;~End(){flag=false;}} end{closing_};closing_=true;
        try{
            if(registry_){
                // A stock boundary may already have consumed every native
                // row. The empty Registry can detach without dereferencing
                // old native pointers; otherwise a lost anchor blocks teardown.
                if(!stock_anchor_intact&&registry_->has_prepared_native_state())return false;
                if(!registry_->detach_lifecycle())return false;
                registry_.reset();
            }
            if(borrow_){if(!release(*borrow_,life_->mark()))return false;borrow_.reset();}
            life_->retire();life_.reset();thread_={};return true;
        }catch(...){return false;}
    }
};
}
