#pragma once
// Native actor-bound first-person view for the explicit matched guest owner.
// This is not a second render proxy, Device camera owner, stock HUD or spawn.
#include "prepared_guest_view_contract.hpp"
#include "Actor.h"
#include "Level.h"
#include "Inventory.h"
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/PHCharacter.h"
#include "xrPhysics/IPHWorld.h"
#include "xrEngine/CameraBase.h"
#include "xrEngine/Render.h"
#include "xrEngine/defines.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrCore/Animation/Bone.hpp"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include "ai_space.h"
#include <thread>
#include <cstdlib>

extern float cammera_into_collision_shift;
extern ENGINE_API bool g_bRendering;

namespace oxrmp::guest_actor {
class PreparedView final {
    friend class Prepared;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    friend class oxrmp::native_guest::HostParticipant;
#endif
    CActor* actor_{}; CLevel* level_{}; IGame_Persistent* persistent_{};
    const game_cl_GameState* game_ptr_{};
    const CInifile* settings_{}; CCameraBase* camera_{};
    lifetime::Mark actor_mark_,game_mark_;
    native_guest_actor::View peer_;
    float previous_factor_{};
    view_contract::Height height_{};
    IRender* renderer_{};
    IRenderVisual* model_{};
    std::string name_;
    shared_str previous_outfit_;
    bool previous_invisible_{};
    std::array<u16,12> rig_{};
    const std::thread::id thread_=std::this_thread::get_id();
    using Frame=view_contract::CameraFrame;
    static view_contract::Vec3 vec(const Fvector& v)noexcept{return {v.x,v.y,v.z};}
    static bool owner_pose(CActor& a,const native_guest_actor::View& host){
        if(!native_guest_actor::valid(host)||!host.sequence||!host.grant||!host.body.health||
           a.getDestroy()||a.getReady()||a.is_spawned()||a.Local()||a.processing_enabled()||a.getEnabled()||a.getVisible()||a.H_Parent()||a.m_holder||a.m_memory||
           a.spatial.node_ptr||a.physics_shell()||!a.inventory().m_all.empty()||a.GetfHealth()!=host.body.health*.001f||
           !a.cNameSect().c_str()||xr_strcmp(a.cNameSect().c_str(),"actor"))return false;
        auto* physics=a.character_physics_support();auto* movement=physics?physics->movement():nullptr;
        auto* body=movement?movement->PHCharacter():nullptr;
        if(!physics_world()||!physics||physics->Type()!=CCharacterPhysicsSupport::etActor||!movement||!movement->CharacterExist()||
           !body||!body->get_body()||!body->dSpace()||!body->is_active()||body->PhysicsRefObject()!=&a||!body->GetSpatialData().node_ptr)return false;
        Fvector actual;body->GetPosition(actual);
        const view_contract::Vec3 expected{host.body.position[0]*.01f,host.body.position[1]*.01f,host.body.position[2]*.01f};
        if(!view_contract::vectors_close(vec(actual),expected)||!view_contract::vectors_close(vec(a.Position()),expected))return false;
        const auto yaw=static_cast<float>(host.body.yaw*native_guest::orientation::rad);
        const auto rotation=native_guest::orientation::to_stock({host.body.yaw,host.pitch});
        return view_contract::vectors_close(vec(a.XFORM().k),{std::sin(yaw),0.f,std::cos(yaw)})&&
            std::abs(a.r_model_yaw-rotation.model_yaw)<=.0005f&&std::abs(a.r_model_yaw_delta)<=.0005f&&
            std::abs(a.r_torso.yaw-rotation.torso_yaw)<=.0005f&&std::abs(a.r_torso.pitch-rotation.torso_pitch)<=.0005f&&
            std::abs(a.r_torso.roll)<=.0005f;
    }
    bool exact_model()const noexcept{
        if(!model_)return actor_&&!actor_->Visual()&&!actor_->NameVisual.size();
        if(!actor_||renderer_!=GEnv.Render||actor_->Visual()!=model_||!actor_->NameVisual.c_str()||
           name_!=actor_->NameVisual.c_str()||!actor_->renderable.invisible)return false;
        auto* k=model_->dcast_PKinematics();auto* anim=model_->dcast_PKinematicsAnimated();
        if(!k||!anim||k->LL_BoneCount()<rig_.size()||k->LL_BoneCount()>64||
           k->GetUpdateCallback()||k->GetUpdateCallbackParam()||anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback())return false;
        const BoneCallback look[]{CActor::Spin0Callback,CActor::Spin1Callback,CActor::ShoulderCallback,CActor::HeadCallback};
        for(u16 i=0;i<k->LL_BoneCount();++i){
            auto& bone=k->LL_GetBoneInstance(i);bool owned=false;
            for(unsigned j=0;j<4;++j)if(i==rig_[j]){
                if(bone.callback()!=look[j]||bone.callback_param()!=actor_||bone.callback_overwrite())return false;
                owned=true;break;
            }
            if(!owned&&(bone.callback()||bone.callback_param()))return false;
        }
        return true;
    }
    bool exact_context()const noexcept{
#if !defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        return false; // body-only cold sample remains independent, no published actor
#else
        return actor_&&level_&&thread_==std::this_thread::get_id()&&!g_bRendering&&
            actor_mark_.alive()&&game_mark_.alive()&&!actor_mark_.same(game_mark_)&&persistent_==g_pGamePersistent&&settings_==pSettings&&
            g_pGameLevel==level_&&CallOfPripyatMode&&!ShadowOfChernobylMode&&!ClearSkyMode&&!GEnv.isDedicatedServer&&level_->pLevel&&
            game_ptr_&&level_->game==game_ptr_&&!level_->Server&&!level_->bReady&&!g_actor&&!(g_ai_space&&g_ai_space->get_alife())&&
            !level_->CurrentEntity()&&!level_->CurrentControlEntity()&&!level_->CurrentViewEntity()&&
            actor_->ID()==peer_.id&&level_->Objects.OXRMP_ExactPreparedGuest(actor_)&&
            camera_&&camera_==actor_->cam_FirstEye()&&camera_==actor_->cam_Active()&&camera_->GetOwner()==static_cast<IGameObject*>(actor_)&&
            exact_model();
#endif
    }
    static std::optional<view_contract::Height> local_height(CActor& a,unsigned expected_box=0){
        if(!pSettings||!pSettings->line_exist("actor","camera_height_factor"))return {};
        auto* physics=a.character_physics_support();auto* movement=physics?physics->movement():nullptr;
        if(!movement||expected_box>=3||movement->BoxID()!=expected_box)return {};
        Fvector size;movement->Box().getsize(size);
        const auto* raw=pSettings->r_string("actor","camera_height_factor");
        if(!raw)return {};
        const auto config=view_contract::height_config(raw,size.y,cammera_into_collision_shift);
        return config&&pSettings->r_float("actor","camera_height_factor")==config->factor?config:std::nullopt;
    }
    // Actual CameraHeight and actual first-eye camera update, never
    // CameraManager::ApplyDevice or CActor::cam_Update (stock side effects).
    static std::optional<Frame> sample(CActor& a,const native_guest_actor::View& host,const view_contract::Height& h,const Fbox& bounds){
        if(!owner_pose(a,host)||a.m_fCamHeightFactor!=h.factor)return {};
        auto* cam=a.cam_FirstEye();
        if(!cam||a.cam_Active()!=cam||cam->GetOwner()!=static_cast<IGameObject*>(&a)||a.CameraHeight()!=h.height)return {};
        const auto angles=native_guest::orientation::to_stock({host.body.yaw,host.pitch});
        // Root is already verified; don't move it or update the solver here.
        // Stock cam_Update computes zero-roll standing camera at foot +
        // CameraHeight, not the legacy spectator's fixed 1.55 m.
        Fvector point=a.Position();point.y+=a.CameraHeight();
        const view_contract::Bounds box{vec(bounds.vMin),vec(bounds.vMax)};
        if(!view_contract::contains(box,vec(point)))return {};
        cam->Set(-angles.torso_yaw,angles.torso_pitch,0.f);
        Fvector noise;noise.set(0,0,0);cam->Update(point,noise);
        Fvector foot;a.character_physics_support()->movement()->PHCharacter()->GetPosition(foot);
        return view_contract::verify_camera(host,h,box,{vec(foot),vec(a.XFORM().k),vec(cam->Position()),vec(cam->Direction()),vec(cam->Up())});
    }
    bool open(CActor& a,const lifetime::Mark& actor,const lifetime::Mark& game,const native_guest_actor::View& host){
        if(actor_||thread_!=std::this_thread::get_id()||!actor.alive()||!game.alive()||actor.same(game)||!g_pGameLevel||
           !g_pGamePersistent||!pSettings||a.Visual()||a.NameVisual.size()||!owner_pose(a,host))return false;
        auto* level=dynamic_cast<CLevel*>(g_pGameLevel);const auto cfg=local_height(a);
        if(!level||!cfg)return false;
        actor_=&a;level_=level;persistent_=g_pGamePersistent;settings_=pSettings;camera_=a.cam_FirstEye();game_ptr_=level->game;
        actor_mark_=actor;game_mark_=game;peer_=host;height_=*cfg;previous_factor_=a.m_fCamHeightFactor;
        if(!exact_context()){if(!close())std::abort();return false;}
        a.m_fCamHeightFactor=height_.factor;
        if(!camera(host)){if(!close())std::abort();return false;}
        return true;
    }
    std::optional<Frame> camera(const native_guest_actor::View& host,unsigned expected_box=0){
        if(!exact_context()||!native_guest_actor::same_identity(peer_,host)||peer_.grant!=host.grant||host.sequence<peer_.sequence||
           (host.sequence==peer_.sequence&&(!(host.body==peer_.body)||host.pitch!=peer_.pitch)))return {};
        const auto h=local_height(*actor_,expected_box);
        if(!h||h->factor!=height_.factor||h->shift!=height_.shift)return {};
        // Only Prepared's checked native box can alter eye height. No
        // remotely reported height, no fixed spectator camera fallback.
        const auto frame=sample(*actor_,host,*h,level_->ObjectSpace.GetBoundingVolume());
        if(!frame||!exact_context())return {};
        if(model_&&host.sequence>peer_.sequence&&(!(host.body==peer_.body)||host.pitch!=peer_.pitch)){
            auto* k=model_->dcast_PKinematics();
            k->CalculateBones_Invalidate();k->CalculateBones(TRUE); // same native actor look callbacks, no synthetic body
            if(!finite_rig(*k)||!exact_context())return {};
        }
        height_=*h;peer_=host;return frame;
    }
    static std::optional<std::array<u16,12>> rig(IKinematics& k,const CInifile& settings){
        const auto n=k.LL_BoneCount();if(n<12||n>64||k.LL_GetBoneRoot()>=n)return {};
        constexpr const char* weapon_keys[]={"weapon_bone0","weapon_bone1","weapon_bone2"};
        std::array<const char*,12> names{"bip01_spine","bip01_spine1","bip01_spine2","bip01_head","eye_left","eye_right",
            "bip01_neck","bip01_l_clavicle","bip01_r_clavicle",nullptr,nullptr,nullptr};
        for(unsigned i=0;i<3;++i){if(!settings.line_exist("actor",weapon_keys[i]))return {};names[9+i]=settings.r_string("actor",weapon_keys[i]);}
        std::array<u16,12> ids{};
        for(unsigned i=0;i<ids.size();++i){
            if(!names[i]||!names[i][0]||xr_strlen(names[i])>=128)return {};
            const auto id=k.LL_BoneID(names[i]);
            if(id>=n||!k.LL_BoneName_dbg(id)||xr_stricmp(k.LL_BoneName_dbg(id),names[i]))return {};
            for(unsigned j=0;j<i;++j)if(ids[j]==id)return {};
            ids[i]=id;
        }
        return ids;
    }
    static bool idle(IKinematicsAnimated& a,const IKinematics& k){
        // Three actual native stock actor idle cycles, not invented names or
        // g_SetAnimation (which touches held objects, step/sound, stock HUD).
        constexpr const char* names[]={"norm_idle_0","norm_torso_0_aim_0","head_idle_0"};
        std::array<MotionID,3> ids{};std::array<u16,3> parts{};
        for(unsigned i=0;i<ids.size();++i){
            ids[i]=a.ID_Cycle_Safe(names[i]);if(!ids[i].valid())return false;
            auto* def=a.LL_GetMotionDef(ids[i]);
            if(!def||def->StopAtEnd()||def->bone_or_part>=MAX_PARTS)return false;
            const auto part=def->bone_or_part;const auto& partition=a.partitions().part(part);
            if(!partition.Name.size()||partition.bones.empty()||partition.bones.size()>k.LL_BoneCount())return false;
            for(const auto b:partition.bones)if(b>=k.LL_BoneCount())return false;
            for(unsigned j=0;j<i;++j)if(parts[j]==part)return false;
            parts[i]=part;
        }
        // All 3 clips checked before any production animation mutation.
        for(unsigned i=0;i<ids.size();++i){
            auto* blend=a.PlayCycle(parts[i],ids[i],FALSE,nullptr,nullptr);
            if(!blend||blend->motionID!=ids[i]||blend->Callback||blend->CallbackParam)return false;
        }
        return true;
    }
    static bool finite_rig(IKinematics& k){
        for(u16 i=0;i<k.LL_BoneCount();++i){const auto& m=k.LL_GetTransform(i);
            if(!std::isfinite(m.i.x)||!std::isfinite(m.i.y)||!std::isfinite(m.i.z)||!std::isfinite(m.j.x)||!std::isfinite(m.j.y)||!std::isfinite(m.j.z)||
               !std::isfinite(m.k.x)||!std::isfinite(m.k.y)||!std::isfinite(m.k.z)||!std::isfinite(m.c.x)||!std::isfinite(m.c.y)||!std::isfinite(m.c.z))return false;
        }
        return true;
    }
    bool attach_model(){
        if(!exact_context()||!owner_pose(*actor_,peer_)||model_||!GEnv.Render||!settings_->line_exist("actor","visual")||
            FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
        const auto* local=settings_->r_string("actor","visual");const auto name=view_contract::local_model(local?local:"");
        if(name.empty())return false;
        string_path file;if(!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return false;
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(name.c_str());
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        auto* k=visual?visual->dcast_PKinematics():nullptr;auto* anim=visual?visual->dcast_PKinematicsAnimated():nullptr;
        if(!k||!anim)return false;
        const auto bones=rig(*k,*settings_);if(!bones)return false;
        for(u16 i=0;i<k->LL_BoneCount();++i){auto& bone=k->LL_GetBoneInstance(i);if(bone.callback()||bone.callback_param())return false;}
        k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
        if(!idle(*anim,*k))return false;
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);if(!finite_rig(*k)||!exact_context()||renderer!=GEnv.Render)return false;
        auto& a=*actor_;
        previous_outfit_=a.GetDefaultVisualOutfit();previous_invisible_=a.renderable.invisible;
        const shared_str model_name(name.c_str());
        name_=name;renderer_=renderer;rig_=*bones;
        // Bind exactly this model to the actual same CActor, NOT to a proxy.
        // Stock cNameVisual_set -> OnChangeVisual would create unsupported
        // physics/death/vehicle/step callbacks, so don't run that lifecycle.
        model_=visual;visual=nullptr;a.renderable.visual=model_;a.NameVisual=model_name;a.SetDefaultVisualOutfit(a.NameVisual);
        a.m_spine=rig_[0];a.m_spine1=rig_[1];a.m_spine2=rig_[2];a.m_head=rig_[3];a.m_eye_left=rig_[4];a.m_eye_right=rig_[5];
        a.m_neck=rig_[6];a.m_l_clavicle=rig_[7];a.m_r_clavicle=rig_[8];a.m_r_hand=rig_[9];a.m_l_finger1=rig_[10];a.m_r_finger2=rig_[11];
        a.renderable.invisible=true; // own first-person body; no duplicate proxy/render row
        a.SetCallbacks(); // stock pure four-bone look matrices only
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
        if(!finite_rig(*k)||!exact_context()){if(!release_model())std::abort();return false;}
        return true;
    }
    bool release_model()noexcept{
        if(!model_)return actor_&&!actor_->Visual()&&!actor_->NameVisual.size();
        if(!actor_||thread_!=std::this_thread::get_id()||g_bRendering||renderer_!=GEnv.Render||
           actor_->Visual()!=model_||!actor_->NameVisual.c_str()||name_!=actor_->NameVisual.c_str()||actor_->spatial.node_ptr)return false;
        auto* k=model_->dcast_PKinematics();auto* anim=model_->dcast_PKinematicsAnimated();if(!k||!anim)return false;
        // Retire actual private bone callbacks before returning the instance
        // to the stock model pool; never leave CActor* in pooled callbacks.
        if(!k->LL_BoneCount()||k->LL_BoneCount()>64)return false;
        for(u16 i=0;i<k->LL_BoneCount();++i)k->LL_GetBoneInstance(i).reset_callback();
        k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
        for(u16 part=0;part<MAX_PARTS;++part)anim->LL_CloseCycle(part,0xff);
        renderer_->model_Delete(actor_->renderable.visual);actor_->NameVisual=nullptr;actor_->SetDefaultVisualOutfit(previous_outfit_);
        actor_->renderable.invisible=previous_invisible_;
        actor_->m_spine=actor_->m_spine1=actor_->m_spine2=actor_->m_head=actor_->m_eye_left=actor_->m_eye_right=BI_NONE;
        actor_->m_neck=actor_->m_l_clavicle=actor_->m_r_clavicle=actor_->m_r_hand=actor_->m_l_finger1=actor_->m_r_finger2=BI_NONE;
        model_=nullptr;renderer_=nullptr;name_.clear();previous_outfit_=nullptr;return !actor_->Visual();
    }
    bool close()noexcept{
        if(!actor_)return true;
        // Marks may have been retired first; this exact inverse still owns the
        // raw actor only until Prepared deletes it (never across Level teardown).
        if(thread_!=std::this_thread::get_id()||g_bRendering||g_pGameLevel!=level_||g_pGamePersistent!=persistent_||!release_model())return false;
        actor_->m_fCamHeightFactor=previous_factor_;actor_=nullptr;level_=nullptr;persistent_=nullptr;settings_=nullptr;camera_=nullptr;game_ptr_=nullptr;
        actor_mark_={};game_mark_={};peer_={};return true;
    }
public:
    PreparedView()=default;
    PreparedView(const PreparedView&)=delete;PreparedView& operator=(const PreparedView&)=delete;
    ~PreparedView(){if(actor_&&!close())std::abort();}
};
}
