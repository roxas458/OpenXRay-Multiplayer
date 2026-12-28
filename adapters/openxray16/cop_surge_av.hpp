#pragma once
#include "original_surge_task_adapter_native.hpp"
#include "cop_surge_ppe_preflight.hpp"
#include "cop_surge_camera_preflight.hpp"
#include "ActorEffector.h"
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
inline bool mounted_final_fade()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_anims$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        string_path local{},path{};
        // Stock tries level first. This lane intentionally refuses an
        // unverified level override rather than playing a different effect.
        if(FS.path_exist("$level$")&&FS.exist(local,"$level$","surge_fade.ppe"))return false;
        if(!FS.exist(path,"$game_anims$","surge_fade.ppe"))return false;
        const auto* file=FS.GetFileDesc(path);if(!file||file->size_real<4||file->size_real>512*1024)return false;
        struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(path)};
        return in.p&&in.p->length()==file->size_real&&bounded_ppe(in.p->pointer(),in.p->length());
    }catch(...){return false;}
}
inline bool mounted_quake_camera()noexcept{
    try{
        if(!xr_FS||!FS.path_exist("$game_anims$")||!FS.path_exist("$level$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        string_path local{},path{};
        if(FS.path_exist("$level$")&&FS.exist(local,"$level$","camera_effects\\earthquake.anm"))return false;
        if(!FS.exist(path,"$game_anims$","camera_effects\\earthquake.anm"))return false;
        const auto* file=FS.GetFileDesc(path);if(!file||file->size_real<8||file->size_real>512*1024)return false;
        struct Close{IReader* p;~Close(){if(p)FS.r_close(p);}} in{FS.r_open(path)};
        return in.p&&in.p->length()==file->size_real&&bounded_camera_motion(in.p->pointer(),in.p->length());
    }catch(...){return false;}
}
class Display final {
    CPostprocessAnimator* shock_{};CPostprocessAnimator* final_fade_{};CAnimatorCamEffector* camera_{};
    // A confirmed personal final result is a one-shot edge, not the
    // continuous host stage. Retain the consumed edge through visual lease
    // withdrawal, pause and missing resources. Native scene retirement
    // destroys this owner, and new roles cannot borrow an old result.
    std::uint32_t final_serial_{};std::uint64_t final_step_{};
    ref_sound quake_,rumble_;
    ISoundScene* sound_scene_{};ISoundScene* rumble_scene_{};
    std::optional<float> rumble_volume_;
    bool manager_checked_{},manager_ok_{},shock_attempted_{},quake_attempted_{},rumble_attempted_{},camera_attempted_{};
    std::optional<std::uint16_t> shock_phase_;
    bool projection_{};u32 last_pp_frame_=u32(-1);
    bool current_{};
    struct CameraSample{u32 frame;Fvector before_p,before_d,before_n,p,d,n,r;};
    struct CameraDevice{Fvector p,d,n,r;Fmatrix view,inv,full,inv_full;};
    std::optional<CameraSample> camera_sample_;
    std::optional<CameraDevice> device_camera_;
    u32 last_camera_frame_=u32(-1);
    static bool same(const Fvector& a,const Fvector& b)noexcept{return _valid(a)&&_valid(b)&&a.x==b.x&&a.y==b.y&&a.z==b.z;}
    void stop_camera()noexcept{xr_delete(camera_);camera_sample_.reset();camera_attempted_=false;last_camera_frame_=u32(-1);}
    // Native original camera animator receives the already verified camera
    // basis once per actual owner frame. Keep the unshaken actor/input
    // unchanged and reject a malformed/obstructed transformed eye.
    void sample_camera()noexcept{
        if(!camera_||last_camera_frame_==Device.dwFrame)return;
        last_camera_frame_=Device.dwFrame;camera_sample_.reset();
        try{
            SCamEffectorInfo info;info.p=Device.vCameraPosition;info.d=Device.vCameraDirection;info.n=Device.vCameraTop;
            info.fFov=Device.fFOV;info.fAspect=Device.fASPECT;
            if(!_valid(info.p)||!_valid(info.d)||!_valid(info.n)||!camera_->Valid())return;
            const auto eye=info.p,dir=info.d,top=info.n;
            if(!camera_->ProcessCam(info)||!_valid(info.p)||!_valid(info.d)||!_valid(info.n)||info.fFov!=Device.fFOV||
               info.d.square_magnitude()<=EPS_L||info.n.square_magnitude()<=EPS_L)return;
            info.d.normalize();info.n.normalize();info.r.crossproduct(info.n,info.d);
            if(info.r.square_magnitude()<=EPS_L||std::abs(info.r.square_magnitude()-1.f)>.002f)return;
            info.n.crossproduct(info.d,info.r);
            const auto& bounds=Level().ObjectSpace.GetBoundingVolume();if(!bounds.contains(eye)||!bounds.contains(info.p))return;
            Fvector displacement;displacement.sub(info.p,eye);const float distance=displacement.magnitude();
            if(!std::isfinite(distance)||distance>2.f)return;
            if(distance>EPS_L){
                displacement.div(distance);collide::rq_result hit{};
                if(Level().ObjectSpace.RayPick(eye,displacement,distance,collide::rqtStatic,hit,nullptr))return;
            }
            camera_sample_=CameraSample{Device.dwFrame,eye,dir,top,info.p,info.d,info.n,info.r};
        }catch(...){camera_sample_.reset();}
    }
    void camera_begin_render()noexcept{
        if(!current_||!camera_sample_||camera_sample_->frame!=Device.dwFrame||device_camera_)return;
        const auto& sample=*camera_sample_;
        if(!same(sample.before_p,Device.vCameraPosition)||!same(sample.before_d,Device.vCameraDirection)||!same(sample.before_n,Device.vCameraTop))return;
        device_camera_=CameraDevice{Device.vCameraPosition,Device.vCameraDirection,Device.vCameraTop,Device.vCameraRight,
            Device.mView,Device.mInvView,Device.mFullTransform,Device.mInvFullTransform};
        Device.vCameraPosition=sample.p;Device.vCameraDirection=sample.d;Device.vCameraTop=sample.n;Device.vCameraRight=sample.r;
        Device.mView.build_camera_dir(sample.p,sample.d,sample.n);
        Device.mInvView.invert(Device.mView);Device.mFullTransform.mul(Device.mProject,Device.mView);
        Device.mInvFullTransform.invert_44(Device.mFullTransform);
    }
    void camera_end_render()noexcept{
        if(!device_camera_)return;const auto& saved=*device_camera_;
        Device.vCameraPosition=saved.p;Device.vCameraDirection=saved.d;Device.vCameraTop=saved.n;Device.vCameraRight=saved.r;
        Device.mView=saved.view;Device.mInvView=saved.inv;Device.mFullTransform=saved.full;Device.mInvFullTransform=saved.inv_full;
        device_camera_.reset();
    }

    void stop_shock()noexcept{xr_delete(shock_);shock_phase_.reset();shock_attempted_=false;}
    void stop_quake()noexcept{
        if(quake_._handle()&&sound_scene_&&DefaultSoundScene==sound_scene_)quake_.stop();
        quake_.destroy();sound_scene_=nullptr;quake_attempted_=false;
    }
    void stop_rumble()noexcept{
        if(rumble_._handle()&&rumble_scene_&&DefaultSoundScene==rumble_scene_)rumble_.stop();
        rumble_.destroy();rumble_scene_=nullptr;rumble_attempted_=false;rumble_volume_.reset();
    }
public:
    Display()=default;Display(const Display&)=delete;Display& operator=(const Display&)=delete;
    ~Display(){clear();}
    void clear_stage()noexcept{current_=false;stop_quake();stop_rumble();stop_shock();stop_camera();}
    void clear()noexcept{clear_stage();xr_delete(final_fade_);manager_checked_=manager_ok_=false;}
    // Existing authenticated, fully settled personal result; not a new
    // script action. A missing stage does not revoke a finished final edge
    // while the actual same-body role and its host sky lease remain fresh.
    void observe_final(const std::optional<remote_live_weather::Outcome>& outcome,bool live_body)noexcept{
        try{
            if(!live_body||!g_pGameLevel||!GEnv.Render||Device.Paused()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){clear();return;}
            if(!outcome||!remote_live_weather::valid(*outcome)||outcome->kind!=remote_live_weather::OutcomeKind::exposed_final||
               outcome->serial<=final_serial_||outcome->step<final_step_)return;
            final_serial_=outcome->serial;final_step_=outcome->step;
            if(!manager_checked_){manager_checked_=true;manager_ok_=stock_manager();}
            if(!manager_ok_||!mounted_final_fade())return;
            xr_delete(final_fade_);
            // The original final survivor callback adds id 4, non-cyclic.
            // No camera/input/story callback or health write is copied.
            final_fade_=xr_new<CPostprocessAnimator>(4,false);final_fade_->Load("surge_fade.ppe");
            const auto length=final_fade_->GetLength();
            if(!std::isfinite(length)||length<=0.f||length>60.f||!final_fade_->bOverlap)xr_delete(final_fade_);
        }catch(...){xr_delete(final_fade_);}
    }
    // Called only for a currently installed exact private native owner/ACK
    // and its fresh signed host stage. No action, actor mutation, Lua or AI.
    void observe(const std::optional<remote_live_weather::Stage>& stage,const Fvector& position)noexcept{
        current_=false;
        try{
            if(!g_pGameLevel||!GEnv.Render||Device.Paused()||
               !_valid(position)||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){clear();return;}
            if(!stage||!remote_live_weather::valid(*stage)){clear_stage();return;}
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
            // The new observed scalar provenance distinguishes the real
            // stock initial .25 assignment from a subsequent phase/180
            // setter. Legacy v2 or unknown volume never invents gain.
            const auto gain=remote_live_weather::rumble_gain(*stage);
            if(!gain)stop_rumble();
            else{
                if(!rumble_attempted_){
                    rumble_attempted_=true;string_path file{};
                    if(GEnv.Sound&&Engine.Sound.IsSoundEnabled()&&Level().Sound&&DefaultSoundScene==Level().Sound&&
                       stock_quake_theme()&&FS.path_exist("$game_sounds$")&&FS.exist(file,"$game_sounds$","ambient\\blowout_rumble",".ogg")&&
                       rumble_.create("ambient\\blowout_rumble",st_Effect,SOUND_TYPE_NO_SOUND)){
                        rumble_scene_=DefaultSoundScene;
                        rumble_.play_at_pos(nullptr,position,sm_Looped);
                    }
                }
                if(rumble_scene_&&DefaultSoundScene!=rumble_scene_)stop_rumble();
                else if(rumble_._feedback()&&rumble_volume_!=*gain){rumble_.set_volume(*gain);rumble_volume_=gain;}
            }
            if(!(stage->flags&8))stop_camera();
            else if(stage->phase>=140){
                if(!camera_attempted_){camera_attempted_=true;if(mounted_quake_camera()){
                    // Original cyclic earthquake animation, no script
                    // callback and no actual Actor camera manager.
                    camera_=xr_new<CAnimatorCamEffector>();camera_->SetType(static_cast<ECamEffectorType>(2));
                    camera_->SetCyclic(true);camera_->Start("camera_effects\\earthquake.anm");
                    if(!std::isfinite(camera_->GetAnimatorLength())||camera_->GetAnimatorLength()<=0.f)xr_delete(camera_);
                }}
                sample_camera();
            }else stop_camera();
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
    // Per-render scope of the actual stock overlapping postprocess effects;
    // no independent actor CameraManager or game time. The separately
    // sampled original quake camera is restored with the renderer scope.
    void begin_render()noexcept{
        projection_=false;
        camera_begin_render();
        if(((!current_||!shock_)&&!final_fade_)||!GEnv.Render||last_pp_frame_==Device.dwFrame)return;
        last_pp_frame_=Device.dwFrame;
        try{
            // Match stock CCameraManager::UpdatePPEffectors in reverse
            // installation order: original short final fade is newer than
            // the continuous shock. Both stock CPostprocessAnimators overlap.
            SPPInfo affected=pp_identity;unsigned count=0;
            const auto blend=[&](CPostprocessAnimator* pp){
                SPPInfo effect=pp_zero;
                if(!pp||!pp->bOverlap||!pp->Valid()||!pp->Process(effect))return false;
                affected.add(effect);affected.sub(pp_identity);affected.validate("OXRMP original surge composition");
                ++count;return true;
            };
            if(final_fade_&&!blend(final_fade_))xr_delete(final_fade_);
            if(current_&&shock_)(void)blend(shock_);
            if(!count)return;
            affected.normalize();
            if(!positive(affected.noise.grain))affected.noise.grain=pp_identity.noise.grain;
            clamp(affected.noise.grain,EPS_L,1000.f);affected.validate("OXRMP original surge presentation");
            projection_=true;GEnv.Render->SetPostProcessParams(affected);
        }catch(...){if(projection_&&GEnv.Render)CCameraManager::ResetPP();projection_=false;}
    }
    void end_render()noexcept{if(projection_&&GEnv.Render)CCameraManager::ResetPP();projection_=false;camera_end_render();}
    struct RenderScope{Display& owner;explicit RenderScope(Display& o):owner(o){owner.begin_render();}~RenderScope(){owner.end_render();}};
    struct FrameScope{Display& owner;bool observed=false;explicit FrameScope(Display& o):owner(o){}~FrameScope(){if(!observed)owner.clear();}};
};
}
