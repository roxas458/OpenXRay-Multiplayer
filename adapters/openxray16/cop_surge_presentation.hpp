#pragma once
#include "managed_scripted_emission.hpp"
#include "oxrmp/remote_live_weather.hpp"
namespace oxrmp::cop_surge_presentation {
namespace se=managed_scripted_emission;namespace rw=remote_live_weather;
using Clock=rw::Clock;
// Owner-thread observations only. Never used as an effect command or a
// durability witness. New scope/load expires all old visual results.
struct Book {
    se::World phase_world{},result_world{};Clock::time_point phase_at{},result_at{};
    std::optional<rw::Stage> phase;std::uint32_t result_serial{};bool result_pending{};
    std::array<std::optional<rw::HostOutcome>,bootstrap::max_managed_guests> outcomes{};
};
inline Book& book(){static Book b;return b;}
inline void observe_phase(const se::World& world,std::optional<rw::Stage> actual)noexcept{
    auto& b=book();b.phase_world=world;b.phase_at=Clock::now();b.phase=actual;
}
inline void begin_outcome(const se::World& world,std::uint32_t serial)noexcept{
    auto& b=book();if(!world.valid()||!serial)return;
    if(b.result_world.same_history(world)&&serial<=b.result_serial){b.result_pending=false;return;}
    b.result_world=world;b.result_serial=serial;b.result_pending=true;b.outcomes={};
}
inline void observe_outcomes(const se::World& world,std::uint32_t serial,const std::array<std::optional<rw::HostOutcome>,bootstrap::max_managed_guests>& actual)noexcept{
    auto& b=book();if(!(b.result_world==world)||b.result_serial!=serial||!b.result_pending)return;
    b.result_pending=false;b.result_at=Clock::now();b.outcomes=actual;
}
inline rw::HostExtras current(const se::World& world,bool active_wfx)noexcept{
    rw::HostExtras out;const auto& b=book();const auto now=Clock::now();
    const auto age=[&](auto at)->std::optional<std::uint16_t>{
        if(now<at||now-at>=std::chrono::milliseconds(rw::stage_ttl_ms))return {};
        return std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-at).count());
    };
    if(world.valid()&&active_wfx&&b.phase&&b.phase_world==world)if(const auto a=age(b.phase_at)){
        out.stage=b.phase;out.stage->age=*a;
    }
    if(world.valid()&&b.result_world==world)if(const auto a=age(b.result_at)){
        out.outcomes=b.outcomes;for(auto& row:out.outcomes)if(row)row->observation.age=*a;
    }
    return out;
}
}
