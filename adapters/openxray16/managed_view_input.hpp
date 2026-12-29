#pragma once
#include "oxrmp/native_guest_motion_input.hpp"
#include <array>

namespace oxrmp::static_surface {
// Only retained own exact local native scene/ACK may mint an input sample.
// No camera/actor transform, physics, stock input callback or weapon action.
class ManagedViewInput final{
public:
    enum Key:unsigned {forward,back,left,right,run_left,run_right,crouch_left,crouch_right,precision,jump,sprint,crouch_toggle,count};
    struct Receipt {native_guest_actor::View host;native_guest_role::Frame role;};
private:
    using Clock=native_guest_motion::Clock;
    static constexpr auto tap_window=std::chrono::milliseconds(75);
    std::array<bool,count> keys_{};std::optional<native_guest_role::Frame> last_;
    std::optional<Clock::time_point> pending_jump_; // one actual local press before next attempted sample
    const bool stock_defaults_;
    bool focused_{},armed_{},jump_blocked_{},sprint_latched_{},crouch_latched_{};int yaw_{},pitch_{};
    static int wrap(int yaw){return (yaw+54000)%36000-18000;}
public:
    explicit ManagedViewInput(bool stock_defaults=false)noexcept:stock_defaults_(stock_defaults){}
    void clear()noexcept{keys_.fill(false);last_.reset();pending_jump_.reset();armed_=false;jump_blocked_=false;sprint_latched_=false;crouch_latched_=false;}
    void focus(bool active)noexcept{focused_=active;if(!active)clear();}
    // Brief OV8/ACK skew: no packet, no delayed jump; releases still matter
    // for other physically held continuous axes of this SAME retained role.
    // New presses/mouse during the gap are not queued or replayed.
    void suspend(bool clear_continuous=false)noexcept{
        armed_=false;pending_jump_.reset();sprint_latched_=false;crouch_latched_=false;
        jump_blocked_=jump_blocked_||keys_[jump];keys_[jump]=false;
        if(clear_continuous)keys_.fill(false);
    }
    bool activate(const Receipt& one)noexcept{
        namespace ng=native_guest_actor;namespace nr=native_guest_role;
        const auto& a=one.host;const auto& r=one.role;
        if(!ng::valid(a)||!nr::valid(r)||r.op!=nr::Op::grant||r.scope.actor_sequence>a.sequence||
           !(r.scope.identity==ng::game_identity(a))||!(r.scope.token==a.offer)||r.scope.world!=a.world||r.scope.grant!=a.grant||
           (last_&&(!nr::follows(last_->scope,r.scope)||r.sequence<last_->sequence||r.solved.role!=last_->solved.role||
             r.solved.step<last_->solved.step||(r.sequence==last_->sequence&&
                (!(r.solved==last_->solved)||!native_guest_motion::exact_scope(r.scope,last_->scope)))))){clear();return false;}
        if(!focused_){suspend(true);return true;}
        if(!last_){keys_.fill(false);pending_jump_.reset();jump_blocked_=false;}
        if(!armed_){yaw_=a.body.yaw;pitch_=a.pitch;}
        last_=r;armed_=true;return true;
    }
    void key(Key key,bool down,Clock::time_point now=Clock::now())noexcept{
        if(key>=count)return;
        if(!down){keys_[key]=false;if(key==jump)jump_blocked_=false;return;}
        if(key==jump&&!armed_){jump_blocked_=true;return;}
        if(focused_&&armed_&&!(key==jump&&jump_blocked_)){
            // A physical down/up can fall entirely between two OR input
            // samples. Only an actual new press on the currently armed
            // same owner is retained; keyboard repeats do not renew it.
            if(!keys_[key]){
                if(stock_defaults_&&key==sprint)sprint_latched_=!sprint_latched_;
                if(stock_defaults_&&key==crouch_toggle){crouch_latched_=!crouch_latched_;sprint_latched_=false;}
            }
            if(key==jump&&!keys_[jump])pending_jump_=now;
            keys_[key]=true;
        }
    }
    bool precision_held()const noexcept{return focused_&&armed_&&last_&&keys_[precision];}
    // First-eye movement is a read-only original clip selected from the
    // actual acknowledged body. These local action edges can only suppress
    // that display, not produce a movement/animation receipt.
    bool held_hud_presentation(bool solved_locomotion=false)const noexcept{return focused_&&armed_&&last_&&
        (solved_locomotion||(!pending_jump_&&!keys_[jump]&&!keys_[sprint]&&!sprint_latched_));}
    bool ordinary_hud_presentation()const noexcept{return focused_&&armed_&&last_&&!pending_jump_&&
        !keys_[precision]&&!keys_[jump]&&!keys_[sprint]&&!sprint_latched_;}
    bool idle_presentation()const noexcept{return focused_&&armed_&&last_&&!pending_jump_&&
        !keys_[precision]&&!keys_[forward]&&!keys_[back]&&!keys_[left]&&!keys_[right]&&!keys_[jump]&&
        !keys_[crouch_left]&&!keys_[crouch_right]&&!keys_[sprint]&&!crouch_latched_&&!sprint_latched_;}
    void mouse(int x,int y)noexcept{
        if(!armed_||!focused_)return;
        yaw_=wrap(yaw_+12*std::clamp(x,-128,128));
        pitch_=std::clamp(pitch_-12*std::clamp(y,-128,128),-8900,8900);
    }
    std::optional<native_guest_motion::Wish> sample(Clock::time_point now=Clock::now())noexcept{
        // This is the one attempted movement send, not a pending action
        // queue. Consume the tap before validation or network result: no
        // retry after send pressure, receipt loss, focus change or expiry.
        const auto tap=pending_jump_;pending_jump_.reset();
        if(!armed_||!focused_||!last_)return {};
        const bool quick_jump=tap&&now>=*tap&&now-*tap<tap_window;
        const int f=int(keys_[forward])-int(keys_[back]),s=int(keys_[right])-int(keys_[left]);
        const int magnitude=f&&s?70:100;
        const bool crouched=keys_[crouch_left]||keys_[crouch_right]||crouch_latched_;
        if(stock_defaults_){
            // In original CoP accel is a walk modifier; normal movement
            // runs. Sprint_toggle is an edge, not a held button.
            const bool walking=keys_[run_left]||keys_[run_right]||keys_[precision];
            // Cancel before creating the next wish when stock would clear
            // sprint on lack of forward movement, side-step or crouch.
            if(f<=0||s||walking||crouched||keys_[jump]||quick_jump)sprint_latched_=false;
            return native_guest_motion::Wish{{std::int16_t(f*magnitude),std::int16_t(s*magnitude),std::int16_t(yaw_),std::int16_t(pitch_)},
                sprint_latched_?native_guest_motion::Pace::sprint:walking?native_guest_motion::Pace::walk:native_guest_motion::Pace::run,
                crouched,keys_[precision],keys_[jump]||quick_jump};
        }
        return native_guest_motion::Wish{{std::int16_t(f*magnitude),std::int16_t(s*magnitude),std::int16_t(yaw_),std::int16_t(pitch_)},
            keys_[sprint]?native_guest_motion::Pace::sprint:keys_[run_left]||keys_[run_right]?native_guest_motion::Pace::run:native_guest_motion::Pace::walk,
            keys_[crouch_left]||keys_[crouch_right],keys_[precision],keys_[jump]||quick_jump};
    }
};
// Physical keyboard routing in the remote native frontend. Remember an
// accepted scancode's exact logical movement key until release even if
// settings change. Distinct primary/secondary keys share a held action.
// A modal focus reset removes the movement intent, not the physical mapping:
// no held toggle or direction is replayed on the next owner activation.
template<std::size_t N> class ManagedMovementKeys final {
    using Key=ManagedViewInput::Key;
    std::array<std::optional<Key>,N> held_{};
    std::array<unsigned,ManagedViewInput::count> counts_{};
public:
    bool release(int raw,ManagedViewInput& input)noexcept{
        if(raw<0||std::size_t(raw)>=held_.size()||!held_[raw])return false;
        const auto key=*held_[raw];held_[raw].reset();
        if(counts_[key]&&--counts_[key]==0)input.key(key,false);
        return true;
    }
    bool key(int raw,std::optional<Key> bound,bool down,ManagedViewInput& input)noexcept{
        if(raw<0||std::size_t(raw)>=held_.size())return false;
        if(!down)return release(raw,input)||bool(bound);
        if(held_[raw])return true;
        if(!bound||*bound>=ManagedViewInput::count)return false;
        held_[raw]=*bound;if(++counts_[*bound]==1)input.key(*bound,true);
        return true;
    }
    void clear()noexcept{held_.fill(std::nullopt);counts_.fill(0);}
};

}
