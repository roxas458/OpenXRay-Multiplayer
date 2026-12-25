#pragma once
#include "oxrmp/native_guest_action.hpp"
#include <array>
namespace oxrmp::static_surface {
// Edge-only action input for a locally installed, freshly acknowledged role.
// A held/unavailable input or stale frame is never queued for the new role.
class ManagedActionPanel final{
    using Verb=native_guest_action::Verb;using Outcome=native_guest_action::Outcome;
    std::array<bool,7> held_{};bool focused_{},armed_{};
    std::optional<Outcome> view_;std::optional<Verb> queued_,last_;
    bool allowed(Verb verb)const noexcept{return focused_&&armed_&&view_&&
        (view_->capabilities&native_guest_action::capability(verb));}
public:
    void clear()noexcept{held_.fill(false);armed_=false;view_.reset();queued_.reset();last_.reset();}
    void focus(bool active)noexcept{focused_=active;if(!active)clear();}
    void update(std::optional<Outcome> value,bool exact)noexcept{
        view_=exact?value:std::nullopt;armed_=exact&&bool(view_);
        if(queued_&&!allowed(*queued_))queued_.reset();
    }
    void key(Verb verb,bool down)noexcept{
        const auto cap=native_guest_action::capability(verb);if(!cap)return;
        const auto slot=cap==native_guest_action::use_medkit_cap?0:cap==native_guest_action::drop_medkit_cap?1:
            cap==native_guest_action::pickup_medkit_cap?2:cap==native_guest_action::drop_bandage_cap?3:
            cap==native_guest_action::pickup_bandage_cap?4:cap==native_guest_action::take_box_medkit_cap?5:6;
        auto& held=held_[slot];
        if(!down){held=false;return;}
        if(held)return;
        held=true;
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    std::optional<Verb> take()noexcept{
        auto queued=queued_;queued_.reset();return queued&&allowed(*queued)?queued:std::nullopt;
    }
    void sent(Verb verb)noexcept{last_=verb;view_=Outcome{native_guest_action::Status::waiting};armed_=false;}
    const std::optional<Outcome>& view()const noexcept{return view_;}
    std::optional<Verb> last()const noexcept{return last_;}
};
}
