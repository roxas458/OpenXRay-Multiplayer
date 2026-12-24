#pragma once
#include "oxrmp/observer_control.hpp"
#include <algorithm>
#include <iterator>
namespace oxrmp::static_surface {
// Only local wishes: no coordinates, velocity, health, item, use or script
// command. First look is seeded by the host's acknowledged body, never by the
// title screen or host story actor camera. Camera rendering never reads this.
class ObserverInput final {
public:
    enum Axis {forward,back,left,right};
private:
    bool keys_[4]{};
    bool focused_=false, seeded_=false;
    int yaw_{},pitch_{};
    static int wrap(int yaw){return (yaw+54000)%36000-18000;}
public:
    void focus(bool active)noexcept{
        focused_=active;
        if(!active){std::fill(std::begin(keys_),std::end(keys_),false);seeded_=false;}
    }
    void key(Axis which,bool down)noexcept{keys_[which]=focused_&&down;}
    bool acknowledge(const observer_control::View& actual)noexcept{
        if(!actual.sequence||!actual.grant_serial||!companion_input::valid(actual.body)||actual.pitch<-8900||actual.pitch>8900)return false;
        if(!seeded_){yaw_=actual.body.yaw;pitch_=actual.pitch;seeded_=focused_;}
        return true;
    }
    void mouse(int x,int y) noexcept{
        if(!focused_||!seeded_)return;
        // A bounded 0.12 degree per relative mouse count; never consume
        // raw device coordinates or authorize the requested angle locally.
        yaw_=wrap(yaw_+12*std::clamp(x,-128,128));
        pitch_=std::clamp(pitch_-12*std::clamp(y,-128,128),-8900,8900);
    }
    companion_input::Move sample()const noexcept{
        int f=0,s=0;
        if(focused_&&seeded_){f=int(keys_[forward])-int(keys_[back]);s=int(keys_[right])-int(keys_[left]);}
        const int magnitude=f&&s?70:100;
        return {std::int16_t(f*magnitude),std::int16_t(s*magnitude),std::int16_t(yaw_),std::int16_t(pitch_)};
    }
};
}
