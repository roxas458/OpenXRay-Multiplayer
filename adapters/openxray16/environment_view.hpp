#pragma once
#include "oxrmp/environment.hpp"
#include <chrono>
#include <mutex>
namespace oxrmp::environment_view {
inline std::uint64_t now_ms(){
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
// UI/renderer never call an ENet endpoint. Local epoch and level accompany
// every copy; a repeated packet cannot extend this presentation lease.
struct Publication{
    std::mutex guard; EnvironmentMirror mirror; std::uint64_t epoch=0,level=0;
};
inline Publication& publication(){static Publication p;return p;}
inline void clear(){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    p.epoch=p.level=0;p.mirror.clear();
}
inline bool update(std::uint64_t epoch,std::uint64_t level,const EnvironmentState& s){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    if(p.epoch!=epoch||p.level!=level){p.mirror.clear();p.epoch=epoch;p.level=level;}
    return p.mirror.accept(epoch,level,s,now_ms());
}
struct Scene { EnvironmentState state; EnvironmentView timing; };
inline std::optional<Scene> scene(){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    auto timing=p.mirror.sample(p.epoch,p.level,now_ms());if(!timing)return {};
    return Scene{*p.mirror.state(),*timing};
}
inline std::uint64_t display_clock(std::uint64_t stock){
    auto& p=publication();std::lock_guard<std::mutex> lock(p.guard);
    auto s=p.mirror.sample(p.epoch,p.level,now_ms());
    return s? stock-stock%environment_day+s->clock_ms:stock;
}
}
