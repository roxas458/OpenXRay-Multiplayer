#pragma once
#include "xrEngine/Render.h"
#include "static_surface_mode.hpp"
#include <cstdlib>
#include <string_view>
#ifndef _WIN32
#include <dlfcn.h>
#endif
namespace oxrmp::static_surface {
// Only preloaded, known renderer modules. A peer can never choose a path, load
// a module, or enable this capability. Version mismatch preserves one-shot mode.
class RendererLease final {
    using Function=bool(*)(IRender*,unsigned);
    Function fn_=nullptr; IRender* owner_=nullptr;bool control_=false;
    static Function find(IRender* expected,bool control) noexcept {
        if(!expected)return nullptr;
        const char* symbol=control?"oxrmp_spectator_renderer_v2":"oxrmp_spectator_renderer_v1";
#if defined(_WIN32)
        for(const auto* name:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
            auto mod=GetModuleHandleW(name);if(!mod)continue;
            auto fn=reinterpret_cast<Function>(GetProcAddress(mod,symbol));
            if(fn&&fn(expected,0))return fn;
        }
#elif defined(__linux__)
        if(auto* mod=dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)){
            auto fn=reinterpret_cast<Function>(dlsym(mod,symbol));dlclose(mod);
            if(fn&&fn(expected,0))return fn;
        }
#endif
        return nullptr;
    }
public:
    RendererLease()=default;
    RendererLease(const RendererLease&)=delete;
    ~RendererLease(){clear();}
    static bool available() noexcept{return spectator_requested()&&find(GEnv.Render,control_requested());}
    bool acquire() noexcept {
        if(owner_)return false;
        const bool control=control_requested();auto fn=find(GEnv.Render,control);if(!fn||!fn(GEnv.Render,1))return false;
        fn_=fn;owner_=GEnv.Render;control_=control;return true;
    }
    bool live()const noexcept{return owner_&&owner_==GEnv.Render&&fn_&&fn_(owner_,0);}
    bool camera_ready(bool ready)noexcept{return live()&&(!control_||fn_(owner_,ready?5u:4u));}
    bool finish_render()noexcept{return live()&&fn_(owner_,3);}
    void clear() noexcept {if(owner_&&owner_==GEnv.Render){finish_render();fn_(owner_,2);}owner_=nullptr;fn_=nullptr;control_=false;}
};
}
