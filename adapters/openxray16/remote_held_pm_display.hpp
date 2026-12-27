#pragma once
#include "remote_held_hud_pass.hpp"
#include "Level.h"
#include "remote_native_optic.hpp"
#include "prepared_guest_view_contract.hpp"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "Include/xrRender/RenderVisual.h"
#include "xrCore/Animation/Motion.hpp"
#include "xrCore/Animation/Bone.hpp"
#include <chrono>
#include "xrUICore/ui_base.h"

namespace oxrmp::remote_held_hud {
// First verified original CoP first-eye stock idle presentation. No stock
// player_hud/CHudItem ownership is synthesized. The original arms and PM
// models are separate local render resources, not world/stock inventory items.
class IdlePM final{
    struct Model {IRenderVisual* visual{};IKinematicsAnimated* anim{};};
    struct Layout{Fmatrix hands{},item{};};
    IRender* renderer_{};Root root_;Model hands_,item_;
    std::optional<Image> image_;std::optional<u16> anchor_;
    unsigned width_{},height_{};bool wide_{};
    std::chrono::steady_clock::time_point retry_after_{};
    static constexpr const char* arms_section="actor_hud_05";
    static constexpr const char* arms_model="dynamics\\weapons\\wpn_hand\\wpn_hand_05";
    static constexpr const char* item_section="wpn_pm_hud";
    static constexpr const char* item_model="dynamics\\weapons\\wpn_pm\\wpn_pm_hud.ogf";
    static constexpr const char* idle="pm_idle";
    static bool equal(const char* section,const char* key,const char* expected){
        const auto current=remote_bag_display::installed_value(section,key);return current&&*current==expected;
    }
    static std::optional<Fvector> vector(const char* section,const char* key){
        const auto raw=remote_bag_display::installed_value(section,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::vector(*raw);if(!v)return {};
        const auto actual=pSettings->r_fvector3(section,key);
        if(actual.x!=(*v)[0]||actual.y!=(*v)[1]||actual.z!=(*v)[2])return {};
        for(float c:*v)if(std::abs(c)>360.f)return {};
        return actual;
    }
    static std::optional<Fmatrix> offset(const char* position,const char* rotation){
        const auto pos=vector(item_section,position),rot=vector(item_section,rotation);
        if(!pos||!rot||pos->square_magnitude()>4.f)return {};
        // Actual stock hud_item_measures::update / player_hud::update
        // only use the original locally installed authored UI transforms.
        Fmatrix out;const auto scale=PI/180.f;
        out.setHPB(rot->x*scale,rot->y*scale,rot->z*scale);out.translate_over(*pos);return out;
    }
    static std::optional<Layout> config(const native_guest_action::WeaponState& item,bool wide){
        namespace na=native_guest_action;namespace nw=native_weapon;
        if(!na::valid(item)||!item.known||!item.present||!item.hand||
           (item.section!=nw::Section::none&&item.section!=nw::Section::pm))return {};
        const auto slot=remote_bag_display::installed_number("wpn_pm","slot"),capacity=remote_bag_display::installed_number("wpn_pm","ammo_mag_size");
        const auto attach=remote_bag_display::installed_number(item_section,"attach_place_idx");
        const auto scope=remote_bag_display::installed_number("wpn_pm","scope_status"),silencer=remote_bag_display::installed_number("wpn_pm","silencer_status"),launcher=remote_bag_display::installed_number("wpn_pm","grenade_launcher_status");
        if(!slot||*slot!=std::uint8_t(nw::Slot::sidearm)||!capacity||*capacity!=na::magazine_capacity(item)||!attach||*attach!=0||!scope||*scope||!silencer||*silencer||!launcher||*launcher||
           !equal("wpn_pm","class","WP_PM")||!equal("wpn_pm","hud",item_section)||
           !equal(arms_section,"visual",arms_model)||!equal(arms_section,"ancor_0","lead_gun")||
           !equal(item_section,"item_visual",item_model)||!equal(item_section,"anm_idle",idle))return {};
        const auto hands=offset(wide?"hands_position_16x9":"hands_position",wide?"hands_orientation_16x9":"hands_orientation");
        const auto held=offset("item_position","item_orientation");
        if(!hands||!held)return {};return Layout{*hands,*held};
    }
    static bool finite(const Fmatrix& matrix)noexcept{
        for(unsigned n=0;n<4;++n)for(unsigned j=0;j<4;++j)if(!std::isfinite(matrix.m[n][j]))return false;return true;
    }
    static bool loop(IKinematicsAnimated& anim,MotionID motion){
        const auto* def=motion.valid()?anim.LL_GetMotionDef(motion):nullptr;
        if(!def||(def->flags&esmStopAtEnd))return false;
        const auto count=anim.partitions().count();if(!count||count>MAX_PARTS)return false;
        for(u16 part=0;part<count;++part)if(!anim.PlayCycle(part,motion,FALSE,nullptr,nullptr))return false;
        return true;
    }
    bool create(Model& model,const char* path,const char* exact_file){
        string_path file{};if(!FS.exist(file,"$game_meshes$",exact_file))return false;
        model.visual=renderer_->model_Create(path);
        model.anim=model.visual?model.visual->dcast_PKinematicsAnimated():nullptr;
        return model.anim&&model.anim->dcast_PKinematics();
    }
    bool load(){
        if(!renderer_||renderer_!=GEnv.Render||g_bRendering)return false;
        if(!create(hands_,arms_model,"dynamics\\weapons\\wpn_hand\\wpn_hand_05.ogf")||!create(item_,item_model,item_model))return false;
        auto* bones=hands_.anim->dcast_PKinematics();const auto anchor=bones->LL_BoneID("lead_gun");
        if(anchor==BI_NONE||anchor>=bones->LL_BoneCount())return false;
        auto* item_bones=item_.anim->dcast_PKinematics();const auto root=item_bones->LL_GetBoneRoot();
        if(root==BI_NONE||root>=item_bones->LL_BoneCount())return false;
        // Stock separated HUD item root uses the hands anchor instead of
        // carrying its own duplicate authored root transform.
        auto& root_instance=item_bones->LL_GetBoneInstance(root);
        root_instance.set_callback_overwrite(TRUE);root_instance.mTransform.identity();
        // Original base PM has every addon disabled. The local detached HUD
        // mesh follows the original disabled-bone display, not a guessed addon.
        for(const auto* bone:{"wpn_scope","wpn_silencer","wpn_launcher","wpn_grenade_launcher"}){
            const auto idx=item_bones->LL_BoneID(bone);
            if(idx!=BI_NONE){if(idx>=item_bones->LL_BoneCount())return false;item_bones->LL_SetBoneVisible(idx,FALSE,TRUE);}
        }
        const auto hands_idle=hands_.anim->ID_Cycle_Safe(idle);
        auto item_idle=item_.anim->ID_Cycle_Safe(idle);
        // Stock attachable_hud_item::anim_play uses authored additional
        // motion and exact native "idle" fallback for its separate item.
        if(!item_idle.valid())item_idle=item_.anim->ID_Cycle_Safe("idle");
        if(!loop(*hands_.anim,hands_idle)||!loop(*item_.anim,item_idle))return false;
        anchor_=anchor;return true;
    }
    static void update(Model& model){
        model.anim->UpdateTracks();auto* bones=model.anim->dcast_PKinematics();
        bones->CalculateBones_Invalidate();bones->CalculateBones(TRUE);
    }
public:
    ~IdlePM(){clear();}
    void disarm()noexcept{image_.reset();}
    void clear()noexcept{
        disarm();
        if(renderer_&&(hands_.visual||item_.visual)){
            if(renderer_!=GEnv.Render||g_bRendering||active.load(std::memory_order_acquire))std::abort();
            if(hands_.visual)renderer_->model_Delete(hands_.visual);
            if(item_.visual)renderer_->model_Delete(item_.visual);
        }
        renderer_=nullptr;hands_={};item_={};anchor_.reset();width_=height_=0;wide_=false;
    }
    bool prepare(CLevel& level,const native_guest_action::WeaponState& held,const guest_actor::view_contract::CameraFrame& frame){
        disarm();
        if(&level!=g_pGameLevel||!level.OXRMP_PreparedGuestFrontend()||!level.pHUD||!GEnv.Render||g_bRendering||!Device.dwWidth||!Device.dwHeight||
           !find_consumer(GEnv.Render)||!psHUD_Flags.is(HUD_WEAPON|HUD_WEAPON_RT|HUD_WEAPON_RT2)||psHUD_Flags.test(HUD_LEFT_HANDED))return false;
        const bool wide=UICore::is_widescreen();const auto layout=config(held,wide);if(!layout)return false;
        if(renderer_&&(renderer_!=GEnv.Render||width_!=Device.dwWidth||height_!=Device.dwHeight||wide_!=wide))clear();
        if(!renderer_){
            const auto now=std::chrono::steady_clock::now();if(now<retry_after_)return false;
            renderer_=GEnv.Render;width_=Device.dwWidth;height_=Device.dwHeight;wide_=wide;
            if(!load()){clear();retry_after_=now+std::chrono::seconds(1);return false;}
        }
        if(!anchor_||!hands_.anim||!item_.anim)return false;
        const auto v=[](const auto& a){return Fvector().set(a[0],a[1],a[2]);};
        const auto direction=v(frame.direction),top=v(frame.top);Fvector right;right.crossproduct(top,direction);
        Fmatrix camera;camera.set(right,top,direction,v(frame.position));
        update(hands_);update(item_);
        Fmatrix hands,weapon;
        hands.mul(camera,layout->hands);
        // Stock player_hud::calc_transform: the actual animated hands
        // anchor links the separate authored item to this camera's hands.
        const auto& anchor=hands_.anim->dcast_PKinematics()->LL_GetTransform(*anchor_);
        weapon.mul(hands,anchor);weapon.mulB_43(layout->item);
        if(!finite(camera)||!finite(hands)||!finite(weapon))return false;
        image_=Image{&level,level.pHUD,renderer_,&root_,{{hands_.visual,item_.visual}},{{hands,weapon}},Device.dwFrame};return true;
    }
    std::optional<Image> image()const noexcept{return image_;}
};
}
