// Actual stock host resources, still quarantined before a physical body or
// script-admitted role. Included only in the explicit matched native Actor TU.
#include "prepared_guest_body_config_native.hpp"
#include "prepared_guest_view_native.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_avatar_native.hpp"
#include "native_pm_sound.hpp"
#include "visual_overlay_native.hpp"
#include "oxrmp/managed_actor_accuracy.hpp"
#endif
#include "PHMovementControl.h"
#include "CharacterPhysicsSupport.h"
#include "PHSoundPlayer.h"
#include "material_manager.h"
#include "xrEngine/xr_collide_form.h"
#include "xrAICore/Navigation/ai_object_location.h"
#include "xrAICore/Navigation/game_level_cross_table.h"
#include "xrAICore/Navigation/game_graph.h"
#include "xrPhysics/IPHWorld.h"
#include "xrPhysics/PHCharacter.h"
namespace oxrmp::native_guest {
struct HostParticipant::Resources {
    guest_actor::body_config::NativeConfig config;
    const IPHWorld* world{};
    Fvector foot;
    CCharacterPhysicsSupport* support{};CPHMovementControl* movement{};
    IRender* renderer{};IRenderVisual* model{};CCF_Skeleton* form{};
    CAI_ObjectLocation* location{};
    std::string name;shared_str previous_outfit;
    bool previous_invisible{},complete{};
    std::array<u16,12> rig{};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // The existing actor skin and CForm remain independently owned while
    // an exact native jacket slot borrows an alternate actual installed rig.
    // Not a replacement of the physical owner, default skin or controller.
    struct RetainedJacketSkin {
        IRenderVisual* model{};CCF_Skeleton* form{};
        std::string name;shared_str native_name,default_name;bool returned{};
        const managed_supply::LocalJacket* committed{};
        std::optional<personal::NativeWornOutfit> identity;
    };
    std::unique_ptr<RetainedJacketSkin> retained_jacket_skin;
    managed_avatar::StockAnimation animation;
    struct PaidPM {native_pm_presentation::Cue cue;std::chrono::steady_clock::time_point at;u16 item{};IRenderVisual* rig{};};
    std::optional<PaidPM> paid_pm;
    std::uint64_t paid_pm_sequence{};
    native_pm_presentation::Sound paid_pm_sound;
    managed_avatar::LandingTrack landing;
    std::optional<managed_avatar::LandingContact> landing_contact;
    std::optional<bool> exact_visual_available,exact_muzzle_available,exact_accuracy_available;
    std::optional<std::array<float,6>> accuracy_config;
    managed_actor_accuracy::AngularTrack angular;
    u64 accuracy_step{};float accuracy_rate{},accuracy_value{};
#endif
    Resources(guest_actor::body_config::NativeConfig cfg,const IPHWorld* w,const Fvector& p)
        :config(std::move(cfg)),world(w),foot(p){}
};
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
// Exact original installed [actor] settings used by CActor::Load. The
// protected native actor deliberately never enters that generic Load path.
// A mod with missing/malformed values does not lose movement, but receives
// no native weapon accuracy readiness.
std::optional<std::array<float,6>> stock_accuracy_config(){
    if(!pSettings||!pSettings->section_exist("actor"))return {};
    constexpr const char* keys[]{"disp_base","disp_aim","disp_vel_factor","disp_accel_factor","disp_crouch_factor","disp_crouch_no_acc_factor"};
    std::array<float,6> result{};
    for(unsigned n=0;n<result.size();++n){
        if(!pSettings->line_exist("actor",keys[n]))return {};
        const auto* raw=pSettings->r_string("actor",keys[n]);
        const auto v=raw?guest_actor::body_config::detail::scalar(raw):std::nullopt;
        if(!v||std::abs(*v)>1000.f||(n<2&&(*v<0.f||*v>180.f))||pSettings->r_float("actor",keys[n])!=*v)return {};
        result[n]=*v;
    }
    return result;
}
#endif
struct HostAiVertex{u32 level{};GameGraph::_GRAPH_ID game{};};
std::optional<HostAiVertex> actual_ai_vertex(const Fvector& foot){
    if(!g_ai_space||!g_ai_space->get_level_graph()||!g_ai_space->get_game_graph()||!g_ai_space->get_cross_table()||!_valid(foot))return {};
    const auto& graph=ai().level_graph();const auto& cross=ai().cross_table();const auto& game=ai().game_graph();
    // Stock vertex_id resolves the actual cell and vertical layer, but asserts
    // on points outside the level-graph bounds. No guessed nearest vertex.
    if(!graph.valid_vertex_position(foot))return {};
    const auto id=graph.vertex_id(foot);
    if(!graph.valid_vertex_id(id)||id>=cross.header().level_vertex_count()||!graph.inside(id,foot))return {};
    const auto game_id=cross.vertex(id).game_vertex_id();
    if(!game.valid_vertex_id(game_id)||game.vertex(game_id)->level_id()!=graph.level_id())return {};
    return HostAiVertex{id,game_id};
}
bool actual_host_foot(CLevel& level,const Fvector& foot){
    const auto& b=level.ObjectSpace.GetBoundingVolume();
    return _valid(foot)&&_valid(b.vMin)&&_valid(b.vMax)&&foot.x>=b.vMin.x&&foot.y>=b.vMin.y&&foot.z>=b.vMin.z&&
        foot.x<=b.vMax.x&&foot.y<=b.vMax.y&&foot.z<=b.vMax.z;
}
}
// Stock model_Create returns a distinct pooled or duplicated visual. Never
// attach callbacks or return a model to the pool if it aliases another live
// owner's actor or a retained outfit-swap resource.
bool HostParticipant::foreign_visual(const IRenderVisual* model)const noexcept{
    if(!model)return false;
    if(g_actor&&g_actor->Visual()==model)return true;
    const auto owners=owner_bank().snapshot();if(!owners)return true;
    for(auto* prior:*owners)if(prior&&prior!=this){
        if(prior->actor_&&prior->actor_->Visual()==model)return true;
        if(prior->resources_){
            const auto& r=*prior->resources_;if(r.model==model)return true;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            if(r.retained_jacket_skin&&r.retained_jacket_skin->model==model)return true;
#endif
        }
    }
    return false;
}
bool HostParticipant::resource_owners_distinct()const noexcept{
    if(!actor_||!resources_||!base_owners_distinct())return false;
    auto& a=*actor_;const auto& r=*resources_;
    if(foreign_visual(a.Visual())||foreign_visual(r.model))return false;
    auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* body=movement?movement->PHCharacter():nullptr;
    auto* sound=support?support->ph_sound_player():nullptr;
    const auto form_conflict=[&](const ICollisionForm* form){
        if(!form)return false;
        if(a.GetCForm()==form||r.form==form)return true;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(r.retained_jacket_skin&&r.retained_jacket_skin->form==form)return true;
#endif
        return false;
    };
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(r.retained_jacket_skin&&foreign_visual(r.retained_jacket_skin->model))return false;
#endif
    const auto conflicts=[&](CActor* other){
        if(!other)return false;
        auto* s=other->character_physics_support();auto* m=s?s->movement():nullptr;
        auto* os=s?s->ph_sound_player():nullptr;
        return (support&&support==s)||(movement&&movement==m)||(body&&m&&body==m->PHCharacter())||
            (sound&&(sound==os||sound==other->m_phSoundPlayer))||
            (a.m_phSoundPlayer&&(a.m_phSoundPlayer==other->m_phSoundPlayer||a.m_phSoundPlayer==os))||
            (a.m_ai_location&&a.m_ai_location==other->m_ai_location)||form_conflict(other->GetCForm());
    };
    if(conflicts(g_actor))return false;
    const auto owners=owner_bank().snapshot();if(!owners)return false;
    for(auto* prior:*owners)if(prior&&prior!=this){
        if(conflicts(prior->actor_))return false;
        const auto* other=prior->resources_.get();if(!other)continue;
        if((r.support&&r.support==other->support)||(r.movement&&r.movement==other->movement)||
           (r.location&&r.location==other->location)||form_conflict(other->form))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(other->retained_jacket_skin&&form_conflict(other->retained_jacket_skin->form))return false;
#endif
    }
    return true;
}
bool HostParticipant::prepare_resources(){
    auto* level=anchor();auto* world=physics_world();
    if(!level||!linked()||resources_||resource_busy_||!world||
       !OXRMP_host_resource_world_exact(world,&level->ObjectSpace,&level->Objects))return false;
    auto& a=*actor_;const Fvector foot=a.Position();
    const auto cfg=guest_actor::body_config::capture_local();const auto vertex=actual_ai_vertex(foot);
    const auto outfit=g_actor->GetDefaultVisualOutfit();
    const auto name=guest_actor::view_contract::local_model(outfit.c_str()?outfit.c_str():"");
    if(!cfg||!vertex||name.empty()||!actual_host_foot(*level,foot)||!GEnv.Render||a.m_ai_location||
       FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
    string_path filename;if(!FS.exist(filename,"$game_meshes$",(name+".ogf").c_str()))return false;
    resources_=std::make_unique<Resources>(*cfg,world,foot);
    auto& r=*resources_;resource_busy_=true;
    struct Busy{bool& active;~Busy(){active=false;}} busy{resource_busy_};
    try{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        r.accuracy_config=stock_accuracy_config();
        if(r.accuracy_config){
            const auto& d=*r.accuracy_config;
            a.m_fDispBase=deg2rad(d[0]);a.m_fDispAim=deg2rad(d[1]);
            a.m_fDispVelFactor=d[2];a.m_fDispAccelFactor=d[3];
            a.m_fDispCrouchFactor=d[4];a.m_fDispCrouchNoAccelFactor=d[5];
        }
#endif
        // Unlike AllocateCharacterObject, the host resource constructor never
        // calls SetPosition(origin) in the live non-origin CFORM. Native stock
        // controller cache is configured only with the verified host foot.
        a.m_pPhysics_support=CCharacterPhysicsSupport::prepare_host_single(&a);r.support=a.m_pPhysics_support;
        if(!a.m_pPhysics_support||!resource_owners_distinct()||!a.prepare_detached_material())return false;
        auto* movement=a.character_physics_support()->movement();r.movement=movement;
        if(!movement||!movement->configure_prepared_body(&a,r.config.value,foot)||!movement->host_resource_dormant(&a,foot))return false;
        a.material().Load("actor");a.material().reinit();
        if(!a.material().prepared_loaded_for(&a,movement,r.config.actor_material,r.config.default_material))return false;
        a.CPhysicsShellHolder::init();
        if(a.CStepManager::_construct()!=static_cast<IFactoryObject*>(&a))return false;
        // Real installed local model from the story actor's default outfit;
        // never a peer asset path or the pending mesh proxy.
        auto* renderer=GEnv.Render;IRenderVisual* visual=renderer->model_Create(name.c_str());
        if(foreign_visual(visual)){visual=nullptr;return false;}
        struct Guard{IRender* owner;IRenderVisual*& ptr;~Guard(){if(ptr)owner->model_Delete(ptr);}} guard{renderer,visual};
        auto* k=visual?visual->dcast_PKinematics():nullptr;auto* anim=visual?visual->dcast_PKinematicsAnimated():nullptr;
        if(!k||!anim)return false;
        const auto rig=guest_actor::PreparedView::rig(*k,*settings_);if(!rig)return false;
        for(u16 i=0;i<k->LL_BoneCount();++i){auto& bone=k->LL_GetBoneInstance(i);if(bone.callback()||bone.callback_param())return false;}
        k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
        if(!guest_actor::PreparedView::idle(*anim,*k))return false;
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
        if(!guest_actor::PreparedView::finite_rig(*k)||!base_dormant()||renderer!=GEnv.Render)return false;
        r.previous_outfit=a.GetDefaultVisualOutfit();r.previous_invisible=a.renderable.invisible;r.name=name;r.renderer=renderer;r.rig=*rig;
        const shared_str model_name(name.c_str());
        r.model=visual;visual=nullptr;a.renderable.visual=r.model;a.NameVisual=model_name;a.SetDefaultVisualOutfit(a.NameVisual);
        a.m_spine=r.rig[0];a.m_spine1=r.rig[1];a.m_spine2=r.rig[2];a.m_head=r.rig[3];a.m_eye_left=r.rig[4];a.m_eye_right=r.rig[5];
        a.m_neck=r.rig[6];a.m_l_clavicle=r.rig[7];a.m_r_clavicle=r.rig[8];a.m_r_hand=r.rig[9];a.m_l_finger1=r.rig[10];a.m_r_finger2=r.rig[11];
        a.renderable.invisible=true;a.SetCallbacks();
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
        if(!guest_actor::PreparedView::finite_rig(*k)||a.GetCForm())return false;
        r.form=xr_new<CCF_Skeleton>(static_cast<IGameObject*>(&a));a.SetCForm(r.form);
        if(!r.form->OXRMP_PrepareHostOwned(&a))return false;
        // Actual level graph/cross-table identity, without registering with
        // A-Life or exposing the object to NPC vision or enemy memory.
        r.location=xr_new<CAI_ObjectLocation>();a.m_ai_location=r.location;
        r.location->level_vertex(vertex->level);r.location->game_vertex(vertex->game);
        r.complete=true;
        if(!resources_intact())return false;
        controller_life_.emplace();
        return controller_resource_witness().has_value();
    }catch(...){return false;}
}
bool HostParticipant::resources_intact()const noexcept{
    try{
        auto* level=anchor();if(!resources_||!resources_->complete||!level||!base_dormant()||!resource_owners_distinct())return false;
        auto& a=*actor_;const auto& r=*resources_;
        auto* support=a.character_physics_support();auto* movement=support?support->movement():nullptr;
        bool physical=movement&&movement->host_resource_dormant(&a,a.Position());Fvector resource_foot=a.Position();
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        if(active_body_bound_){physical=active_body_intact();resource_foot=r.foot;}
        // A failed native outfit inverse is not a new gameplay rig. Only
        // a synchronous owner transaction or exact committed restore may
        // hold this retained pair.
        if(r.retained_jacket_skin&&!resource_busy_&&!committed_jacket())return false;
#endif
        if(!OXRMP_host_resource_world_exact(r.world,&level->ObjectSpace,&level->Objects)||
           !guest_actor::body_config::current_local(r.config)||!actual_host_foot(*level,resource_foot)||!actual_host_foot(*level,a.Position())||
           !movement||support!=r.support||movement!=r.movement||support->Type()!=CCharacterPhysicsSupport::etActor||!physical||
           !a.material().prepared_loaded_for(&a,movement,r.config.actor_material,r.config.default_material)||
           !a.CStepManager::prepared_for(&a)||!a.m_phSoundPlayer||!a.m_phSoundPlayer->prepared_empty_for(&a)||
           support->ph_sound_player()==a.m_phSoundPlayer||!support->ph_sound_player()->prepared_empty_for(&a)||a.IsSheduled()||
           !r.model||r.renderer!=GEnv.Render||a.Visual()!=r.model||!a.NameVisual.c_str()||r.name!=a.NameVisual.c_str()||!a.renderable.invisible||
           !r.form||a.GetCForm()!=r.form||r.form->Owner()!=static_cast<IGameObject*>(&a)||r.form->_GetElements().empty()||
           !r.location||a.m_ai_location!=r.location)return false;
        auto* k=r.model->dcast_PKinematics();auto* anim=r.model->dcast_PKinematicsAnimated();
        if(!k||!anim||k->GetUpdateCallback()||k->GetUpdateCallbackParam()||anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback()||
           !guest_actor::PreparedView::finite_rig(*k))return false;
        const BoneCallback look[]{CActor::Spin0Callback,CActor::Spin1Callback,CActor::ShoulderCallback,CActor::HeadCallback};
        for(u16 i=0;i<k->LL_BoneCount();++i){auto& bone=k->LL_GetBoneInstance(i);bool owned=false;
            for(unsigned j=0;j<4;++j)if(i==r.rig[j]){if(bone.callback()!=look[j]||bone.callback_param()!=actor_||bone.callback_overwrite())return false;owned=true;break;}
            if(!owned&&(bone.callback()||bone.callback_param()))return false;}
        const auto vertex=actual_ai_vertex(resource_foot);
        return vertex&&vertex->level==r.location->level_vertex_id()&&vertex->game==r.location->game_vertex_id()&&
            resource_foot.distance_to_sqr(r.foot)<=.0005f*.0005f;
    }catch(...){return false;}
}
std::optional<lifetime::Mark> HostParticipant::controller_resource_witness()const noexcept{
    if(!actor_life_||!controller_life_||!actor_life_->mark().alive()||!controller_life_->mark().alive()||
       actor_life_->mark().same(controller_life_->mark())||!resources_intact())return {};
    return controller_life_->mark();
}
bool HostParticipant::refresh_resources(){
    if(!resources_||!resources_->complete||resource_busy_||!base_dormant()||!resource_owners_distinct())return false;
    auto* level=anchor();auto& r=*resources_;auto& a=*actor_;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // Never advance native pose/position after a faulted outfit inverse.
    if(r.retained_jacket_skin&&!committed_jacket())return false;
#endif
    if(!level||!OXRMP_host_resource_world_exact(r.world,&level->ObjectSpace,&level->Objects)||!a.character_physics_support()||
       !r.location||a.m_ai_location!=r.location||!r.form||a.GetCForm()!=r.form||!r.model||a.Visual()!=r.model||r.renderer!=GEnv.Render||
       !actual_host_foot(*level,a.Position()))return false;
    const auto vertex=actual_ai_vertex(a.Position());if(!vertex)return false;
    auto* movement=a.character_physics_support()->movement();if(!movement||a.character_physics_support()!=r.support||movement!=r.movement)return false;
    bool active=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    active=active_body_bound_;if(active&&!active_body_intact())return false;
#endif
    if(!active&&!movement->host_resource_dormant(&a,r.foot))return false;
    resource_busy_=true;struct Busy{bool& active;~Busy(){active=false;}} busy{resource_busy_};
    if(!active&&!movement->refresh_host_resource_position(&a,a.Position()))return false;
    r.location->level_vertex(vertex->level);r.location->game_vertex(vertex->game);r.foot=a.Position();
    auto* k=r.model->dcast_PKinematics();if(!k)return false;
    k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
    return guest_actor::PreparedView::finite_rig(*k)&&r.form->OXRMP_PrepareHostOwned(&a)&&resources_intact();
}
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
// Read-only checkpoint seam after the exact native body was sampled.
// A temporary/faulted outfit inverse may still leave a real CForm or slot
// alive; it is not the publicly admitted passive profile. Do not repeat
// the stock owner/virtual eligibility check merely to inspect these owned
// resource pointers. Full native bag/condition capture follows separately.
bool HostParticipant::checkpoint_resources_clear()const noexcept{
    if(thread_!=std::this_thread::get_id()||resource_busy_||!resources_||!resources_->complete||
       !actor_||actor_==g_actor||g_bRendering||!active_role_.alive())return false;
    auto* level=dynamic_cast<CLevel*>(g_pGameLevel);
    if(!level||level!=scope_.scene||level->Server!=scope_.server)return false;
    const auto& r=*resources_;auto& a=*actor_;
    return r.model&&r.form&&r.renderer==GEnv.Render&&a.Visual()==r.model&&a.GetCForm()==r.form&&
        a.NameVisual.c_str()&&r.name==a.NameVisual.c_str()&&(r.retained_jacket_skin?bool(committed_jacket()):!a.GetOutfit());
}
// This exact native pair can survive a restore only after the actual slot
// and stock armor identity were reproduced from the immutable V9 record.
const CCustomOutfit* HostParticipant::committed_jacket()const noexcept{
    if(!resources_||!resources_->retained_jacket_skin||!actor_)return nullptr;
    const auto& r=*resources_;const auto& old=*r.retained_jacket_skin;
    if(!old.committed||!old.identity||old.returned||!old.native_name.c_str()||!old.model||!old.form||old.model==r.model||old.form==r.form||
       actor_->GetOutfit()!=static_cast<const CCustomOutfit*>(old.committed)||actor_->GetDefaultVisualOutfit()!=old.default_name||
       actor_->Visual()!=r.model||actor_->GetCForm()!=r.form||old.form->Owner()!=static_cast<IGameObject*>(actor_))return nullptr;
    return actor_->GetOutfit();
}
std::optional<personal::NativeWornOutfit> HostParticipant::worn_jacket_identity(managed_supply::LocalJacket& jacket,
        const CSE_ALifeItem& child,u16 logical)const noexcept{
    try{
        if(committed_jacket()!=static_cast<const CCustomOutfit*>(&jacket)||!jacket.wear_capture_ready())return {};
        const auto& r=*resources_;const auto& old=*r.retained_jacket_skin;
        auto* base=old.model->dcast_PKinematics();auto* skin=r.model?r.model->dcast_PKinematics():nullptr;
        const auto condition=personal::condition_word(jacket.GetCondition());
        if(!base||!skin||!condition||condition!=personal::condition_word(child.m_fCondition)||!jacket.exact(child,logical)||
           !jacket.worn_table_||!managed_supply::jacket_native::same_bone_table(jacket.m_boneProtection,*jacket.worn_table_))return {};
        auto expected=*old.identity;expected.condition_bits=*condition;
        const personal::NativeWornOutfit actual{logical,*condition,model_id(old.native_name.c_str()),corpse_pose::native_rig::signature(*base),
            model_id(r.name),corpse_pose::native_rig::signature(*skin),managed_supply::jacket_native::armor_signature(jacket.config_,jacket.m_boneProtection)};
        return personal::valid(actual)&&actual==expected?std::optional<personal::NativeWornOutfit>{actual}:std::nullopt;
    }catch(...){return {};}
}
// Restore the independently retained original actual skin/form only after
// the SAME native jacket slot has been removed. The alternate rig can
// never die while its actual stock armor table borrows it.
bool HostParticipant::return_original_jacket_skin(const std::function<bool()>& inspect)noexcept{
    if(!resources_||!resources_->retained_jacket_skin)return true;
    try{
        auto& r=*resources_;auto& a=*actor_;auto& old=*r.retained_jacket_skin;
        if(!resource_busy_||thread_!=std::this_thread::get_id()||r.renderer!=GEnv.Render||g_bRendering||
           a.GetOutfit()||!base_dormant()||!r.model||!r.form||a.Visual()!=r.model||a.GetCForm()!=r.form||
           !a.NameVisual.c_str()||r.name!=a.NameVisual.c_str()||a.GetDefaultVisualOutfit()!=old.default_name||
           r.form->Owner()!=static_cast<IGameObject*>(&a)||!old.native_name.c_str()||!resource_owners_distinct())return false;
        const auto candidate_callbacks=[&](IKinematics& k,IKinematicsAnimated& anim,bool allow_cleared){
            if(k.GetUpdateCallback()||k.GetUpdateCallbackParam()||anim.GetUpdateTracksCalback()||anim.GetBlendDestroyCallback()||
               !guest_actor::PreparedView::finite_rig(k))return false;
            const BoneCallback look[]{CActor::Spin0Callback,CActor::Spin1Callback,CActor::ShoulderCallback,CActor::HeadCallback};
            for(u16 n=0;n<k.LL_BoneCount();++n){
                auto& bone=k.LL_GetBoneInstance(n);bool owned=false;
                for(unsigned j=0;j<4;++j)if(n==r.rig[j]){
                    if(!(allow_cleared&&!bone.callback()&&!bone.callback_param())&&
                       (bone.callback()!=look[j]||bone.callback_param()!=actor_||bone.callback_overwrite()))return false;
                    owned=true;break;}
                if(!owned&&(bone.callback()||bone.callback_param()))return false;
            }
            return true;
        };
        if(!old.returned){
            if(!old.model||!old.form||old.model==r.model||old.form==r.form||
               old.form->Owner()!=static_cast<IGameObject*>(&a)||old.name!=old.native_name.c_str())return false;
            auto* candidate=r.model;auto* k=candidate->dcast_PKinematics();auto* anim=candidate->dcast_PKinematicsAnimated();
            auto* original_rig=old.model->dcast_PKinematics();
            if(!k||!anim||!original_rig||k->LL_BoneCount()!=original_rig->LL_BoneCount()||
               !guest_actor::PreparedView::finite_rig(*original_rig)||!candidate_callbacks(*k,*anim,false))return false;
            // All validations precede release. Return both actor and Resources
            // pointers before retiring the candidate. Keep the original animation
            // palette/callbacks, name and default outfit unchanged throughout.
            const shared_str candidate_name=a.NameVisual;
            a.SetCForm(old.form);a.renderable.visual=old.model;a.NameVisual=old.native_name;
            std::swap(r.form,old.form);std::swap(r.model,old.model);r.name.swap(old.name);old.returned=true;
            if(inspect){
                bool accepted=false;try{accepted=inspect();}catch(...){}
                if(!accepted){
                    // Candidate still exists untouched: put it back before
                    // the caller restores its exact native outfit slot.
                    a.SetCForm(old.form);a.renderable.visual=old.model;a.NameVisual=candidate_name;
                    std::swap(r.form,old.form);std::swap(r.model,old.model);r.name.swap(old.name);old.returned=false;
                    return false;
                }
            }
        }
        // Keep ownership of the detached candidate in Resources until its
        // actual deletion completes (also on an exceptional/partial cleanup).
        // A later exact teardown can retry only its remaining resources.
        if(a.NameVisual!=old.native_name||r.model==old.model||r.form==old.form||
           a.GetCForm()!=r.form||a.Visual()!=r.model)return false;
        if(old.form){if(old.form->Owner()!=static_cast<IGameObject*>(&a))return false;xr_delete(old.form);}
        if(old.model){
            auto* k=old.model->dcast_PKinematics();auto* anim=old.model->dcast_PKinematicsAnimated();
            if(!k||!anim||!candidate_callbacks(*k,*anim,true))return false;
            for(u16 n=0;n<k->LL_BoneCount();++n)k->LL_GetBoneInstance(n).reset_callback();
            k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
            for(u16 part=0;part<MAX_PARTS;++part)anim->LL_CloseCycle(part,0xff);
            r.renderer->model_Delete(old.model);
            if(old.model)return false;
        }
        r.retained_jacket_skin.reset();return true;
    }catch(...){return false;}
}
// Exact live unequip: inspect the actual original model/body while the
// candidate still exists. On a refusal roll both pointers AND real slot
// back; an uncertain resource destruction is a terminal custody fault.
bool HostParticipant::jacket_skin_remove(managed_supply::LocalJacket& jacket,const CSE_ALifeItem& child,u16 logical,
        const std::function<bool(bool)>& slot,bool& inverse_fault,const std::function<bool()>& inspect){
    inverse_fault=false;u64 step{};auto* level=anchor();
    const auto identity=worn_jacket_identity(jacket,child,logical);
    if(!identity||!slot||!inspect||!level||resource_busy_||g_bRendering||Device.Paused()||Device.dwPrecacheFrame||
       !resources_intact()||!body_native_exact(step)||!wound_clock_current(step)||actor_->inventory().GetActiveSlot()!=NO_ACTIVE_SLOT||
       actor_->inventory().ItemFromSlot(DETECTOR_SLOT))return false;
    auto& a=*actor_;auto& r=*resources_;const Fmatrix transform=a.XFORM();const auto item=jacket.exact(child,logical);
    const auto current=[&]{
        u64 actual{};const auto& m=a.XFORM();
        for(unsigned n=0;n<4;++n)for(unsigned j=0;j<4;++j)
            if(!std::isfinite(m.m[n][j])||managed_wound::bits(m.m[n][j])!=managed_wound::bits(transform.m[n][j]))return false;
        return body_native_exact(actual)&&actual==step&&wound_clock_current(step)&&jacket.exact(child,logical)==item;
    };
    resource_busy_=true;struct Busy{bool& flag;~Busy(){flag=false;}} busy{resource_busy_};
    bool left=false;
    try{
        if(!slot(false))return false;
        left=true;const bool ok=return_original_jacket_skin([&]{
            auto* rig=r.model?r.model->dcast_PKinematics():nullptr;
            if(!rig||!r.form)return false;
            rig->CalculateBones_Invalidate();rig->CalculateBones(TRUE);
            return r.form->OXRMP_PrepareHostOwned(&a)&&!a.GetOutfit()&&current()&&resources_intact()&&inspect();
        });
        if(ok){r.animation={};return !a.GetOutfit()&&current()&&resources_intact();}
    }catch(...){}
    if(left&&r.retained_jacket_skin&&!r.retained_jacket_skin->returned){
        try{if(slot(true)&&current()&&worn_jacket_identity(jacket,child,logical)==identity&&resources_intact())return false;}catch(...){}
    }
    inverse_fault=true;return false;
}
// Actual synchronous native resource + slot transaction on the exact
// existing protected body. This private scope can now enter the real stock
// OUTFIT_SLOT using the retained candidate model/CForm, prove GetOutfit and
// the same native owner, then take the jacket off and restore the old rig.
// No live equip action invokes it. A returning immutable V9 owner can
// retain the real outfit only after exact measured postcondition; the
// ordinary audit always runs the original inverse.
bool HostParticipant::jacket_skin_preflight(managed_supply::LocalJacket& jacket,const CSE_ALifeItem& child,u16 logical,
        const std::function<bool(bool)>& slot,bool& inverse_fault,const std::function<bool(const personal::NativeWornOutfit&)>& inspect,bool retain){
    inverse_fault=false;auto* level=anchor();u64 step{};
    if((retain&&!inspect)||!slot||!level||!level->game||!IsGameTypeSingle()||!actor_||actor_==g_actor||!actor_->g_Alive()||resource_busy_||
       !resources_intact()||!active_body_intact()||!body_native_exact(step)||!ruck_||Device.Paused()||Device.dwPrecacheFrame||g_bRendering||
       !actor_->inventory().m_belt.empty()||actor_->inventory().GetActiveSlot()!=NO_ACTIVE_SLOT||
       actor_->inventory().ItemFromSlot(OUTFIT_SLOT)||actor_->inventory().ItemFromSlot(HELMET_SLOT)||actor_->inventory().ItemFromSlot(DETECTOR_SLOT)||
       jacket.object().H_Parent()!=actor_||child.ID_Parent!=actor_->ID()||!jacket.exact(child,logical))return false;
    auto& a=*actor_;auto& r=*resources_;auto* original=r.model;auto* original_form=r.form;
    auto* original_rig=original?original->dcast_PKinematics():nullptr;
    // SP stock ApplySkinModel chooses the actual installed actor_visual
    // (no multiplayer TeamSection override). An unknown/custom skin is not
    // a guessed actor0 or generic OnChangeVisual callback.
    if(r.retained_jacket_skin||!original_rig||!corpse_pose::native_rig::signature(*original_rig)||::Game().getTeamSection(a.g_Team()))return false;
    const auto name=jacket.armor_skin(child,logical);if(!name||name->empty()||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return false;
    string_path filename;if(!FS.exist(filename,"$game_meshes$",(*name+".ogf").c_str()))return false;
    const shared_str original_name=a.NameVisual,original_default=a.GetDefaultVisualOutfit();bool borrowed=false;
    const Fmatrix original_transform=a.XFORM();
    const auto transform_exact=[&]()noexcept{
        const auto& actual=a.XFORM();
        for(unsigned n=0;n<4;++n)for(unsigned m=0;m<4;++m)
            if(!std::isfinite(actual.m[n][m])||managed_wound::bits(actual.m[n][m])!=managed_wound::bits(original_transform.m[n][m]))return false;
        return true;
    };
    const auto before=jacket.exact(child,logical);if(!before||a.GetOutfit()||!transform_exact())return false;
    const auto inverse_exact=[&]()noexcept{
        try{u64 current{};return !r.retained_jacket_skin&&!a.GetOutfit()&&a.GetCForm()==original_form&&a.Visual()==original&&
            a.NameVisual==original_name&&a.GetDefaultVisualOutfit()==original_default&&transform_exact()&&
            body_native_exact(current)&&current==step&&resources_intact()&&jacket.exact(child,logical)==before;}
        catch(...){return false;}
    };
    auto slot_change=[&](bool equip)noexcept{try{return slot(equip);}catch(...){return false;}};
    resource_busy_=true;struct Busy{bool& flag;~Busy(){flag=false;}} busy{resource_busy_};
    auto unwear=[&]()noexcept{
        // Never dispose of the borrowed skin if its actual jacket still
        // occupies the native slot. Failure retains both resources and
        // requires recovery; normal native teardown unlinks the bag first.
        if(r.retained_jacket_skin){
            if(a.GetOutfit()){
                if(a.GetOutfit()!=static_cast<CCustomOutfit*>(&jacket)||!slot_change(false))return false;
            }
            if(!return_original_jacket_skin())return false;
        }
        return inverse_exact();
    };
    try{
        auto* renderer=r.renderer;IRenderVisual* visual=renderer->model_Create(name->c_str());
        // Never delete an unexpectedly aliased existing body model.
        if(visual==original||visual==jacket.model_||foreign_visual(visual)){visual=nullptr;return false;}
        struct ModelGuard{IRender* owner;IRenderVisual*& ptr;~ModelGuard(){if(ptr)owner->model_Delete(ptr);}} model_guard{renderer,visual};
        auto* k=visual?visual->dcast_PKinematics():nullptr;auto* anim=visual?visual->dcast_PKinematicsAnimated():nullptr;
        if(!visual||renderer!=GEnv.Render||!k||!anim||!managed_supply::jacket_native::model_intact(*visual)||
           !corpse_pose::native_rig::signature(*k)||k->LL_BoneCount()!=original_rig->LL_BoneCount()||
           k->LL_GetBoneRoot()!=original_rig->LL_GetBoneRoot()||k->LL_GetBonesVisible()!=original_rig->LL_GetBonesVisible())return false;
        // Existing exact CWound IDs, native hit-bone material and all role
        // geometry continue to use actual index/name/parent. New bone
        // shapes get their own CForm rather than reusing the old cache.
        for(u16 n=0;n<k->LL_BoneCount();++n){const auto* before=original_rig->LL_BoneName_dbg(n);const auto* after=k->LL_BoneName_dbg(n);
            if(!before||!after||std::strcmp(before,after)||k->LL_GetData(n).GetParentID()!=original_rig->LL_GetData(n).GetParentID())return false;}
        const auto bones=guest_actor::PreparedView::rig(*k,*settings_);if(!bones||*bones!=r.rig||!jacket.audit_stock_armor(child,logical,*k))return false;
        if(!guest_actor::PreparedView::idle(*anim,*k))return false;
        k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
        if(!guest_actor::PreparedView::finite_rig(*k)||!resources_intact()||!jacket.exact(child,logical))return false;
        const shared_str next_name(name->c_str());
        // All fallible retained-skin allocation precedes the pointer swap.
        auto retained=std::make_unique<Resources::RetainedJacketSkin>();
        retained->model=original;retained->form=original_form;retained->name=*name;
        retained->native_name=original_name;retained->default_name=original_default;
        CCF_Skeleton* staged=nullptr;bool proved=false;
        auto restore=[&]()noexcept{
            // Early candidate failure, before committing Resources ownership.
            if(borrowed){
                a.SetCForm(original_form);a.renderable.visual=original;a.NameVisual=original_name;
                for(u16 n=0;n<k->LL_BoneCount();++n)k->LL_GetBoneInstance(n).reset_callback();
                k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
                for(u16 part=0;part<MAX_PARTS;++part)anim->LL_CloseCycle(part,0xff);
            }
            xr_delete(staged);
        };
        {
            struct Restore{decltype(restore)& fn;~Restore(){fn();}} scoped{restore};
            borrowed=true;a.renderable.visual=visual;a.NameVisual=next_name;
            a.SetCallbacks();k->CalculateBones_Invalidate();k->CalculateBones(TRUE);
            if(guest_actor::PreparedView::finite_rig(*k)){
                staged=xr_new<CCF_Skeleton>(static_cast<IGameObject*>(&a));a.SetCForm(staged);
                u64 current{};proved=staged&&staged->OXRMP_PrepareHostOwned(&a)&&a.GetCForm()==staged&&a.Visual()==visual&&
                    body_native_exact(current)&&current==step&&a.GetDefaultVisualOutfit()==original_default&&transform_exact();
            }
            if(proved){
                // Adopt the actual candidate into Resources; keep the exact
                // original independently owned until the real slot inverse.
                r.name.swap(retained->name);r.model=visual;r.form=staged;
                r.retained_jacket_skin=std::move(retained);
                visual=nullptr;staged=nullptr;borrowed=false;
            }
        }
        if(!proved){inverse_fault=!inverse_exact();return false;}
        bool wore=false;
        if(resources_intact()&&slot_change(true)){
            u64 current{};
            // Genuine stock inventory accessor resolves the same item, and
            // the actual native jacket verifies its retained stock bone table.
            wore=a.GetOutfit()==static_cast<CCustomOutfit*>(&jacket)&&jacket.worn_rig_==k&&
                jacket.worn_entity_==&child&&jacket.exact(child,logical)==before&&resources_intact()&&
                body_native_exact(current)&&current==step;
        }
        std::optional<personal::NativeWornOutfit> accepted;
        if(wore&&inspect){
            // Measure actual installed original and replacement rigs while
            // the exact private slot is truly occupied and before inverse.
            const auto& old=*r.retained_jacket_skin;
            const auto* installed=old.native_name.c_str();
            const auto actual=jacket.exact(child,logical);const auto condition=personal::condition_word(jacket.GetCondition());
            const auto armor=managed_supply::jacket_native::armor_signature(jacket.config_,jacket.m_boneProtection);
            const personal::NativeWornOutfit observed{logical,condition.value_or(UINT32_MAX),
                model_id(installed?installed:""),corpse_pose::native_rig::signature(*original_rig),
                model_id(r.name),corpse_pose::native_rig::signature(*k),armor};
            u64 current{};
            wore=actual&&condition&&condition==personal::condition_word(child.m_fCondition)&&
                old.model==original&&old.form==original_form&&old.default_name==original_default&&!old.returned&&
                jacket.worn_table_&&managed_supply::jacket_native::same_bone_table(jacket.m_boneProtection,*jacket.worn_table_)&&
                jacket.wear_capture_ready()&&personal::valid(observed)&&inspect(observed)&&
                a.GetOutfit()==static_cast<CCustomOutfit*>(&jacket)&&body_native_exact(current)&&current==step&&transform_exact()&&resources_intact()&&
                jacket.exact(child,logical)==before; // audit itself may not wear or replace the original child
            if(wore)accepted=observed;
        }
        if(retain&&wore&&accepted){
            auto& old=*r.retained_jacket_skin;old.committed=&jacket;old.identity=*accepted;
            if(committed_jacket()){r.animation={};return true;}
            old.committed=nullptr;old.identity.reset();
        }
        inverse_fault=!unwear();return wore&&!inverse_fault;
    }catch(...){inverse_fault=!unwear();return false;}
}
#endif
bool HostParticipant::close_resources()noexcept{
    if(!resources_)return true;
    if(resource_busy_||!base_dormant()||!resource_owners_distinct())return false;
    // Even a partially prepared resource stage has exact owned pointers. CForm
    // must die before its actual skin/kinematics; actual AI location is never
    // spatially published. CActor's normal C++ resource destructors handle its
    // uncreated native controller, material and empty sound.
    auto& a=*actor_;auto& r=*resources_;
    if(a.character_physics_support()!=r.support||a.GetCForm()!=r.form||a.Visual()!=r.model||a.m_ai_location!=r.location)return false;
    if(r.support){auto* movement=r.support->movement();auto* body=movement?movement->PHCharacter():nullptr;
        if(!movement||!body||(r.movement&&r.movement!=movement)||body->b_exist||body->get_body()||body->dSpace()||
            body->is_active()||body->GetSpatialData().node_ptr)return false;}
    resource_busy_=true;struct Busy{bool& active;~Busy(){active=false;}} busy{resource_busy_};
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // If an impossible scoped inverse was faulted, the exact native bag
    // teardown has already removed its outfit slot. Release the retained
    // candidate before deleting the original resource pair.
    if(r.retained_jacket_skin&&!return_original_jacket_skin())return false;
#endif
    if(r.form){if(a.GetCForm()!=r.form||r.form->Owner()!=static_cast<IGameObject*>(&a))return false;a.SetCForm(nullptr);xr_delete(r.form);}
    if(r.model){
        if(r.renderer!=GEnv.Render||a.Visual()!=r.model||!a.NameVisual.c_str()||r.name!=a.NameVisual.c_str())return false;
        auto* k=r.model->dcast_PKinematics();auto* anim=r.model->dcast_PKinematicsAnimated();
        if(!k||!anim||!k->LL_BoneCount()||k->LL_BoneCount()>64||k->GetUpdateCallback()||k->GetUpdateCallbackParam()||
            anim->GetUpdateTracksCalback()||anim->GetBlendDestroyCallback())return false;
        const BoneCallback look[]{CActor::Spin0Callback,CActor::Spin1Callback,CActor::ShoulderCallback,CActor::HeadCallback};
        for(u16 i=0;i<k->LL_BoneCount();++i){auto& bone=k->LL_GetBoneInstance(i);if(!bone.callback()&&!bone.callback_param())continue;
            bool own=false;for(unsigned j=0;j<4;++j)if(i==r.rig[j]&&bone.callback()==look[j]&&bone.callback_param()==actor_&&!bone.callback_overwrite())own=true;
            if(!own)return false;}
        for(u16 i=0;i<k->LL_BoneCount();++i)k->LL_GetBoneInstance(i).reset_callback();
        k->Callback(nullptr,nullptr);anim->SetUpdateTracksCalback(nullptr);anim->SetBlendDestroyCallback(nullptr);
        for(u16 part=0;part<MAX_PARTS;++part)anim->LL_CloseCycle(part,0xff);
        r.renderer->model_Delete(a.renderable.visual);a.NameVisual=nullptr;a.SetDefaultVisualOutfit(r.previous_outfit);
        a.renderable.invisible=r.previous_invisible;r.model=nullptr;
    }
    if(r.location){if(a.m_ai_location!=r.location)return false;xr_delete(a.m_ai_location);r.location=nullptr;}
    resources_.reset();return true;
}
}
