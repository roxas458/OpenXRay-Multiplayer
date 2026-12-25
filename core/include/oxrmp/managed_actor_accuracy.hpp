#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace oxrmp::managed_actor_accuracy {
// This samples ONLY a completed native solver step's actual private camera
// direction and native elapsed solver time. The ordinary stock actor gets
// fCurAVelocity from consecutive real first-eye direction vectors. A private
// actor is not in ordinary cam_Update; no render dt or peer angular value
// may substitute. First/invalid/gapped samples grant no accuracy witness.
using Direction=std::array<float,3>;
struct Frame {std::uint64_t step{};double elapsed{};Direction direction{};};
class AngularTrack final {
    std::optional<Frame> previous_;
    static bool valid(const Direction& d)noexcept {
        double magnitude=0.;for(auto v:d){if(!std::isfinite(v))return false;magnitude+=double(v)*v;}
        return std::abs(std::sqrt(magnitude)-1.)<=.001;
    }
public:
    void reset()noexcept{previous_.reset();}
    std::optional<float> observe(std::uint64_t step,double elapsed,const Direction& direction)noexcept {
        if(!step||!std::isfinite(elapsed)||elapsed<0.||!valid(direction)){reset();return {};}
        const Frame now{step,elapsed,direction};
        if(!previous_){previous_=now;return {};}
        if(step<=previous_->step||elapsed<=previous_->elapsed){reset();return {};}
        const auto dt=elapsed-previous_->elapsed;
        double magnitude=0.;for(unsigned n=0;n<3;++n){const double v=double(direction[n])-previous_->direction[n];magnitude+=v*v;}
        previous_=now;
        // A missing/very long owner sample cannot assert a current velocity.
        if(dt<.000001||dt>.25)return {};
        const auto speed=float(std::sqrt(magnitude)/dt);
        return std::isfinite(speed)&&speed>=0.f?std::optional<float>(speed):std::nullopt;
    }
    bool current(std::uint64_t step,const Direction& direction)const noexcept {
        return previous_&&previous_->step==step&&previous_->direction==direction;
    }
};
}
