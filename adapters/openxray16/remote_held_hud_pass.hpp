#pragma once
#include "xrEngine/IRenderable.h"
#include "xrEngine/IGame_Level.h"
#include "xrEngine/Render.h"
#include "xrEngine/CustomHUD.h"
#include "xrEngine/device.h"
#include <array>
#include <atomic>
#include <cstdlib>
#include <optional>

namespace oxrmp::remote_held_hud {
// Visual submission only. No spatial registration, stock game object or
// fake CHudItem, no local inventory, no callback into actor gameplay.
class Root final:public IRenderable{
    RenderData data_{};
public:
    Root(){data_.xform.identity();data_.hud=true;data_.pROS_Allowed=false;}
    RenderData& GetRenderData()override{return data_;}
    void renderable_Render(u32,IRenderable*)override{} // never a world object
    IRender_ObjectSpecific* renderable_ROS()override{return nullptr;}
    bool renderable_ShadowGenerate()override{return false;}
    bool renderable_ShadowReceive()override{return false;}
    bool renderable_Invisible()override{return false;}
    void renderable_Invisible(bool)override{}
    bool renderable_HUD()override{return true;}
    void renderable_HUD(bool)override{}
};
struct Image {
    IGame_Level* level{};CCustomHUD* hud{};IRender* renderer{};Root* root{};
    std::array<IRenderVisual*,2> models{};std::array<Fmatrix,2> xforms{};u32 frame{};
};
struct Token {Image image{};std::atomic<bool> submitted{false};};
inline std::atomic<Token*> active{nullptr};
inline void draw_detached(IRender* renderer,u32 context_id)noexcept;
using SubmitFn=void(*)(IRender*,u32);
using RegisterFn=bool(*)(IRender*,unsigned,SubmitFn);
inline RegisterFn find_consumer(IRender* renderer)noexcept{
#if defined(_WIN32)
    for(const auto* name:{L"xrRender_GL.dll",L"xrRender_R4.dll",L"xrRenderPC_R4.dll"}){
        const auto module=GetModuleHandleW(name);if(!module)continue;
        const auto fn=reinterpret_cast<RegisterFn>(GetProcAddress(module,"oxrmp_spectator_detached_hud_v1"));
        if(fn&&fn(renderer,0,&draw_detached))return fn;
    }
#endif
    return nullptr;
}
// One explicit, drained RemoteScene render graph. Nothing is published by
// OnFrame, the ordinary camera graph, or a staged/loading/observer scene.
class Scope final{
    Token token_{};RegisterFn renderer_fn_{};bool armed_{};
public:
    explicit Scope(const std::optional<Image>& image)noexcept{
        if(!image||!image->level||!image->hud||!image->renderer||!image->root||!image->models[0]||!image->models[1]||
           image->level!=g_pGameLevel||image->level->pHUD!=image->hud||image->renderer!=GEnv.Render||image->frame!=Device.dwFrame)return;
        renderer_fn_=find_consumer(image->renderer);if(!renderer_fn_)return;
        token_.image=*image;Token* expected=nullptr;
        if(!active.compare_exchange_strong(expected,&token_,std::memory_order_release,std::memory_order_relaxed))return;
        if(!(armed_=renderer_fn_(image->renderer,1,&draw_detached))){
            expected=&token_;if(!active.compare_exchange_strong(expected,nullptr,std::memory_order_acq_rel))std::abort();
        }
    }
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    bool armed()const noexcept{return armed_;}
    // The caller MUST finish_render / join actual graph consumers first.
    void drained()noexcept{
        if(!armed_)return;
        // Actual render consumer must attest all its HUD queues are empty,
        // or that Render skipped the consumer entirely. No live root release.
        if(!renderer_fn_||!renderer_fn_(token_.image.renderer,2,&draw_detached))std::abort();
        auto* expected=&token_;
        if(!active.compare_exchange_strong(expected,nullptr,std::memory_order_acq_rel))std::abort();
        armed_=false;
    }
    ~Scope(){if(armed_)std::abort();}
};
inline void draw_detached(IRender* renderer,u32 context_id)noexcept{
    auto* token=active.load(std::memory_order_acquire);if(!token)return;
    const auto& image=token->image;
    if(renderer!=image.renderer||image.level!=g_pGameLevel||image.renderer!=GEnv.Render||image.frame!=Device.dwFrame||
       !image.level||image.level->pHUD!=image.hud||!image.root||!image.root->renderable_HUD()||
       token->submitted.exchange(true,std::memory_order_acq_rel))return;
    // Only the pinned actual main HUD R_dsgraph_structure::render_hud consumer invokes this. Like native
    // player_hud::render_hud, both local models are queued with HUD=true;
    // matrices are copied for the renderer's nonconst add_Visual interface.
    for(unsigned i=0;i<image.models.size();++i){auto matrix=image.xforms[i];image.renderer->add_Visual(context_id,image.root,image.models[i],matrix);}
}
}
