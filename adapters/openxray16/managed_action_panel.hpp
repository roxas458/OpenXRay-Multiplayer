#pragma once
#include "oxrmp/native_guest_action.hpp"
#include "oxrmp/native_quick_use.hpp"
#include <array>
#include <algorithm>
namespace oxrmp::static_surface {
// Edge-only action input for a locally installed, freshly acknowledged role.
// A held/unavailable input or stale frame is never queued for the new role.
class ManagedActionPanel final{
    using Verb=native_guest_action::Verb;using Outcome=native_guest_action::Outcome;
    std::array<int,8> quick_held_{{-1,-1,-1,-1,-1,-1,-1,-1}};
    std::array<bool,14> held_{};bool focused_{},armed_{},trigger_held_{};
    // Three separate physical edges: C selects a recipe, Z drops it, L
    // picks it up. O uses it and Q takes it from an eligible native box.
    // Changing selection cannot replay an already held key.
    std::array<bool,2> extended_held_{};bool cycle_held_{},consume_held_{},box_held_{},jacket_held_{},jacket_drop_held_{},echo_held_{},echo_drop_held_{},echo_active_held_{},medusa_held_{},medusa_belt_held_{},jacket_active_held_{},weapon_pickup_held_{},weapon_cycle_held_{},ammo_pickup_held_{},weapon_mode_held_{},shared_pickup_held_{};unsigned selected_{};
    std::optional<Outcome> view_;std::optional<Verb> queued_,last_;bool box_open_{};std::array<bool,11> box_number_held_{};
    bool allowed(Verb verb)const noexcept{return focused_&&armed_&&view_&&
        native_guest_action::action_available(verb,*view_)&&native_guest_action::weapon_available(verb,*view_)&&native_guest_action::bandage_available(verb,*view_)&&native_guest_action::extended_available(verb,*view_);}
public:
    void clear()noexcept{quick_held_.fill(-1);box_open_=false;box_number_held_.fill(false);held_.fill(false);extended_held_.fill(false);cycle_held_=consume_held_=box_held_=jacket_held_=jacket_drop_held_=echo_held_=echo_drop_held_=echo_active_held_=medusa_held_=medusa_belt_held_=jacket_active_held_=weapon_pickup_held_=weapon_cycle_held_=ammo_pickup_held_=weapon_mode_held_=false;shared_pickup_held_=false;selected_=0;trigger_held_=false;armed_=false;view_.reset();queued_.reset();last_.reset();}
    void focus(bool active)noexcept{
        focused_=active;
        if(!active){box_open_=false;box_number_held_.fill(false);held_.fill(false);armed_=false;view_.reset();queued_.reset();}
        // Focus/journal loss is not a new role. Retain the last exact sent
        // verb for its eventual receipt label; clear() owns role teardown.
    }
    void update(std::optional<Outcome> value,bool exact)noexcept{
        view_=exact?value:std::nullopt;armed_=exact&&bool(view_);
        if(view_&&(view_->extended_mask|view_->consume_mask|view_->box_mask)&&!((view_->extended_mask|view_->consume_mask|view_->box_mask)&native_guest_action::extended_bit(native_guest_action::extended_action(selected_,true))))
            for(unsigned n=0;n<native_guest_action::extended_kinds.size();++n)if((view_->extended_mask|view_->consume_mask|view_->box_mask)&native_guest_action::extended_bit(native_guest_action::extended_action(n,true))){selected_=n;break;}
        if(queued_&&!allowed(*queued_))queued_.reset();
    }
    static constexpr Verb box_slot(unsigned n)noexcept{
        return n==0?Verb::take_box_medkit:n==1?Verb::take_box_bandage:n<6?native_guest_action::expanded_box_action(n-2):n==6?Verb::take_corpse_echo:n==7?Verb::take_corpse_sunrise:n==8?Verb::take_corpse_medusa:n==9?Verb::take_box_weapon:n==10?Verb::take_box_ammo:Verb{};
    }
    bool box_slot_available(unsigned n)const noexcept{return n<box_number_held_.size()&&allowed(box_slot(n));}
    bool box_visible()const noexcept{return box_open_;}
    bool open_box()noexcept{
        if(!queued_&&!box_open_)for(unsigned n=0;n<box_number_held_.size();++n)if(box_slot_available(n)){box_open_=true;box_number_held_.fill(false);return true;}
        return false;
    }
    void close_box()noexcept{box_open_=false;box_number_held_.fill(false);queued_.reset();}
    void box_choose(unsigned n,bool down)noexcept{
        if(n>=box_number_held_.size())return;
        auto& held=box_number_held_[n];if(!down){held=false;return;}if(held)return;held=true;
        if(box_open_&&!queued_&&box_slot_available(n))queued_=box_slot(n);
    }
    bool release_quick(int key)noexcept{
        if(key<0)return false;const auto at=std::find(quick_held_.begin(),quick_held_.end(),key);
        if(at==quick_held_.end())return false;*at=-1;return true;
    }
    void quick_press(int key,Verb verb,bool down)noexcept{
        if(!down){(void)release_quick(key);return;}
        if(key<0||std::find(quick_held_.begin(),quick_held_.end(),key)!=quick_held_.end())return;
        const auto free=std::find(quick_held_.begin(),quick_held_.end(),-1);if(free==quick_held_.end())return;*free=key;
        // Record even unrecognized/disabled sections so later config or
        // availability cannot turn a held old key into another action.
        if(native_quick_use::supported(verb)&&allowed(verb)&&!queued_&&
           (verb!=Verb::use_medkit||(view_&&view_->inventory_known&&view_->medkits)))queued_=verb;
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
    void cycle_extended(bool down)noexcept{
        if(!down){cycle_held_=false;return;}if(cycle_held_)return;cycle_held_=true;
        if(!focused_||!armed_||!view_||!view_->extended.known||!(view_->extended_mask|view_->consume_mask|view_->box_mask))return;
        for(unsigned n=1;n<=native_guest_action::extended_kinds.size();++n){
            const auto candidate=(selected_+n)%native_guest_action::extended_kinds.size();
            if((view_->extended_mask|view_->consume_mask|view_->box_mask)&native_guest_action::extended_bit(native_guest_action::extended_action(unsigned(candidate),true))){selected_=unsigned(candidate);break;}
        }
    }
    void extended_key(bool drop,bool down)noexcept{
        auto& held=extended_held_[drop?0:1];
        if(!down){held=false;return;}if(held)return;held=true;
        const auto verb=native_guest_action::extended_action(selected_,drop);
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    void consume_key(bool down)noexcept{
        if(!down){consume_held_=false;return;}if(consume_held_)return;consume_held_=true;
        const auto verb=native_guest_action::consume_action(selected_);
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    // Q is independent of L/V/M. A held press cannot migrate into a
    // selected different supply or become active on later negotiation.
    void expanded_box_key(bool down)noexcept{
        if(!down){box_held_=false;return;}if(box_held_)return;box_held_=true;
        const auto verb=native_guest_action::expanded_box_action(selected_);
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    void jacket_key(bool down)noexcept{
        if(!down){jacket_held_=false;return;}if(jacket_held_)return;jacket_held_=true;
        if(allowed(Verb::pickup_jacket)&&!queued_)queued_=Verb::pickup_jacket;
    }
    void jacket_drop_key(bool down)noexcept{
        if(!down){jacket_drop_held_=false;return;}if(jacket_drop_held_)return;jacket_drop_held_=true;
        if(allowed(Verb::drop_jacket)&&!queued_)queued_=Verb::drop_jacket;
    }
    void echo_key(bool down)noexcept{
        if(!down){echo_held_=false;return;}if(echo_held_)return;echo_held_=true;
        if(allowed(Verb::pickup_echo)&&!queued_)queued_=Verb::pickup_echo;
    }
    void echo_drop_key(bool down)noexcept{
        if(!down){echo_drop_held_=false;return;}if(echo_drop_held_)return;echo_drop_held_=true;
        if(allowed(Verb::drop_echo)&&!queued_)queued_=Verb::drop_echo;
    }
    void echo_active_key(bool down)noexcept{
        if(!down){echo_active_held_=false;return;}if(echo_active_held_)return;echo_active_held_=true;
        if(!view_)return;
        const auto verb=view_->echo_active?Verb::deactivate_echo:Verb::activate_echo;
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    void jacket_active_key(bool down)noexcept{
        if(!down){jacket_active_held_=false;return;}if(jacket_active_held_)return;jacket_active_held_=true;
        if(!view_)return;
        const auto verb=view_->jacket_active?Verb::deactivate_jacket:Verb::activate_jacket;
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    void medusa_key(bool down)noexcept{
        if(!down){medusa_held_=false;return;}if(medusa_held_)return;medusa_held_=true;
        if(allowed(Verb::pickup_medusa)&&!queued_)queued_=Verb::pickup_medusa;
    }
    void medusa_belt_key(bool down)noexcept{
        if(!down){medusa_belt_held_=false;return;}if(medusa_belt_held_)return;medusa_belt_held_=true;
        if(!view_)return;
        const auto verb=view_->medusa_belt_active?Verb::unbelt_medusa:Verb::belt_medusa;
        if(allowed(verb)&&!queued_)queued_=verb;
    }
    void shared_pickup_key(bool down)noexcept{
        if(!down){shared_pickup_held_=false;return;}if(shared_pickup_held_)return;shared_pickup_held_=true;
        if(!queued_){if(allowed(Verb::pickup_shared_quest))queued_=Verb::pickup_shared_quest;else if(allowed(Verb::pickup_medkit))queued_=Verb::pickup_medkit;}
    }
    void weapon_pickup_key(bool down)noexcept{
        if(!down){weapon_pickup_held_=false;return;}if(weapon_pickup_held_)return;weapon_pickup_held_=true;
        if(allowed(Verb::pickup_weapon)&&!queued_)queued_=Verb::pickup_weapon;
    }
    void ammo_pickup_key(bool down)noexcept{
        if(!down){ammo_pickup_held_=false;return;}if(ammo_pickup_held_)return;ammo_pickup_held_=true;
        if(allowed(Verb::pickup_ammo)&&!queued_)queued_=Verb::pickup_ammo;
    }
    void weapon_cycle_key(bool down)noexcept{
        if(!down){weapon_cycle_held_=false;return;}if(weapon_cycle_held_)return;weapon_cycle_held_=true;
        if(allowed(Verb::cycle_weapon)&&!queued_)queued_=Verb::cycle_weapon;
    }
    void weapon_mode_key(bool down)noexcept{
        if(!down){weapon_mode_held_=false;return;}if(weapon_mode_held_)return;weapon_mode_held_=true;
        if(allowed(Verb::cycle_weapon_mode)&&!queued_)queued_=Verb::cycle_weapon_mode;
    }
    unsigned selected_extended()const noexcept{return selected_;}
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
