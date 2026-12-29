#pragma once
#include "remote_held_hud_pass.hpp"
#include "Level.h"
#include "oxrmp/native_solved_body.hpp"
#include "oxrmp/remote_native_held_hud.hpp"
#include "remote_native_optic.hpp"
#include "prepared_guest_view_contract.hpp"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "Include/xrRender/RenderVisual.h"
#include "xrCore/Animation/Motion.hpp"
#include "xrCore/Animation/Bone.hpp"
#include <chrono>
#include <string>
#include "xrUICore/ui_base.h"

namespace oxrmp::remote_held_hud {
// Local resource IDs only. The network supplies the signed game item identity,
// never a model path, animation name, transform, or renderer command.
class IdleHeld final{
    using S=native_weapon::Section;
    struct Asset{S section;const char* hud;const char* model;const char* idle;const char* opened;u8 scope,silencer,launcher;};
    inline static constexpr Asset assets[]{
        {S::pm,"wpn_pm_hud",R"(dynamics\weapons\wpn_pm\wpn_pm_hud.ogf)","pm_idle","pm_opened",0,0,0},
        {S::fort,"wpn_fort_hud",R"(dynamics\weapons\wpn_fort\wpn_fort_hud)","fort_idle","fort_opened",0,0,0},
        {S::colt1911,"wpn_colt1911_hud",R"(dynamics\weapons\wpn_colt1911\wpn_colt1911_hud.ogf)","colt1911_idle","colt1911_opened",0,0,0},
        {S::desert_eagle,"wpn_desert_eagle_hud",R"(dynamics\weapons\wpn_desert_eagle\wpn_desert_eagle_hud.ogf)","desert_eagle_idle","desert_eagle_opened",0,0,0},
        {S::hpsa,"wpn_hpsa_hud",R"(dynamics\weapons\wpn_hpsa\wpn_hpsa_hud.ogf)","hpsa_idle","hpsa_opened",0,0,0},
        {S::beretta,"wpn_beretta_hud",R"(dynamics\weapons\wpn_beretta92fs\wpn_beretta92fs_hud)","beretta_idle",nullptr,0,0,0},
        {S::walther,"wpn_walther_hud",R"(dynamics\weapons\wpn_walter99\wpn_walter99_hud.ogf)","walter99_idle",nullptr,0,0,0},
        {S::sig220,"wpn_sig220_hud",R"(dynamics\weapons\wpn_sig220\wpn_sig220_hud.ogf)","sig220_idle",nullptr,0,2,0},
        {S::usp,"wpn_usp_hud",R"(dynamics\weapons\wpn_usp45\wpn_usp45_hud.ogf)","usp45_idle",nullptr,0,2,0},
        {S::mp5,"wpn_mp5_hud",R"(dynamics\weapons\wpn_mp5\wpn_mp5_hud.ogf)","mp5_idle",nullptr,0,2,0},
        {S::abakan,"wpn_abakan_hud",R"(dynamics\weapons\wpn_abakan\wpn_abakan_hud.ogf)","abakan_idle",nullptr,2,0,0},
        {S::g36,"wpn_g36_hud",R"(dynamics\weapons\wpn_g36\wpn_g36_hud.ogf)","g36_idle",nullptr,1,0,0},
        {S::l85,"wpn_l85_hud",R"(dynamics\weapons\wpn_l85\wpn_l85_hud.ogf)","l85_idle",nullptr,1,0,0},
        {S::ak74u,"wpn_ak74u_hud",R"(dynamics\weapons\wpn_ak74u\wpn_ak74u_hud.ogf)","ak74u_idle",nullptr,0,0,0},
        {S::ak74,"wpn_ak74_hud",R"(dynamics\weapons\wpn_ak74\wpn_ak74_hud.ogf)","ak74_idle",nullptr,0,0,2},
        {S::lr300,"wpn_lr300_hud",R"(dynamics\weapons\wpn_lr300\wpn_lr300_hud.ogf)","lr300_idle",nullptr,2,2,2},
        {S::sig550,"wpn_sig550_hud",R"(dynamics\weapons\wpn_sig550\wpn_sig550_hud)","sig550_idle",nullptr,0,0,2},
        {S::svd,"wpn_svd_hud",R"(dynamics\weapons\wpn_svd\wpn_svd_hud)","svd_idle",nullptr,1,0,0},
        {S::svu,"wpn_svu_hud",R"(dynamics\weapons\wpn_svu\wpn_svu_hud)","svu_idle",nullptr,1,0,0},
    };
    static const Asset* find_asset(S section)noexcept{
        for(const auto& a:assets)if(a.section==section)return &a;
        return nullptr;
    }
    using Arms=remote_native_held_hud::Arms;
    struct ArmsAsset{Arms kind;const char* outfit;const char* section;const char* model;const char* file;};
    inline static constexpr ArmsAsset arms_assets[]{
        {Arms::unarmored,nullptr,"actor_hud_05",R"(dynamics\weapons\wpn_hand\wpn_hand_05)",R"(dynamics\weapons\wpn_hand\wpn_hand_05.ogf)"},
        {Arms::novice,"novice_outfit","actor_hud_01",R"(dynamics\weapons\wpn_hand\wpn_hand_01)",R"(dynamics\weapons\wpn_hand\wpn_hand_01.ogf)"},
        {Arms::sunrise,"stalker_outfit","actor_hud_05",R"(dynamics\weapons\wpn_hand\wpn_hand_05)",R"(dynamics\weapons\wpn_hand\wpn_hand_05.ogf)"}
    };
    static const ArmsAsset* find_arms(Arms kind)noexcept{
        for(const auto& a:arms_assets)if(a.kind==kind)return &a;
        return nullptr;
    }
    struct Model {IRenderVisual* visual{};IKinematicsAnimated* anim{};};
    struct Layout{Fmatrix hands{},item{};const Asset* asset{};const ArmsAsset* arms{};bool empty{};std::string hands_cycle,item_cycle;};
    IRender* renderer_{};Root root_;Model hands_,item_;
    const Asset* loaded_{};const ArmsAsset* loaded_arms_{};bool opened_{};MotionID hands_clip_,item_clip_;
    std::optional<Image> image_;std::optional<u16> anchor_;
    unsigned width_{},height_{};bool wide_{};
    std::chrono::steady_clock::time_point retry_after_{};
    static bool equal(const char* section,const char* key,const char* expected){
        const auto current=remote_bag_display::installed_value(section,key);return current&&*current==expected;
    }
    static std::optional<Fvector> vector(const char* section,const char* key){
        const auto raw=remote_bag_display::installed_value(section,key);if(!raw)return {};
        const auto v=guest_actor::body_config::detail::vector(*raw);if(!v)return {};
        const auto actual=pSettings->r_fvector3(section,key);
        if(actual.x!=(*v)[0]||actual.y!=(*v)[1]||actual.z!=(*v)[2])return {};
        // Several mounted original primary models have authoring angles just above one turn.
        for(float c:*v)if(std::abs(c)>720.f)return {};
        return actual;
    }
    static std::optional<Fmatrix> offset(const char* section,const char* position,const char* rotation){
        const auto pos=vector(section,position),rot=vector(section,rotation);
        if(!pos||!rot||pos->square_magnitude()>4.f)return {};
        // Actual stock hud_item_measures::update / player_hud::update
        // only use the original locally installed authored UI transforms.
        Fmatrix out;const auto scale=PI/180.f;
        out.setHPB(rot->x*scale,rot->y*scale,rot->z*scale);out.translate_over(*pos);return out;
    }
    static std::optional<Layout> config(const remote_native_held_hud::Held& held,bool wide,
            const native_solved_body::Sample& motion){
        if(!motion.grounded||motion.jumping||!motion.body.health)return {};
        namespace na=native_guest_action;namespace nw=native_weapon;namespace bag=remote_bag_display;
        const auto& item=held.weapon;const auto* arms=find_arms(held.arms);
        if(!arms||!na::valid(item)||!item.known||!item.present||!item.hand)return {};
        if(arms->outfit&&!equal(arms->outfit,"player_hud_section",arms->section))return {};
        const auto section=item.section==S::none?S::pm:item.section;
        const auto* stock=nw::private_spec(section);const auto* catalog=nw::find(section);const auto* a=find_asset(section);
        if(!stock||!catalog||!a||stock->family!=catalog->family)return {};
        const auto* name=catalog->name;
        const auto cls=bag::installed_value(name,"class");
        const auto slot=bag::installed_number(name,"slot"),capacity=bag::installed_number(name,"ammo_mag_size");
        const auto attach=bag::installed_number(a->hud,"attach_place_idx");
        const auto scope=bag::installed_number(name,"scope_status"),silencer=bag::installed_number(name,"silencer_status"),launcher=bag::installed_number(name,"grenade_launcher_status");
        if(!cls||*cls!=bag::stock_family(stock->family)||!slot||*slot!=std::uint8_t(stock->slot)||
           !capacity||*capacity!=stock->capacity||*capacity!=na::magazine_capacity(item)||!attach||*attach!=0||
           !scope||*scope!=a->scope||!silencer||*silencer!=a->silencer||!launcher||*launcher!=a->launcher||
           !equal(name,"hud",a->hud)||!equal(arms->section,"visual",arms->model)||!equal(arms->section,"ancor_0","lead_gun")||
           !equal(a->hud,"item_visual",a->model)||!equal(a->hud,"anm_idle",a->idle))return {};
        // Only CWeaponPistol and its native HPSA child branch on an empty
        // magazine in PlayAnimIdle; not every item with a sidearm slot does.
        const bool empty=a->opened&&item.rounds==0;
        if(empty){
            const auto v=bag::installed_value(a->hud,"anm_idle_empty");if(!v)return {};
            const auto comma=v->find(',');
            if(comma==std::string_view::npos||bag::trim(v->substr(0,comma))!=a->idle||
               bag::trim(v->substr(comma+1))!=a->opened)return {};
        }
        const auto hands=offset(a->hud,wide?"hands_position_16x9":"hands_position",wide?"hands_orientation_16x9":"hands_orientation");
        const auto item_offset=offset(a->hud,"item_position","item_orientation");
        if(!hands||!item_offset)return {};
        Layout out{*hands,*item_offset,a,arms,empty,a->idle,empty?a->opened:a->idle};
        // Actual CHudItem::TryPlayAnimIdle chooses the original moving
        // alias for ordinary standing locomotion. Vanilla supported HUDs
        // have no crouched-moving alias; stock falls back to regular idle.
        if(motion.moving&&motion.stance==native_solved_body::Stance::standing){
            out.hands_cycle+= "_moving";
            const auto alias=bag::installed_value(a->hud,"anm_idle_moving");
            if(!alias||*alias!=out.hands_cycle)return {};
            if(empty){
                const auto opened=bag::installed_value(a->hud,"anm_idle_moving_empty");if(!opened)return {};
                const auto comma=opened->find(',');
                if(comma==std::string_view::npos||bag::trim(opened->substr(0,comma))!=out.hands_cycle||
                   bag::trim(opened->substr(comma+1))!=a->opened)return {};
            }else out.item_cycle=out.hands_cycle;
        }else if(motion.moving&&bag::installed_value(a->hud,"anm_idle_moving_crouch"))return {};
        return out;
    }
    static bool finite(const Fmatrix& matrix)noexcept{
        for(unsigned n=0;n<4;++n)for(unsigned j=0;j<4;++j)if(!std::isfinite(matrix.m[n][j]))return false;return true;
    }
    static bool loop_available(IKinematicsAnimated& anim,MotionID motion){
        const auto* def=motion.valid()?anim.LL_GetMotionDef(motion):nullptr;
        if(!def||(def->flags&esmStopAtEnd))return false;
        const auto count=anim.partitions().count();return count&&count<=MAX_PARTS;
    }
    static bool loop(IKinematicsAnimated& anim,MotionID motion,BOOL mixing){
        const auto count=anim.partitions().count();
        for(u16 part=0;part<count;++part){
            const auto* blend=anim.PlayCycle(part,motion,mixing,nullptr,nullptr);
            if(!blend||blend->motionID!=motion||blend->bone_or_part!=part||blend->channel||
               blend->Callback||blend->CallbackParam||blend->stop_at_end)return false;
        }
        return true;
    }
    bool create(Model& model,const char* path,const char* exact_file){
        string_path file{};if(!FS.exist(file,"$game_meshes$",exact_file))return false;
        model.visual=renderer_->model_Create(path);
        model.anim=model.visual?model.visual->dcast_PKinematicsAnimated():nullptr;
        return model.anim&&model.anim->dcast_PKinematics();
    }
    static bool apply_bone(IKinematics& bones,const char* name,u8 status){
        const auto id=bones.LL_BoneID(name);
        // Stock's optional disabled/permanent bone can be absent (e.g. geometry
        // baked into the base mesh). An authored attachable bone is required.
        if(id==BI_NONE)return status!=2;
        if(id>=bones.LL_BoneCount())return false;
        const BOOL visible=status==1?TRUE:FALSE; // closed carrier has no detachable addons
        if(bool(bones.LL_GetBoneVisible(id))!=bool(visible))bones.LL_SetBoneVisible(id,visible,TRUE);
        return bool(bones.LL_GetBoneVisible(id))==bool(visible);
    }
    bool load(const Asset& a,const ArmsAsset& arms){
        if(!renderer_||renderer_!=GEnv.Render||g_bRendering)return false;
        const std::string_view path(a.model);
        std::string file(a.model);
        if(path.size()<4||path.substr(path.size()-4)!=".ogf")file+=".ogf";
        if(!create(hands_,arms.model,arms.file)||!create(item_,a.model,file.c_str()))return false;
        auto* bones=hands_.anim->dcast_PKinematics();const auto anchor=bones->LL_BoneID("lead_gun");
        if(anchor==BI_NONE||anchor>=bones->LL_BoneCount())return false;
        auto* item_bones=item_.anim->dcast_PKinematics();const auto root=item_bones->LL_GetBoneRoot();
        if(root==BI_NONE||root>=item_bones->LL_BoneCount())return false;
        // Stock separated HUD item root uses the hands anchor instead of
        // carrying its own duplicate authored root transform.
        auto& root_instance=item_bones->LL_GetBoneInstance(root);
        root_instance.set_callback_overwrite(TRUE);root_instance.mTransform.identity();
        if(!apply_bone(*item_bones,"wpn_scope",a.scope)||!apply_bone(*item_bones,"wpn_silencer",a.silencer))return false;
        const auto launcher=item_bones->LL_BoneID("wpn_launcher")!=BI_NONE?"wpn_launcher":"wpn_grenade_launcher";
        if(!apply_bone(*item_bones,launcher,a.launcher))return false;
        anchor_=anchor;return true;
    }
    bool play_layout(const Layout& layout){
        const auto hands_motion=hands_.anim->ID_Cycle_Safe(layout.hands_cycle.c_str());
        auto item_motion=item_.anim->ID_Cycle_Safe(layout.item_cycle.c_str());
        // Generic "idle" is the original fallback only for the regular item
        // cycle. An explicit open-slide witness must not silently look loaded.
        if(!layout.empty&&!item_motion.valid())item_motion=item_.anim->ID_Cycle_Safe("idle");
        // Preflight both renderer-only motions before changing either rig.
        if(!loop_available(*hands_.anim,hands_motion)||!loop_available(*item_.anim,item_motion))return false;
        if(hands_clip_==hands_motion&&item_clip_==item_motion&&opened_==layout.empty)return true;
        const BOOL mixing=hands_clip_.valid()?TRUE:FALSE;
        if(!loop(*hands_.anim,hands_motion,mixing)||!loop(*item_.anim,item_motion,mixing)){
            // Even a partially installed pair must not reach the HUD.
            clear();retry_after_=std::chrono::steady_clock::now()+std::chrono::seconds(1);return false;
        }
        hands_clip_=hands_motion;item_clip_=item_motion;opened_=layout.empty;return true;
    }
    static void update(Model& model){
        model.anim->UpdateTracks();auto* bones=model.anim->dcast_PKinematics();
        bones->CalculateBones_Invalidate();bones->CalculateBones(TRUE);
    }
public:
    ~IdleHeld(){clear();}
    void disarm()noexcept{image_.reset();}
    void clear()noexcept{
        disarm();
        if(renderer_&&(hands_.visual||item_.visual)){
            if(renderer_!=GEnv.Render||g_bRendering||active.load(std::memory_order_acquire))std::abort();
            if(hands_.visual)renderer_->model_Delete(hands_.visual);
            if(item_.visual)renderer_->model_Delete(item_.visual);
        }
        renderer_=nullptr;hands_={};item_={};anchor_.reset();width_=height_=0;wide_=false;loaded_=nullptr;loaded_arms_=nullptr;opened_=false;hands_clip_={};item_clip_={};
    }
    bool prepare(CLevel& level,const remote_native_held_hud::Held& held,const guest_actor::view_contract::CameraFrame& frame,
            const native_solved_body::Sample& motion){
        disarm();
        if(&level!=g_pGameLevel||!level.OXRMP_PreparedGuestFrontend()||!level.pHUD||!GEnv.Render||g_bRendering||!Device.dwWidth||!Device.dwHeight||
           !find_consumer(GEnv.Render)||!psHUD_Flags.is(HUD_WEAPON|HUD_WEAPON_RT|HUD_WEAPON_RT2)||psHUD_Flags.test(HUD_LEFT_HANDED))return false;
        const bool wide=UICore::is_widescreen();const auto layout=config(held,wide,motion);if(!layout)return false;
        if(renderer_&&(renderer_!=GEnv.Render||width_!=Device.dwWidth||height_!=Device.dwHeight||wide_!=wide||loaded_!=layout->asset||loaded_arms_!=layout->arms))clear();
        if(!renderer_){
            const auto now=std::chrono::steady_clock::now();if(now<retry_after_)return false;
            renderer_=GEnv.Render;width_=Device.dwWidth;height_=Device.dwHeight;wide_=wide;
            if(!load(*layout->asset,*layout->arms)){clear();retry_after_=now+std::chrono::seconds(1);return false;}
            loaded_=layout->asset;loaded_arms_=layout->arms;
        }
        if(!anchor_||!hands_.anim||!item_.anim||!play_layout(*layout))return false;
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
