#pragma once
#include "environment_render.hpp"
#include "oxrmp/native_atmosphere.hpp"
#include <string>
#include <string_view>

namespace oxrmp::environment_native {
// Owned by one retained persistent Viewer. The actual engine environment
// performs one ordinary presentation pass; selectors/time are restored. No
// Game clock, A-Life, script, damage, local surge scheduler or new audio.
class Atmosphere final {
    environment_render::Resources resources_;
    std::optional<native_atmosphere::Scope> owner_;
    std::string status_;
    std::string shelter_;
public:
    Atmosphere()=default;Atmosphere(const Atmosphere&)=delete;Atmosphere& operator=(const Atmosphere&)=delete;
    ~Atmosphere(){clear();}
    void clear(){environment_render::release(resources_);owner_.reset();status_.clear();shelter_.clear();}
    void frame(CEnvironment& e,const std::optional<native_atmosphere::Presentation>& view){
        // The native quest objective is a separate real source. A missing
        // local sky descriptor or the end of a WFX must not erase a still
        // fresh host task, or turn the task into a safety/immunity claim.
        std::string objective;
        if(view&&view->image&&view->image->sample){
            const auto& s=view->image->sample->sky;
            if(view->has_shelter_distance)objective="HOST SHELTER OBJECTIVE | "+std::to_string(view->shelter_m)+" m";
            else if(s.shelter.phase==ShelterPhase::target||s.shelter.phase==ShelterPhase::unlocated)
                objective="HOST SHELTER OBJECTIVE ACTIVE";
            if(view->contact==native_atmosphere::ContactState::inside)objective+=" | INSIDE MARKED AREA";
            else if(view->contact==native_atmosphere::ContactState::outside)objective+=" | OUTSIDE MARKED AREA";
        }
        // Once the last actual WFX countdown ends, its descriptor pair is no
        // longer an observation of the sky. Wait for the next host sample.
        if(view&&view->image&&view->image->sample&&environment_visual_current(view->image->sample->sky,view->timing)){
            const auto& f=*view->image;const auto& s=f.sample->sky;
            if(!owner_||!native_atmosphere::same_owner(*owner_,f.scope)){clear();owner_=f.scope;}
            // A re-used host descriptor is always resolved by installed local
            // key/cycle, not a received path or script/console command.
            {
                environment_render::Frame projection(e,s,view->timing,resources_);
                if(projection.active()){
                    e.OnFrame();
                    status_="OXRMP: HOST SKY " + std::to_string(view->timing.clock_ms/3600000) + ":" +
                        (view->timing.clock_ms/60000%60<10?"0":"")+std::to_string(view->timing.clock_ms/60000%60);
                    if(!s.effect.empty())status_+=" | WFX: "+s.effect;
                    shelter_=std::move(objective);return;
                }
            }
        }
        // Explicit unavailable/legacy source: use local presentation only, no
        // stale host phase, and do not claim matched particles/damage/weather.
        e.OnFrame();clear();shelter_=std::move(objective);
    }
    std::string_view status()const noexcept{return status_.empty()?std::string_view("OXRMP: HOST ATMOSPHERE UNAVAILABLE (LOCAL SKY)"):std::string_view(status_);}
    const std::string& shelter()const noexcept{return shelter_;}
};
}
