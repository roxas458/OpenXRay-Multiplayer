#include "oxrmp/replica.hpp"
#include <algorithm>
#include <cmath>
namespace oxrmp {
bool Replicas::apply(const Message& m,double now) {
    if(!m.id || !std::isfinite(now)) return false;
    if(m.kind==Kind::joined) {
        if(peers_.size()>=8) return false;
        return peers_.try_emplace(m.id).second;
    }
    auto it=peers_.find(m.id);
    if(it==peers_.end()) return false;
    if(m.kind==Kind::left) { peers_.erase(it); return true; }
    auto& t=it->second;
    if(m.kind==Kind::ready) { t.ready=true; return true; }
    if(m.kind==Kind::action) {
        if(!t.ready || !valid_action(m.action) || m.action.sequence<=t.action.sequence
            || (t.action.sequence && now<t.action_at)) return false;
        t.action=m.action; t.action_at=now; return true;
    }
    if(m.kind!=Kind::pose || !t.ready || !valid_pose(m.pose) || (t.has && (m.pose.sequence<=t.to.sequence || now<t.arrival))) return false;
    Sample target;
    for(unsigned i=0;i<3;++i) {
        target.position[i]=m.pose.position[i]/100.f;
        target.look[i]=m.pose.look[i]/1000.f;
    }
    target.moving=m.pose.moving!=0;
    target.body_yaw=static_cast<float>(m.pose.body_yaw*pi/18000.0);
    target.motion=m.pose.motion; target.direction=m.pose.direction;
    auto previous=t.has?sample(m.id,now):std::nullopt;
    float distance2=0;
    if(previous) for(unsigned i=0;i<3;++i) {
        auto delta=target.position[i]-previous->position[i]; distance2+=delta*delta;
    }
    t.from=previous && distance2<=625.f?*previous:target;
    t.duration=t.has?std::clamp(now-t.arrival,0.06,0.15):0.10;
    t.to=m.pose; t.arrival=now; t.has=true;
    return true;
}
std::vector<std::pair<std::uint64_t,Sample>> Replicas::visible(double now) const {
    std::vector<std::pair<std::uint64_t,Sample>> result;
    for(const auto& entry:peers_) if(auto s=sample(entry.first,now)) result.emplace_back(entry.first,*s);
    return result;
}
std::optional<Sample> Replicas::sample(std::uint64_t id,double now) const {
    auto it=peers_.find(id);
    if(it==peers_.end() || !std::isfinite(now) || !it->second.has || now<it->second.arrival || now-it->second.arrival>2.0) return std::nullopt;
    const auto& t=it->second;
    auto a=static_cast<float>(std::clamp((now-t.arrival)/t.duration,0.0,1.0));
    Sample s; s.pose_age_s=now-t.arrival; float norm=0;
    for(unsigned i=0;i<3;++i) {
        s.position[i]=t.from.position[i]+(t.to.position[i]/100.f-t.from.position[i])*a;
        s.look[i]=t.from.look[i]+(t.to.look[i]/1000.f-t.from.look[i])*a;
        norm+=s.look[i]*s.look[i];
    }
    if(norm>0.0001f) { for(auto& x:s.look) x/=std::sqrt(norm); }
    else {
        norm=0;
        for(unsigned i=0;i<3;++i) { s.look[i]=t.to.look[i]/1000.f; norm+=s.look[i]*s.look[i]; }
        for(auto& x:s.look) x/=std::sqrt(norm);
    }
    const double yaw=t.to.body_yaw*pi/18000.0;
    const double delta=std::remainder(yaw-t.from.body_yaw,2*pi);
    s.body_yaw=static_cast<float>(std::remainder(t.from.body_yaw+delta*a,2*pi));
    s.moving=t.to.moving!=0; s.motion=t.to.motion; s.direction=t.to.direction;
    // Freeze the last known position during short packet gaps instead of
    // playing a walk/run cycle in place. The existing two-second expiry stays.
    if(now-t.arrival>0.35) {
        s.moving=false;
        if(s.motion==Motion::crouch_walk) s.motion=Motion::crouch_idle;
        else s.motion=Motion::idle;
    }
    s.appearance=t.to.appearance; s.equipment=t.to.equipment; s.health=t.to.health;
    if(t.action.sequence && now>=t.action_at && now-t.action_at<=0.25) s.action=t.action;
    return s;
}
}
