#pragma once
#include "oxrmp/native_guest_action.hpp"
#include <array>
namespace oxrmp::static_surface {
// Edge-only action input for a locally installed, freshly acknowledged role.
// A held/unavailable input or stale frame is never queued for the new role.
class ManagedActionPanel final{
    using Verb=native_guest_action::Verb;using Outcome=native_guest_action::Outcome;
    std::array<bool,14> held_{};bool focused_{},armed_{},trigger_held_{};
    std::optional<Outcome> view_;std::optional<Verb> queued_,last_;
    bool allowed(Verb verb)const noexcept{return focused_&&armed_&&view_&&
        (view_->capabilities&native_guest_action::capability(verb))&&native_guest_action::weapon_available(verb,*view_)&&native_guest_action::bandage_available(verb,*view_);}
public:
    void clear()noexcept{held_.fill(false);trigger_held_=false;armed_=false;view_.reset();queued_.reset();last_.reset();}
    void focus(bool active)noexcept{
        focused_=active;
        if(!active){held_.fill(false);armed_=false;view_.reset();queued_.reset();}
        // Focus/journal loss is not a new role. Retain the last exact sent
        // verb for its eventual receipt label; clear() owns role teardown.
    }
    void update(std::optional<Outcome> value,bool exact)noexcept{
        view_=exact?value:std::nullopt;armed_=exact&&bool(view_);
        if(queued_&&!allowed(*queued_))queued_.reset();
    }
    void key(Verb verb,bool down)noexcept{
        const auto cap=native_guest_action::capability(verb);if(!cap)return;
        unsigned slot=0;while(slot<held_.size()&&(native_guest_action::Caps(1u)<<slot)!=cap)++slot;
        if(slot>=held_.size())return;
        auto& held=held_[slot];
        if(!down){held=false;return;}
        if(held)return;
        held=true;
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    // One physical mouse edge, not two independent verb buttons. A newer
    // capability arriving while LMB stays held cannot reinterpret the old
    // terminal request as a flight or create a second discharge.
    void trigger(bool down)noexcept{
        if(!down){trigger_held_=false;return;}
        if(trigger_held_)return;
        trigger_held_=true;
        if(queued_)return;
        if(allowed(Verb::fire_pm_flight))queued_=Verb::fire_pm_flight;
        else if(allowed(Verb::fire_pm))queued_=Verb::fire_pm;
    }
    std::optional<Verb> take()noexcept{
        auto queued=queued_;queued_.reset();return queued&&allowed(*queued)?queued:std::nullopt;
    }
    void sent(Verb verb)noexcept{last_=verb;view_=Outcome{native_guest_action::Status::waiting};armed_=false;}
    const std::optional<Outcome>& view()const noexcept{return view_;}
    std::optional<Verb> last()const noexcept{return last_;}
};
}
