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
    struct AimRecipe{Fvector position{},rotation{};float seconds{};};
    struct Layout{Fmatrix hands{},item{};const Asset* asset{};const ArmsAsset* arms{};bool empty{};
        std::string hands_cycle,item_cycle;std::optional<AimRecipe> aim{};};
    IRender* renderer_{};Root root_;Model hands_,item_;
    const Asset* loaded_{};const ArmsAsset* loaded_arms_{};bool opened_{};MotionID hands_clip_,item_clip_;
    std::optional<Image> image_;std::optional<u16> anchor_;bool signed_locomotion_{};
    unsigned width_{},height_{};bool wide_{};
    std::chrono::steady_clock::time_point retry_after_{};
    using Action=remote_native_held_hud::Action;
    std::optional<Action> seen_action_,active_action_; // survives rig reload, never restarts a cue
    std::chrono::steady_clock::time_point action_frame_{};
    enum class ActionFrame{idle,active,fault};
    float aim_factor_{};u32 aim_frame_{};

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
    static std::optional<AimRecipe> aim_recipe(const Asset& a,const char* section,bool wide){
        // Original hud_item_measures::load stores aim offsets in radians,
        // unlike the authored base hands orientation in degrees.
        const auto pos=vector(a.hud,wide?"aim_hud_offset_pos_16x9":"aim_hud_offset_pos");
        const auto rot=vector(a.hud,wide?"aim_hud_offset_rot_16x9":"aim_hud_offset_rot");
        if(!pos||!rot||pos->square_magnitude()>4.f||std::abs(rot->x)>PI||std::abs(rot->y)>PI||std::abs(rot->z)>PI)return {};
        float seconds=.25f; // actual stock Weapon.cpp ROTATION_TIME fallback
        if(pSettings->line_exist(section,"zoom_rotate_time")){
            const auto raw=remote_bag_display::installed_value(section,"zoom_rotate_time");if(!raw)return {};
            const auto parsed=guest_actor::body_config::detail::scalar(*raw);
            if(!parsed||pSettings->r_float(section,"zoom_rotate_time")!=*parsed)return {};
            seconds=*parsed;
        }
        if(!std::isfinite(seconds)||seconds<=0.f||seconds>2.f)return {};
        return AimRecipe{*pos,*rot,seconds};
    }
    static std::optional<Layout> config(const remote_native_held_hud::Held& held,bool wide,
            const native_solved_body::Sample& motion,bool aiming,bool transitioning){
        namespace hud=remote_native_held_hud;
        if(!hud::motion_current(motion)||(aiming&&hud::sprinting(motion)))return {};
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
        if(aiming||transitioning){
            // Fixed original optical scopes remain the separate stock mask,
            // never a magnified view of detached hip-held meshes.
            if(nw::private_fixed_scope(section)){if(aiming)return {};}
            else{out.aim=aim_recipe(*a,name,wide);if(aiming&&!out.aim)return {};}
        }
        if(aiming){
            // Stock CWeaponPistol::PlayAnimIdle handles empty first;
            // otherwise CWeaponMagazined::PlayAnimIdle selects PlayAnimAim.
            // MovingAnimAllowedNow is false while zoomed.
            if(!empty){
                out.hands_cycle+="_aim";
                if(!equal(a->hud,"anm_idle_aim",out.hands_cycle.c_str()))return {};
                out.item_cycle=out.hands_cycle;
            }
            return out;
        }
        // Original CHudItem::TryPlayAnimIdle prioritises the actual
        // sprint state even before the ordinary moving alias. The two
        // stock marksman models author the sprint alias as their moving
        // clip; all other current models author a distinct sprint loop.
        if(hud::sprinting(motion)){
            out.hands_cycle+=(section==S::svd||section==S::svu)?"_moving":"_sprint";
            if(!equal(a->hud,"anm_idle_sprint",out.hands_cycle.c_str()))return {};
            if(empty){
                const auto opened=bag::installed_value(a->hud,"anm_idle_sprint_empty");if(!opened)return {};
                const auto comma=opened->find(',');
                if(comma==std::string_view::npos||bag::trim(opened->substr(0,comma))!=out.hands_cycle||
                   bag::trim(opened->substr(comma+1))!=a->opened)return {};
            }else out.item_cycle=out.hands_cycle;
            return out;
        }
        // Stock HUD has no separate hands jump/fall alias. Genuine airborne
        // AnyMove uses the same ordinary movement/idle path, not fake recoil.
        if(hud::moving(motion)&&motion.stance==native_solved_body::Stance::standing){
            out.hands_cycle+= "_moving";
            const auto alias=bag::installed_value(a->hud,"anm_idle_moving");
            if(!alias||*alias!=out.hands_cycle)return {};
            if(empty){
                const auto opened=bag::installed_value(a->hud,"anm_idle_moving_empty");if(!opened)return {};
                const auto comma=opened->find(',');
                if(comma==std::string_view::npos||bag::trim(opened->substr(0,comma))!=out.hands_cycle||
                   bag::trim(opened->substr(comma+1))!=a->opened)return {};
            }else out.item_cycle=out.hands_cycle;
        }else if(hud::moving(motion)&&bag::installed_value(a->hud,"anm_idle_moving_crouch"))return {};
        return out;
    }
    struct ActionClips{std::string hands,item;BOOL mixing;};
    static std::optional<ActionClips> action_clips(const Asset& a,const Action& action){
        namespace hud=remote_native_held_hud;namespace bag=remote_bag_display;
        std::string stem(a.idle);
        if(stem.size()<6||stem.substr(stem.size()-5)!="_idle")return {};
        stem.resize(stem.size()-5);
        // Original CWeaponMagazined reload chooses its optional empty
        // alias; only CWeaponPistol/its native HPSA child uses last-cycle.
        const bool reload=action.kind==hud::ActionKind::reload;
        const bool empty_reload=reload&&!action.before.rounds&&pSettings->line_exist(a.hud,"anm_reload_empty");
        const bool last=!reload&&a.opened&&action.before.rounds==1;
        const char* alias=empty_reload?"anm_reload_empty":reload?"anm_reload":last?"anm_shot_l":"anm_shots";
        const auto text=bag::installed_value(a.hud,alias);if(!text)return {};
        auto hands=stem+(reload?"_reload":"_shoot");
        auto item=empty_reload?stem+"_close":last?stem+"_open":hands;
        const auto comma=text->find(',');
        if(comma==std::string_view::npos){
            if(empty_reload||last||*text!=hands)return {};
        }else if((!empty_reload&&!last)||bag::trim(text->substr(0,comma))!=hands||
                 bag::trim(text->substr(comma+1))!=item)return {};
        return ActionClips{std::move(hands),std::move(item),reload?TRUE:FALSE};
    }
    static bool finite_cycle_available(IKinematicsAnimated& anim,MotionID motion){
        const auto* definition=motion.valid()?anim.LL_GetMotionDef(motion):nullptr;
        const auto* root=motion.valid()?anim.LL_GetRootMotion(motion):nullptr;
        if(!definition||!root||!(definition->flags&esmStopAtEnd)||!std::isfinite(definition->Speed())||definition->Speed()<=0.f)return false;
        const auto duration=root->GetLength()/definition->Speed();
        const auto count=anim.partitions().count();
        return count&&count<=MAX_PARTS&&std::isfinite(duration)&&duration>SAMPLE_SPF&&duration<=8.f;
    }
    static bool play_finite(IKinematicsAnimated& anim,MotionID motion,BOOL mixing){
        const auto count=anim.partitions().count();
        for(u16 part=0;part<count;++part){
            const auto* blend=anim.PlayCycle(part,motion,mixing,nullptr,nullptr);
            if(!blend||blend->motionID!=motion||blend->bone_or_part!=part||blend->channel||
               blend->Callback||blend->CallbackParam||!blend->stop_at_end||!blend->playing)return false;
        }
        return true;
    }
    static bool running_finite(IKinematicsAnimated& anim,MotionID id){
        const auto count=anim.partitions().count();
        for(u16 part=0;part<count;++part){
            bool found=false;
            for(u32 n=0;n<anim.LL_PartBlendsCount(part);++n){
                const auto* b=anim.LL_PartBlend(part,n);
                if(b&&b->motionID==id&&b->bone_or_part==part&&!b->channel&&!b->Callback&&!b->CallbackParam&&
                   b->stop_at_end&&b->playing&&b->blend_state()!=CBlend::eFREE_SLOT){found=true;break;}
            }
            if(!found)return false;
        }
        return count!=0;
    }
    ActionFrame play_action(const Layout& layout,const std::optional<Action>& cue){
        namespace hud=remote_native_held_hud;
        const auto now=hud::Clock::now();
        if(active_action_){
            if(cue&&hud::same_action(*active_action_,*cue)&&now>=action_frame_&&
               now-action_frame_<hud::start_window&&running_finite(*hands_.anim,hands_clip_)){
                action_frame_=now;return ActionFrame::active;
            }
            // Native hands callback/stop-at-end would end the original
            // stock state here. Models are detached, so no gameplay callback.
            active_action_.reset();hands_clip_={};item_clip_={};
        }
        if(!cue)return ActionFrame::idle;
        if(seen_action_&&native_guest_role::same_owner(seen_action_->ack.scope,cue->ack.scope)&&
           seen_action_->ack.solved.role==cue->ack.solved.role&&cue->ordinal<=seen_action_->ordinal)return ActionFrame::idle;
        seen_action_=*cue; // one attempt even for a missing/mismatched asset
        if(now<cue->at||now-cue->at>=hud::start_window)return ActionFrame::idle;
        const auto clips=action_clips(*layout.asset,*cue);if(!clips)return ActionFrame::idle;
        const auto hands_id=hands_.anim->ID_Cycle_Safe(clips->hands.c_str());
        const auto item_id=item_.anim->ID_Cycle_Safe(clips->item.c_str());
        // Both actual original separated models must advertise finite
        // tracks. Never replace a missing action with a guessed loop.
        if(!finite_cycle_available(*hands_.anim,hands_id)||!finite_cycle_available(*item_.anim,item_id))return ActionFrame::idle;
        if(!play_finite(*hands_.anim,hands_id,clips->mixing)||!play_finite(*item_.anim,item_id,clips->mixing)){
            clear();retry_after_=now+std::chrono::seconds(1);return ActionFrame::fault;
        }
        hands_clip_=hands_id;item_clip_=item_id;active_action_=*cue;action_frame_=now;
        return ActionFrame::active;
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
    void update_aim(Fmatrix& camera,const Layout& layout,bool aiming){
        if(!layout.aim){aim_factor_=0.f;return;}
        if(!aim_frame_||Device.dwFrame-aim_frame_>1)aim_factor_=0.f;
        aim_frame_=Device.dwFrame;
        auto position=layout.aim->position,rotation=layout.aim->rotation;
        position.mul(aim_factor_);rotation.mul(aim_factor_);
        // Same native original CWeapon::UpdateHudAdditonal matrix order;
        // no local CWeapon/actor zoom state is created or changed.
        Fmatrix offset,axis;offset.identity();offset.rotateX(rotation.x);
        axis.identity();axis.rotateY(rotation.y);offset.mulA_43(axis);
        axis.identity();axis.rotateZ(rotation.z);offset.mulA_43(axis);
        offset.translate_over(position);camera.mulB_43(offset);
        if(std::isfinite(Device.fTimeDelta)&&Device.fTimeDelta>=0.f)
            aim_factor_=std::clamp(aim_factor_+(aiming?1.f:-1.f)*Device.fTimeDelta/layout.aim->seconds,0.f,1.f);
    }
    static void update(Model& model){
        model.anim->UpdateTracks();auto* bones=model.anim->dcast_PKinematics();
        bones->CalculateBones_Invalidate();bones->CalculateBones(TRUE);
    }
public:
    ~IdleHeld(){clear();}
    void disarm()noexcept{image_.reset();signed_locomotion_=false;}
    bool signed_locomotion()const noexcept{return bool(image_)&&signed_locomotion_;}
    bool suppress_optic(const remote_native_held_hud::Held& held)const{
        namespace hud=remote_native_held_hud;
        const auto& cue=held.action;
        if(!cue||cue->kind!=hud::ActionKind::reload)return false;
        const auto now=hud::Clock::now();
        if(active_action_&&hud::same_action(*active_action_,*cue)&&hands_.anim&&
           now>=action_frame_&&now-action_frame_<hud::start_window&&running_finite(*hands_.anim,hands_clip_))return true;
        // CWeapon::Reload exits zoom. Only a fresh actual settled reload
        // that has not already been consumed can temporarily leave optics.
        return now>=cue->at&&now-cue->at<hud::start_window&&
            (!seen_action_||!native_guest_role::same_owner(seen_action_->ack.scope,cue->ack.scope)||
             seen_action_->ack.solved.role!=cue->ack.solved.role||cue->ordinal>seen_action_->ordinal);
    }
    void clear()noexcept{
        disarm();
        if(renderer_&&(hands_.visual||item_.visual)){
            if(renderer_!=GEnv.Render||g_bRendering||active.load(std::memory_order_acquire))std::abort();
            if(hands_.visual)renderer_->model_Delete(hands_.visual);
            if(item_.visual)renderer_->model_Delete(item_.visual);
        }
        active_action_.reset();action_frame_={};aim_factor_=0.f;aim_frame_=0;renderer_=nullptr;hands_={};item_={};anchor_.reset();width_=height_=0;wide_=false;loaded_=nullptr;loaded_arms_=nullptr;opened_=false;hands_clip_={};item_clip_={};
    }
    bool prepare(CLevel& level,const remote_native_held_hud::Held& held,const guest_actor::view_contract::CameraFrame& frame,
            const native_solved_body::Sample& motion,bool aiming){
        disarm();
        if(&level!=g_pGameLevel||!level.OXRMP_PreparedGuestFrontend()||!level.pHUD||!GEnv.Render||g_bRendering||!Device.dwWidth||!Device.dwHeight||
           !find_consumer(GEnv.Render)||!psHUD_Flags.is(HUD_WEAPON|HUD_WEAPON_RT|HUD_WEAPON_RT2)||psHUD_Flags.test(HUD_LEFT_HANDED))return false;
        const bool wide=UICore::is_widescreen();const auto layout=config(held,wide,motion,aiming,aim_factor_>0.f);if(!layout)return false;
        if(renderer_&&(renderer_!=GEnv.Render||width_!=Device.dwWidth||height_!=Device.dwHeight||wide_!=wide||loaded_!=layout->asset||loaded_arms_!=layout->arms))clear();
        if(!renderer_){
            const auto now=std::chrono::steady_clock::now();if(now<retry_after_)return false;
            renderer_=GEnv.Render;width_=Device.dwWidth;height_=Device.dwHeight;wide_=wide;
            if(!load(*layout->asset,*layout->arms)){clear();retry_after_=now+std::chrono::seconds(1);return false;}
            loaded_=layout->asset;loaded_arms_=layout->arms;
        }
        if(!anchor_||!hands_.anim||!item_.anim)return false;
        const auto action=play_action(*layout,held.action);
        if(action==ActionFrame::fault||(action==ActionFrame::idle&&!play_layout(*layout)))return false;
        const auto v=[](const auto& a){return Fvector().set(a[0],a[1],a[2]);};
        const auto direction=v(frame.direction),top=v(frame.top);Fvector right;right.crossproduct(top,direction);
        Fmatrix camera;camera.set(right,top,direction,v(frame.position));
        update_aim(camera,*layout,aiming);
        update(hands_);update(item_);
        Fmatrix hands,weapon;
        hands.mul(camera,layout->hands);
        // Stock player_hud::calc_transform: the actual animated hands
        // anchor links the separate authored item to this camera's hands.
        const auto& anchor=hands_.anim->dcast_PKinematics()->LL_GetTransform(*anchor_);
        weapon.mul(hands,anchor);weapon.mulB_43(layout->item);
        if(!finite(camera)||!finite(hands)||!finite(weapon))return false;
        image_=Image{&level,level.pHUD,renderer_,&root_,{{hands_.visual,item_.visual}},{{hands,weapon}},Device.dwFrame};
        signed_locomotion_=remote_native_held_hud::has_native_motion(motion);return true;
    }
    std::optional<Image> image()const noexcept{return image_;}
};
}
