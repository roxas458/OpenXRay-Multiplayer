#pragma once
#include "original_surge_task_adapter_native.hpp"
#include "cop_surge_ppe_preflight.hpp"
#include "oxrmp/remote_live_weather.hpp"
#include "PostprocessAnimator.h"
#include "xrEngine/CameraManager.h"
#include "xrEngine/IGame_Level.h"
#include "xrSound/Sound.h"
#include "ai_sounds.h"
#include "xrEngine/Engine.h"
#include "Level.h"
#include <cstring>
#include <limits>

namespace oxrmp::cop_surge_av {
// No downloaded assets or arbitrary resource name from a peer. Only the
// original locally mounted sound theme and original manager can opt in.
inline constexpr original_surge_task::cop::Pin xr_sound_pin{6914,{{0x21,0xbc,0xb3,0x32,0x75,0x3d,0xc5,0xef,0x45,0xf6,0x08,0xe9,0xf7,0x80,0x9e,0xce,0x8d,0x17,0x24,0x17}},UINT64_C(0xddcf4fed02dd5c42)};
inline constexpr original_surge_task::cop::Pin theme_pin{25649,{{0xb2,0x03,0xc9,0xac,0x96,0x32,0x1c,0xa5,0x9c,0x08,0xae,0xb7,0xfb,0xd9,0xab,0x10,0x5d,0xed,0x1b,0xe5}},UINT64_C(0x9a452ad2efc77e18)};
inline constexpr original_surge_task::cop::Pin sound_config_pin{10807,{{0xdc,0x72,0x0a,0x4a,0x43,0xff,0x31,0x9b,0x2f,0x67,0xbe,0xf8,0x57,0xff,0xdb,0x99,0x77,0x86,0xd1,0x45}},UINT64_C(0x7c42614b9cfcbe28)};
inline bool stock_manager()noexcept{
    try{return original_surge_task::cop_resource("$game_scripts$","surge_manager.script",original_surge_task::cop::manager);}catch(...){return false;}
}
inline bool stock_quake_theme()noexcept{
    try{return original_surge_task::cop_resource("$game_scripts$","xr_sound.script",xr_sound_pin)&&
        original_surge_task::cop_resource("$game_scripts$","sound_theme.script",theme_pin)&&
        original_surge_task::cop_resource("$game_config$","misc\\script_sound.ltx",sound_config_pin);}catch(...){return false;}
}
inline bool mounted_shock()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_anims$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        string_path local{},path{};
        // Stock tries level first. This lane intentionally refuses an
        // unverified level override rather than playing a different effect.
        if(FS.path_exist("$level$")&&FS.exist(local,"$level$","surge_shock.ppe"))return false;
        if(!FS.exist(path,"$game_anims$","surge_shock.ppe"))return false;
        const auto* file=FS.GetFileDesc(path);if(!file||file->size_real<4||file->size_real>512*1024)return false;
        struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(path)};
        return in.p&&in.p->length()==file->size_real&&bounded_ppe(in.p->pointer(),in.p->length());
    }catch(...){return false;}
}
class Display final {
    CPostprocessAnimator* shock_{};
    ref_sound quake_;
    ISoundScene* sound_scene_{};
    bool manager_checked_{},manager_ok_{},shock_attempted_{},quake_attempted_{};
    std::optional<std::uint16_t> shock_phase_;
    bool projection_{};u32 last_pp_frame_=u32(-1);
    bool current_{};
    void stop_shock()noexcept{xr_delete(shock_);shock_phase_.reset();shock_attempted_=false;last_pp_frame_=u32(-1);}
    void stop_quake()noexcept{
        if(quake_._handle()&&sound_scene_&&DefaultSoundScene==sound_scene_)quake_.stop();
        quake_.destroy();sound_scene_=nullptr;quake_attempted_=false;
    }
public:
    Display()=default;Display(const Display&)=delete;Display& operator=(const Display&)=delete;
    ~Display(){clear();}
    void clear()noexcept{current_=false;stop_quake();stop_shock();manager_checked_=manager_ok_=false;}
    // Called only for a currently installed exact private native owner/ACK
    // and its fresh signed host stage. No action, actor mutation, Lua or AI.
    void observe(const std::optional<remote_live_weather::Stage>& stage,const Fvector& position)noexcept{
        current_=false;
        try{
            if(!stage||!remote_live_weather::valid(*stage)||!g_pGameLevel||!GEnv.Render||Device.Paused()||
               !_valid(position)||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){clear();return;}
            if(!manager_checked_){manager_checked_=true;manager_ok_=stock_manager();}
            if(!manager_ok_){clear();return;}
            current_=true;
            if(!(stage->flags&4))stop_shock();
            else if(stage->phase>=100){
                if(!shock_attempted_){shock_attempted_=true;if(mounted_shock()){
                    shock_=xr_new<CPostprocessAnimator>(1,true);shock_->Load("surge_shock.ppe");
                }}
                if(shock_&&shock_phase_!=stage->phase){
                    // Original setter: the actual host's observed diff_sec,
                    // not a local countdown or a new balance. Stock clamps
                    // factor during its native renderer Process.
                    shock_phase_=stage->phase;shock_->SetDesiredFactor(static_cast<float>(double(stage->phase)/90.),.1f);
                }
            }else stop_shock();
            if(!(stage->flags&8))stop_quake();
            else if(!quake_attempted_){
                quake_attempted_=true;string_path file{};
                if(GEnv.Sound&&Engine.Sound.IsSoundEnabled()&&Level().Sound&&DefaultSoundScene==Level().Sound&&
                   stock_quake_theme()&&FS.path_exist("$game_sounds$")&&FS.exist(file,"$game_sounds$","ambient\\earthquake",".ogg")&&
                   quake_.create("ambient\\earthquake",st_Effect,SOUND_TYPE_NO_SOUND)){
                    sound_scene_=DefaultSoundScene;
                    // Exact original loop is 3D at actor position. Use our
                    // actual solved guest point and no gameplay object/AI
                    // sound event owner. Never replay it at every frame.
                    quake_.play_at_pos(nullptr,position,sm_Looped);
                }
            }else if(sound_scene_&&DefaultSoundScene!=sound_scene_)stop_quake();
        }catch(...){clear();}
    }
    // Per-render scope of actual one-effector stock postprocess composition;
    // no independent actor CameraManager, camera transform, or game time.
    void begin_render()noexcept{
        projection_=false;
        if(!current_||!shock_||!GEnv.Render||last_pp_frame_==Device.dwFrame)return;
        last_pp_frame_=Device.dwFrame;
        try{
            SPPInfo effect=pp_zero;if(!shock_->Valid()||!shock_->Process(effect))return;
            SPPInfo affected=pp_identity;affected.add(effect);affected.sub(pp_identity);affected.normalize();
            if(!positive(affected.noise.grain))affected.noise.grain=pp_identity.noise.grain;
            clamp(affected.noise.grain,EPS_L,1000.f);affected.validate("OXRMP original surge presentation");
            projection_=true;GEnv.Render->SetPostProcessParams(affected);
        }catch(...){end_render();}
    }
    void end_render()noexcept{if(projection_&&GEnv.Render)CCameraManager::ResetPP();projection_=false;}
    struct RenderScope{Display& owner;explicit RenderScope(Display& o):owner(o){owner.begin_render();}~RenderScope(){owner.end_render();}};
    struct FrameScope{Display& owner;bool observed=false;explicit FrameScope(Display& o):owner(o){}~FrameScope(){if(!observed)owner.clear();}};
};
}
