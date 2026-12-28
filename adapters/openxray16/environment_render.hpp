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
    std::optional<EnvironmentCatalogMiss> miss;
};
inline Resources& resources(){static Resources r;return r;}
inline void release_shadows(Resources& r){
#ifdef XR_COMPILER_GCC
    // At this pin FactoryPtr::DestroyObject on GCC only nulls the pointer.
    // These are OUR two renderer-owned descriptors, not retail catalog handles.
    for(auto& d:r.shadow)if(d&&d->m_pDescriptor)
        GEnv.RenderFactory->DestroyEnvDescriptorRender(&*d->m_pDescriptor);
#endif
    r.shadow={};r.hints={};
}
inline void release(Resources& r){
    release_shadows(r);r.miss.reset();
}
inline void release(){release(resources());}
inline CEnvDescriptor* find_frame(CEnvironment& e,std::uint64_t key,const std::string& effect,Hint& hint){
    if(!key)return nullptr;
    if(!hint.name.empty()&&(!hint.fx||(!effect.empty()&&hint.name==effect))){
        auto& m=hint.fx?e.WeatherFXs:e.WeatherCycles;auto it=m.find(shared_str(hint.name.c_str()));
        if(it!=m.end()&&hint.index<it->second.size()){
            auto* p=it->second[hint.index];if(environment_assets::key(p)==key)return p;
        }
    }
    std::size_t budget=8192;
    for(bool fx:{false,true})for(const auto& series:fx?e.WeatherFXs:e.WeatherCycles){
        // Stock WFX copies its leading/trailing frames *from the previous
        // cycle*. All installed cycles are valid transition sources, but not
        // mutable placeholders left by an unrelated local effect.
        if(fx&&(effect.empty()||!series.first.c_str()||effect!=series.first.c_str()))continue;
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
    bool active_=false;
    void begin(CEnvironment& e,const EnvironmentState& s,const EnvironmentView& timing,Resources& r){
        if(!e.CurrentWeather||e.CurrentWeather->size()<2||!valid_environment(s)||!environment_visual_current(s,timing)||
           bool(e.Current[0])!=bool(e.Current[1])||(e.bWFX&&(!e.Current[0]||!std::isfinite(e.wfx_time)||
               (e.wfx_time<=0.f&&(!e.CurrentCycleName.size()||e.WeatherCycles.find(e.CurrentCycleName)==e.WeatherCycles.end()||
                   !e.WFX_end_desc[0]||!e.WFX_end_desc[1])))))return;
        const auto now=environment_view::now_ms();
        if(r.miss&&r.miss->matches(s,now))return;
        const auto refuse=[&](){r.miss=EnvironmentCatalogMiss::record(s,now);};
        if(e.WeatherCycles.find(shared_str(s.cycle.c_str()))==e.WeatherCycles.end()||
            (!s.effect.empty()&&e.WeatherFXs.find(shared_str(s.effect.c_str()))==e.WeatherFXs.end())){refuse();return;}
        std::array<CEnvDescriptor*,2> local{};
        for(unsigned i=0;i<2;++i){
            local[i]=find_frame(e,s.frame_key[i],s.effect,r.hints[i]);if(!local[i]){refuse();return;}
        }
        for(unsigned i=0;i<2;++i){
            if(!r.shadow[i]||!r.shadow[i]->m_pDescriptor)r.shadow[i]=std::make_unique<CEnvDescriptor>(shared_str("00:00:00"));
            if(!r.shadow[i]->m_pDescriptor){refuse();return;}
            // Copy updates GPU refs across device resets without aliasing or
            // writing the retail catalog. It preserves our own private time.
            r.shadow[i]->copy(*local[i]);r.shadow[i]->exec_time=float(s.frame_ms[i])*.001f;
        }
        r.miss.reset();
        const auto sample=bracket_clock(s.frame_ms[0],s.frame_ms[1],timing.sky_ms);
        scope_.enter(e,r.shadow[0].get(),r.shadow[1].get(),float(sample)*.001f,float(s.factor_milli)*.001f,s.soc_style);
        active_=true;
    }
public:
    Frame(const Frame&)=delete;Frame& operator=(const Frame&)=delete;
    Frame(CEnvironment* context,const char* level){
        const auto sc=environment_view::scene();
        if(!context||!level||!sc||sc->state.level!=campaign_level_id(std::string("openxray16:")+level)){
            if(resources().shadow[0]||resources().shadow[1]||resources().miss)release();
            return;
        }
        begin(*context,sc->state,sc->timing,resources());
    }
    // Native persistent Viewer owns distinct shadows and a scoped exact OV6
    // receipt. No global legacy EnvMirror or independent SP weather state.
    Frame(CEnvironment& context,const EnvironmentState& s,const EnvironmentView& timing,Resources& owned){begin(context,s,timing,owned);}
    bool active()const noexcept{return active_;}
};
}
