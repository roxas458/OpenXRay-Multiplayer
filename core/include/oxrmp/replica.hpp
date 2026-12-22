#pragma once
#include "oxrmp/protocol.hpp"
#include <map>
#include "oxrmp/motion_stream.hpp"
#include <utility>
namespace oxrmp {
struct Sample {
    std::array<float,3> position{}, look{};
    bool moving=false;
    float body_yaw=0;
    Motion motion=Motion::idle;
    Direction direction=Direction::forward;
    std::uint64_t appearance=0;
    Equipment equipment{};
    std::uint16_t health=1000;
    LoadoutDetail detail{};
    Action action{};
    double buffer_s=.100;
    double pose_age_s=10.; // local monotonic receive age, not supplied on wire
};
class Replicas {
public:
    bool apply(const Message&, double now);
    std::optional<Sample> sample(std::uint64_t id,double now) const;
    void clear() { peers_.clear(); }
    std::vector<std::pair<std::uint64_t,Sample>> visible(double now) const;
    std::size_t size() const { return peers_.size(); }
private:
    struct Track { bool ready=false, has=false; MotionStream stream{}; Pose to{}; double arrival=0; Action action{}; double action_at=0; };
    std::map<std::uint64_t,Track> peers_;
};
}
