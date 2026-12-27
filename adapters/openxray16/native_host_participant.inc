// Appended to the matched stock Actor.cpp, after the detached constructor and
// its local config preflight. This is a genuine CActor/inventory allocated in
// the existing live host Level, with only a checked private NETID map row.
#include "native_host_participant.hpp"
#include "native_guest_orientation.hpp"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "alife_simulator.h"
#include "managed_relation_native.hpp"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#include <cstdlib>
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_stock_ruck.hpp"
#endif
namespace oxrmp::native_guest {
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
}
#include "native_host_resources.inc"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "native_host_body_owner.inc"
#include "managed_medkit_native.inc"
#include "managed_projectile_native.inc"
#include "managed_zone_damage_native.inc"
#include "managed_material_native.inc"
#include "managed_scripted_emission_native.inc"
#include "managed_wound_native.inc"
#include "managed_survival_native.inc"
#include "managed_consumable_native.inc"
#include "managed_sleep_condition_native.inc"
#endif
namespace oxrmp::native_guest {
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
u32& HostParticipant::managed_balance(){return actor_->m_money;}
#endif
HostParticipant::HostParticipant(observer_control::Scope scope,const CSE_Abstract* entity,
    const xrClientData* client,const xrClientData* story_client,lifetime::Mark registry,lifetime::Mark row,
    lifetime::Mark owner,Observation identity):scope_(scope),entity_(entity),native_client_(client),
    story_client_(story_client),registry_(registry),row_(row),client_(owner),identity_(std::move(identity)),
    persistent_(g_pGamePersistent),settings_(pSettings){}
namespace {
// Initialized with xrGame before the lazy host Runtime and its final inverse.
participant_ownership::Owners<HostParticipant> native_participant_owners;
}
participant_ownership::Owners<HostParticipant>& HostParticipant::owner_bank()noexcept{return native_participant_owners;}
participant_ownership::Source HostParticipant::owner_source()const noexcept{
    return {scope_,identity_,entity_,native_client_,story_client_,registry_,row_,client_};
}
// Complete set of currently attached exact local native rows. This is an
// allocation/attach gate, not a dependency between live inverses.
bool HostParticipant::owner_bank_exact(CLevel& level)const noexcept{
    const auto owners=owner_bank().snapshot();if(!owners)return false;
    std::array<const IGameObject*,bootstrap::max_managed_guests> exact{};u32 count=0;
    for(auto* prior:*owners)if(prior){
        if(prior==this&&!prior->registered_)continue;
        if(!prior->owner_claimed_||!prior->registered_||prior->anchor()!=&level||!prior->actor_||
           !level.Objects.OXRMP_ExactHostParticipant(prior->actor_)||level.Objects.net_Find(prior->identity_.id)||
           !prior->linked())return false;
        exact[count++]=prior->actor_;
    }
    return level.Objects.OXRMP_HostParticipantsMatch(exact.data(),count);
}
bool HostParticipant::reserve_owner(CLevel& level){
    if(owner_claimed_||actor_||registered_||anchor()!=&level||!owner_bank_exact(level)||
       !level.Objects.OXRMP_CanRegisterHostParticipantID(identity_.id))return false;
    owner_claimed_=owner_bank().claim(this,owner_source());return owner_claimed_;
}
bool HostParticipant::release_owner()noexcept{
    if(!owner_claimed_)return true;
    if(actor_||registered_||actor_life_||!owner_bank().release(this))return false;
    owner_claimed_=false;return true;
}
bool HostParticipant::base_owners_distinct()const noexcept{
    if(!actor_||!g_actor||actor_==g_actor||!owner_claimed_||!owner_bank().owns_exact(this,owner_source()))return false;
    auto& a=*actor_;
    if(!a.m_entity_condition||&a.conditions().object()!=&a||!a.cam_FirstEye())return false;
    // No peer may borrow another actor's mutable camera, condition,
    // inventory or actual local manager instances.
    const auto aliases=[&](CActor* other){
        return other&&(other==&a||&other->inventory()==&a.inventory()||other->cam_FirstEye()==a.cam_FirstEye()||
            other->m_entity_condition==a.m_entity_condition||
            (a.m_pCharacterInfo&&a.m_pCharacterInfo==other->m_pCharacterInfo)||
            (a.m_known_info_registry&&a.m_known_info_registry==other->m_known_info_registry)||
            (a.monster_community&&a.monster_community==other->monster_community)||
            (a.m_anims&&a.m_anims==other->m_anims)||(a.m_vehicle_anims&&a.m_vehicle_anims==other->m_vehicle_anims)||
            (a.m_location_manager&&a.m_location_manager==other->m_location_manager)||
            (a.encyclopedia_registry&&a.encyclopedia_registry==other->encyclopedia_registry)||
            (a.game_news_registry&&a.game_news_registry==other->game_news_registry));
    };
    if(aliases(g_actor))return false;
    const auto owners=owner_bank().snapshot();if(!owners)return false;
    for(auto* prior:*owners)if(prior&&prior!=this&&aliases(prior->actor_))return false;
    return true;
}
CLevel* HostParticipant::anchor()const noexcept{
    // Resolve live objects in current engine containers before comparing
    // addresses. Close also works for an expired observer lease or dead host;
    // native registry/client/row lifetimes must remain intact until removal.
    if(thread_!=std::this_thread::get_id()||(owner_claimed_&&!owner_bank().owns_exact(this,owner_source()))||!scope_.active()||!registry_.alive()||!row_.alive()||!client_.alive()||
       registry_.same(row_)||registry_.same(client_)||row_.same(client_)||!persistent_||persistent_!=g_pGamePersistent||
       !settings_||settings_!=pSettings||!g_pGameLevel||g_bRendering||!CallOfPripyatMode||ShadowOfChernobylMode||
       ClearSkyMode||GEnv.isDedicatedServer||!g_ai_space||!g_ai_space->get_alife()||
       !g_ai_space->get_alife()->initialized()||!native_guest_actor::valid(identity_)||!identity_.id||
       identity_.world!=scope_.world||identity_.offer.epoch!=scope_.session)return nullptr;
    auto* level=dynamic_cast<CLevel*>(g_pGameLevel);
    if(!level||level!=scope_.scene||level->Server!=scope_.server||!level->Server)return nullptr;
    auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* server=level->Server;
    auto* local=server->GetServerClient();
    if(!story||story!=scope_.story||story->ID!=0||!local||local!=story_client_||local==native_client_||
       !local->flags.bLocal||!local->flags.bConnected||story->owner!=local||story->owner->owner!=story||
       server->ID_to_entity(story->ID)!=story||sim.objects().object(story->ID,true)!=story||!story->can_save()||
       !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!g_actor||g_actor->ID()!=story->ID||
       level->Objects.net_Find(story->ID)!=g_actor)return nullptr;
    // The row is the exact already committed CSE/PlayersMonitor owner. Never
    // reconstruct from peer IDs or reuse the stock story actor's inventory.
    auto* found=server->ID_to_entity(identity_.id);ClientID native_id;native_id.set(identity_.native_client);
    auto* owner=server->ID_to_client(native_id);auto* cse=dynamic_cast<CSE_ALifeCreatureActor*>(found);
    if(!found||found!=entity_||!cse||cse==story||!owner||owner!=native_client_||
       cse->owner!=owner||owner->owner!=cse||cse->ID!=identity_.id||owner->flags.bLocal||owner->flags.bConnected||
       owner->net_Ready||owner->net_Accepted||owner->net_PassUpdates||cse->m_bALifeControl||cse->can_save()||
       cse->s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)||
       cse->ID_Parent!=UINT16_MAX||
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
       (ruck_?!ruck_->shape(*cse):(!cse->children.empty()||cse->m_dwMoney))||
#else
       !cse->children.empty()||
#endif
       sim.objects().object(identity_.id,true))return nullptr;
    return level;
}
bool HostParticipant::base_dormant()const noexcept{
    auto* level=anchor();if(!level||!actor_||actor_==g_actor||!base_owners_distinct())return false;
    auto& a=*actor_;
    return a.cast_actor()==&a&&a.GetClassId()==CLSID_OBJECT_ACTOR&&a.ID()==identity_.id&&a.story_id()==UINT32_MAX&&
        !a.getReady()&&!a.is_spawned()&&!a.Local()&&!a.processing_enabled()&&!a.getDestroy()&&!a.getEnabled()&&
        !a.getVisible()&&!a.H_Parent()&&!a.physics_shell()&&
        !a.spatial.node_ptr&&a.spatial.space==&persistent_->SpatialSpace&&!a.m_memory&&
        a.cam_FirstEye()&&a.cam_Active()==a.cam_FirstEye()&&a.cam_FirstEye()->GetOwner()==static_cast<IGameObject*>(&a)&&
        &a.inventory()!=&g_actor->inventory()&&a.inventory().GetOwner()==static_cast<CInventoryOwner*>(&a)&&
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        (ruck_?ruck_->local_shape(a):(a.inventory().m_all.empty()&&a.get_money()==0))&&
#else
        a.inventory().m_all.empty()&&a.get_money()==0&&
#endif
        !a.IsTalkEnabled()&&!a.IsTradeEnabled()&&!a.IsInvUpgradeEnabled()&&
        level->CurrentEntity()!=&a&&level->CurrentViewEntity()!=&a&&level->CurrentControlEntity()!=&a
#ifndef MASTER_GOLD
        &&!Engine.Sheduler.Registered(&a)
#endif
        ;
}
bool HostParticipant::dormant()const noexcept{
    if(!base_dormant())return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    if(resources_)return controller_life_&&controller_life_->mark().alive()&&resources_intact();
#endif
    const auto& a=*actor_;
    return !a.Visual()&&!a.GetCForm()&&!a.character_physics_support()&&!a.m_phSoundPlayer;
}
std::unique_ptr<HostParticipant> HostParticipant::create(observer_control::Scope scope,const CSE_Abstract* entity,
    const xrClientData* native_client,const xrClientData* story_client,lifetime::Mark registry,lifetime::Mark row,
    lifetime::Mark client,const Observation& pose){
    auto result=std::unique_ptr<HostParticipant>(new HostParticipant(scope,entity,native_client,story_client,registry,row,client,pose));
    auto* level=result->anchor();if(!level||!level->bReady||!level->pLevel||!g_actor->getReady()||!g_actor->g_Alive()||
        level->CurrentControlEntity()!=g_actor||level->Objects.net_Find(pose.id)||!guest_actor::config()||
        !result->reserve_owner(*level))return {};
    // Initialize only native resources isolated by the detached ctor. Never
    // invoke generic _construct, Load, reinit, reload, spawn, Die or net_Destroy.
    result->actor_=new CActor(true);
    auto& a=*result->actor_;a.CLS_ID=CLSID_OBJECT_ACTOR;a.setID(pose.id);
    a.inventory().m_pOwner=static_cast<CInventoryOwner*>(&a);
    a.m_money=0;a.m_bTalking=false;a.m_bTrading=false;a.m_pTalkPartner=nullptr;
    a.SetZoomAimingMode(false); // private detached actor never enters ordinary weapon/camera update
    a.DisableTalk();a.DisableTrade();a.DisableInvUpgrade();
    if(a.CEntity::_construct()!=static_cast<IFactoryObject*>(&a))return {};
    a.cName_set("oxrmp_host_participant");a.cNameSect_set("actor");
    if(!result->refresh(pose))return {};
    return result;
}
bool HostParticipant::attach(){
    auto* level=anchor();if(!level||registered_||!owner_claimed_||!dormant()||level->Objects.net_Find(identity_.id)||
        !owner_bank_exact(*level)||!level->Objects.OXRMP_CanRegisterHostParticipantID(identity_.id))return false;
    registered_=level->Objects.OXRMP_RegisterHostParticipant(actor_);
    if(!registered_)return false;
    actor_life_.emplace();
    // Optional fixed relation seed only; inability to resolve it denies
    // dialogue but does not disable the independently verified movement role.
    if(auto* e=dynamic_cast<const CSE_ALifeCreatureActor*>(entity_)){
        managed_relation::prepare(*actor_,*e);
        (void)managed_relation::prepare_monster(*actor_,*e);
    }
    return linked()&&owner_bank_exact(*level);
}
bool HostParticipant::linked()const noexcept{
    auto* level=anchor();return level&&registered_&&actor_life_&&actor_life_->mark().alive()&&dormant()&&level->Objects.OXRMP_ExactHostParticipant(actor_)&&
        !level->Objects.net_Find(identity_.id);
}
std::optional<lifetime::Mark> HostParticipant::actor_witness()const noexcept{
    return linked()?std::optional<lifetime::Mark>(actor_life_->mark()):std::nullopt;
}
bool HostParticipant::refresh(const Observation& pose){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(active_body_bound_)return false; // no pending CDB teleport after actual solver ownership
#endif
    if(!native_guest_actor::valid(pose)||!native_guest_actor::same_identity(identity_,pose)||!dormant()||(registered_&&!linked()))return false;
    auto& a=*actor_;const auto rotation=orientation::to_stock({pose.body.yaw,pose.pitch});
    const auto foot=Fvector().set(pose.body.position[0]*.01f,pose.body.position[1]*.01f,pose.body.position[2]*.01f);
    a.r_model_yaw=a.r_model_yaw_dest=rotation.model_yaw;a.r_model_yaw_delta=0.f;
    a.r_torso=SRotation(rotation.torso_yaw,rotation.torso_pitch,0.f);a.unaffected_r_torso=a.r_torso;a.r_torso_tgt_roll=0.f;
    a.XFORM().rotateY(-rotation.model_yaw);a.XFORM().c.set(foot);a.SetfHealth(pose.body.health*.001f);
    a.cam_FirstEye()->Set(-rotation.torso_yaw,rotation.torso_pitch,0.f);
    Fvector noise;noise.set(0,0,0);a.cam_FirstEye()->Update(foot,noise);
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    if(resources_&&!refresh_resources())return false;
#endif
    return matches(pose);
}
bool HostParticipant::matches(const Observation& pose)const noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(active_body_bound_){u64 step{};return active_sample_&&active_body_intact()&&resources_intact()&&
        native_guest_actor::valid(pose)&&native_guest_actor::same_identity(identity_,pose)&&
        body_native_exact(step)&&step==active_sample_->step&&pose.body==active_sample_->body&&pose.pitch==active_sample_->pitch;}
#endif
    if(!native_guest_actor::valid(pose)||!native_guest_actor::same_identity(identity_,pose)||!dormant()||(registered_&&!linked()))return false;
    auto& a=*actor_;const auto yaw=float(pose.body.yaw*orientation::rad),pitch=float(pose.pitch*orientation::rad);
    const auto foot=Fvector().set(pose.body.position[0]*.01f,pose.body.position[1]*.01f,pose.body.position[2]*.01f);
    const auto model=Fvector().set(std::sin(yaw),0,std::cos(yaw));
    const auto view=Fvector().set(std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch));
    auto equal=[](const Fvector& x,const Fvector& y){return std::isfinite(x.x)&&std::isfinite(x.y)&&std::isfinite(x.z)&&x.distance_to_sqr(y)<=.0005f*.0005f;};
    return equal(a.Position(),foot)&&equal(a.XFORM().k,model)&&equal(a.cam_FirstEye()->Direction(),view)&&a.GetfHealth()==pose.body.health*.001f;
}
bool HostParticipant::close()noexcept{
    if(thread_!=std::this_thread::get_id())return false;
    if(!actor_)return !registered_&&release_owner();
    if(!owner_claimed_)return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    // Reentrant stock teardown cannot consume an actor while a renderer/model
    // resource operation is executing. Gate fails closed rather than UAF.
    if(resource_busy_)return false;
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    if(active_body_bound_&&!close_body())return false;
#endif
    if(registered_){
        auto* level=anchor();if(!level||!base_dormant()||!level->Objects.OXRMP_ExactHostParticipant(actor_))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
        if(resources_){if(!close_resources())return false;}
        else if(!dormant())return false;
#else
        if(!dormant())return false;
#endif
        if(!level->Objects.OXRMP_UnregisterHostParticipant(actor_))return false;registered_=false;
    }
    // Fresh failed allocation is never published. The registered path above
    // removes the exact real row before deleting the actor or its inventory.
    actor_->inventory().m_pOwner=nullptr;actor_->setID(UINT16_MAX);delete actor_;actor_=nullptr;
    // Any independently installed managed gameplay role must first withdraw
    // its own grant and Book. Dormant native resource marks live through the
    // exact local inverse, then expire; no pointer is published asynchronously.
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    if(controller_life_){controller_life_->retire();controller_life_.reset();}
#endif
    if(actor_life_){actor_life_->retire();actor_life_.reset();}
    return release_owner();
}
HostParticipant::~HostParticipant(){if(!close())std::abort();}
}
