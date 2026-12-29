#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <optional>

namespace oxrmp::remote_join_menu::preflight_recovery {
// Local title-only continuity, not a wire grant. A retry is an entirely
// fresh connection and starts the stock image from byte zero. The initial
// exact mounted content and selected immutable save must stay unchanged.
inline constexpr unsigned max_retries=3;
inline constexpr auto delay=std::chrono::seconds(2);
constexpr std::chrono::seconds backoff(unsigned attempt)noexcept{
    return attempt<=1?delay:std::chrono::seconds(attempt==2?8:20);
}
inline bool binding_same(const personal::Binding& a,const personal::Binding& b)noexcept{
    return a.campaign()==b.campaign()&&a.player()==b.player()&&a.manifest()==b.manifest();
}
inline bool same_edition(const checkpoint_transfer::Selection& a,const checkpoint_transfer::Selection& b){
    if(!checkpoint_transfer::valid(a)||!checkpoint_transfer::valid(b)||a.digest!=b.digest||a.content!=b.content)return false;
    auto candidate=b.offer;candidate.token=a.offer.token;
    return bootstrap::same(a.offer,candidate); // only the real new link token may differ
}
class Scope final {
    using Clock=checkpoint_transfer::Clock;
    enum class Phase:std::uint8_t {empty,open,backing_off,awaiting_offer};
    Phase phase_=Phase::empty;
    std::optional<checkpoint_transfer::Selection> anchor_;
    std::optional<personal::Binding> member_;
    std::array<bootstrap::Token,max_retries+1> tokens_{};
    unsigned count_{},attempts_{};
    Clock::time_point last_{},next_{};
public:
    bool arm(const checkpoint_transfer::Selection& selected,const personal::Binding& member){
        if(phase_!=Phase::empty||!checkpoint_transfer::valid(selected)||member.manifest()!=selected.offer.target.manifest||
           member.campaign()!=selected.offer.campaign||member.player()==personal::Guid{}||member.player()==member.campaign())return false;
        anchor_.emplace(selected);member_.emplace(member);tokens_[0]=selected.offer.token;count_=1;phase_=Phase::open;return true;
    }
    void clear()noexcept{
        anchor_.reset();member_.reset();tokens_={};count_=attempts_=0;last_=next_={};phase_=Phase::empty;
    }
    bool retrying()const noexcept{return attempts_!=0;}
    bool awaiting_offer()const noexcept{return phase_==Phase::awaiting_offer;}
    bool interrupt(Clock::time_point now)noexcept{
        if(!anchor_||!member_||(phase_!=Phase::open&&!awaiting_offer())||attempts_>=max_retries||
           (attempts_&&now<last_))return false;
        ++attempts_;last_=now;next_=now+backoff(attempts_);phase_=Phase::backing_off;return true;
    }
    bool may_connect(Clock::time_point now)const noexcept{
        return phase_==Phase::backing_off&&now>=last_&&now>=next_;
    }
    bool connecting(Clock::time_point now)noexcept{
        if(!may_connect(now))return false;phase_=Phase::awaiting_offer;return true;
    }
    bool accept(const checkpoint_transfer::Selection& selected,const personal::Binding& member){
        if(!awaiting_offer()||!anchor_||!member_||!binding_same(*member_,member)||!same_edition(*anchor_,selected)||
           count_>=tokens_.size())return false;
        for(unsigned n=0;n<count_;++n)if(tokens_[n]==selected.offer.token)return false;
        tokens_[count_++]=selected.offer.token;phase_=Phase::open;return true;
    }
    bool current(const checkpoint_transfer::Selection& selected,const personal::Binding& member)const{
        return phase_==Phase::open&&anchor_&&member_&&count_&&binding_same(*member_,member)&&
            tokens_[count_-1]==selected.offer.token&&same_edition(*anchor_,selected);
    }
};
}
