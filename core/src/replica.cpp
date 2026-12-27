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
    MotionPoint point;for(unsigned i=0;i<3;++i){
        point.p[i]=m.pose.position[i]/100.;point.look[i]=m.pose.look[i]/1000.;
    }
    point.yaw=m.pose.body_yaw*pi/18000.;
    point.moving=m.pose.moving!=0;point.motion=m.pose.motion;point.direction=m.pose.direction;
    if(!t.stream.push(point,m.pose.sequence,m.pose.capture_ms,now))return false;
    t.to=m.pose;t.arrival=now;t.has=true;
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
    const auto delay=t.stream.render_delay(now);const auto p=t.stream.sample(now,delay);if(!p)return {};
    Sample s;s.buffer_s=delay;s.pose_age_s=now-t.arrival;s.body_yaw=float(p->yaw);
    for(unsigned i=0;i<3;++i){s.position[i]=float(p->p[i]);s.look[i]=float(p->look[i]);}
    s.moving=p->moving; s.motion=p->motion; s.direction=p->direction;
    // Freeze the last known position during short packet gaps instead of
    // playing a walk/run cycle in place. The existing two-second expiry stays.
    if(now-t.arrival>0.35) {
        s.moving=false;
        if(s.motion==Motion::crouch_walk) s.motion=Motion::crouch_idle;
        else s.motion=Motion::idle;
    }
    s.detail=t.to.detail;s.appearance=t.to.appearance; s.equipment=t.to.equipment; s.health=t.to.health;
    if(t.action.sequence && now>=t.action_at && now-t.action_at<=0.25) s.action=t.action;
    return s;
}
}
