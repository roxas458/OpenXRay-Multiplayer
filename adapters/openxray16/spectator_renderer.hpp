#pragma once
#include "xrEngine/Render.h"
#include <cstdlib>
#include <string_view>
#ifndef _WIN32
#include <dlfcn.h>
#endif
namespace oxrmp::static_surface {
inline bool spectator_requested() noexcept {
    const auto* s=std::getenv("OXRMP_LOCAL_SPECTATOR");
    return s&&std::string_view(s)=="1";
}
// Only preloaded, known renderer modules. A peer can never choose a path, load
// a module, or enable this capability. Version mismatch preserves one-shot mode.
class RendererLease final {
    using Function=bool(*)(IRender*,unsigned);
    Function fn_=nullptr; IRender* owner_=nullptr;
    static Function find(IRender* expected) noexcept {
        if(!expected)return nullptr;
#if defined(_WIN32)
        for(const auto* name:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
            auto mod=GetModuleHandleW(name);if(!mod)continue;
            auto fn=reinterpret_cast<Function>(GetProcAddress(mod,"oxrmp_spectator_renderer_v1"));
            if(fn&&fn(expected,0))return fn;
        }
#elif defined(__linux__)
        if(auto* mod=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
            auto fn=reinterpret_cast<Function>(dlsym(mod,"oxrmp_spectator_renderer_v1"));dlclose(mod);
            if(fn&&fn(expected,0))return fn;
        }
#endif
        return nullptr;
    }
public:
    RendererLease()=default;
    RendererLease(const RendererLease&)=delete;
    ~RendererLease(){clear();}
    static bool available() noexcept{return spectator_requested()&&find(GEnv.Render);}
    bool acquire() noexcept {
        if(owner_)return false;
        auto fn=find(GEnv.Render);if(!fn||!fn(GEnv.Render,1))return false;
        fn_=fn;owner_=GEnv.Render;return true;
    }
    bool live()const noexcept{return owner_&&owner_==GEnv.Render&&fn_&&fn_(owner_,0);}
    bool finish_render()noexcept{return live()&&fn_(owner_,3);}
    void clear() noexcept {if(owner_&&owner_==GEnv.Render){finish_render();fn_(owner_,2);}owner_=nullptr;fn_=nullptr;}
};
}
