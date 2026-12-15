#pragma once
#include "oxrmp/protocol.hpp"
#include <map>
#include <array>
#include <set>
namespace oxrmp {
// Small session-scoped catalog. Positions are host supplied, in centimeters.
class WorldRuntime {
    WorldState state_;
    std::set<std::uint64_t> observed_only_;
    std::map<std::uint64_t,std::array<std::int32_t,3>> positions_;
public:
    bool add(std::uint64_t id,ObjectKind kind,const std::array<std::int32_t,3>& pos,bool open=false,bool locked=false,bool requestable=true) {
        if(positions_.size()>=32) return false;
        for(auto x:pos) if(x < -100000000 || x > 100000000) return false;
        if(!state_.add(id,kind,open,locked)) return false;
        positions_.emplace(id,pos); if(!requestable) observed_only_.insert(id); return true;
    }
    std::optional<WorldSnapshot> snapshot(std::uint64_t id) const {
        auto s=state_.get(id); if(!s) return std::nullopt; return WorldSnapshot{id,*s};
    }
    std::vector<WorldSnapshot> snapshots() const {
        std::vector<WorldSnapshot> result;
        for(const auto& e:positions_) if(auto s=snapshot(e.first)) result.push_back(*s);
        return result;
    }
    InteractionResult observe(std::uint64_t id,bool open,bool locked) {
        if(!observed_only_.count(id)) return InteractionResult::invalid;
        return state_.observe(id,open,locked);
    }
    InteractionResult apply(const Interaction& request,const Pose& last_pose) {
        if(observed_only_.count(request.object)) return InteractionResult::invalid;
        if(!valid_interaction(request) || !valid_pose(last_pose) || !last_pose.health) return InteractionResult::invalid;
        auto i=positions_.find(request.object);
        if(i==positions_.end()) return InteractionResult::unknown;
        double distance2=0;
        for(unsigned n=0;n<3;++n) { const double d=double(last_pose.position[n])-i->second[n]; distance2+=d*d; }
        if(distance2>90000.0) return InteractionResult::invalid;
        return state_.apply(request.object,request.revision,request.action);
    }
};
class WorldMirror {
    std::map<std::uint64_t,WorldObject> states_;
public:
    bool apply(const WorldSnapshot& s) {
        if(!valid_snapshot(s)) return false;
        auto i=states_.find(s.object);
        if(i!=states_.end()) {
            if(i->second.kind!=s.state.kind || i->second.revision>=s.state.revision) return false;
            i->second=s.state; return true;
        }
        if(states_.size()>=32) return false;
        states_.emplace(s.object,s.state); return true;
    }
    std::optional<WorldObject> get(std::uint64_t id) const {
        auto i=states_.find(id); return i==states_.end()?std::nullopt:std::optional<WorldObject>{i->second};
    }
};
}
