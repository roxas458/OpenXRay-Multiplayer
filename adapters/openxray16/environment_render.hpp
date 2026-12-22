#pragma once
#include "environment_view.hpp"
#include "environment_assets.hpp"
#include "environment_scope.hpp"
#include <memory>
#include "oxrmp/campaign.hpp"
namespace oxrmp::environment_render {
// Stores no engine catalog pointer between frames. Cached positions are checked
// against the full descriptor key; an independent guest WFX may resort its list.
struct Hint { bool fx=false;std::string name;std::size_t index=0; };
struct Resources {
    std::array<std::unique_ptr<CEnvDescriptor>,2> shadow;
    std::array<Hint,2> hints;
    std::uint32_t blocked=0;std::uint64_t retry_at=0;
};
inline Resources& resources(){static Resources r;return r;}
inline void release(){
    auto& r=resources();
#ifdef XR_COMPILER_GCC
    // At this pin FactoryPtr::DestroyObject on GCC only nulls the pointer.
    // These are OUR two renderer-owned descriptors, not retail catalog handles.
    for(auto& d:r.shadow)if(d&&d->m_pDescriptor)
        GEnv.RenderFactory->DestroyEnvDescriptorRender(&*d->m_pDescriptor);
#endif
    r=Resources{};
}
inline CEnvDescriptor* find_frame(CEnvironment& e,std::uint64_t key,Hint& hint){
    if(!hint.name.empty()){
        auto& m=hint.fx?e.WeatherFXs:e.WeatherCycles;auto it=m.find(shared_str(hint.name.c_str()));
        if(it!=m.end()&&hint.index<it->second.size()){
            auto* p=it->second[hint.index];if(environment_assets::key(p)==key)return p;
        }
    }
    std::size_t budget=8192;
    for(bool fx:{false,true})for(const auto& series:fx?e.WeatherFXs:e.WeatherCycles){
        for(std::size_t i=0;i<series.second.size();++i){
            if(!budget--)return nullptr;
            auto* p=series.second[i];if(environment_assets::key(p)==key){
                hint={fx,series.first.c_str(),i};return p;
            }
        }
    }
    return nullptr;
}
// Scope exists only inside CGamePersistent::OnFrame, around the original
// IGame_Persistent pass. Its native rain, lens flare, thunder and renderer use
// our PRIVATE descriptor copies exactly once. Restore local script-visible
// selectors, WFX timer and clock before the scheduler/WeathersUpdate runs.
// No ALife/game clock, object, RNG seed, Lua state or save is written.
class Frame{
    PresentationScope<CEnvironment,CEnvDescriptor> scope_;
public:
    Frame(const Frame&)=delete;Frame& operator=(const Frame&)=delete;
    Frame(CEnvironment* context,const char* level){
        auto sc=environment_view::scene();
        if(!context||!level||!sc||sc->state.level!=campaign_level_id(std::string("openxray16:")+level)){
            if(resources().shadow[0])release();
            return;
        }
        auto& e=*context;
        if(!e.CurrentWeather||e.CurrentWeather->size()<2)return;
        const auto& s=sc->state;auto& r=resources();
        auto now=environment_view::now_ms();if(r.blocked==s.revision&&now<r.retry_at)return;
        const auto refuse=[&](){r.blocked=s.revision;r.retry_at=now+1000;};
        if(e.WeatherCycles.find(shared_str(s.cycle.c_str()))==e.WeatherCycles.end()||
            (!s.effect.empty()&&e.WeatherFXs.find(shared_str(s.effect.c_str()))==e.WeatherFXs.end())){refuse();return;}
        std::array<CEnvDescriptor*,2> local{};
        for(unsigned i=0;i<2;++i){
            local[i]=find_frame(e,s.frame_key[i],r.hints[i]);if(!local[i]){refuse();return;}
        }
        for(unsigned i=0;i<2;++i){
            if(!r.shadow[i])r.shadow[i]=std::make_unique<CEnvDescriptor>(shared_str("00:00:00"));
            // Copy updates GPU refs across device resets without aliasing or
            // writing the retail catalog. It preserves our own private time.
            r.shadow[i]->copy(*local[i]);r.shadow[i]->exec_time=float(s.frame_ms[i])*.001f;
        }
        r.blocked=0;
        auto sample=bracket_clock(s.frame_ms[0],s.frame_ms[1],sc->timing.sky_ms);
        scope_.enter(e,r.shadow[0].get(),r.shadow[1].get(),float(sample)*.001f,float(s.factor_milli)*.001f,s.soc_style);
    }
};
}
