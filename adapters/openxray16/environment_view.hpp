#pragma once
#include "oxrmp/environment.hpp"
#include <chrono>
#include <mutex>
#include <utility>
namespace oxrmp::environment_view {
inline std::uint64_t now_ms(){
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
// UI/renderer never call an ENet endpoint. Local epoch and level accompany
// every copy; a repeated packet cannot extend this presentation lease.
struct Publication{
    std::mutex guard; EnvironmentMirror mirror; std::uint64_t epoch=0,level=0;bool show_shelter=false;
};
inline Publication& publication(){static Publication p;return p;}
inline void clear(){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    p.epoch=p.level=0;p.show_shelter=false;p.mirror.clear();
}
inline bool update(std::uint64_t epoch,std::uint64_t level,const EnvironmentState& s,bool show_shelter=false){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    if(p.epoch!=epoch||p.level!=level){p.mirror.clear();p.epoch=epoch;p.level=level;}
    if(!show_shelter)p.show_shelter=false;
    if(!p.mirror.accept(epoch,level,s,now_ms()))return false;
    p.show_shelter=show_shelter;return true;
}
inline void hide_shelter(){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);p.show_shelter=false;
}
inline std::optional<std::pair<std::uint64_t,std::array<std::int32_t,3>>> shelter_target(std::uint64_t epoch){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    auto* s=p.mirror.state();
    if(!p.show_shelter||p.epoch!=epoch||!s||s->shelter.phase!=ShelterPhase::target||
       !p.mirror.sample(epoch,p.level,now_ms()))return {};
    return std::make_pair(p.level,s->shelter.point);
}
struct Scene { EnvironmentState state; EnvironmentView timing; };
inline std::optional<Scene> scene(){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    auto timing=p.mirror.sample(p.epoch,p.level,now_ms());if(!timing||!p.mirror.state()||!environment_visual_current(*p.mirror.state(),*timing))return {};
    return Scene{*p.mirror.state(),*timing};
}
inline std::uint64_t display_clock(std::uint64_t stock){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    auto s=p.mirror.sample(p.epoch,p.level,now_ms());
    return s? stock-stock%environment_day+s->clock_ms:stock;
}
}
