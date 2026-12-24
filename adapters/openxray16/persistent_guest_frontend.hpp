#pragma once
#include <utility>
class CLevel;
namespace oxrmp::guest_frontend {
// The actual queue creates this only AFTER local Ticket and world verification.
// Merely requesting this role never permits an actor/Game/body registration.
// It selects an inert task/HUD frontend BEFORE CLevel's stock manager ctor.
enum class Claim {ordinary,restricted,refused};
enum class Start {ordinary,restricted,refused};
class Reservation final {
    bool requested_{},claimed_{},consumed_{},poisoned_{};
    const void* level_{};
public:
    explicit Reservation(bool requested=false)noexcept:requested_(requested){}
    Reservation(const Reservation&)=delete;Reservation& operator=(const Reservation&)=delete;
    Reservation(Reservation&& other)noexcept:
        requested_(other.requested_),claimed_(other.claimed_),consumed_(other.consumed_),poisoned_(other.poisoned_),level_(other.level_){
        other.poisoned_=true;other.consumed_=true;
    }
    Reservation& operator=(Reservation&&)=delete;
    bool requested()const noexcept{return requested_;}
    Claim claim(const void* level)noexcept{
        if(!requested_)return Claim::ordinary;
        if(!level||claimed_||consumed_||poisoned_){poisoned_=true;return Claim::refused;}
        claimed_=true;level_=level;return Claim::restricted;
    }
    Start start(const void* level,bool private_route,bool still_enabled)noexcept{
        if(!requested_)return Start::ordinary;
        if(poisoned_||consumed_||!claimed_||!level||level!=level_||!private_route||!still_enabled){
            poisoned_=true;return Start::refused;
        }
        consumed_=true;return Start::restricted;
    }
};
// Actual owner-thread implementation in the static-surface native TU. Only
// a verified pending private queue may select this restrictive construction;
// a normal new game/Free Play never sees a role from environment flags alone.
Claim claim_level(CLevel*)noexcept;
// True only while the real, exact local quarantined Game/actor/body owner is
// established. This is native resource context, NOT gameplay Ready/authorization.
bool native_context(const CLevel*)noexcept;
}
