#pragma once
#include "prepared_guest_game_seed.hpp"
#include <atomic>
#include <exception>

namespace oxrmp::guest_game { class Prepared; }
namespace oxrmp::guest_task {
// This tag selects an INERT stock manager only in the optional full-kit.
// It grants no actor, connection, Game/HUD install or story/quest authority.
struct PreparedFrontendTag {};
enum class Decision {stock,prepared_frontend,refused};
namespace detail {
// Local pre-Level construction reservation, independent of all network state.
// The only native wrapper below verifies the exact prepared Game resource in
// an empty native context BEFORE the stock factory/IGame_Level constructor.
// Invalid, nested, foreign-thread or reused scopes cannot accidentally fall
// back to the ordinary story manager while a guest preparation is in flight.
class Scope final {
    static inline std::atomic<bool> reserved_{false};
    static inline thread_local Scope* current_=nullptr;
    bool installed_{},owns_reservation_{},armed_{},consumed_{},poisoned_{};
public:
    Scope(const guest_game::Seed& seed,bool native_prepared_before)noexcept{
        if(current_){current_->poisoned_=true;return;}
        current_=this;installed_=true;
        bool free=false;owns_reservation_=reserved_.compare_exchange_strong(free,true,std::memory_order_acq_rel);
        armed_=owns_reservation_&&native_prepared_before&&guest_game::valid(seed)&&seed.actor!=0;
    }
    ~Scope()noexcept{
        if(!installed_)return;
        if(current_!=this)std::terminate(); // never leak a reservation by cross-thread destruction
        current_=nullptr;
        if(owns_reservation_)reserved_.store(false,std::memory_order_release);
    }
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    Scope(Scope&&)=delete;Scope& operator=(Scope&&)=delete;
    bool ready()const noexcept{return current_==this&&armed_&&!poisoned_&&!consumed_;}
    bool consumed()const noexcept{return current_==this&&armed_&&!poisoned_&&consumed_;}
    static Decision consume()noexcept{
        if(!current_)return reserved_.load(std::memory_order_acquire)?Decision::refused:Decision::stock;
        if(!current_->ready())return Decision::refused;
        current_->consumed_=true;return Decision::prepared_frontend;
    }
};
}
// Only available as a native definition in --prepared-guest-game-context.
// Construct this on the local owner thread before the stock Level factory.
// No caller exists in gameplay; the token is a construction restriction, NOT
// an admission receipt. Future caller must still prove actor/owner and scene.
class PreparedLevelRole final {
    detail::Scope scope_;
public:
    PreparedLevelRole(const guest_game::Prepared&,const guest_game::Seed&)noexcept;
    ~PreparedLevelRole()noexcept;
    PreparedLevelRole(const PreparedLevelRole&)=delete;
    PreparedLevelRole& operator=(const PreparedLevelRole&)=delete;
    bool ready()const noexcept;
    bool consumed()const noexcept;
};
}
