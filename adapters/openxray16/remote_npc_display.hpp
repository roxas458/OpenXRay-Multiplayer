#pragma once
#include "oxrmp/ranked_prefix.hpp"
// Owned explicitly by the verified serverless map stage. No autonomous scheduler,
// script, hitbox, AI, Level.Objects registration, control entity or stock spawn.
#include "oxrmp/endpoint.hpp"
#include "oxrmp/scene_motion.hpp"
#include "oxrmp/npc_scene_pacing.hpp"
#include "oxrmp/companion_scene_motion.hpp"
#include "oxrmp/scene_render_schedule.hpp"
#include "visual_overlay_native.hpp"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
#include "native_pm_sound.hpp"
#endif
#include "native_creature_cycle.hpp"
#include "xrCore/Animation/Motion.hpp"
#include "stock_party_gait_native.hpp"
#include "native_stalker_sight.hpp"
#include "corpse_rig_native.hpp"
#include "held_visual.hpp"
#include "gadget_visual.hpp"
#include "ground_loot_spatial.hpp"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "prepared_guest_scene_rows.hpp"
#include "native_ground_display.hpp"
#include "native_world_props_display.hpp"
#include "prepared_guest_view_contract.hpp"
#include "persistent_guest_frontend.hpp"
#include "xrEngine/GameFont.h"
#include "xrUICore/ui_base.h"
#include "xrUICore/FontManager/FontManager.h"
#include "xrEngine/StringTable/StringTable.h"
#include "dialogue_view.hpp"
#include "npc_community_native.hpp"
#endif
#include "Level.h"
#include "Actor.h"
#include "ai_space.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/IRenderable.h"
#include "xrEngine/Render.h"
#include "xrEngine/vis_common.h"
#include "Include/xrRender/RenderVisual.h"
#include "Include/xrRender/Kinematics.h"
#include "Include/xrRender/KinematicsAnimated.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <set>

namespace oxrmp::remote_npc_display {
using Clock=std::chrono::steady_clock;
class Models final {
    npc_scene::LocalModelCatalog catalog_;
public:
    void clear(){catalog_.clear();}
    std::string get(std::uint64_t id){
        // Do not hand out an older local index during a mount/rescan. A
        // later successful complete current listing can retry the same ID.
        if(!FS.path_exist("$game_meshes$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan)){clear();return {};}
        return catalog_.get(id,Clock::now(),[](const char* root,const auto& offer){
            // File names come from this already-mounted map's local VFS,
            // never from a network path. Both stock roots must be complete.
            auto* files=FS.file_list_open("$game_meshes$",root,FS_ListFiles);if(!files)return false;
            struct Close {decltype(files) p;~Close(){FS.file_list_close(p);}} close{files};
            if(files->size()>npc_scene::LocalModelCatalog::max_entries_per_root)return false;
            for(const char* leaf:*files)if(!leaf||!offer(leaf))return false;
            return FS.path_exist("$game_meshes$")&&!FS.m_Flags.test(CLocatorAPI::flNeedRescan);
        });
    }
};
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
// Exact mesh triangle pick, limited by its actual native bounding sphere.
// This is an observational HUD query only: no stock gameplay ray/event.
inline std::optional<float> pick_render_mesh(SpatialBase& spatial,IRenderable& renderable,const Fvector& eye,const Fvector& direction,float limit){
    const auto& sd=spatial.spatial;if(!sd.node_ptr||renderable.renderable_Invisible())return {};
    auto& data=renderable.GetRenderData();auto* k=data.visual?data.visual->dcast_PKinematics():nullptr;
    if(!k||!k->LL_BoneCount()||k->LL_BoneCount()>64||!std::isfinite(sd.sphere.R)||sd.sphere.R<=0.f)return {};
    Fvector relative;relative.sub(eye,sd.sphere.P);
    const auto b=relative.dotproduct(direction),c=relative.square_magnitude()-sd.sphere.R*sd.sphere.R,disc=b*b-c;
    if(!std::isfinite(disc)||disc<0.f||(c>0.f&&b>=0.f)||-b-std::sqrt(disc)>limit)return {};
    auto best=limit;bool found=false;
    for(u16 bone=0;bone<k->LL_BoneCount();++bone){
        if(!k->LL_GetBoneVisible(bone)||k->LL_GetData(bone).shape.flags.is(SBoneShape::sfNoPickable))continue;
        IKinematics::pick_result hit{};hit.dist=best;
        if(k->PickBone(data.xform,hit,best,eye,direction,bone)&&std::isfinite(hit.dist)&&hit.dist>.05f&&hit.dist<best){best=hit.dist;found=true;}
    }
    return found?std::optional<float>(best):std::nullopt;
}
#endif
class Mesh final:public SpatialBase,public RenderableBase {
    bool animated_=false,gait_attempted_=false,moving_=false;Direction moving_direction_=Direction::forward;
    party_gait::Gait party_gait_=party_gait::Gait::unknown;Direction party_gait_direction_=Direction::forward;
    visual_overlay::PartMask party_leg_parts_{};
    party_gait::Torso party_torso_{};visual_overlay::PartMask party_torso_parts_{};
    const bool monster_model_;
    std::atomic<std::uint64_t>& submitted_;
    visual_overlay::RenderHandover observed_;
    held::Visual held_;
    loadout::GadgetVisual detector_{loadout::Gadget::detector},torch_{loadout::Gadget::torch};
    native_creature_cycle::PlaybackSet creature_cycle_;
    native_stalker_sight::Playback sight_;
    MotionID local_action_;bool observed_started_=false;visual_overlay::GearKey previous_gear_{};std::uint64_t last_actual_shot_{};
    bool parts_checked_=false;std::optional<visual_overlay::PartMask> rig_parts_;
    struct OrdinaryIdleLayout {u16 torso{},head{};MotionID head_cycle;};
    bool ordinary_idle_checked_{};
    std::optional<OrdinaryIdleLayout> ordinary_idle_;
    std::array<MotionID,14> idle_torso_cycles_{};std::uint16_t idle_torso_checked_{};
    std::uint32_t corrected_reload_{}; // exact current OV9/OG phase receipt, no replay
    std::uint64_t seeded_paid_reload_{}; // local detached initial phase install for this actual paid serial
    std::uint32_t corrected_death_{}; // one actual finite native phase per OF receipt

    // Stock PlayCycle(MotionID) uses CMotionDef::bone_or_part, and BI_NONE
    // fans out to all authored parts. Verify the installed rig once before
    // allowing an actual action to coexist with gait on disjoint bones.
    std::optional<visual_overlay::PartMask> rig_parts(IKinematicsAnimated& anim,IKinematics& bones){
        namespace vo=visual_overlay;
        static_assert(MAX_PARTS==vo::part_limit,"pinned animation partition count");
        static_assert(BI_NONE==UINT16_MAX,"pinned all-part motion sentinel");
        if(parts_checked_)return rig_parts_;parts_checked_=true;
        const auto count=bones.LL_BoneCount();if(!count||count>512)return {};
        std::array<bool,512> visited{};vo::PartMask mask=0;
        for(u16 index=0;index<MAX_PARTS;++index){
            const auto& part=anim.partitions().part(index);
            if(!part.Name.size()){if(!part.bones.empty())return {};continue;}
            if(part.bones.empty()||part.bones.size()>count)return {};
            for(const auto bone:part.bones){if(bone>=count||visited[bone])return {};visited[bone]=true;}
            mask=vo::PartMask(mask|(1u<<index));
        }
        if(mask)rig_parts_=mask;return rig_parts_;
    }
    visual_overlay::PartMask motion_parts(IKinematicsAnimated& anim,IKinematics& bones,MotionID motion){
        const auto available=rig_parts(anim,bones);
        if(!available||!motion.valid()||motion.slot>=anim.LL_MotionsSlotCount())return 0;
        const auto* def=anim.LL_GetMotionDef(motion);
        return def?visual_overlay::authored_parts(def->bone_or_part,*available):0;
    }
    static void retire_parts(IKinematicsAnimated& anim,visual_overlay::PartMask parts){
        // This is the detached renderer rig only, with no callbacks.
        for(u16 part=0;part<MAX_PARTS;++part)if(parts&(1u<<part))anim.LL_CloseCycle(part,1);
    }
    static void play_parts(IKinematicsAnimated& anim,MotionID motion,visual_overlay::PartMask parts,BOOL mixing){
        for(u16 part=0;part<MAX_PARTS;++part)if(parts&(1u<<part))anim.PlayCycle(part,motion,mixing,nullptr,nullptr);
    }
    bool play_gait(IKinematicsAnimated& anim,IKinematics& bones,MotionID motion,BOOL mixing){
        if(!motion.valid())return false;
        if(!rig_parts(anim,bones)){
            // Legacy ordinary locomotion remains available for an unusual
            // local rig that cannot prove disjoint partitions. Such a rig
            // cannot have admitted an exact protected action clip.
            if(observed_.active_parts())return false;
            anim.PlayCycle(motion,mixing);return true;
        }
        const auto authored=motion_parts(anim,bones,motion);if(!authored)return false;
        const auto playable=visual_overlay::PartMask(observed_.gait_parts(authored)&~creature_cycle_.active_parts());if(!playable)return false;
        play_parts(anim,motion,playable,mixing);return true;
    }

    bool play_party_gait(IKinematicsAnimated& anim,IKinematics& bones,party_gait::Gait gait,Direction direction){
        const auto clip=stock_party_gait::resolve(anim,bones,gait,direction);if(!clip)return false;
        const auto part=visual_overlay::PartMask(1u<<clip->part);
        if(motion_parts(anim,bones,clip->id)!=part||(observed_.active_parts()&part)||(creature_cycle_.active_parts()&part))return false;
        // Exact stock lower-body loop only; a paid weapon/torso action
        // change must not restart this same already playing leg clip.
        const auto count=anim.LL_PartBlendsCount(clip->part);if(count>32)return false;
        bool playing=false;
        for(u32 n=0;n<count;++n){
            const auto* blend=anim.LL_PartBlend(clip->part,n);
            if(!blend||blend->Callback||blend->CallbackParam)return false;
            if(blend->playing&&blend->blend_state()==CBlend::eAccrue&&blend->motionID==clip->id)playing=true;
        }
        if(!playing){
            const auto* blend=anim.PlayCycle(clip->part,clip->id,animated_?TRUE:FALSE,nullptr,nullptr);
            if(!blend||blend->motionID!=clip->id||blend->Callback||blend->CallbackParam)return false;
        }
        party_leg_parts_=part;return true;
    }
    void retire_party_gait(IKinematicsAnimated& anim){
        // No callback-bearing/paid action ownership is retired by loss of
        // an optional gait witness. The normal fallback owns only free legs.
        retire_parts(anim,visual_overlay::PartMask(party_leg_parts_&~observed_.active_parts()&~creature_cycle_.active_parts()));
        party_leg_parts_=0;
    }

    bool play_party_torso(IKinematicsAnimated& anim,IKinematics& bones,party_gait::Torso torso,
            unsigned held_slot,const visual_overlay::Row* gear,bool trusted_empty_host){
        const bool exact_empty=trusted_empty_host&&torso.hold==party_gait::Hold::empty&&!held_slot&&!gear;
        if(!exact_empty&&(!gear||!gear->actual||gear->actual->kind!=visual_overlay::Kind::idle||gear->actual->clip||gear->actual->zoom||
           torso.slot!=held_slot||(torso.hold==party_gait::Hold::empty)!=!gear->held))return false;
        const auto clip=stock_party_gait::resolve_torso(anim,bones,torso);if(!clip)return false;
        const auto part=visual_overlay::PartMask(1u<<clip->part);
        if(motion_parts(anim,bones,clip->id)!=part||(observed_.active_parts()&part)||(creature_cycle_.active_parts()&part)||
           (party_leg_parts_&part))return false;
        const auto count=anim.LL_PartBlendsCount(clip->part);if(count>32)return false;
        bool playing=false;
        for(u32 n=0;n<count;++n){
            const auto* blend=anim.LL_PartBlend(clip->part,n);
            if(!blend||blend->Callback||blend->CallbackParam)return false;
            if(blend->playing&&blend->blend_state()==CBlend::eAccrue&&blend->motionID==clip->id)playing=true;
        }
        if(!playing){
            const auto* blend=anim.PlayCycle(clip->part,clip->id,animated_?TRUE:FALSE,nullptr,nullptr);
            if(!blend||blend->motionID!=clip->id||blend->Callback||blend->CallbackParam)return false;
        }
        party_torso_parts_=part;return true;
    }
    void retire_party_torso(IKinematicsAnimated& anim){
        retire_parts(anim,visual_overlay::PartMask(party_torso_parts_&~party_leg_parts_&~observed_.active_parts()&~creature_cycle_.active_parts()));
        party_torso_parts_=0;
    }

    // Stock humanoid idle/walk only owns the authored legs partition.
    // On the first sparse image (or withdrawal of an optional exact
    // torso/head receipt), otherwise vacant upper-body partitions must not
    // remain in their model bind pose. Use only locally proven original
    // ordinary idle loops as presentation fallback, not an observed action.
    bool fill_vacant_ordinary_idle(IKinematicsAnimated& anim,IKinematics& bones,unsigned held_slot){
        using G=party_gait::Gait;using H=party_gait::Hold;using Mask=visual_overlay::PartMask;
        if(!ordinary_idle_checked_){
            ordinary_idle_checked_=true;
            const auto leg=stock_party_gait::resolve(anim,bones,G::standing_idle,Direction::forward);
            const auto torso=stock_party_gait::resolve_torso(anim,bones,{H::empty,0,false});
            const auto head=anim.ID_Cycle_Safe("head_idle_0");
            const auto* def=head.valid()?anim.LL_GetMotionDef(head):nullptr;
            if(leg&&torso&&def&&!(def->flags&esmStopAtEnd)&&def->bone_or_part<MAX_PARTS&&
               def->bone_or_part!=leg->part&&def->bone_or_part!=torso->part&&
               motion_parts(anim,bones,head)==Mask(1u<<def->bone_or_part)){
                ordinary_idle_=OrdinaryIdleLayout{torso->part,def->bone_or_part,head};
                idle_torso_cycles_[0]=torso->id;idle_torso_checked_|=1u;
            }
        }
        if(!ordinary_idle_)return false;
        const auto& layout=*ordinary_idle_;
        const auto protected_parts=Mask(observed_.active_parts()|creature_cycle_.active_parts()|party_leg_parts_|party_torso_parts_);
        const auto free=[&](u16 part){return !(protected_parts&(1u<<part))&&anim.LL_PartBlendsCount(part)==0;};
        const auto fill=[&](u16 part,MotionID clip){
            if(!clip.valid()||!free(part)||motion_parts(anim,bones,clip)!=Mask(1u<<part))return false;
            const auto* blend=anim.PlayCycle(part,clip,FALSE,nullptr,nullptr);
            if(!blend||blend->motionID!=clip||blend->bone_or_part!=part||blend->channel||blend->Callback||blend->CallbackParam||blend->stop_at_end){
                // This was an empty detached partition immediately before
                // PlayCycle. Do not retain an unexpected partial setup.
                anim.LL_CloseCycle(part,1);return false;
            }
            return true;
        };
        bool started=fill(layout.head,layout.head_cycle);
        if(held_slot<idle_torso_cycles_.size()&&free(layout.torso)){
            const auto bit=std::uint16_t(1u<<held_slot);
            if(!(idle_torso_checked_&bit)){
                idle_torso_checked_|=bit;
                const party_gait::Torso neutral{held_slot?H::idle:H::empty,std::uint8_t(held_slot),false};
                if(const auto clip=stock_party_gait::resolve_torso(anim,bones,neutral))
                    if(clip->part==layout.torso)idle_torso_cycles_[held_slot]=clip->id;
            }
            started=fill(layout.torso,idle_torso_cycles_[held_slot])||started;
        }
        return started;
    }

    // Correct only an already started renderer-owned ordinary finite
    // reload, using the phase from the SAME actual OV9 NPC or signed OG companion held/action row.
    // Never replay a shot, start a clip, control gameplay, or touch a host
    // actor or an unrelated local partition. A late phase never rewinds.
    bool correct_reload_phase(IKinematicsAnimated& anim,const visual_overlay::RenderActionKey& key,const visual_overlay::Row* overlay){
        if(key.kind!=visual_overlay::Kind::reload||!key.clip||!key.gear.model||!overlay||!overlay->actual||
           !overlay->actual->reload_phase||!overlay->reload_phase_age_ms||
           !overlay->reload_phase_sequence||overlay->reload_phase_sequence<=corrected_reload_)return false;
        const auto& p=*overlay->actual->reload_phase;
        if(!visual_overlay::valid(p)||overlay->actual->kind!=key.kind||overlay->actual->clip!=key.clip||
           overlay->actual->held_model!=key.gear.model)return false;
        const auto mask=visual_overlay::PartMask(1u<<(p.part-1));
        if(observed_.active_parts()!=mask||!observed_started_||!local_action_.valid())return false;
        const auto* def=anim.LL_GetMotionDef(local_action_);
        const auto part=u16(p.part-1);
        if(!def||def->bone_or_part!=part||!(def->flags&esmStopAtEnd))return false;
        const auto* root=anim.LL_GetRootMotion(local_action_);if(!root)return false;
        const float total=root->GetLength(),usable=(std::max)(0.f,total-(SAMPLE_SPF+EPS));
        const auto authored=visual_overlay::capture_reload_phase(0.f,total,0.f,p.part);
        if(!authored||authored->total_ms!=p.total_ms)return false;
        const auto count=anim.LL_PartBlendsCount(part);if(!count||count>32)return false;
        CBlend* b=nullptr;
        for(u32 n=0;n<count;++n){
            auto* actual=anim.LL_PartBlend(part,n);
            if(!actual||actual->bone_or_part!=part)return false;
            if(actual->channel||actual->motionID!=local_action_||actual->blend_state()!=CBlend::eAccrue)continue;
            if(b)return false;b=actual;
        }
        if(!b||b->Callback||b->CallbackParam||!b->playing||!b->stop_at_end||b->fall_at_end||b->timeTotal!=total)return false;
        const auto phase=visual_overlay::advance_reload_phase(p,usable,b->timeCurrent,*overlay->reload_phase_age_ms);
        if(!phase)return false;
        if(*phase>b->timeCurrent){
            b->timeCurrent=*phase;
            b->dwFrame=Device.dwFrame; // this correction already includes this render frame's known residence
        }
        b->speed=float(p.speed_milli)/1000.f;
        corrected_reload_=overlay->reload_phase_sequence;return true;
    }

    bool correct_remote_death_phase(IKinematicsAnimated& anim,const remote_live_scene::DeathPresentation& receipt){
        namespace rs=remote_live_scene;namespace np=native_npc_perception;
        if(!rs::valid(receipt.phase)||!receipt.sequence||receipt.age_ms>=np::cycle_ttl_ms||
           !observed_started_||!local_action_.valid()||observed_.active_parts()!=receipt.phase.parts||
           receipt.sequence<corrected_death_)return false;
        const bool novel=receipt.sequence!=corrected_death_; // never replay a death clip for heartbeat
        const auto* def=anim.LL_GetMotionDef(local_action_);const auto* root=anim.LL_GetRootMotion(local_action_);
        if(!def||!(def->flags&esmStopAtEnd)||!root)return false;
        const auto length=root->GetLength(),usable=(std::max)(0.f,length-(SAMPLE_SPF+EPS));
        const auto authored=np::capture_cycle(receipt.phase.cycle.clip,0.f,length,0.f,true);
        const auto phase=np::advance_phase(receipt.phase.cycle,usable,receipt.age_ms);
        if(!authored||authored->total_ms!=receipt.phase.cycle.total_ms||!phase)return false;
        std::array<CBlend*,MAX_PARTS> exact{};
        for(u16 part=0;part<MAX_PARTS;++part)if(receipt.phase.parts&(1u<<part)){
            const auto count=anim.LL_PartBlendsCount(part);if(!count||count>32)return false;
            for(u32 n=0;n<count;++n){
                auto* blend=anim.LL_PartBlend(part,n);
                if(!blend||blend->bone_or_part!=part)return false;
                if(blend->channel||blend->motionID!=local_action_||blend->blend_state()!=CBlend::eAccrue)continue;
                if(exact[part])return false;exact[part]=blend;
            }
            const auto* b=exact[part];
            if(!b||b->Callback||b->CallbackParam||!b->stop_at_end||b->timeTotal!=length||
               !std::isfinite(b->timeCurrent)||b->timeCurrent<0.f||b->timeCurrent>usable+.001f||
               (!b->playing&&b->timeCurrent<usable-.001f))return false;
        }
        // All actual renderer-owned parts were proved before changing any.
        // Never rewind completed/advanced death animation or run a callback.
        if(novel)for(auto* blend:exact)if(blend){
            if(*phase>blend->timeCurrent){blend->timeCurrent=*phase;blend->dwFrame=Device.dwFrame;}
            blend->speed=float(receipt.phase.cycle.speed_milli)/1000.f;
        }
        corrected_death_=receipt.sequence;return true;
    }

public:
    explicit Mesh(const std::string& local,std::atomic<std::uint64_t>& submitted):SpatialBase(g_pGamePersistent->SpatialSpace),
        monster_model_(local.compare(0,9,"monsters\\")==0),submitted_(submitted){
        spatial.type|=STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Create(local.c_str());
        if(renderable.visual){
            if(auto* bones=renderable.visual->dcast_PKinematics())bones->Callback(nullptr,nullptr);
            if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()){
                anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
            }
        }
    }
    ~Mesh()override{sight_.clear();spatial_unregister();} // RenderableBase releases this separate model instance
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(renderable.visual){
            GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            held_.submit(context,root);detector_.submit(context,root);torch_.submit(context,root);
            if(root==this)submitted_.fetch_add(1,std::memory_order_relaxed); // main-pass native submission, NOT visible pixels
        }
    }
    void hide(){sight_.clear();detector_.suspend();torch_.suspend();spatial_unregister();}
    bool skeletal()const{return renderable.visual&&renderable.visual->dcast_PKinematics();}
    bool supports(const visual_overlay::Row& r){
        auto* anim=renderable.visual?renderable.visual->dcast_PKinematicsAnimated():nullptr;
        auto* bones=renderable.visual?renderable.visual->dcast_PKinematics():nullptr;
        return anim&&bones&&motion_parts(*anim,*bones,visual_overlay::resolve_local_clip(*anim,r.clip,r.kind));
    }
    bool supports_remote_death(const visual_overlay::Row& row,const remote_live_scene::DeathPresentation& receipt){
        namespace np=native_npc_perception;
        if(!skeletal()||row.kind!=visual_overlay::Kind::death||row.clip!=receipt.phase.cycle.clip||
           !remote_live_scene::valid(receipt.phase)||receipt.age_ms>=np::cycle_ttl_ms)return false;
        auto* anim=renderable.visual->dcast_PKinematicsAnimated();auto* bones=renderable.visual->dcast_PKinematics();
        if(!anim||!bones)return false;
        const auto motion=visual_overlay::resolve_local_clip(*anim,row.clip,row.kind);
        const auto available=rig_parts(*anim,*bones);
        if(!available||motion_parts(*anim,*bones,motion)!=receipt.phase.parts||*available!=receipt.phase.parts)return false;
        const auto* def=anim->LL_GetMotionDef(motion);const auto* root=anim->LL_GetRootMotion(motion);
        const auto authored=root?np::capture_cycle(row.clip,0.f,root->GetLength(),0.f,def&&(def->flags&esmStopAtEnd)):std::nullopt;
        return authored&&authored->stop&&authored->total_ms==receipt.phase.cycle.total_ms&&
            np::advance_phase(receipt.phase.cycle,(std::max)(0.f,root->GetLength()-(SAMPLE_SPF+EPS)),receipt.age_ms);
    }
    void place(const Fvector& position,float yaw,bool moving,Direction direction=Direction::forward,const visual_overlay::Row* overlay=nullptr,std::uint64_t actual_shot=0,
        const native_npc_perception::CreatureCycle* cycle=nullptr,std::uint32_t cycle_sequence=0,std::uint16_t known_age_ms=0,
        const native_npc_perception::ExtraCycles* extra=nullptr,const native_npc_perception::SightPose* sight=nullptr,
        const remote_live_scene::DeathPresentation* remote_death=nullptr,
        party_gait::Gait gait=party_gait::Gait::unknown,Direction gait_direction=Direction::forward,
        party_gait::Torso torso={},bool trusted_empty_host=false,
        const party_gadget::Mount& detector={},const party_gadget::Torch& torch={}){
        if(!skeletal()||(remote_death&&(!overlay||!supports_remote_death(*overlay,*remote_death)))){hide();return;}
        renderable.xform.identity();
        // Host sends atan2(forward.x,forward.z); form the basis explicitly so
        // that world yaw does not pick up a second sign flip from the renderer.
        const float s=std::sin(yaw),c=std::cos(yaw);
        renderable.xform.i.set(c,0,-s);renderable.xform.k.set(s,0,c);renderable.xform.c=position;
        auto* bones=renderable.visual->dcast_PKinematics();
        unsigned held_slot=0;try{
            if(overlay&&overlay->held)held_slot=held_.select(overlay->held,bones,overlay->addons_known,overlay->addons,overlay->actual?overlay->actual->held_model:0,
                overlay->actual&&overlay->actual->kind==visual_overlay::Kind::reload,
                overlay->actual&&overlay->actual->weapon_mount?&*overlay->actual->weapon_mount:nullptr);
            else held_.hide();
        }catch(...){held_.hide();}
        const auto key=visual_overlay::presentation_key(overlay,held_slot);
        const bool held_changed=!(key.gear==previous_gear_);
        if(auto* anim=renderable.visual->dcast_PKinematicsAnimated()){
            const auto kind=key.kind;const auto clip=key.clip;
            const bool changed=observed_.changed(key);
            if(changed){
                // A same numeric weapon animation slot is not the same
                // section/model/addon state. Retire the exact old stock
                // action partitions before any new gait/prop animation.
                local_action_=clip?visual_overlay::resolve_local_clip(*anim,clip,kind):MotionID{};
                const auto parts=motion_parts(*anim,*bones,local_action_);
                retire_parts(*anim,observed_.replace(key,parts));
                if(!parts)local_action_=MotionID{};
                observed_started_=false;corrected_death_=0;seeded_paid_reload_=0;
            }
            // Replaying the same actual fire clip needs a newly observed
            // genuine stock discharge. The first receipt may coincide with
            // the normal state transition, so never play that clip twice.
            if(actual_shot>last_actual_shot_&&(kind==visual_overlay::Kind::fire||kind==visual_overlay::Kind::reload)&&clip){
                if(last_actual_shot_&&!changed&&local_action_.valid())observed_started_=false;
                last_actual_shot_=actual_shot;
            }
            const bool death=kind==visual_overlay::Kind::death&&local_action_.valid();
            // Exact host creature base cycle takes precedence over the old
            // translation-derived gait. On withdrawal restart fallback once.
            const bool previously_native=creature_cycle_.active();
            const bool exact_kind=cycle&&((monster_model_&&!cycle->part&&!overlay)||(!monster_model_&&cycle->part&&!death));
            // Only ordinary exact authored humanoid extra parts can
            // coexist with the original live OV9 action/held partitions.
            const auto* exact_extra=!monster_model_&&!death?extra:nullptr;
            const bool native_cycle=creature_cycle_.update(*anim,*bones,exact_kind?cycle:nullptr,cycle_sequence,known_age_ms,
                Device.dwFrame,observed_.active_parts(),exact_extra);
            const bool retired_native=creature_cycle_.take_retirement();
            // A single withdrawn part needs its disjoint fallback even if
            // another real part (for example legs) remains active.
            if(retired_native||(previously_native&&!native_cycle))gait_attempted_=false;
            if(native_cycle)animated_=true;
            const bool native_full=native_cycle&&monster_model_;
            if(!party_gait::looping_move(gait))gait_direction=Direction::forward;
            const bool gait_changed=gait!=party_gait_||gait_direction!=party_gait_direction_;
            const bool torso_changed=torso!=party_torso_;
            // Real humanoid pairs own only their respective authored parts. Preserve
            // exact held/action torso parts and the old disjoint gait fallback.
            if(!native_full&&!death&&(!gait_attempted_||moving!=moving_||direction!=moving_direction_||changed||held_changed||gait_changed||torso_changed)){
                bool started=false;
                const auto try_cycles=[&](const auto& cycles){
                    for(auto* cycle:cycles){
                        const auto motion=anim->ID_Cycle_Safe(cycle);
                        if(play_gait(*anim,*bones,motion,animated_?TRUE:FALSE))return true;
                    }
                    return false;
                };
                if(monster_model_){
                    // Actual pinned stock mutant eAnimWalkFwd/eAnimStandIdle
                    // cycle names (chimera uses stand_walk_). Only local
                    // installed cycles, driven by observed translation; this
                    // is not a host attack, run or animation-phase receipt.
                    if(moving){const char* cycles[]={"stand_walk_fwd_0","stand_walk_0"};started=try_cycles(cycles);}
                    else{const char* cycles[]={"stand_idle_0"};started=try_cycles(cycles);}
                }else{
                    if(gait!=party_gait::Gait::unknown)started=play_party_gait(*anim,*bones,gait,gait_direction);
                    if(!started){
                        if(party_leg_parts_)retire_party_gait(*anim);
                        const auto* suffix=direction==Direction::backward?"back":direction==Direction::left?"ls":direction==Direction::right?"rs":"fwd";
                        const std::string walk=std::string("norm_walk_")+suffix+"_0";
                        const char* cycles[]={moving?walk.c_str():"norm_idle_0",moving?"norm_walk_fwd_0":"stand_idle_0",moving?"walk_0":"idle_0","idle_0"};
                        started=try_cycles(cycles);
                    }
                }
                // Only a locally available stock humanoid aim/idle fallback.
                // Never impose actor torso partitions on a mutant skeleton.
                const bool exact_torso=!monster_model_&&torso.hold!=party_gait::Hold::unknown&&
                    play_party_torso(*anim,*bones,torso,held_slot,overlay,trusted_empty_host);
                if(exact_torso)started=true;
                else if(party_torso_parts_)retire_party_torso(*anim);
                if(!exact_torso&&!monster_model_&&(overlay||changed||held_changed||retired_native||torso_changed)&&
                   (!animated_||changed||held_changed||retired_native||torso_changed)&&(!local_action_.valid()||(!death&&!held_slot))){
                    const auto name=held_slot?std::string("norm_torso_")+std::to_string(held_slot)+"_aim_1":"norm_torso_0_aim_0";
                    const auto idle=anim->ID_Cycle_Safe(name.c_str());started=play_gait(*anim,*bones,idle,TRUE)||started;
                }
                if(started)animated_=true;
                gait_attempted_=true;moving_=moving;moving_direction_=direction;party_gait_=gait;party_gait_direction_=gait_direction;party_torso_=torso;
            }
            // Play only on observed state/clip change; repeated reliable
            // snapshots must not retrigger a one-shot reload/death animation.
            if(!observed_started_&&local_action_.valid()&&(death||held_slot)){
                play_parts(*anim,local_action_,observed_.active_parts(),animated_?TRUE:FALSE);
                animated_=true;observed_started_=true;
            }
            // After all actual native/held/action owners have reserved
            // their parts, fill only a truly unanimated humanoid part.
            if(!monster_model_&&kind!=visual_overlay::Kind::death&&fill_vacant_ordinary_idle(*anim,*bones,held_slot))animated_=true;
            const bool corrected_reload=correct_reload_phase(*anim,key,overlay);
            // The new signed companion path must seed its exact phase
            // before the detached model is submitted at all. Incompatible
            // local assets fail closed instead of displaying a replay from
            // zero. Existing NPC observations keep their original fallback.
            if(actual_shot&&kind==visual_overlay::Kind::reload&&overlay&&overlay->actual&&overlay->actual->reload_phase){
                if(corrected_reload)seeded_paid_reload_=actual_shot;
                if(seeded_paid_reload_!=actual_shot){hide();return;}
            }
            if(remote_death&&!correct_remote_death_phase(*anim,*remote_death)){hide();return;}
            anim->UpdateTracks();
            if(remote_death&&!correct_remote_death_phase(*anim,*remote_death)){hide();return;}
        }
        previous_gear_=key.gear;
        if(bones){
            (void)sight_.update(*bones,!monster_model_&&(!overlay||overlay->kind!=visual_overlay::Kind::death)?sight:nullptr,
                cycle_sequence,known_age_ms,Clock::now());
            bones->CalculateBones();
        }
        try {held_.position(bones,renderable.xform);}catch(...){held_.hide();}
        // Exact same-source gadget bytes select only local presentation
        // assets; a missing/withdrawn/stale mount extinguishes the light.
        try{detector_.update_exact(party_gadget::host_detector(detector)?detector:party_gadget::Mount{},bones,renderable.xform,{},false,false);}
        catch(...){detector_.clear();}
        try{
            std::array<float,3> beam{};for(unsigned i=0;i<3;++i)beam[i]=torch.beam[i]*.0001f;
            const auto actual=party_gadget::valid(torch)?torch:party_gadget::Torch{};
            torch_.update_exact(actual.item,bones,renderable.xform,beam,actual.on,actual.has_beam());
        }catch(...){torch_.clear();}
        const auto& vis=renderable.visual->getVisData();
        ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere);
    }
};
// Only a separate renderer model. The exact local rig-compatible observed
// host pose is applied by local overwrite callbacks; no simulation, physics
// shell, entity, animation fallback or collision object is constructed.
class CorpseMesh final:public SpatialBase,public RenderableBase {
    corpse_pose::native_rig::Override pose_;
    std::atomic<std::uint64_t>& submitted_;
    bool ready_=false;
    bool place(const corpse_pose::Snapshot& row,bool retained){
        ready_=false;
        auto* k=renderable.visual?renderable.visual->dcast_PKinematics():nullptr;
        Fmatrix root;
        if(!k||!corpse_pose::native_rig::root_matrix(row,root)||
           !(retained?pose_.refresh(*k,row):pose_.bind(*k,row))){
            spatial_unregister();return false;
        }
        // Only our detached model, with the original native palette. The
        // live callback storage stays at exactly the same address during a
        // same-rig update; no host physics shell or stock death callback.
        k->CalculateBones(TRUE);
        if(!pose_.verify(row)){spatial_unregister();return false;}
        renderable.xform=root;
        const auto& vis=renderable.visual->getVisData();
        ready_=ground_render::place_bounds(*this,renderable.xform,vis.box,vis.sphere)&&spatial.node_ptr;
        if(!ready_)spatial_unregister();
        return ready_;
    }
public:
    CorpseMesh(const std::string& path,const corpse_pose::Snapshot& row,std::atomic<std::uint64_t>& count):
        SpatialBase(g_pGamePersistent->SpatialSpace),submitted_(count){
        spatial.type|=STYPE_RENDERABLE;
        renderable.visual=GEnv.Render->model_Create(path.c_str());
        (void)place(row,false);
    }
    ~CorpseMesh()override{spatial_unregister();pose_.clear();}
    bool ready()const{return ready_;}
    bool refresh(const corpse_pose::Snapshot& row){return ready_&&place(row,true);}
    IRenderable* dcast_Renderable()override{return this;}
    void renderable_Render(u32 context,IRenderable* root)override{
        if(ready_&&renderable.visual){GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform);
            if(root==this)submitted_.fetch_add(1,std::memory_order_relaxed);}
    }
};
class Scene final {
    struct Entry {std::uint64_t model{},visual_clip{};npc_scene::Track pose;std::unique_ptr<Mesh> mesh;Clock::time_point retry_at{};};
    struct HostEntry {std::uint64_t model{};npc_scene::presentation::HostTrack pose;std::unique_ptr<Mesh> mesh;Clock::time_point retry_at{};};
    struct LivingEntry {std::uint64_t model{};npc_scene::presentation::Track pose;std::unique_ptr<Mesh> mesh;Clock::time_point retry_at{};};
    struct CompanionEntry {std::uint64_t model{};observer_scene::presentation::Track pose;std::unique_ptr<Mesh> mesh;Clock::time_point retry_at{};};
    // Counter's lifetime strictly encloses all mesh references.
    std::atomic<std::uint64_t> submitted_{0},submitted_host_{0},submitted_companions_{0},submitted_corpses_{0};
    struct CorpseEntry{std::optional<corpse_pose::Snapshot> pose;std::unique_ptr<CorpseMesh> mesh;Clock::time_point retry_at{};};
    std::map<std::uint64_t,CorpseEntry> corpses_;
    std::map<std::uint64_t,LivingEntry> pool_;std::map<std::uint64_t,Entry> deaths_;std::map<std::uint64_t,CompanionEntry> companions_;HostEntry host_;Models models_;std::optional<bootstrap::Token> token_;lifetime::Mark link_;
    using LifePhase=npc_scene::LifePhase;
    npc_scene::LifeFence npc_life_;npc_scene::RenderSchedule render_schedule_;
    bool roster_required_=false;native_agent_roster::View roster_;u32 roster_frame_=u32(-1);
    npc_scene::Track camera_track_;bool camera_valid_=false;
    const IGame_Level* native_level_{};const IGame_Persistent* native_persistent_{};const IRender* native_renderer_{};
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    enum class PlayerRole{none,host,companion};
    std::string aimed_name_;std::uint64_t aimed_community_{};std::optional<native_npc_perception::Row> aimed_perception_;std::uint64_t aimed_item_section_{};PlayerRole aimed_player_=PlayerRole::none;u32 aimed_frame_=u32(-1);
    native_ground_display::Pool ground_;
    native_world_props::Pool world_props_;
    template<class Perception,class PlayerName,class PlayerCommunity>
    void choose_npc_name(const native_npc_identity::View& names,const npc_scene::View& poses,
            const std::optional<npc_scene::HostImage>& host_view,const std::optional<observer_scene::Frame>& companion_view,
            Perception&& perception_for,PlayerName&& player_name,PlayerCommunity&& player_community){
        aimed_name_.clear();aimed_community_=0;aimed_perception_.reset();aimed_item_section_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);
        if(!g_pGameLevel||!Level().game)return;
        const auto eye=Device.vCameraPosition,direction=Device.vCameraDirection;
        float closest=30.f;const native_npc_identity::Row* aimed=nullptr;std::uint64_t item_section{},player_visual{},player_model{};PlayerRole player_role=PlayerRole::none;
        // Every actual visible body can occlude the name. A nearer unknown,
        // unnamed companion, host or corpse must not label a distant NPC.
        auto test=[&](auto* mesh,std::uint64_t id,std::uint64_t model,std::uint64_t section=0,PlayerRole role=PlayerRole::none,std::uint64_t visual=0){
            if(!mesh)return;
            const auto t=pick_render_mesh(*mesh,*mesh,eye,direction,closest);if(!t)return;
            closest=*t;aimed=nullptr;item_section=0;player_role=PlayerRole::none;player_visual=player_model=0;
            if(role!=PlayerRole::none){player_role=role;player_visual=visual;player_model=model;}
            if(id&&current_life(id,LifePhase::living)&&names&&poses&&std::any_of(poses->rows.begin(),poses->rows.end(),[&](const auto& r){return r.id==id&&r.model==model;}))
                aimed=native_npc_identity::match(names,id,model);
            // Near actual host supply visual only. This label is not a
            // claim of exclusive proximity, pristine custody or pickup permission.
            if(section&&*t<=3.f&&ground_loot::allowed(section))item_section=section;
        };
        // The singleton host actor and private companion render serials
        // are independent from NPC identity and ordinary Ready roster IDs.
        test(host_.mesh.get(),0,host_.model,0,host_view&&host_view->actor.model==host_.model?PlayerRole::host:PlayerRole::none);
        for(const auto& [id,e]:companions_){
            const bool exact=companion_view&&std::any_of(companion_view->rows.begin(),companion_view->rows.end(),[&](const auto& r){return r.visual==id&&r.model==e.model;});
            test(e.mesh.get(),0,e.model,0,exact?PlayerRole::companion:PlayerRole::none,id);
        }
        for(const auto& [id,e]:deaths_)test(e.mesh.get(),0,0);
        for(const auto& [id,e]:corpses_)test(e.mesh.get(),0,0);
        for(const auto& [id,e]:pool_)test(e.mesh.get(),id,e.model);
        (void)world_props_.registered([&](auto,auto,auto* mesh){test(mesh,0,0);return true;});
        (void)ground_.registered_targets([&](auto,auto section,auto* mesh){test(mesh,0,0,section);return true;});
        if(!aimed&&!item_section&&player_role==PlayerRole::none)return;
        collide::rq_result blocker{};
        if(Level().ObjectSpace.RayPick(eye,direction,closest+.01f,collide::rqtStatic,blocker,nullptr))return;
        if(item_section){aimed_item_section_=item_section;aimed_frame_=Device.dwFrame;return;}
        if(player_role!=PlayerRole::none){
            // Optional exact native role-bound player name. No ordinary
            // player-ID lookup or guessed nickname for a companion serial.
            aimed_name_=player_name(player_visual,player_model);aimed_community_=player_community(player_visual,player_model);
            aimed_player_=player_role;aimed_frame_=Device.dwFrame;return;
        }
        if(const auto perception=perception_for(aimed->id,aimed->model))if(const auto* row=native_npc_perception::match(perception,aimed->id,aimed->model))
            if(row->engagement!=native_npc_perception::Engagement::unknown)aimed_perception_=*row;
        if(aimed->name.empty()&&!aimed->community&&!aimed_perception_)return; // a nameless mutant may have a real AI target
        aimed_name_=aimed->name;aimed_community_=aimed->community;aimed_frame_=Device.dwFrame;
    }
    void choose_npc_name(const Endpoint& peer,const bootstrap::Offer& verified){
        choose_npc_name(peer.native_npc_identity_view(verified),peer.npc_scene_view(verified),peer.npc_host_view(verified),
            peer.observer_scene_view(verified),[&](std::uint64_t,std::uint64_t){return peer.native_npc_perception_view(verified);},
            [&](std::uint64_t player_visual,std::uint64_t player_model){
                return peer.native_player_name(verified,player_visual,player_model);
            },[](std::uint64_t,std::uint64_t){return std::uint64_t{};});
    }

#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)
    u32 remote_rows_frame_=u32(-1);
    std::uint32_t remote_snapshot_sequence_{},remote_sequence_floor_{};
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
    native_world_props::View remote_artifacts_;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
    std::optional<remote_live_scene::DetailProjection> remote_detail_;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
    std::optional<remote_live_scene::DeathProjection> remote_death_;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
    std::optional<remote_live_scene::PartyProjection> remote_party_;
    struct PaidAudioSlot {std::uint64_t role{},birth{};native_pm_presentation::Sound sound;};
    std::array<PaidAudioSlot,bootstrap::max_managed_guests> paid_audio_;
    PaidAudioSlot own_paid_audio_;
    void silence_pm_audio(bool reset=false)noexcept{
        const auto silence=[&](auto& slot){if(reset){slot.sound.clear();slot.role=slot.birth=0;}else slot.sound.silence();};
        for(auto& slot:paid_audio_)silence(slot);silence(own_paid_audio_);
    }
#endif
#endif
    std::uint64_t last_reported_=0,last_host_reported_=0,last_companion_reported_=0,last_corpse_reported_=0,shot_seen_=0;
    void clear_presentation(){pool_.clear();companions_.clear();deaths_.clear();corpses_.clear();host_={};render_schedule_.reset();roster_frame_=u32(-1);
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        silence_pm_audio();
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        aimed_name_.clear();aimed_community_=0;aimed_perception_.reset();aimed_item_section_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);ground_.clear();world_props_.clear();
#endif
    }
    void withdraw_view(){clear_presentation();camera_track_={};camera_valid_=false;}
    bool native_safe()const{
        if(!g_pGameLevel||!g_pGamePersistent||!GEnv.Render||GEnv.isDedicatedServer||!Level().pLevel||
           FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$")||Level().Server||Level().bReady||
           g_actor||Level().CurrentControlEntity()||Level().CurrentEntity()||Level().CurrentViewEntity()||
           (g_ai_space&&g_ai_space->get_alife()))return false;
        if(!Level().game)return true; // old spectator (no native Game or actor)
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        // Actual Game and quarantined actor/body are permitted only under
        // the gated persistent owner; this does not enable stock AI/callbacks.
        return guest_frontend::native_context(&Level());
#else
        return false;
#endif
    }
    bool bind(const Endpoint& peer,const bootstrap::Offer& verified){
        const auto live=peer.dropin_link_lifetime();const auto ticket=peer.dropin_offer();
        const bool same=token_&&*token_==verified.token&&link_.same(live)&&native_level_==g_pGameLevel&&
            native_persistent_==g_pGamePersistent&&native_renderer_==GEnv.Render;
        if(!native_safe()||!live.alive()||!ticket||!bootstrap::same(*ticket,verified)){
            if(same){
                // The same scope may temporarily withdraw while the mounted
                // VFS is changing. Its old resource index cannot survive it.
                if(FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))models_.clear();
                withdraw_view();
            }else clear();return false;
        }
        if(!same){
            clear();token_=verified.token;link_=live;native_level_=g_pGameLevel;native_persistent_=g_pGamePersistent;native_renderer_=GEnv.Render;
        }
        return true;
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
    // The remote checkpoint link has its own authenticated canonical live
    // Offer. Never synthesize a legacy dropin_offer or grant an unsigned
    // observer scene subscription. Only an independently confirmed real
    // native frontend can bind these exact renderer resource lifetimes.
    bool remote_ticket(const Endpoint& peer,const bootstrap::Offer& verified,const lifetime::Mark& link)const{
        const auto live=peer.checkpoint_native_live_offer();const auto admitted=peer.checkpoint_native_guest_receipt();
        return link.alive()&&peer.checkpoint_native_live_link_lifetime().same(link)&&live&&bootstrap::same(*live,verified)&&admitted&&admitted->live()&&
            admitted->link_lifetime().same(link)&&remote_native_motion::matched_offer(admitted->offer(),verified);
    }
    bool bind_remote(const Endpoint& peer,const bootstrap::Offer& verified,const lifetime::Mark& link){
        const bool same=token_&&*token_==verified.token&&link_.same(link)&&native_level_==g_pGameLevel&&
            native_persistent_==g_pGamePersistent&&native_renderer_==GEnv.Render;
        if(!native_safe()||!remote_ticket(peer,verified,link)){
            if(same)withdraw_view();else clear();return false;
        }
        if(!same){
            clear();token_=verified.token;link_=link;native_level_=g_pGameLevel;
            native_persistent_=g_pGamePersistent;native_renderer_=GEnv.Render;
        }
        return true;
    }
#endif
    static Fvector position(const npc_scene::Pose& p){Fvector v;v.set(p.metres[0],p.metres[1],p.metres[2]);return v;}
    bool current_life(std::uint64_t id,LifePhase phase)const noexcept{
        return npc_life_.visible(id,phase,roster_required_,native_agent_roster::life(roster_,id));
    }
    void observe_lifecycle(const npc_scene::View& rows,const native_combat::View& combat,
                           const visual_overlay::Frame* actions,const std::shared_ptr<const corpse_pose::Received>& corpses,
                           bool supported,const native_agent_roster::View& canonical){
        // Once this exact native link/offer has received OV18, do not fall
        // back to sparse visuals on temporary source/role withdrawal. An
        // incomplete receipt hides NPCs but cannot erase their life history.
        roster_required_=roster_required_||supported;
        roster_=roster_required_?canonical:native_agent_roster::View{};roster_frame_=Device.dwFrame;
        if(roster_&&roster_->complete)for(const auto& row:roster_->rows){
            npc_life_.observe(row.first,row.second==AgentLife::retired?LifePhase::retired:
                row.second==AgentLife::dead?LifePhase::dying:LifePhase::living);
        }
        // Consume only the endpoint's exact fresh, complete scene views. Do
        // this for every row, even outside render distance or missing assets.
        // Old living poses, a delayed death clip and a settled body from one
        // incarnation cannot coexist with a newer birth in the same slot.
        if(rows)for(const auto& row:rows->rows)npc_life_.observe(row.id,LifePhase::living);
        if(combat)for(const auto& row:combat->rows)if(row.domain==native_combat::Domain::npc)
            npc_life_.observe(row.id,row.stock.kind==visual_overlay::Kind::death?LifePhase::dying:LifePhase::living);
        if(actions)for(const auto& row:actions->rows)if(row.id)
            npc_life_.observe(row.id,row.kind==visual_overlay::Kind::death?LifePhase::dying:LifePhase::living);
        if(corpses)for(const auto& row:corpses->rows)npc_life_.observe(row.id,LifePhase::corpse);
        // A living->dying receipt for the exact same incarnation/model
        // can reuse its installed detached renderer rig, without consuming
        // a second shared creation slot. Withdraw registration BEFORE the
        // transfer; only update_deaths' actual local clip/complete phase
        // proof can show it again. A settled corpse has its own palette
        // ownership and must never reuse this animated mesh.
        if(actions)for(const auto& row:actions->rows){
            if(row.kind!=visual_overlay::Kind::death||!current_life(row.id,LifePhase::dying))continue;
            const auto prior=pool_.find(row.id);
            if(prior==pool_.end()||prior->second.model!=row.model||!prior->second.mesh)continue;
            auto& target=deaths_[row.id];
            if(target.mesh)continue;
            prior->second.mesh->hide(); // immediately retire the old spatial row
            target={};target.model=row.model;
            // Deliberately unset visual_clip. update_deaths must prove the
            // exact local finite clip (and full signed remote phase).
            target.mesh=std::move(prior->second.mesh);
        }
        // Unregister all superseded instances BEFORE any model allocation.
        const auto retire=[&](auto& pool,LifePhase phase){
            for(auto it=pool.begin();it!=pool.end();)if(!current_life(it->first,phase))it=pool.erase(it);else ++it;
        };
        retire(pool_,LifePhase::living);retire(deaths_,LifePhase::dying);retire(corpses_,LifePhase::corpse);
    }
    void update_host(const std::optional<npc_scene::HostImage>& shot,Clock::time_point now,unsigned& created,
                     const visual_overlay::Frame* actions,const native_combat::View& combat,const native_combat::ShotRows& shots){
        if(!shot){host_={};return;}
        const auto& h=shot->actor;const auto target=npc_scene::pose(h);
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        if(!bounds.contains(position(target))){host_={};return;}
        if(host_.model!=h.model&&host_.model)host_={};
        if(host_.model!=h.model)host_.model=h.model;
        if(!host_.pose.accept(shot->sequence,h,shot->received,now,shot->nominal)){
            if(host_.mesh)host_.mesh->hide();return;
        }
        const auto shown=host_.pose.sample(now);
        const auto& eye=Device.vCameraPosition;const std::array<float,3> camera{eye.x,eye.y,eye.z};
        if(!shown||!bounds.contains(position(shown->pose))||!npc_scene::host_body_visible(target,camera)||!npc_scene::host_body_visible(shown->pose,camera)){
            if(host_.mesh)host_.mesh->hide();return;
        }
        if(!host_.mesh&&created<2&&now>=host_.retry_at){
            host_.retry_at=now+std::chrono::seconds(2);
            // Host player needs a local ACTOR mesh. No monsters/props and no
            // synthesized fallback outfit if the exact verified asset is absent.
            const auto path=npc_scene::host_model(models_.get(h.model));
            if(!path.empty()){string_path file;const auto asset=path+".ogf";
                if(FS.exist(file,"$game_meshes$",asset.c_str())){auto mesh=std::make_unique<Mesh>(path,submitted_host_);++created;if(mesh->skeletal())host_.mesh=std::move(mesh);}}
        }
        const visual_overlay::Row* overlay=nullptr;std::optional<visual_overlay::Row> exact;const native_combat::Row* actual=nullptr;
        if(combat){actual=native_combat::match(combat,native_combat::Domain::host,0,h.model);if(actual)exact=native_combat::renderer_overlay(combat,actual);if(exact)overlay=&*exact;}
        else if(actions)for(const auto& row:actions->rows)if(!row.id&&row.model==h.model){overlay=&row;break;}
        const auto animation=party_gait::valid(shot->animation)?shot->animation:party_gait::HostAnimation{};
        auto torso=animation.torso;
        // Exact same signed OY singleton and matching actual OD gear. Mere
        // absence of an OD page is never taken as an empty-hand witness.
        const bool trusted_empty_host=torso.hold==party_gait::Hold::empty&&!overlay;
        if(torso.slot&&(!actual||actual->held!=animation.held||actual->stock.held_model!=animation.held_model||
           actual->addons!=animation.addons||actual->stock.kind!=native_combat::Kind::idle||actual->stock.clip||actual->stock.zoom))torso={};
        if(host_.mesh)host_.mesh->place(position(shown->pose),shown->pose.yaw,shown->moving,shown->direction,overlay,native_combat::matching_shot(actual,shots),
            nullptr,0,0,nullptr,nullptr,nullptr,animation.gait,animation.direction,torso,trusted_empty_host,shot->gadgets.detector,shot->gadgets.torch);
    }
    void update_host(const Endpoint& peer,const bootstrap::Offer& verified,Clock::time_point now,unsigned& created,
                     const visual_overlay::Frame* actions,const native_combat::View& combat,const native_combat::ShotRows& shots){
        update_host(peer.npc_host_view(verified),now,created,actions,combat,shots);
    }
    void update_companions(const std::optional<observer_scene::TimedFrame>& image,Clock::time_point now,unsigned& created,const native_combat::View& combat,
        const remote_live_scene::PartyProjection* paid_party=nullptr){
        if(!image){companions_.clear();return;}
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();const auto& eye=Device.vCameraPosition;
        const std::array<float,3> camera{eye.x,eye.y,eye.z};
        std::set<std::uint64_t> seen;
        for(const auto& row:image->frame.rows){
            // Distinct private-body identity, never share the ordinary NPC or
            // host mesh map. The receiver's own grant cannot be present.
            if(row.visual==image->frame.grant)continue;
            const npc_scene::Pose target{{row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f},row.yaw*npc_scene::radians_per_cdeg,0};
            const auto p=position(target);
            if(!bounds.contains(p)||eye.distance_to_sqr(p)>22500.f)continue;
            seen.insert(row.visual);auto& e=companions_[row.visual];
            if(e.model!=row.model&&e.model)e={};
            // Track model identity even before its first visible allocation;
            // an off-screen outfit replacement must not retain old legs.
            if(e.model!=row.model)e.model=row.model;
            if(!e.pose.accept(image->frame.sequence,row,image->received,now,image->source_age_ms,image->nominal)){if(e.mesh)e.mesh->hide();continue;}
            const auto shown=e.pose.sample(now);
            if(!shown||!bounds.contains(position(shown->pose))||!npc_scene::host_body_visible(target,camera)||!npc_scene::host_body_visible(shown->pose,camera)){
                if(e.mesh)e.mesh->hide();continue;
            }
            if(!e.mesh&&created<2&&now>=e.retry_at){
                e.retry_at=now+std::chrono::seconds(2);
                const auto path=npc_scene::host_model(models_.get(row.model));
                if(!path.empty()){string_path file;const auto asset=path+".ogf";
                    if(FS.exist(file,"$game_meshes$",asset.c_str())){
                        auto model=std::make_unique<Mesh>(path,submitted_companions_);++created;
                        if(model->skeletal())e.mesh=std::move(model);
                    }}
            }
            std::optional<visual_overlay::Row> exact;
            if(const auto* observed=native_combat::match(combat,native_combat::Domain::companion,row.visual,row.model))
                exact=paid_party&&combat==paid_party->gear?remote_live_scene::party::companion_overlay(*paid_party,observed):native_combat::overlay(*observed);
            std::uint64_t paid=0;auto gait=party_gait::Gait::unknown;party_gait::Torso torso{};party_gadget::Mount detector{};
            if(paid_party){
                const auto stamp=paid_party->stamps.find(row.visual);
                if(stamp!=paid_party->stamps.end()){
                    if(party_gait::matches(stamp->second.gait,row.moving,row.direction))gait=stamp->second.gait;
                    if(exact&&party_gait::valid(stamp->second.torso))torso=stamp->second.torso;
                    if(exact&&!exact->held&&party_gadget::detector(stamp->second.detector))detector=stamp->second.detector;
                    if(exact&&exact->clip&&stamp->second.action.serial&&
                       exact->actual&&exact->actual->held_model==stamp->second.action.held_model&&exact->held==native_pm_presentation::held_section(stamp->second.action)&&
                       exact->addons_known&&native_pm_presentation::matches_visual_addons(stamp->second.action,exact->addons))paid=stamp->second.action.serial;
                }
            }
            if(e.mesh)e.mesh->place(position(shown->pose),shown->pose.yaw,shown->moving,shown->direction,exact?&*exact:nullptr,paid,
                nullptr,0,0,nullptr,nullptr,nullptr,gait,row.direction,torso,false,detector);
        }
        for(auto it=companions_.begin();it!=companions_.end();)if(!seen.count(it->first))it=companions_.erase(it);else ++it;
        const auto n=submitted_companions_.load(std::memory_order_relaxed);
        if(n&&!last_companion_reported_){Msg("OXRMP: observer first other private companion main-pass visual submission");last_companion_reported_=n;}
    }
    void update_companions(const Endpoint& peer,const bootstrap::Offer& verified,Clock::time_point now,unsigned& created,const native_combat::View& combat){
        update_companions(peer.observer_scene_presentation(verified),now,created,combat);
    }
    void update_corpses(const std::shared_ptr<const corpse_pose::Received>& image,unsigned& created){
        if(!image){corpses_.clear();return;}
        const auto now=Clock::now();std::set<std::uint64_t> seen;
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        for(const auto& row:image->rows){
            if(!current_life(row.id,LifePhase::corpse))continue;
            Fmatrix root;if(!corpse_pose::native_rig::root_matrix(row,root)||
                !bounds.contains(root.c)||Device.vCameraPosition.distance_to_sqr(root.c)>22500.f)continue;
            seen.insert(row.id);auto& entry=corpses_[row.id];
            if(!entry.pose||!corpse_pose::same_rig_layout(*entry.pose,row)){
                entry={};entry.pose=row;
            }else if(!(*entry.pose==row)){
                // A fresher settled sample of the same installed rig may
                // have a different root/bone orientation. Keep the actual
                // model instead of reallocating it and resetting the retry
                // gate on every changed observation.
                entry.pose=row;
                if(entry.mesh&&!entry.mesh->refresh(row)){
                    // A failed native palette readback/layout is no longer
                    // a renderable corpse. Never leave the old pose visible.
                    entry.mesh.reset();entry.retry_at=now+std::chrono::seconds(2);
                    continue;
                }
            }
            if(entry.mesh||created>=2||now<entry.retry_at)continue;
            entry.retry_at=now+std::chrono::seconds(2);
            const auto path=models_.get(row.model);if(path.empty())continue;
            string_path file;if(!FS.exist(file,"$game_meshes$",(path+".ogf").c_str()))continue;
            auto mesh=std::make_unique<CorpseMesh>(path,row,submitted_corpses_);++created;
            if(mesh->ready())entry.mesh=std::move(mesh);
        }
        for(auto it=corpses_.begin();it!=corpses_.end();)if(!seen.count(it->first))it=corpses_.erase(it);else ++it;
        const auto n=submitted_corpses_.load(std::memory_order_relaxed);
        if(n&&!last_corpse_reported_){Msg("OXRMP: observer first settled native corpse main-pass visual submission");last_corpse_reported_=n;}
    }
    void update_deaths(const visual_overlay::Frame* actions,unsigned& created,const remote_live_scene::DeathProjection* remote=nullptr){
        const auto now=Clock::now();std::set<std::uint64_t> seen;
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        if(actions)for(const auto& row:actions->rows){
            if(row.kind!=visual_overlay::Kind::death||!current_life(row.id,LifePhase::dying))continue;
            const remote_live_scene::DeathPresentation* phase=nullptr;
            if(remote){const auto f=remote->phases.find(row.id);if(f==remote->phases.end())continue;phase=&f->second;}
            npc_scene::Pose pose{{row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f},row.yaw*npc_scene::radians_per_cdeg,0};
            const auto pos=position(pose);
            if(!bounds.contains(pos)||Device.vCameraPosition.distance_to_sqr(pos)>22500.f)continue;
            seen.insert(row.id);auto& e=deaths_[row.id];
            if(e.model!=row.model){e={};e.model=row.model;}
            if(!e.mesh&&created<2&&now>=e.retry_at){
                e.retry_at=now+std::chrono::seconds(2);
                const auto path=models_.get(row.model);if(path.empty())continue;
                string_path file;if(!FS.exist(file,"$game_meshes$",(path+".ogf").c_str()))continue;
                auto mesh=std::make_unique<Mesh>(path,submitted_);++created;
                if(phase?mesh->supports_remote_death(row,*phase):mesh->supports(row)){e.visual_clip=row.clip;e.mesh=std::move(mesh);}
            }
            if(e.mesh&&e.visual_clip!=row.clip){if(phase?e.mesh->supports_remote_death(row,*phase):e.mesh->supports(row))e.visual_clip=row.clip;else e.mesh.reset();} // no standing substitute
            if(e.mesh)e.mesh->place(pos,pose.yaw,false,Direction::forward,&row,0,nullptr,0,0,nullptr,nullptr,phase);
        }
        for(auto it=deaths_.begin();it!=deaths_.end();)if(!seen.count(it->first))it=deaths_.erase(it);else ++it;

    }
    void update_living(const npc_scene::View& rows,Clock::time_point received,const visual_overlay::Frame* actions,const native_combat::View& combat,
                       const native_combat::ShotRows& shots,const native_npc_perception::View& creature_cycles,
                       std::uint16_t cycle_age_ms,Clock::time_point now,unsigned& created,bool native_scene_budget,
                       std::chrono::milliseconds pose_period=npc_scene::presentation::legacy_living_period,std::uint16_t source_age_ms=0
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
                       ,const remote_live_scene::DetailProjection* detail=nullptr
#endif
                       ){
        if(!rows){pool_.clear();return;}
        using Near=std::pair<float,const npc_scene::Row*>;
        std::vector<Near> nearby;const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        for(const auto& r:rows->rows){if(!current_life(r.id,LifePhase::living))continue;const auto p=position(npc_scene::pose(r));
            const float dist=Device.vCameraPosition.distance_to_sqr(p);
            if(dist<=150.f*150.f&&bounds.contains(p))nearby.emplace_back(dist,&r);}
        std::size_t living_limit=32; // preserve the old non-native observer budget
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        living_limit=guest_actor::scene_rows::max_legacy_living;
        // The exact native prepared world admits all of these separately
        // owned render-only rows, not independent stock NPC objects or AI.
        if(native_scene_budget)
            living_limit=guest_actor::scene_rows::max_native_living;
#else
        (void)native_scene_budget;
#endif
        ranked_prefix(nearby,living_limit,[](const Near& a,const Near& b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
        std::set<std::uint64_t> seen;for(const auto& n:nearby)seen.insert(n.second->id);
        for(auto it=pool_.begin();it!=pool_.end();)if(!seen.count(it->first))it=pool_.erase(it);else ++it;
        for(const auto& n:nearby){
            const auto& r=*n.second;auto& e=pool_[r.id];
            if(e.model!=r.model){e=LivingEntry{};e.model=r.model;}
            // Track the actual current canonical pose even while its model
            // is waiting for the local asset or shared creation opportunity.
            if(!e.pose.accept(rows->sequence,r,received,now,pose_period,source_age_ms)){if(e.mesh)e.mesh->hide();continue;}
            const auto shown=e.pose.sample(now);if(!shown){if(e.mesh)e.mesh->hide();continue;}
            const auto at=position(shown->pose);
            if(!bounds.contains(at)||Device.vCameraPosition.distance_to_sqr(at)>22500.f){if(e.mesh)e.mesh->hide();continue;}
            // A previously failed local model allocation is not a permanent
            // acknowledgement of appearance. Retry only the same actual
            // current model, with the shared two-creations-per-frame budget.
            if(!e.mesh&&created<2&&now>=e.retry_at){
                e.retry_at=now+std::chrono::seconds(2);const auto path=models_.get(r.model);
                if(!path.empty()){string_path file;const auto asset=path+".ogf";
                    if(FS.exist(file,"$game_meshes$",asset.c_str())){auto mesh=std::make_unique<Mesh>(path,submitted_);++created;if(mesh->skeletal())e.mesh=std::move(mesh);}}
            }
            if(!e.mesh)continue;
            auto row_combat=combat;auto row_cycles=creature_cycles;auto row_age=cycle_age_ms;
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
            if(detail){
                // Independently signed per-row receipt; the same exact
                // installed local model/partition/rig checks remain below.
                const auto held=detail->combat.find(r.id);const auto cycle=detail->cycles.find(r.id);
                row_combat=held!=detail->combat.end()?held->second:native_combat::View{};
                row_cycles=cycle!=detail->cycles.end()?cycle->second.view:native_npc_perception::View{};
                row_age=cycle!=detail->cycles.end()?cycle->second.age_ms:0;
            }
#endif
            const visual_overlay::Row* overlay=nullptr;std::optional<visual_overlay::Row> exact;const native_combat::Row* actual=nullptr;
            if(row_combat){actual=native_combat::match(row_combat,native_combat::Domain::npc,r.id,r.model);if(actual&&actual->stock.kind!=visual_overlay::Kind::death)exact=native_combat::renderer_overlay(row_combat,actual);if(exact)overlay=&*exact;}
            else if(actions)for(const auto& x:actions->rows)if(x.id==r.id&&x.model==r.model&&x.kind!=visual_overlay::Kind::death){overlay=&x;break;}
            const auto* observed_cycle=native_npc_perception::match(row_cycles,r.id,r.model);
            e.mesh->place(at,shown->pose.yaw,shown->moving,shown->direction,overlay,native_combat::matching_shot(actual,shots),
                observed_cycle&&observed_cycle->cycle?&*observed_cycle->cycle:nullptr,row_cycles?row_cycles->sequence:0,row_age,
                observed_cycle?&observed_cycle->extra:nullptr,observed_cycle&&observed_cycle->sight?&*observed_cycle->sight:nullptr);
        }
    }
    bool present_camera_basis(const Fvector& at,const Fvector& direction,const Fvector& top,float fov,bool installed_optic=false){
        if(!Device.dwWidth||!Device.dwHeight||!std::isfinite(fov)||fov<(installed_optic?1.f:10.f)||fov>160.f){withdraw_view();return false;}
        const auto finite=[](const Fvector& v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);};
        Fvector right;right.crossproduct(top,direction);
        if(!finite(at)||!finite(direction)||!finite(top)||!finite(right)||
           std::abs(direction.square_magnitude()-1.f)>.002f||std::abs(top.square_magnitude()-1.f)>.002f||
           std::abs(right.square_magnitude()-1.f)>.002f||std::abs(direction.dotproduct(top))>.002f){withdraw_view();return false;}
        const float aspect=float(Device.dwHeight)/float(Device.dwWidth);
        if(!std::isfinite(aspect)||aspect<.1f||aspect>10.f){withdraw_view();return false;}
        Device.vCameraPosition=at;Device.vCameraDirection=direction;Device.vCameraTop=top;Device.vCameraRight=right;
        Device.fFOV=fov;Device.fASPECT=aspect;
        Device.mView.build_camera_dir(at,direction,top);
        Device.mProject.build_projection(deg2rad(Device.fFOV),aspect,.1f,300.f);
        Device.mInvView.invert(Device.mView);
        Device.mFullTransform.mul(Device.mProject,Device.mView);
        Device.mInvFullTransform.invert_44(Device.mFullTransform);
        camera_valid_=true;return true;
    }
    bool present_camera(const npc_scene::Pose& q){
        const auto at=position(q);const float h=std::cos(q.pitch);
        Fvector direction,top,right;
        direction.set(h*std::sin(q.yaw),std::sin(q.pitch),h*std::cos(q.yaw));
        right.set(std::cos(q.yaw),0,-std::sin(q.yaw));top.crossproduct(direction,right);
        return present_camera_basis(at,direction,top,65.f);
    }

public:
    // clear BEFORE destroying the stage's SpatialSpace or unloading the renderer.
    void clear(){
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)
        remote_rows_frame_=u32(-1);remote_snapshot_sequence_=remote_sequence_floor_=0;
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
        remote_artifacts_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
        remote_detail_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
        remote_death_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        remote_party_.reset();silence_pm_audio(true);
#endif
#endif
        clear_presentation();npc_life_={};roster_required_=false;roster_.reset();models_.clear();token_.reset();link_={};camera_track_={};camera_valid_=false;native_level_=nullptr;native_persistent_=nullptr;native_renderer_=nullptr;
        last_reported_=0;last_host_reported_=0;last_companion_reported_=0;last_corpse_reported_=0;shot_seen_=0;submitted_.store(0,std::memory_order_relaxed);submitted_host_.store(0,std::memory_order_relaxed);submitted_companions_.store(0,std::memory_order_relaxed);submitted_corpses_.store(0,std::memory_order_relaxed);
    }
    // Main-thread frame stage only. Derive camera basis/matrices locally; no
    // remote float matrix, fov, clip planes, actor, inputs or stock Ready.
    bool apply_camera(const Endpoint& peer,const bootstrap::Offer& verified){
        if(!g_pGameLevel||Level().game||!bind(peer,verified))return false;
        const auto shot=peer.npc_camera_view(verified);
        if(!shot||!Device.dwWidth||!Device.dwHeight){withdraw_view();return false;}
        const auto now=Clock::now();const auto p=npc_scene::pose(shot->pose);
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        if(!bounds.contains(position(p))){withdraw_view();return false;}
        camera_track_.accept(shot->sequence,p,now,2.f);
        const auto q=camera_track_.sample(now);
        const auto at=position(q);
        if(!bounds.contains(at)){withdraw_view();return false;}
        return present_camera(q);
    }
    // The observer-only transport does NOT supply host story camera frames.
    // Eye height is a fixed local presentation offset from authoritative foot
    // coordinates. No input prediction or interpolation through collision.
    bool apply_observer_camera(const Endpoint& peer,const bootstrap::Offer& verified){
        if(!g_pGameLevel||Level().game||!bind(peer,verified))return false;
        const auto shot=peer.observer_control_view(verified);
        if(!shot||!shot->sequence||!companion_input::valid(shot->body)||
           shot->pitch<-8900||shot->pitch>8900){withdraw_view();return false;}
        npc_scene::Pose actual{{shot->body.position[0]*.01f,shot->body.position[1]*.01f,
                               shot->body.position[2]*.01f},shot->body.yaw*npc_scene::radians_per_cdeg,
                               shot->pitch*npc_scene::radians_per_cdeg};
        const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
        auto foot=position(actual);actual.metres[1]+=1.55f;auto eye=position(actual);
        if(!bounds.contains(foot)||!bounds.contains(eye)){withdraw_view();return false;}
        Fvector start=foot;start.y+=.1f;Fvector up;up.set(0,1,0);collide::rq_result hit{};
        if(Level().ObjectSpace.RayPick(start,up,1.45f,collide::rqtStatic,hit,nullptr)){withdraw_view();return false;}
        return present_camera(actual);
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    // Only the actual private native first-eye frame is valid after the
    // persistent owner is established. No fixed spectator offset fallback.
    bool apply_prepared_camera(const Endpoint& peer,const bootstrap::Offer& verified,const guest_actor::view_contract::CameraFrame& frame){
        if(!g_pGameLevel||!Level().game||!bind(peer,verified))return false;
        const auto v=[](const auto& a){return Fvector().set(a[0],a[1],a[2]);};
        const auto at=v(frame.position);if(!Level().ObjectSpace.GetBoundingVolume().contains(at)){withdraw_view();return false;}
        return present_camera_basis(at,v(frame.direction),v(frame.top),g_fov); // stock no-item first-eye local FOV
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
    // The authenticated remote endpoint is not a legacy dropin Ticket.
    // Reuse the same actual native camera basis/projection, without
    // granting the unsigned legacy NPC scene streams to the remote link.
    bool apply_remote_prepared_camera(const Endpoint& peer,const bootstrap::Offer& verified,
        const lifetime::Mark& link,const guest_actor::view_contract::CameraFrame& frame,std::optional<float> installed_optic={}){
        if(!native_safe()||!g_pGameLevel||!Level().game||!bind_remote(peer,verified,link))return false;
        const auto v=[](const auto& a){return Fvector().set(a[0],a[1],a[2]);};
        const auto at=v(frame.position);if(!Level().ObjectSpace.GetBoundingVolume().contains(at)){withdraw_view();return false;}
        return present_camera_basis(at,v(frame.direction),v(frame.top),installed_optic.value_or(g_fov),bool(installed_optic));
    }
#endif
    // Called after Scene::update, before admitting the next native body
    // proof. The actual engine tree still needs exact local validation; this
    // is an inventory of our own current instances, not blanket permission.
    // Stock yellow hover text on the current verified actual mesh only.
    // No invented faction/name, no second actor, no through-wall marker.
    void draw_npc_name(CGameFont* font)const{
        if(!font||aimed_frame_!=Device.dwFrame||(aimed_name_.empty()&&!aimed_community_&&!aimed_perception_&&!aimed_item_section_&&aimed_player_==PlayerRole::none)||Device.dwWidth<160||Device.dwHeight<120)return;
        // The original CHUDTarget draws names with Graffiti19. The
        // detached guest uses that same installed font instead of the
        // Letterica debug overlay, without creating a local stock HUD.
        if(auto* stock=UI().Font().pFontGraffiti19Russian)font=stock;
        auto lang=StringTable().GetCurrentLanguage();const std::string_view l(lang.c_str()?lang.c_str():"");
        const bool ru=l=="ru"||l=="rus"||l=="russian"||l=="Russian";
        std::string name=aimed_name_,player_role_name,role_line;bool community_shown=false;
        if(aimed_player_==PlayerRole::host)player_role_name=ru?"\xd0\xa5\xd0\xbe\xd1\x81\xd1\x82":"Host";
        else if(aimed_player_==PlayerRole::companion)player_role_name=ru?"\xd0\x9d\xd0\xb0\xd0\xbf\xd0\xb0\xd1\x80\xd0\xbd\xd0\xb8\xd0\xba":"Companion";
        if(!name.empty()&&!player_role_name.empty())role_line=player_role_name;
        else if(name.empty())name=player_role_name;
        if(aimed_community_&&!aimed_item_section_){
            const auto faction=npc_community_native::label(aimed_community_,ru);community_shown=!faction.empty();
            if(community_shown){role_line=faction;if(name.empty()){name=role_line;role_line.clear();}}
        }
        if(aimed_item_section_){
            const auto* section=ground_loot::local_section(aimed_item_section_);if(!section)return;
            name=section;
            if(pSettings&&pSettings->section_exist(section)&&pSettings->line_exist(section,"inv_name")){
                const auto* key=pSettings->r_string(section,"inv_name");
                if(key&&*key){const auto localized=StringTable().translate(key);const auto value=dialogue_view::label(localized.c_str(),ru,96);
                    if(!value.empty()&&value!=key)name=value;}
            }
        }
        if(name.empty()&&!aimed_perception_)return;
        const auto color=font->GetColor();const auto alignment=OXRMP_Alignment(*font);
        font->SetColor(0xfff0e484);font->SetAligment(CGameFont::alCenter);
        // A fixed .02*height separation overlaps the two name lines at
        // 720p and lower with the real original font. Use actual glyph
        // height and a viewport-constrained complete-width fit.
        const auto line_height=std::max(12.f,std::max(font->GetHeight(),font->CurrentHeight_())+2.f);
        const auto screen_width=float(Device.dwWidth),screen_height=float(Device.dwHeight);
        float y=screen_height*.54f;
        const auto multi=font->IsMultibyte();
        auto width=[&](std::string_view text){const auto bytes=dialogue_view::for_font(text,multi,ru);return font->SizeOf_(bytes.c_str());};
        const auto line=[&](std::string_view text){
            if(y+line_height>screen_height)return;
            const auto parts=dialogue_view::wrap(text,screen_width*.62f,1,width);
            if(parts.empty())return;
            const auto bytes=dialogue_view::for_font(parts.front(),multi,ru);
            if(bytes.empty())return;
            font->Out(screen_width*.5f,y,"%s",bytes.c_str());y+=line_height;
        };
        line(name);
        if(!role_line.empty())line(role_line);
        if(aimed_perception_&&!community_shown){ // stock name + faction, not an AI debug line
            namespace np=native_npc_perception;const auto& p=*aimed_perception_;
            std::string label;
            switch(p.engagement){
            case np::Engagement::none:label=ru?"\xd0\x9d\xd0\xb5\xd1\x82\x20\xd0\xb2\xd1\x8b\xd0\xb1\xd1\x80\xd0\xb0\xd0\xbd\xd0\xbd\xd0\xbe\xd0\xb9\x20\xd1\x86\xd0\xb5\xd0\xbb\xd0\xb8":"No selected target";break;
            case np::Engagement::story:label=ru?"\xd0\xa6\xd0\xb5\xd0\xbb\xd1\x8c\x3a\x20\xd1\x85\xd0\xbe\xd1\x81\xd1\x82":"Target: host";break;
            case np::Engagement::self:label=ru?"\xd0\xa6\xd0\xb5\xd0\xbb\xd1\x8c\x3a\x20\xd0\xb2\xd1\x8b":"Target: you";break;
            case np::Engagement::unknown:break; // cycle-only row does not establish a selected target
            case np::Engagement::other:label=ru?"\xd0\xa6\xd0\xb5\xd0\xbb\xd1\x8c\x3a\x20\xd0\xb4\xd1\x80\xd1\x83\xd0\xb3\xd0\xbe\xd0\xb9":"Target: another";break;
            }
            if(p.engagement!=np::Engagement::none&&p.engagement!=np::Engagement::unknown)label+=p.visible?(ru?"\x20\x7c\x20\xd0\xb2\xd0\xb8\xd0\xb4\xd0\xb8\xd1\x82":" | visible"):(ru?"\x20\x7c\x20\xd0\xbd\xd0\xb5\x20\xd0\xb2\xd0\xb8\xd0\xb4\xd0\xb8\xd1\x82":" | not visible");
            line(label);
        }
        font->SetAligment(alignment);font->SetColor(color);
    }
    // Current owner-frame census counts, not visible mesh totals or an
    // assertion that native gameplay/AI/campaign is fully synchronized.
    void draw_census_status(CGameFont* font)const{
        if(!font||Device.dwWidth<320||Device.dwHeight<240)return;
        if(roster_frame_!=Device.dwFrame){font->Out(20,115,"%s","HOST NPC CENSUS: UNAVAILABLE");return;}
        if(!roster_required_){font->Out(20,115,"%s","HOST NPC CENSUS: NOT NEGOTIATED");return;}
        if(!roster_||!roster_->complete){font->Out(20,115,"%s","HOST NPC CENSUS: INCOMPLETE / UNAVAILABLE");return;}
        unsigned living=0,dead=0,retired=0;
        for(const auto& row:roster_->rows){
            if(row.second==AgentLife::alive)++living;
            else if(row.second==AgentLife::dead)++dead;
            else if(row.second==AgentLife::retired)++retired;
        }
        font->Out(20,115,"HOST NPC CENSUS: ALIVE %u | DEAD %u | RETIRED %u",living,dead,retired);
    }
private:
    std::optional<std::vector<const ISpatial*>> collect_registered_rows()const{
        namespace sr=guest_actor::scene_rows;
        static_assert(remote_live_scene::max_living<=sr::max_native_living,"managed scene fits the native living renderer");
        static_assert(sr::max_rows>=sr::max_native_living+visual_overlay::max_rows+corpse_pose::max_rows+
            1+observer_scene::max_others+ground_loot::max_drops+native_world_props::max_rows,"complete bounded native spatial budget");
        sr::Inventory<const ISpatial*> owned;
        auto add=[&](sr::Kind kind,std::uint64_t id,std::uint64_t model,auto* mesh){
            if(!mesh||!mesh->spatial.node_ptr)return true; // hidden/offscreen model has no native row
            if(mesh->spatial.space!=&g_pGamePersistent->SpatialSpace||mesh->dcast_GameObject()||mesh->dcast_FeelSound()||mesh->dcast_Light()||
               mesh->dcast_Renderable()!=static_cast<IRenderable*>(mesh)||!mesh->GetRenderData().visual||mesh->renderable_Invisible()||
               (mesh->spatial.type&~u32(STYPEFLAG_INVALIDSECTOR))!=STYPE_RENDERABLE)return false;
            return owned.add({kind,id,model,static_cast<const ISpatial*>(mesh)});
        };
        if(!add(sr::Kind::host,0,host_.model,host_.mesh.get()))return {};
        for(const auto& [id,e]:pool_)if(!current_life(id,LifePhase::living)||!add(sr::Kind::living,id,e.model,e.mesh.get()))return {};
        for(const auto& [id,e]:companions_)if(!add(sr::Kind::companion,id,e.model,e.mesh.get()))return {};
        for(const auto& [id,e]:deaths_)if(!current_life(id,LifePhase::dying)||!add(sr::Kind::dying,id,e.model,e.mesh.get()))return {};
        for(const auto& [id,e]:corpses_)if(!current_life(id,LifePhase::corpse)||!add(sr::Kind::corpse,id,e.pose?e.pose->model:0,e.mesh.get()))return {};
        if(!ground_.registered([&](std::uint32_t id,std::uint64_t model,auto* mesh){return add(sr::Kind::ground,id,model,mesh);}))return {};
        if(!world_props_.registered([&](std::uint64_t id,std::uint64_t model,auto* mesh){return add(sr::Kind::prop,id,model,mesh);}))return {};
        return owned.pointers();
    }
public:
    std::optional<std::vector<const ISpatial*>> registered_rows(const Endpoint& peer,const bootstrap::Offer& verified)const{
        const auto ticket=peer.dropin_offer();const auto link=peer.dropin_link_lifetime();
        if(!token_||!(*token_==verified.token)||!link_.same(link)||!ticket||!bootstrap::same(*ticket,verified)||!peer.dropin_snapshot_complete()||
           !g_pGameLevel||!Level().game||native_level_!=g_pGameLevel||native_persistent_!=g_pGamePersistent||native_renderer_!=GEnv.Render)return {};
        return collect_registered_rows();
    }
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)&&defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
private:
    // The local movement feedback was actually installed on this exact
    // prepared body. Scene rendering never upgrades or creates that role.
    bool remote_scene_owner(const Endpoint& peer,const bootstrap::Offer& offer,
            const native_guest_role::LocalSource& owner,const remote_native_motion::Feedback& installed)const{
        const auto admitted=peer.checkpoint_native_guest_receipt();const auto live=peer.checkpoint_native_motion_view(owner);
        return owner.alive()&&remote_ticket(peer,offer,owner.socket)&&admitted&&admitted->install_lifetime().same(owner.scene)&&
            installed.grant.scope.token==offer.token&&installed.grant.scope.identity.member==admitted->member().player()&&
            live&&remote_native_motion::same(*live,installed);
    }
    static bool valid_remote_image(const remote_live_scene::Presentation& image,const bootstrap::Offer& offer,
            const native_guest_role::Scope& role,Clock::time_point now){
        // Complete same-publication host census and living image. Host may
        // supply an explicit absent story-body pose, never an old fallback.
        if(!image.living||!image.roster||!image.roster->complete||!native_agent_roster::valid(*image.roster)||
           image.roster->op!=native_agent_roster::Op::snapshot||image.roster->level!=offer.base.level||
           image.roster->sequence!=image.living->sequence||
           !(image.roster->scope.token==role.token)||image.roster->scope.grant!=role.grant||
           image.roster->scope.world!=role.world||!(image.roster->scope.identity==role.identity)||
           now<image.received||now-image.received+std::chrono::milliseconds(image.roster->source_age_ms)>=
               std::chrono::milliseconds(native_agent_roster::ttl_ms)||image.living->rows.size()>remote_live_scene::max_living||
           (image.host&&(image.host->sequence!=image.roster->sequence||image.host->received!=image.received||
             image.host->nominal!=remote_live_scene::period||!npc_scene::valid_host(image.host->actor)||!party_gait::valid(image.host->animation)||!party_gadget::valid(image.host->gadgets))))return false;
        // A sparse living pose is allowed only for a member of this complete
        // actual canonical lifetime census. Nonrenderable alive rows are
        // not missing NPCs; a dead/retired row can never be made to stand up.
        std::uint64_t last=0;
        for(const auto& row:image.living->rows){
            if(!npc_scene::valid(row)||row.id<=last||native_agent_roster::life(image.roster,row.id)!=AgentLife::alive)return false;
            last=row.id;
        }
        return true;
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
    static bool same_detail_scope(const native_npc_identity::Scope& a,const native_npc_identity::Scope& b){
        return native_npc_identity::same_owner(a,b)&&a.actor_sequence==b.actor_sequence;
    }
    static std::uint64_t current_remote_model(const remote_live_scene::Presentation& image,std::uint64_t id){
        if(!id)return image.host?image.host->actor.model:0;
        if(!image.living||native_agent_roster::life(image.roster,id)!=AgentLife::alive)return 0;
        const auto i=std::lower_bound(image.living->rows.begin(),image.living->rows.end(),id,[](const npc_scene::Row& r,std::uint64_t key){return r.id<key;});
        return i!=image.living->rows.end()&&i->id==id?i->model:0;
    }
    static remote_live_scene::DetailProjection current_remote_detail(const remote_live_scene::Presentation& image){
        remote_live_scene::DetailProjection out{};
        if(!image.detail||!image.roster||!image.living||image.detail->combat.size()>remote_live_scene::max_living+1||
           image.detail->cycles.size()>remote_live_scene::max_living)return out;
        const auto& exact=image.roster->scope;
        // Name images are the current sorted exact native identity rows;
        // never recover missing labels through a local random NPC name.
        if(const auto& names=image.detail->names;names&&names->sequence==image.roster->sequence&&
           native_npc_identity::same_owner(names->scope,exact)&&names->rows.size()<=native_npc_identity::max_rows){
            bool valid=true;std::uint64_t last=0;
            for(const auto& row:names->rows){
                if(!native_npc_identity::valid(row)||row.id<=last||current_remote_model(image,row.id)!=row.model){valid=false;break;}
                last=row.id;
            }
            if(valid)out.names=names;
        }
        // Each page remains that real OV9 snapshot, with its own sequence,
        // known native source age and local residence (not a synthesized
        // merged state or timestamp). Missing/expired/wrong-model rows are
        // not retained; actual death has no living render fallback.
        for(const auto& [id,view]:image.detail->combat){
            const auto model=current_remote_model(image,id);
            if(!model||!view||!native_combat::valid(*view)||!native_combat::timed_snapshot(view->op)||
               !native_npc_identity::same_owner(view->scope,exact))continue;
            const auto domain=id?native_combat::Domain::npc:native_combat::Domain::host;
            const auto* row=native_combat::match(view,domain,id,model);
            if(!row||row->stock.kind==visual_overlay::Kind::death)continue;
            const auto n=std::size_t(row-view->rows.data());
            if(n>=view->source_age_ms.size()||unsigned(view->source_age_ms[n])+view->local_residence_ms>=native_combat::view_ttl_ms)continue;
            out.combat.emplace(id,view);
        }
        for(const auto& [id,cycle]:image.detail->cycles){
            const auto model=id?current_remote_model(image,id):0;const auto& view=cycle.view;
            if(!model||!view||!native_npc_perception::valid(*view)||!native_npc_perception::cycle_snapshot(view->op)||
               !native_npc_identity::same_owner(view->scope,exact)||cycle.age_ms<view->source_age_ms||
               cycle.age_ms>=native_npc_perception::cycle_ttl_ms||!native_npc_perception::match(view,id,model))continue;
            out.cycles.emplace(id,cycle);
        }
        return out;
    }
    static bool same_remote_detail(const remote_live_scene::DetailProjection& a,const remote_live_scene::DetailProjection& b){
        // Getter returns freshly age-projected values; pointer identity,
        // residence milliseconds and animation age may legitimately differ.
        // Compare original typed receipts and rows, including membership.
        if(bool(a.names)!=bool(b.names)||a.combat.size()!=b.combat.size()||a.cycles.size()!=b.cycles.size())return false;
        if(a.names&&(a.names->sequence!=b.names->sequence||!same_detail_scope(a.names->scope,b.names->scope)||a.names->rows!=b.names->rows))return false;
        for(const auto& [id,view]:a.combat){
            const auto i=b.combat.find(id);
            if(i==b.combat.end()||view->sequence!=i->second->sequence||view->op!=i->second->op||
               !same_detail_scope(view->scope,i->second->scope)||view->rows!=i->second->rows||view->source_age_ms!=i->second->source_age_ms)return false;
        }
        for(const auto& [id,cycle]:a.cycles){
            const auto i=b.cycles.find(id);const auto& v=cycle.view;
            if(i==b.cycles.end()||v->sequence!=i->second.view->sequence||v->op!=i->second.view->op||
               !same_detail_scope(v->scope,i->second.view->scope)||v->rows!=i->second.view->rows||
               v->source_age_ms!=i->second.view->source_age_ms)return false;
        }
        return true;
    }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
    static remote_live_scene::DeathProjection current_remote_death(const remote_live_scene::Presentation& image){
        namespace rs=remote_live_scene;namespace cp=corpse_pose;
        rs::DeathProjection out{};
        if(!image.death||!image.roster||!image.roster->complete||!image.death->serial||
           image.death->serial>UINT32_MAX)return out;
        const auto& d=*image.death;const auto& owner=image.roster->scope;
        const auto serial=std::uint32_t(d.serial);
        std::set<std::uint64_t> seen;
        if(!d.corpses||!d.dying||!(d.corpses->token==owner.token)||d.corpses->grant!=owner.grant||
           !(d.dying->token==owner.token)||d.dying->grant!=owner.grant||
           d.corpses->sequence!=serial||d.dying->sequence!=serial||d.corpses->rows.size()>rs::death::max_corpses||
           d.dying->rows.size()>rs::death::max_dying||d.phases.size()!=d.dying->rows.size()||
           !visual_overlay::valid(*d.dying))return out;
        std::uint64_t prior=0;
        for(const auto& row:d.corpses->rows){
            if(!cp::valid(row)||row.id<=prior||native_agent_roster::life(image.roster,row.id)!=AgentLife::dead||
               !seen.insert(row.id).second)return {};
            prior=row.id;
        }
        for(const auto& row:d.dying->rows){
            const auto phase=d.phases.find(row.id);const auto actual=native_combat::from_world(row);
            if(!seen.insert(row.id).second||native_agent_roster::life(image.roster,row.id)!=AgentLife::dead||
               phase==d.phases.end()||phase->second.sequence!=serial||
               phase->second.age_ms>=native_npc_perception::cycle_ttl_ms||
               !actual||!rs::valid(rs::NativeDeathSample{*actual,phase->second.phase}))return {};
        }
        return d;
    }
    static bool same_remote_death(const remote_live_scene::DeathProjection& a,const remote_live_scene::DeathProjection& b){
        if(a.serial!=b.serial||bool(a.corpses)!=bool(b.corpses)||bool(a.dying)!=bool(b.dying)||a.phases.size()!=b.phases.size())return false;
        if(a.corpses&&a.corpses->rows!=b.corpses->rows)return false;
        if(a.dying){
            if(a.dying->rows.size()!=b.dying->rows.size())return false;
            for(std::size_t n=0;n<a.dying->rows.size();++n){
                const auto x=native_combat::from_world(a.dying->rows[n]),y=native_combat::from_world(b.dying->rows[n]);
                if(!x||!y||!(*x==*y))return false;
            }
        }
        for(const auto& [id,phase]:a.phases){
            const auto i=b.phases.find(id);
            if(i==b.phases.end()||i->second.sequence!=phase.sequence||!(i->second.phase==phase.phase))return false;
        }
        return true;
    }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
    static remote_live_scene::PartyProjection current_remote_party(const std::shared_ptr<const remote_live_scene::PartyProjection>& image,
            const native_guest_role::Frame& installed){
        namespace rs=remote_live_scene;namespace nc=native_combat;namespace pn=native_player_names;
        rs::PartyProjection out{};
        if(!image||!image->serial||image->serial>UINT32_MAX||!image->names||
           !pn::valid(*image->names)||image->names->sequence!=image->serial)return out;
        const auto& p=*image;auto role=p.names->ack;role.op=native_guest_role::Op::grant;
        if(!rs::follows_grant(role,installed))return out;
        if(!native_pm_presentation::valid(p.own_action))return {};
        if(!p.poses){if(p.gear||!p.slots.empty()||!p.stamps.empty()||p.own_action.serial||!p.reload_phase_age_ms.empty())return {};
            for(const auto& row:p.names->rows)if(row.visual)return {};
            return p;}
        const auto& poses=p.poses->frame;
        if(!observer_scene::valid(poses)||poses.sequence!=p.serial||p.poses->source_age_ms>=rs::party::source_ttl_ms||
           p.poses->nominal!=rs::party::period||!(poses.token==role.scope.token)||poses.grant!=role.scope.grant||
           poses.rows.size()>rs::party::max_others||p.slots.size()!=poses.rows.size()||p.stamps.size()!=poses.rows.size())return {};
        std::set<std::uint8_t> slots;
        for(const auto& row:poses.rows){
            const auto s=p.stamps.find(row.visual);const auto slot=p.slots.find(row.visual);
            if(s==p.stamps.end()||slot==p.slots.end()||slot->second!=s->second.slot||
               slot->second<2||slot->second>bootstrap::max_managed_guests+1||!slots.insert(slot->second).second||
               !s->second.birth||!s->second.role||!s->second.step||s->second.birth==installed.scope.identity.birth||
               s->second.role==installed.solved.role||!native_pm_presentation::valid(s->second.action)||
               !party_gait::matches(s->second.gait,row.moving,row.direction)||!party_gait::valid(s->second.torso)||!party_gadget::detector(s->second.detector))return {};
        }
        if(p.gear){
            if(!nc::valid(*p.gear)||!nc::timed_snapshot(p.gear->op)||p.gear->sequence!=p.serial||
               !native_npc_identity::same_owner(p.gear->scope,rs::scope(role.scope)))return {};
            for(const auto& row:p.gear->rows){
                const auto s=p.stamps.find(row.id);
                const auto pose=std::find_if(poses.rows.begin(),poses.rows.end(),[&](const auto& a){return a.visual==row.id&&a.model==row.model;});
                if(row.domain!=nc::Domain::companion||s==p.stamps.end()||pose==poses.rows.end()||
                   row.birth!=s->second.birth||row.role!=s->second.role||row.step!=s->second.step||
                   row.cm!=pose->cm||row.yaw!=pose->yaw)return {};
            }
        }
        std::size_t phases=0;
        for(const auto& row:poses.rows){
            const auto& stamp=p.stamps.at(row.visual);
            if(!stamp.reload_phase)continue;
            ++phases;const auto* gear=nc::match(p.gear,nc::Domain::companion,row.visual,row.model);
            const auto projected=rs::party::companion_overlay(p,gear);
            if(!projected||!projected->actual||!projected->actual->reload_phase||!projected->reload_phase_age_ms)return {};
        }
        if(phases!=p.reload_phase_age_ms.size())return {};
        for(const auto& name:p.names->rows)if(name.visual&&
            std::none_of(poses.rows.begin(),poses.rows.end(),[&](const auto& row){return row.visual==name.visual&&row.model==name.model;}))return {};
        return p;
    }
    static bool same_remote_party(const remote_live_scene::PartyProjection& a,const remote_live_scene::PartyProjection& b){
        // A phase's known local residence advances between reads within
        // this same frame. Compare the authenticated stamp and presence,
        // not an independently advanced millisecond clock.
        if(a.serial!=b.serial||!(a.own_action==b.own_action)||a.slots!=b.slots||a.stamps!=b.stamps||
           a.reload_phase_age_ms.size()!=b.reload_phase_age_ms.size()||bool(a.poses)!=bool(b.poses)||
           bool(a.gear)!=bool(b.gear)||bool(a.names)!=bool(b.names))return false;
        if(a.poses&&(a.poses->received!=b.poses->received||a.poses->source_age_ms!=b.poses->source_age_ms||
           a.poses->nominal!=b.poses->nominal||a.poses->frame.rows!=b.poses->frame.rows))return false;
        if(a.gear&&(a.gear->rows!=b.gear->rows||a.gear->source_age_ms!=b.gear->source_age_ms))return false;
        if(a.names&&(a.names->rows!=b.names->rows||a.names->nickname!=b.names->nickname||a.names->proposal!=b.names->proposal))return false;
        return true;
    }
    // Genuine already settled stock PM sounds. The serial follows the
    // exact current role across mesh culling and packet repeats; not the
    // local LMB/R key, inferred animation, or a peer-supplied filename.
    void present_pm_audio(const remote_live_scene::PartyProjection& p,const native_guest_role::Frame& installed,Clock::time_point now){
        namespace av=native_pm_presentation;
        if(!p.poses||now<p.poses->received){silence_pm_audio();return;}
        const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-p.poses->received).count();
        std::array<bool,bootstrap::max_managed_guests> present{};
        const auto play=[&](PaidAudioSlot& slot,std::uint64_t role,std::uint64_t birth,av::Cue cue,const Fvector& pos,bool own){
            if(slot.role!=role||slot.birth!=birth){slot.sound.clear();slot.role=role;slot.birth=birth;}
            if(!cue.serial||elapsed>=av::lifetime_ms||cue.age_ms+elapsed>=av::lifetime_ms)return;
            cue.age_ms=std::uint16_t(cue.age_ms+elapsed);
            slot.sound.play(cue,pos,own);
        };
        play(own_paid_audio_,installed.solved.role,installed.scope.identity.birth,p.own_action,Device.vCameraPosition,true);
        for(const auto& row:p.poses->frame.rows){
            const auto stamp=p.stamps.find(row.visual);if(stamp==p.stamps.end()||stamp->second.slot<2||stamp->second.slot>bootstrap::max_managed_guests+1)continue;
            const auto& id=stamp->second;const auto index=std::size_t(id.slot-2);present[index]=true;
            const auto* gear=native_combat::match(p.gear,native_combat::Domain::companion,row.visual,row.model);
            const auto cue=gear&&gear->held==av::held_section(id.action)&&gear->stock.held_model==id.action.held_model&&av::matches_visual_addons(id.action,gear->addons)?id.action:av::Cue{};
            Fvector pos;pos.set(row.cm[0]*.01f,row.cm[1]*.01f,row.cm[2]*.01f);
            if(Level().ObjectSpace.GetBoundingVolume().contains(pos))play(paid_audio_[index],id.role,id.birth,cue,pos,false);
        }
        for(std::size_t i=0;i<present.size();++i)if(!present[i])paid_audio_[i].sound.silence();
    }
    static std::uint64_t remote_party_community(const remote_live_scene::PartyProjection& p,std::uint64_t visual,std::uint64_t model){
        const auto* row=native_player_names::match(p.names,visual,model);return row?row->community:0;
    }
    static std::string remote_party_name(const remote_live_scene::PartyProjection& p,std::uint64_t visual,std::uint64_t model){
        if(const auto* name=native_player_names::match(p.names,visual,model))if(!name->nickname.empty())return name->nickname;
        // Generic stable display slot is not a fabricated nickname or a
        // native engine identity. It survives the same approved member's
        // reconnect without borrowing an old body's name.
        if(visual&&p.poses&&std::any_of(p.poses->frame.rows.begin(),p.poses->frame.rows.end(),
            [&](const auto& row){return row.visual==visual&&row.model==model;})){
            const auto it=p.slots.find(visual);if(it!=p.slots.end())return std::string("P")+std::to_string(it->second);
        }
        return {};
    }
#endif
public:
    // Caller has begun the existing exact prepared spatial update seam.
    // Unknown or expired signed rows are withdrawn, not inferred empty
    // authoritative world and never synthesized as local stock NPCs.
    void withdraw_remote_scene(){
        clear_presentation();roster_required_=true;roster_.reset();
        roster_frame_=Device.dwFrame;remote_rows_frame_=Device.dwFrame;remote_snapshot_sequence_=0;
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
        remote_artifacts_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
        remote_detail_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
        remote_death_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        remote_party_.reset();
#endif
    }
private:
    void withdraw_remote_world(){
        pool_.clear();host_={};deaths_.clear();corpses_.clear();ground_.clear();world_props_.clear();
        aimed_name_.clear();aimed_community_=0;aimed_perception_.reset();aimed_item_section_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);
        roster_required_=true;roster_.reset();roster_frame_=Device.dwFrame;
        remote_rows_frame_=Device.dwFrame;remote_snapshot_sequence_=0;
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
        remote_artifacts_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
        remote_detail_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
        remote_death_.reset();
#endif
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
    void withdraw_remote_party(){
        companions_.clear();remote_party_.reset();silence_pm_audio();
        if(aimed_player_==PlayerRole::companion){aimed_name_.clear();aimed_community_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);}
    }
    void refresh_remote_party(const Endpoint& peer,const native_guest_role::LocalSource& owner,
            const native_guest_role::Frame& installed,Clock::time_point now){
        remote_party_=current_remote_party(peer.checkpoint_native_party_view(owner),installed);
        present_pm_audio(*remote_party_,installed,now);
        if(remote_party_->gear&&!remote_party_->gear->rows.empty()){
            try{held::catalog().configure(pSettings,"actor");}catch(...){held::catalog()=held::Catalog{};}
        }
    }
    void show_remote_party_only(const Endpoint& peer,const native_guest_role::LocalSource& owner,
            const remote_native_motion::Feedback& installed,Clock::time_point now){
        // Missing OY removes every NPC/world/host row. OG has an independent
        // current signed real-role witness and must not lose its mesh/track.
        withdraw_remote_world();refresh_remote_party(peer,owner,installed.grant,now);
        (void)render_schedule_.frame(Device.dwFrame);auto& created=render_schedule_.created();
        update_companions(remote_party_->poses,now,created,remote_party_->gear,&*remote_party_);
        const auto companion_view=remote_party_->poses?std::optional<observer_scene::Frame>(remote_party_->poses->frame):std::nullopt;
        choose_npc_name({}, {}, {}, companion_view,
            [](std::uint64_t,std::uint64_t){return native_npc_perception::View{};},
            [&](std::uint64_t id,std::uint64_t model){return remote_party_name(*remote_party_,id,model);},
            [&](std::uint64_t id,std::uint64_t model){return remote_party_community(*remote_party_,id,model);});
        remote_rows_frame_=Device.dwFrame;
    }
    bool party_only_rows(const std::vector<const ISpatial*>& rows)const{
        if(!remote_party_||!remote_party_->poses)return false;
        // No OY receipt may authorize a world/host pointer. Check that every
        // actual still-registered spatial row is exactly one independently
        // signed current other-guest visual of this real owner.
        for(const auto* row:rows){
            bool matched=false;
            for(const auto& [id,e]:companions_)if(e.mesh&&static_cast<const ISpatial*>(e.mesh.get())==row&&
                std::any_of(remote_party_->poses->frame.rows.begin(),remote_party_->poses->frame.rows.end(),
                    [&](const auto& visual){return visual.visual==id&&visual.model==e.model;})){
                matched=true;break;
            }
            if(!matched)return false;
        }
        return true;
    }
#endif
public:
    bool update_remote(Endpoint& peer,const bootstrap::Offer& offer,const native_guest_role::LocalSource& owner,
            const remote_native_motion::Feedback& installed){
        if(!native_safe()||!camera_valid_||!remote_scene_owner(peer,offer,owner,installed)||
           !token_||!(*token_==offer.token)||!link_.same(owner.socket))return false;
        const auto now=Clock::now();
        // This explicitly requests only the signed read-only live scene on
        // the acknowledged role/socket. Pending send pressure is unavailable
        // presentation, never an old unsigned stream or mutation authority.
        const bool requested=peer.request_checkpoint_native_scene(owner);
        const auto image=requested?peer.checkpoint_native_scene_view(owner):std::optional<remote_live_scene::Presentation>{};
        if(!image){
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
            show_remote_party_only(peer,owner,installed,now);
#else
            withdraw_remote_scene();
#endif
            return true;
        }
        if(!valid_remote_image(*image,offer,installed.grant.scope,now))return false;
        if(remote_sequence_floor_&&image->roster->sequence<remote_sequence_floor_)return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
        (void)peer.request_checkpoint_native_artifacts(owner);
        remote_artifacts_=peer.checkpoint_native_artifacts_view(owner);
        world_props_.withdraw_missing(remote_artifacts_);
#endif
        // No prop identity or inferred action is assumed. The signed
        // independent party projection carries only actual other native roles.
        // Separate native death projection owns only actual canonical
        // finite blends and settled physical bodies.
        // Optional signed detail carries exact installed stock names, gear
        // and animation phases for current canonical alive identities.
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
        remote_detail_=current_remote_detail(*image);
        const auto host_detail=remote_detail_->combat.find(0);
        const auto host_combat=host_detail!=remote_detail_->combat.end()?host_detail->second:native_combat::View{};
        if(!remote_detail_->combat.empty()){try{held::catalog().configure(pSettings,"actor");}catch(...){held::catalog()=held::Catalog{};}}
#else
        const native_combat::View host_combat;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        refresh_remote_party(peer,owner,installed.grant,now);
        const auto companion_view=remote_party_->poses?std::optional<observer_scene::Frame>(remote_party_->poses->frame):std::nullopt;
        const auto player_name=[&](std::uint64_t id,std::uint64_t model){return remote_party_name(*remote_party_,id,model);};
        const auto player_community=[&](std::uint64_t id,std::uint64_t model){return remote_party_community(*remote_party_,id,model);};
#else
        const std::optional<observer_scene::Frame> companion_view;
        const auto player_name=[](std::uint64_t,std::uint64_t){return std::string{};};
        const auto player_community=[](std::uint64_t,std::uint64_t){return std::uint64_t{};};
#endif
        aimed_name_.clear();aimed_community_=0;aimed_perception_.reset();aimed_item_section_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
        remote_death_=current_remote_death(*image);
        const auto* dying=remote_death_->dying?&*remote_death_->dying:nullptr;
        observe_lifecycle(image->living,{},dying,remote_death_->corpses,true,image->roster);
#else
        observe_lifecycle(image->living,{},nullptr,{},true,image->roster);
#endif
        const auto schedule=render_schedule_.frame(Device.dwFrame);auto& created=render_schedule_.created();
        for(const auto lane:schedule)switch(lane){
        case npc_scene::RenderLane::host:
            update_host(image->host,now,created,nullptr,host_combat,{});break;
        case npc_scene::RenderLane::living:
            // Same installed actor/mutant model catalog, native bounds,
            // receipt-age interpolation and shared per-frame creation budget.
            // OY is emitted at 200 ms. The same signed complete census
            // supplies the known source age for the living native poses.
            static_assert(remote_live_scene::period==npc_scene::presentation::signed_living_period,"native scene playback cadence");
            update_living(image->living,image->received,nullptr,{}, {},{},0,now,created,true,
                remote_live_scene::period,image->roster->source_age_ms
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
                ,&*remote_detail_
#endif
                );break;
        case npc_scene::RenderLane::companions:
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
            update_companions(remote_party_->poses,now,created,remote_party_->gear,&*remote_party_);
#else
            companions_.clear();
#endif
            break;
        case npc_scene::RenderLane::corpse:
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
            update_corpses(remote_death_->corpses,created);
#else
            corpses_.clear();
#endif
            break;
        case npc_scene::RenderLane::dying:
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
            update_deaths(dying,created,&*remote_death_);
#else
            deaths_.clear();
#endif
            break;
        case npc_scene::RenderLane::ground:ground_.clear();break;
        case npc_scene::RenderLane::props:
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
            world_props_.update(remote_artifacts_,Device.vCameraPosition,Level().ObjectSpace.GetBoundingVolume(),created);
#else
            world_props_.clear();
#endif
            break;
        }
        // Reuse the same eye ray, nearest actual detached mesh, stock
        // blocked-by-geometry and original yellow font. Host and companion
        // names are exact authenticated choices or a real roster slot label.
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
        choose_npc_name(remote_detail_->names,image->living,image->host,companion_view,[&](std::uint64_t id,std::uint64_t model){
            const auto i=remote_detail_->cycles.find(id);
            return i!=remote_detail_->cycles.end()&&native_npc_perception::match(i->second.view,id,model)?i->second.view:native_npc_perception::View{};
        },player_name,player_community);
#else
        choose_npc_name({},image->living,image->host,companion_view,[](std::uint64_t,std::uint64_t){return native_npc_perception::View{};},player_name,player_community);
#endif
        remote_rows_frame_=Device.dwFrame;remote_snapshot_sequence_=remote_sequence_floor_=image->roster->sequence;
        return true;
    }
    std::optional<std::vector<const ISpatial*>> registered_remote_rows(const Endpoint& peer,const bootstrap::Offer& offer,
            const native_guest_role::LocalSource& owner,const remote_native_motion::Feedback& installed){
        // The native tree's prior expected row set is intentionally stale
        // now; validate exact socket/scene and the actual owned mesh set,
        // then the enclosing prepared world verifies all native rows anew.
        if(remote_rows_frame_!=Device.dwFrame||!token_||!(*token_==offer.token)||!link_.same(owner.socket)||
           !g_pGameLevel||!Level().game||native_level_!=g_pGameLevel||native_persistent_!=g_pGamePersistent||
           native_renderer_!=GEnv.Render||!remote_scene_owner(peer,offer,owner,installed))return {};
        if(remote_snapshot_sequence_){
            const auto still=peer.checkpoint_native_scene_view(owner);
            if(!still||!valid_remote_image(*still,offer,installed.grant.scope,Clock::now())||
               still->roster->sequence!=remote_snapshot_sequence_)withdraw_remote_world();
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT)
            else if(!remote_detail_||!same_remote_detail(*remote_detail_,current_remote_detail(*still)))withdraw_remote_world();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT)
            else if(!remote_death_||!same_remote_death(*remote_death_,current_remote_death(*still)))withdraw_remote_world();
#endif
        }
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        const auto still_party=current_remote_party(peer.checkpoint_native_party_view(owner),installed.grant);
        if(!remote_party_||!same_remote_party(*remote_party_,still_party))withdraw_remote_party();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ARTIFACTS_PRESENT)
        // The signed view can expire between update and native row receipt.
        // Never allow a previous artifact palette to outlive its exact
        // current host observation.
        if(remote_artifacts_!=peer.checkpoint_native_artifacts_view(owner)){
            world_props_.withdraw_missing({});remote_artifacts_.reset();
        }
#endif
        auto rows=collect_registered_rows();
        if(!rows)return {};
        if(!remote_snapshot_sequence_&&!rows->empty()){
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
            if(!party_only_rows(*rows))return {};
#else
            return {};
#endif
        }
        return rows;
    }
#endif
    void update(const Endpoint& peer,const bootstrap::Offer& verified){
        // Update before render, never from a renderer worker.
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        aimed_name_.clear();aimed_community_=0;aimed_perception_.reset();aimed_item_section_=0;aimed_player_=PlayerRole::none;aimed_frame_=u32(-1);
        // Sample exact owner context BEFORE making changes to its current
        // registered scene. The old spatial set is intentionally stale
        // inside the admission seam; do not lower living NPC capacity in
        // response to our own ground/prop insertions or retirements.
        const bool native_scene_budget=g_pGameLevel&&Level().game&&guest_frontend::native_context(&Level());
#else
        const bool native_scene_budget=false;
#endif
        if(!bind(peer,verified))return;
        const auto now=Clock::now();
        const auto actions=peer.visual_overlay_view(verified);
        const auto combat=peer.native_combat_view(verified);
        const auto timed=peer.npc_scene_presentation(verified);
        const auto rows=timed?timed->view:npc_scene::View{};
        const auto received=timed?timed->first:Clock::time_point{};
        std::uint16_t cycle_age_ms=0;const auto creature_cycles=peer.native_npc_perception_cycle_view(verified,&cycle_age_ms);
        const auto corpses=peer.corpse_scene_view(verified);
        // A current timed observation, including an explicit empty one,
        // owns death presentation instead of the independent legacy cache.
        const auto actual_deaths=native_combat::timed_deaths(combat);
        const auto* death_rows=actual_deaths?&*actual_deaths:actions.get();
        const bool roster_supported=peer.native_agent_roster_supported(verified);
        const auto canonical=peer.native_agent_roster_view(verified);
        observe_lifecycle(rows,combat,death_rows,corpses,roster_supported,canonical);
        if(!camera_valid_){clear_presentation();return;}
        native_combat::ShotRows shots;
        // Readback is independent of visuals. A new serial gets one chance
        // to match a current exact visible model; no later mesh recreation,
        // hidden body, or buffer delay can turn it into another firing edge.
        for(const auto& shot:peer.native_combat_shots_view(verified))if(shot.serial>shot_seen_){shot_seen_=shot.serial;shots.push_back(shot);}
        if(actions||combat){try{held::catalog().configure(pSettings,"actor");}catch(...){held::catalog()=held::Catalog{};}}
        // A fixed two-creation budget belongs to the whole owner frame.
        // Every independent lane receives first opportunity in turn; even
        // with no creation budget remaining, it still updates/withdraws its
        // exact current meshes. Never skip life retirement for fairness.
        const auto order=render_schedule_.frame(Device.dwFrame);auto& created=render_schedule_.created();
        for(const auto lane:order)switch(lane){
        case npc_scene::RenderLane::host:
            update_host(peer,verified,now,created,actions.get(),combat,shots);break;
        case npc_scene::RenderLane::companions:
            update_companions(peer,verified,now,created,combat);break;
        case npc_scene::RenderLane::corpse:
            update_corpses(corpses,created);break;
        case npc_scene::RenderLane::dying:
            update_deaths(death_rows,created);break;
        case npc_scene::RenderLane::ground:
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(Level().game)ground_.update(peer.native_ground_scene_view(verified),Device.vCameraPosition,Level().ObjectSpace.GetBoundingVolume(),created);
            else ground_.clear();
#endif
            break;
        case npc_scene::RenderLane::props:
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            if(Level().game)world_props_.update(peer.native_world_props_view(verified),Device.vCameraPosition,Level().ObjectSpace.GetBoundingVolume(),created);
            else world_props_.clear();
#endif
            break;
        case npc_scene::RenderLane::living:
            update_living(rows,received,actions.get(),combat,shots,creature_cycles,cycle_age_ms,now,created,native_scene_budget);break;
        }
        const auto main=submitted_host_.load(std::memory_order_relaxed);
        if(main&&!last_host_reported_){Msg("OXRMP: spectator first native host player main-pass visual submission");last_host_reported_=main;}
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        // Current independent player/NPC/item picks only after ALL owner
        // lanes have retired and placed their exact current observations.
        choose_npc_name(peer,verified);
#endif
        // Useful for two-copy local acceptance: distinguish actual native
        // main-pass callbacks from receipt of a host NPC roster. No pixel claim.
        const auto n=submitted_.load(std::memory_order_relaxed);
        if(rows&&n&&last_reported_==0){
            Msg("OXRMP: spectator first native NPC main-pass visual submission");
            last_reported_=n;
        }
    }
    std::uint64_t main_pass_submissions()const noexcept{return submitted_.load(std::memory_order_relaxed);}
    std::uint64_t host_main_pass_submissions()const noexcept{return submitted_host_.load(std::memory_order_relaxed);}
};
}
