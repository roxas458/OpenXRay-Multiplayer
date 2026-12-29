#pragma once
#include "managed_projectile_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "Level_Bullet_Manager.h"
#include "managed_mutant_impact.hpp"
#include "managed_guest_flight.hpp"
#include "managed_supply_hooks.hpp"
#include "native_guest_host_runtime.hpp"
#include "native_guest_lifecycle.hpp"
#include "runtime_api.hpp"
#include "checkpoint_hooks.hpp"
#include "party_rollback_hooks.hpp"
#include "private_route_hooks.hpp"
#include "managed_scripted_emission.hpp"
#include "campaign_native.hpp"
#include "host_agent_source.hpp"
#include "managed_npc_fire_stock.hpp"
#include "managed_guest_contact_threat.hpp"
#include "game_sv_single.h"
#include "alife_group_registry.h"
#include "alife_graph_registry.h"
#include "alife_level_registry.h"
#include "alife_time_manager.h"
#include "xrServerEntities/clsid_game.h"
#include "ai/stalker/ai_stalker.h"
#include "managed_mutant_species_native.hpp"
#include "EntityCondition.h"
#include "Weapon.h"
#include "WeaponPM.h"
#include "ground_loot_transport.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "xrEngine/xr_collide_form.h"
#include "Include/xrRender/Kinematics.h"
#include "xrMaterialSystem/GameMtlLib.h"
#include <atomic>
#include <chrono>
#include <vector>
#endif
namespace oxrmp::managed_projectile_native {
namespace {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
using Clock=std::chrono::steady_clock;
struct Frame {native_guest_actor::Observation actor;std::uint64_t epoch{},step{};std::uint32_t frame{};std::uintptr_t scene{};Clock::time_point at;};
// Only the authoritative CLevel owner frame sets this. The ordinary MT
// projectile worker has no hint and may not query the private Registry.
thread_local std::vector<Frame> hints;
thread_local std::uint64_t collision_serial{};
struct GuestProbe {std::uint64_t epoch{};std::uintptr_t scene{};Clock::time_point at{};bool ready{},target{};};
thread_local std::optional<GuestProbe> guest_probe;
// Conservative exact invalidation: any native CGameObject destruction can
// recycle a sender/weapon ID/address. No delayed projectile survives it as
// a managed damage candidate. Ordinary bullets remain unaffected.
std::atomic<std::uint64_t> destroy_revision{1};
std::uintptr_t address(const void* p){return reinterpret_cast<std::uintptr_t>(p);}
bool allowed_world(){return native::is_host()&&native::shared_campaign()&&g_pGameLevel&&Level().Server&&Level().bReady&&g_actor&&g_actor->g_Alive()&&
    g_actor->getReady()&&!g_actor->getDestroy()&&Level().CurrentEntity()==g_actor&&Level().CurrentControlEntity()==g_actor&&!Device.Paused()&&!g_bRendering&&
    !runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending();}
bool current_hint(bool frame){
    if(hints.empty()||hints.size()>bootstrap::max_managed_guests||!allowed_world())return false;
    const auto now=Clock::now();const auto epoch=native::connection_epoch();const auto scene=address(g_pGameLevel);
    for(const auto& hint:hints)if(now<hint.at||now-hint.at>=std::chrono::milliseconds(250)||
       (frame&&hint.frame!=Device.dwFrame)||hint.epoch!=epoch||hint.scene!=scene||!hint.step)return false;
    return true;
}
bool ordinary_projectile(const SBullet& bullet){return bullet.flags.allow_sendhit&&!bullet.flags.explosive&&!bullet.flags.magnetic_beam&&
    bullet.hit_type==ALife::eHitTypeFireWound&&!bullet.oxrmp_contact_used&&bullet.parent_id!=UINT16_MAX&&bullet.weapon_id!=UINT16_MAX&&
    std::isfinite(bullet.hit_param.power)&&bullet.hit_param.power>0.f&&std::isfinite(bullet.speed)&&bullet.speed>0.f&&
    std::isfinite(bullet.max_speed)&&bullet.max_speed>0.f&&std::isfinite(bullet.armor_piercing)&&bullet.armor_piercing>=0.f;}
struct StockSource {CAI_Stalker* npc{};CWeapon* weapon{};managed_projectile::Birth birth;};
std::optional<StockSource> stock_source(const SBullet& bullet){
    if(!ordinary_projectile(bullet)||!current_hint(false))return {};
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);
    if(!source)return {};
    auto* npc=smart_cast<CAI_Stalker*>(Level().Objects.net_Find(bullet.parent_id));
    auto* weapon=smart_cast<CWeapon*>(Level().Objects.net_Find(bullet.weapon_id));
    if(!npc||!weapon||npc->ID()!=bullet.parent_id||weapon->ID()!=bullet.weapon_id||!npc->getReady()||npc->getDestroy()||!npc->g_Alive()||
       !weapon->getReady()||weapon->getDestroy()||weapon->H_Parent()!=npc||!managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source))return {};
    const auto* sender=dynamic_cast<const CSE_ALifeMonsterAbstract*>(source->host.ID_to_entity(npc->ID()));
    const auto* gun=dynamic_cast<const CSE_ALifeItemWeapon*>(source->host.ID_to_entity(weapon->ID()));
    if(!sender||!gun||sender->owner!=&source->local||gun->owner!=&source->local||gun->ID!=weapon->ID()||gun->ID_Parent!=npc->ID()||
       !gun->s_name.c_str()||!weapon->cNameSect().c_str()||std::strcmp(gun->s_name.c_str(),weapon->cNameSect().c_str()))return {};
    const auto* registered=source->sim.objects().object(gun->ID,true);
    if(gun->m_bALifeControl?(!gun->m_bOnline||registered!=gun):registered!=nullptr)return {};
    const auto incarnation=managed_npc_fire_stock::source_incarnation(*npc,*source,native::connection_epoch(),native::campaign_level());
    if(!incarnation)return {};
    const auto revision=destroy_revision.load(std::memory_order_relaxed);if(!revision||revision==UINT64_MAX)return {};
    return StockSource{npc,weapon,{native::connection_epoch(),revision,incarnation,address(g_pGameLevel),address(npc),address(weapon),address(sender),address(gun)}};
}
// Only AddBullet's primary-thread post-emplace hook invokes this. A packet,
// a held trigger, or an active CWeapon state alone never creates a shot.
using StockShotKey=std::tuple<std::uint64_t,std::uint32_t,std::uint32_t,std::uintptr_t,std::uintptr_t,std::uintptr_t,std::uint64_t,int>;
thread_local std::optional<StockShotKey> last_stock_shot;
void observe_stock_shot(const SBullet& bullet){
    namespace nc=native_combat;
    if(!allowed_world()||!native::capture_native_combat_shots()||!ordinary_projectile(bullet))return;
    const auto world=native::ground_generation();const auto epoch=native::connection_epoch();if(!world||!epoch)return;
    const auto source=campaign_native::HostAgentSource::bind(*g_actor);if(!source)return;
    auto* shooter=smart_cast<CGameObject*>(Level().Objects.net_Find(bullet.parent_id));
    auto* weapon=dynamic_cast<CWeaponPM*>(Level().Objects.net_Find(bullet.weapon_id));
    if(!shooter||!weapon||shooter->ID()!=bullet.parent_id||weapon->ID()!=bullet.weapon_id||!shooter->getReady()||shooter->getDestroy()||
       !weapon->getReady()||weapon->getDestroy()||weapon->H_Parent()!=shooter||!weapon->cNameSect().c_str()||
       std::strcmp(weapon->cNameSect().c_str(),"wpn_pm")||weapon->GetAmmoElapsed()<=0)return;
    auto* living=shooter->cast_entity_alive();auto* owner=dynamic_cast<CInventoryOwner*>(shooter);
    if(!living||!living->g_Alive()||!owner)return;
    const auto& inv=owner->inventory();const auto slot=inv.GetActiveSlot();
    const bool active=inv.GetOwner()==owner&&slot!=NO_ACTIVE_SLOT&&slot<=inv.LastSlot()&&inv.ActiveItem()==weapon&&
        weapon->CurrSlot()==slot&&weapon->CurrPlace()==eItemPlaceSlot&&weapon->m_pInventory==&inv&&
        std::count(inv.m_all.begin(),inv.m_all.end(),static_cast<CInventoryItem*>(weapon))==1;
    if(!active)return;
    const auto* sender=source->host.ID_to_entity(shooter->ID());
    const auto* gun=dynamic_cast<const CSE_ALifeItemWeapon*>(source->host.ID_to_entity(weapon->ID()));
    const bool custody=sender&&gun&&sender->owner==&source->local&&gun->owner==&source->local&&gun->ID==weapon->ID()&&gun->ID_Parent==sender->ID&&
        std::count(sender->children.begin(),sender->children.end(),gun->ID)==1&&gun->s_name.c_str()&&!std::strcmp(gun->s_name.c_str(),weapon->cNameSect().c_str());
    if(!custody)return;
    const auto* registered=source->sim.objects().object(gun->ID,true);
    if(gun->m_bALifeControl?(!gun->m_bOnline||registered!=gun):registered!=nullptr)return;
    std::uint64_t id=0,model=0;
    if(shooter==g_actor){
        const auto* story=dynamic_cast<const CSE_ALifeCreatureActor*>(sender);
        if(!story||story->owner!=&source->local||story->owner->owner!=story||source->sim.objects().object(shooter->ID(),true)!=story)return;
        const auto visual=g_actor->inventory().ItemFromSlot(OUTFIT_SLOT)?g_actor->cNameVisual():g_actor->GetDefaultVisualOutfit();
        model=model_id(npc_scene::host_model(visual.c_str()?visual.c_str():""));
    }else{
        auto* npc=smart_cast<CAI_Stalker*>(shooter);
        if(!npc||!managed_npc_fire_stock::receiver_weapon_source(*npc,*weapon,*source))return;
        id=managed_npc_fire_stock::source_incarnation(*npc,*source,epoch,native::campaign_level());if(!id)return;
        const auto visual=shooter->cNameVisual();model=model_id(npc_scene::model(visual.c_str()?visual.c_str():""));
    }
    AgentState pose{};const auto& pos=shooter->Position();const auto& k=shooter->XFORM().k;
    if(!model||!Level().ObjectSpace.GetBoundingVolume().contains(pos)||!campaign_view::pose(pos.x,pos.y,pos.z,k.x,k.z,living->GetfHealth(),pose))return;
    const auto observed=visual_overlay::observe(*shooter,{id,model,0,0,pose.position,pose.yaw},true);
    const auto actual=observed?nc::from_world(*observed):std::nullopt;
    if(!actual||actual->stock.kind!=nc::Kind::fire||actual->held!=section_id("wpn_pm"))return;
    // FireTrace emits all pellets of one stock cartridge before decrementing
    // its actual ammo count; these consecutive primary-thread AddBullet
    // callbacks are one observed discharge, not multiple animation events.
    const auto revision=destroy_revision.load(std::memory_order_relaxed);if(!revision||revision==UINT64_MAX)return;
    const StockShotKey key{epoch,world,Device.dwFrame,address(g_pGameLevel),address(shooter),address(weapon),revision,weapon->GetAmmoElapsed()};
    if(last_stock_shot&&*last_stock_shot==key)return;
    last_stock_shot=key;(void)native::record_native_combat_shot(world,*actual);
}
bool target_current(const CActor& guest,const CSE_ALifeCreatureActor& entity,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,const Frame& hint){
    return current_hint(true)&&native_guest_actor::same_identity(hint.actor,pose)&&hint.step==solved.step&&solved.step&&hint.actor.body==pose.body&&hint.actor.pitch==pose.pitch&&pose.body==solved.body&&pose.pitch==solved.pitch&&
        pose.body.health>0&&guest.g_Alive()&&guest.ID()==pose.id&&entity.ID==pose.id&&&guest!=g_actor&&!guest.spatial.node_ptr&&guest.Visual()&&guest.GetCForm()&&
        !Level().Objects.net_Find(guest.ID())&&dynamic_cast<CCF_Skeleton*>(guest.GetCForm());
}
// A valid miss is different from malformed/unavailable geometry. Never
// skip an unknown nearer body and manufacture a hit against a farther one.
bool geometry(const CActor& guest,const collide::ray_defs& ray,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,
    const Frame& frame,std::optional<Candidate>& found){
    found.reset();
    if(!_valid(ray.start)||!_valid(ray.dir)||!std::isfinite(ray.range)||ray.range<=0.f||!fsimilar(ray.dir.square_magnitude(),1.f,EPS_L))return false;
    auto* form=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());auto* rig=smart_cast<IKinematics*>(guest.Visual());
    if(!form||!rig||form->Owner()!=static_cast<const IGameObject*>(&guest))return false;
    // BuildState was explicitly refreshed after the same frame's actual
    // solver pose. The same-frame attention query may otherwise predate it.
    collide::rq_results results;const collide::ray_defs rq(ray.start,ray.dir,ray.range,CDB::OPT_ONLYNEAREST,collide::rqtObject);
    if(!form->_RayQuery(rq,results))return !results.r_count();
    if(results.r_count()!=1)return false;
    const auto& first=*results.r_begin();
    if(first.O!=static_cast<const IGameObject*>(&guest)||first.element<0||std::uint32_t(first.element)>=rig->LL_BoneCount()||
       !std::isfinite(first.range)||first.range<=EPS_L||first.range>ray.range||!rig->LL_GetBoneVisible(u16(first.element)))return false;
    const auto material=rig->LL_GetData(u16(first.element)).game_mtl_idx;
    if(material==UINT16_MAX||material>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(material))return false;
    found=Candidate{frame.epoch,pose.birth,solved.step,frame.frame,pose.id,u16(first.element),material,first.range,pose.native_client,pose.member};
    return true;
}
bool same_candidate(const Candidate& a,const Candidate& b){return a.epoch==b.epoch&&a.birth==b.birth&&a.step==b.step&&a.frame==b.frame&&a.actor==b.actor&&
    a.bone==b.bone&&a.material==b.material&&a.range==b.range&&a.native_client==b.native_client&&a.member==b.member;}
struct SelectedContact{Candidate hit;observer_control::Lease lease;Frame frame;};
std::optional<SelectedContact> select_private_contact(const collide::ray_defs& ray){
    if(!current_hint(true))return {};
    const auto expected=hints;std::array<bool,bootstrap::max_managed_guests> seen{};
    std::vector<SelectedContact> found;found.reserve(expected.size());bool malformed=false;
    const bool complete=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
        const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
        std::size_t n=0;while(n<expected.size()&&!native_guest_actor::same_identity(expected[n].actor,pose))++n;
        if(n==expected.size()||seen[n]||!target_current(guest,entity,pose,solved,expected[n])){malformed=true;return;}
        std::optional<Candidate> actual;
        if(!geometry(guest,ray,pose,solved,expected[n],actual)){malformed=true;return;}
        seen[n]=true;
        if(actual)found.push_back({*actual,lease,expected[n]});
    });
    if(!complete||malformed||!current_hint(true)||hints.size()!=expected.size()||found.empty())return {};
    for(std::size_t n=0;n<expected.size();++n)if(!seen[n]||hints[n].at!=expected[n].at||hints[n].step!=expected[n].step||
       !native_guest_actor::same_identity(hints[n].actor,expected[n].actor))return {};
    const auto best=std::min_element(found.begin(),found.end(),[](const auto& a,const auto& b){return a.hit.range<b.hit.range;});
    for(auto i=found.begin();i!=found.end();++i)
        if(i!=best&&i->hit.range<=best->hit.range+.001f)return {}; // ambiguous same-ray overlapping native bodies
    return *best;
}
bool nearest(const SBullet& bullet,const collide::ray_defs& ray,const Candidate& target,const StockSource& source,float parent_ignore){
    // Conservative physical occlusion, including ties and objects that the
    // stock actor-hit probability callback might ignore. Same unculled full
    // stock ray and stock initial sender exception, not a second fake trace.
    const float limit=std::min(ray.range,target.range+.001f);
    collide::rq_results blockers;const collide::ray_defs upto(ray.start,ray.dir,limit,ray.flags,ray.tgt);
    IGameObject* ignore=bullet.fly_dist<parent_ignore&&!bullet.flags.ricochet_was?source.npc:nullptr;
    return !Level().ObjectSpace.RayQuery(blockers,upto,nullptr,nullptr,nullptr,ignore)&&!blockers.r_count();
}
std::optional<managed_projectile::GuestTargetProbe> guest_flight_target_snapshot(const managed_projectile::GuestBirth&,const collide::rq_result&,const Fvector&,const Fvector&,float,float,std::uint32_t,std::uint32_t,std::uint64_t,bool paid_contact=false);
std::optional<managed_projectile::GuestTargetProbe> guest_target_once(const managed_projectile::GuestBirth& source,const SBullet& draft){
    if(!allowed_world()||!source.valid()||source.epoch!=native::connection_epoch()||source.scene!=address(g_pGameLevel)||draft.parent_id!=source.actor_id||draft.weapon_id!=source.weapon_id||draft.flags.allow_sendhit||!Level().Objects.OXRMP_IsHostParticipantID(source.actor_id))return {};
    auto* server=Level().Server;const auto* actor=dynamic_cast<const CSE_ALifeCreatureActor*>(server->ID_to_entity(source.actor_id));
    const auto* gun=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(server->ID_to_entity(source.weapon_id));
    if(!actor||!gun||!gun->s_name.c_str()||!source.stock_section()||std::strcmp(gun->s_name.c_str(),source.stock_section())||address(static_cast<const CSE_Abstract*>(actor))!=source.actor_entity||address(static_cast<const CSE_Abstract*>(gun))!=source.weapon_entity||!actor->owner||actor->owner->ID.value()!=source.native_client||actor->owner->owner!=actor||gun->owner!=actor->owner||gun->ID_Parent!=actor->ID||std::count(actor->children.begin(),actor->children.end(),gun->ID)!=1||!native_guest_lifecycle::engine_exclude_connect(server,actor->ID,static_cast<const CSE_Abstract*>(actor))||!native_guest_lifecycle::engine_exclude_connect(server,gun->ID,static_cast<const CSE_Abstract*>(gun))||Level().Objects.net_Find(actor->ID)||Level().Objects.net_Find(gun->ID))return {};
    const auto revision=destroy_revision.load(std::memory_order_relaxed);const auto world=native::ground_generation();const auto frame=Device.dwFrame;
    if(!revision||revision==UINT64_MAX||!world||!frame)return {};
    collide::rq_result hit{};Fvector point{},direction{};float time{},speed{};
    if(!Level().BulletManager().OXRMP_ManagedFirstContact(draft,hit,point,direction,time,speed)||destroy_revision.load(std::memory_order_relaxed)!=revision)return {};
    return guest_flight_target_snapshot(source,hit,point,direction,time,speed,world,frame,revision);
}
// Common read-only identity for an actual borrowed stock contact. The
// diagnostic first segment and the distinct paid later flight both use the
// exact same native CSE/census/bone proof, never a retained target pointer.
std::optional<managed_projectile::GuestTargetProbe> guest_flight_target_snapshot(const managed_projectile::GuestBirth& source,
        const collide::rq_result& hit,const Fvector& point,const Fvector& direction,float time,float speed,
        std::uint32_t world,std::uint32_t frame,std::uint64_t revision,bool paid_contact){
    if(!world||!frame||!revision||revision==UINT64_MAX||!source.valid()||!allowed_world()||source.epoch!=native::connection_epoch()||
       source.scene!=address(g_pGameLevel)||world!=native::ground_generation()||frame!=Device.dwFrame||revision!=destroy_revision.load(std::memory_order_relaxed))return {};
    auto* target=smart_cast<CGameObject*>(hit.O);const auto owner=campaign_native::HostAgentSource::bind(*g_actor);
    if(!target||target==g_actor||target->getDestroy()||!target->getReady()||!target->Local()||!owner)return {};
    auto* living=target->cast_entity_alive();const bool stalker=target->cast_stalker()!=nullptr;const bool mutant=target->cast_base_monster()!=nullptr;
    if(!living||!living->g_Alive()||stalker==mutant)return {};
    auto* native_mutant=dynamic_cast<CBaseMonster*>(target);
    const bool alias=mutant&&native_mutant&&mutant_species::scripted(*native_mutant)&&
        (paid_contact?mutant_species::contact_ready(*native_mutant):mutant_species::ready(*native_mutant));
    if(alias?!owner->owns_checked(*target,false,true):!owner->owns(*target,stalker))return {};
    const auto* entity=dynamic_cast<const CSE_ALifeMonsterAbstract*>(owner->host.ID_to_entity(target->ID()));
    // Only canonical online ALife creature rows (explicitly no transient scripted targets).
    if(!entity||!entity->m_bALifeControl||!entity->m_bOnline||owner->sim.objects().object(target->ID(),true)!=entity)return {};
    const auto& scan=campaign_native::state();const auto found=scan.agents.slots.find(target->ID());const auto kind=stalker?AgentKind::stalker:AgentKind::mutant;
    const auto birth=owner->birth(*target,stalker);
    if(!birth||!scan.agents.same_birth(target->ID(),birth)||!scan.local_scan_complete||scan.epoch!=source.epoch||found==scan.agents.slots.end()||found->second.life!=AgentLife::alive||found->second.kind!=kind||found->second.level!=scan.level||found->second.story!=target->story_id()||!target->cNameSect().c_str()||found->second.section!=section_id(target->cNameSect().c_str()))return {};
    auto* rig=target->Visual()?target->Visual()->dcast_PKinematics():nullptr;auto* form=dynamic_cast<CCF_Skeleton*>(target->GetCForm());
    if(!form||form->Owner()!=static_cast<IGameObject*>(target)||!rig||hit.element<0||std::uint32_t(hit.element)>=rig->LL_BoneCount()||!rig->LL_GetBoneVisible(u16(hit.element)))return {};
    const auto material=rig->LL_GetData(u16(hit.element)).game_mtl_idx;
    if(material==UINT16_MAX||material>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(material)||revision!=destroy_revision.load(std::memory_order_relaxed)||frame!=Device.dwFrame||!source.valid())return {};
    managed_projectile::GuestTargetProbe result{source,found->second.id,revision,world,frame,target->ID(),u16(hit.element),material,u8(kind),address(target),address(static_cast<const CSE_Abstract*>(entity)),living->GetfHealth(),hit.range,time,speed,{point.x,point.y,point.z},{direction.x,direction.y,direction.z}};
    return result.valid()?std::optional<managed_projectile::GuestTargetProbe>(result):std::nullopt;
}
#endif
}
bool guest_transaction_current(const managed_projectile::GuestBirth& source,const lifetime::Mark& tx) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return source.valid()&&tx.alive()&&!tx.same(source.role)&&!tx.same(source.child)&&allowed_world()&&source.epoch==native::connection_epoch()&&source.scene==address(g_pGameLevel)&&pending_inventory::managed_discharge_custody_current(tx);}catch(...){return false;}
#else
    (void)source;(void)tx;return false;
#endif
}
std::uint32_t guest_flight_world(const managed_projectile::GuestBirth& source) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!source.valid()||!allowed_world()||source.epoch!=native::connection_epoch()||source.scene!=address(g_pGameLevel)||!Level().Objects.OXRMP_IsHostParticipantID(source.actor_id))return 0;
        auto* server=Level().Server;const auto* actor=dynamic_cast<const CSE_ALifeCreatureActor*>(server->ID_to_entity(source.actor_id));
        const auto* gun=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(server->ID_to_entity(source.weapon_id));
        if(!actor||!gun||!gun->s_name.c_str()||!source.stock_section()||std::strcmp(gun->s_name.c_str(),source.stock_section())||address(static_cast<const CSE_Abstract*>(actor))!=source.actor_entity||address(static_cast<const CSE_Abstract*>(gun))!=source.weapon_entity||!actor->owner||actor->owner->ID.value()!=source.native_client||actor->owner->owner!=actor||gun->owner!=actor->owner||gun->ID_Parent!=actor->ID||std::count(actor->children.begin(),actor->children.end(),gun->ID)!=1||!native_guest_lifecycle::engine_exclude_connect(server,actor->ID,static_cast<const CSE_Abstract*>(actor))||!native_guest_lifecycle::engine_exclude_connect(server,gun->ID,static_cast<const CSE_Abstract*>(gun))||Level().Objects.net_Find(actor->ID)||Level().Objects.net_Find(gun->ID))return 0;
        return native::ground_generation();
    }catch(...){return 0;}
#else
    (void)source;return 0;
#endif
}
bool protected_flight_ready(const managed_projectile::GuestBirth& source) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return guest_flight_world(source)&&Level().BulletManager().OXRMP_ProtectedFlightReady(source);}catch(...){return false;}
#else
    (void)source;return false;
#endif
}
bool guest_flight_owner_current(const managed_projectile::GuestBirth& source,const personal::Binding& member,const observer_control::Lease& lease) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return native_guest_host_runtime::managed_flight_owner_current(source,member,lease);}catch(...){return false;}
#else
    (void)source;(void)member;(void)lease;return false;
#endif
}
std::optional<managed_projectile::GuestTargetProbe> probe_guest_flight_contact(const managed_projectile::GuestBirth& source,std::uint32_t world,
        const collide::rq_result& hit,const Fvector& point,const Fvector& direction,float time,float speed) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!world||guest_flight_world(source)!=world)return {};
        return guest_flight_target_snapshot(source,hit,point,direction,time,speed,world,Device.dwFrame,destroy_revision.load(std::memory_order_relaxed),true);
    }catch(...){return {};}
#else
    (void)source;(void)world;(void)hit;(void)point;(void)direction;(void)time;(void)speed;return {};
#endif
}
std::optional<managed_projectile::GuestTargetProbe> recheck_guest_flight_contact(const managed_projectile::GuestTargetProbe& expected,
        const collide::rq_result& hit,const Fvector& point,const Fvector& direction,float time,float speed) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        // Never dereference the old borrowed collision pointer after an
        // actual stock operation without the *prior* destruction witness.
        if(!expected.valid()||expected.destroy_revision!=destroy_revision.load(std::memory_order_relaxed)||
           expected.frame!=Device.dwFrame||guest_flight_world(expected.source)!=expected.world)return {};
        auto* object=Level().Objects.net_Find(expected.target);
        if(!object||object!=hit.O)return {}; // comparison only; no dereference of an obsolete result
        auto* target=smart_cast<CGameObject*>(object);
        if(!target||address(target)!=expected.target_object)return {};
        const auto now=guest_flight_target_snapshot(expected.source,hit,point,direction,time,speed,expected.world,expected.frame,expected.destroy_revision,true);
        return now&&now->same(expected)?now:std::nullopt;
    }catch(...){return {};}
#else
    (void)expected;(void)hit;(void)point;(void)direction;(void)time;(void)speed;return {};
#endif
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
class TargetReceiver final {
    friend class GuestDischargeReceiver;
    friend class FlightTargetReceiver;
    struct Current {CBaseMonster* body{};CSE_ALifeMonsterAbstract* entity{};};
    enum class Phase {living,local_dead,corpse};
    // All pointers are transient borrows inside one stock owner frame.
    static std::optional<Current> current(const MutantImpact& i,Phase phase=Phase::living){
        const auto& t=i.target_;const auto& b=t.source;
        if(!i.serial_||!t.valid()||t.kind!=u8(AgentKind::mutant)||!allowed_world()||b.epoch!=native::connection_epoch()||b.scene!=address(g_pGameLevel)||t.world!=native::ground_generation()||t.frame!=Device.dwFrame||t.destroy_revision!=destroy_revision.load(std::memory_order_relaxed))return {};
        auto* server=Level().Server;const auto* actor=dynamic_cast<const CSE_ALifeCreatureActor*>(server->ID_to_entity(b.actor_id));
        const auto* gun=dynamic_cast<const CSE_ALifeItemWeaponMagazined*>(server->ID_to_entity(b.weapon_id));
        if(!actor||!gun||address(static_cast<const CSE_Abstract*>(actor))!=b.actor_entity||address(static_cast<const CSE_Abstract*>(gun))!=b.weapon_entity||!actor->owner||actor->owner->ID.value()!=b.native_client||actor->owner->owner!=actor||gun->owner!=actor->owner||gun->ID_Parent!=actor->ID||std::count(actor->children.begin(),actor->children.end(),gun->ID)!=1||!native_guest_lifecycle::engine_exclude_connect(server,actor->ID,static_cast<const CSE_Abstract*>(actor))||!native_guest_lifecycle::engine_exclude_connect(server,gun->ID,static_cast<const CSE_Abstract*>(gun))||Level().Objects.net_Find(actor->ID)||Level().Objects.net_Find(gun->ID))return {};
        const auto owner=campaign_native::HostAgentSource::bind(*g_actor);if(!owner)return {};
        auto* body=dynamic_cast<CBaseMonster*>(Level().Objects.net_Find(t.target));auto* entity=dynamic_cast<CSE_ALifeMonsterAbstract*>(owner->host.ID_to_entity(t.target));
        if(!body||!entity||mutant_species::exact(*body)==mutant_species::Species::none||
           entity->m_tClassID!=body->GetClassId()||
           (phase!=Phase::living&&!mutant_species::terminal(*body)))return {};
        const bool alias=phase==Phase::living&&mutant_species::scripted(*body);
        if(alias?(!dynamic_cast<const CSE_ALifeMonsterBase*>(entity)||!mutant_species::scripted_body_ready(*body)||
                  !owner->owns_checked(*body,false,true)):
                 (typeid(*entity)!=typeid(CSE_ALifeMonsterBase)||!owner->owns(*body,false)))return {};
        if(address(static_cast<CGameObject*>(body))!=t.target_object||address(static_cast<const CSE_Abstract*>(entity))!=t.target_entity||!body->is_spawned()||!body->Local()||!body->getReady()||body->getDestroy()||body->story_id()!=INVALID_STORY_ID||entity->m_story_id!=INVALID_STORY_ID||entity->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||!entity->m_bALifeControl||!entity->m_bOnline||entity->get_killer_id()!=UINT16_MAX||owner->sim.objects().object(t.target,true)!=entity)return {};
        if(phase==Phase::living){
            if(!body->g_Alive()||entity->get_health()!=body->GetfHealth())return {};
        }else{
            // The local native death and stock simulator death are separate
            // original lifecycle operations. Borrow anew before and after the
            // latter; never use a stale native CSE after physical teardown.
            if(body->g_Alive()||body->GetfHealth()!=-1.f||!body->OXRMP_ManagedFatalObserved())return {};
            if(phase==Phase::local_dead){
                if(entity->get_health()!=t.health||entity->m_game_death_time)return {};
            }else if(entity->get_health()!=-1.f||entity->m_game_death_time!=body->GetGameDeathTime())return {};
        }
        const auto& scan=campaign_native::state();const auto row=scan.agents.slots.find(t.target);
        if(!scan.local_scan_complete||scan.epoch!=b.epoch||row==scan.agents.slots.end()||row->second.id!=t.incarnation||row->second.kind!=AgentKind::mutant||row->second.life!=AgentLife::alive||row->second.level!=scan.level||row->second.story!=body->story_id()||!body->cNameSect().c_str()||row->second.section!=section_id(body->cNameSect().c_str()))return {};
        if(phase==Phase::living){
            const auto birth=owner->birth(*body,false);
            if(!birth||!scan.agents.same_birth(t.target,birth))return {};
        }
        const auto& h=i.actual_;auto* rig=body->Visual()?body->Visual()->dcast_PKinematics():nullptr;
        if(h.hit_type!=ALife::eHitTypeFireWound||h.who||h.whoID||h.weaponID||h.boneID!=t.bone||!_valid(h.dir)||!_valid(h.p_in_bone_space)||h.dir.square_magnitude()<=EPS_L||!rig||t.bone>=rig->LL_BoneCount()||(phase==Phase::living&&!rig->LL_GetBoneVisible(t.bone))||rig->LL_GetData(t.bone).game_mtl_idx!=t.material||!body->OXRMP_NoCombatCallbacks())return {};
        return Current{body,entity};
    }
    // Actual canonical world membership witness lives only on the owner
    // stack (not in the receipt, never used after the source frame). No
    // arbitrary scripted creature, story group, attached loot, or raw killer.
    struct DeathPlan {
        std::uint16_t group=UINT16_MAX;
        std::uintptr_t group_incarnation{};
        std::vector<std::pair<std::uint16_t,std::uintptr_t>> roster; // pre-write exact group membership
        GameGraph::_GRAPH_ID vertex{};
        managed_guest_attribution::NativeDeath time{};
    };
    static bool death_world(const Current& now,const DeathPlan& p,bool complete){
        const auto owner=campaign_native::HostAgentSource::bind(*g_actor);if(!owner)return false;
        auto* game=dynamic_cast<game_sv_Single*>(owner->host.GetGameState());
        if(!game||!game->custom_sls_default()||&game->alife()!=&owner->sim)return false;
        if(!now.body||!now.entity||!mutant_species::terminal(*now.body)||typeid(*now.entity)!=typeid(CSE_ALifeMonsterBase)||
           now.entity->m_tClassID!=now.body->GetClassId()||
           !now.entity->m_bDirectControl||now.entity->m_tGraphID!=p.vertex||!now.entity->children.empty()||
           now.entity->ID_Parent!=UINT16_MAX||now.body->H_Parent()||
           now.body->g_Team()!=now.entity->s_team||now.body->g_Squad()!=now.entity->s_squad||now.body->g_Group()!=now.entity->s_group||
           now.entity->m_group_id!=(complete?UINT16_MAX:p.group)||!owner->owns(*now.body,false)||
           owner->sim.objects().object(now.entity->ID,true)!=now.entity||!owner->graph.valid_vertex_id(p.vertex))return false;
        const auto* actor=owner->sim.graph().actor();if(!actor||actor->ID!=g_actor->ID())return false;
        const auto& level=owner->sim.graph().level();
        if(owner->graph.vertex(p.vertex)->level_id()!=level.level_id()||
           level.object(now.entity->ID,true)!=((complete||p.group==UINT16_MAX)?now.entity:nullptr))return false;
        if(p.group==UINT16_MAX)return !p.group_incarnation&&p.roster.empty();
        const auto& groups=owner->sim.groups().objects();const auto group=groups.find(p.group);
        if(group==groups.end()||!group->second||address(group->second)!=p.group_incarnation||
           typeid(*group->second)!=typeid(CSE_ALifeOnlineOfflineGroup)||
           group->second->ID!=p.group||!group->second->m_bALifeControl||!group->second->m_bOnline||
           group->second->m_story_id!=INVALID_STORY_ID||group->second->m_spawn_story_id!=INVALID_SPAWN_STORY_ID||
           owner->sim.objects().object(p.group,true)!=group->second||p.roster.empty())return false;
        const auto& members=group->second->squad_members();const auto member=members.find(now.entity->ID);
        if(complete?members.size()!=p.roster.size()-1||member!=members.end():
            members.size()!=p.roster.size()||member==members.end()||member->second!=now.entity)return false;
        for(const auto& row:p.roster){
            if(complete&&row.first==now.entity->ID)continue;
            const auto prior=members.find(row.first);
            if(prior==members.end()||!prior->second||address(prior->second)!=row.second||prior->second->ID!=row.first||
               prior->second->m_group_id!=p.group||owner->sim.objects().object(row.first,true)!=prior->second)return false;
        }
        return true;
    }
    static std::optional<DeathPlan> death_preflight(const Current& now){
        if(!now.body||!now.entity||!mutant_species::terminal(*now.body)||!now.body->OXRMP_ManagedFatalReady()||now.entity->m_game_death_time||
           typeid(*now.entity)!=typeid(CSE_ALifeMonsterBase)||now.entity->m_tClassID!=now.body->GetClassId()||
           now.entity->m_tSpawnID==UINT16_MAX||now.entity->get_killer_id()!=UINT16_MAX||
           !now.entity->children.empty()||!now.entity->g_Alive())return {};
        const auto owner=campaign_native::HostAgentSource::bind(*g_actor);if(!owner)return {};
        DeathPlan p{};p.group=now.entity->m_group_id;p.vertex=now.entity->m_tGraphID;
        p.time={owner->sim.time_manager().game_time(),Device.dwTimeGlobal};
        if(!p.time.valid())return {};
        if(p.group!=UINT16_MAX){
            const auto& groups=owner->sim.groups().objects();const auto group=groups.find(p.group);
            if(group==groups.end()||!group->second)return {};
            p.group_incarnation=address(group->second);const auto& members=group->second->squad_members();
            if(members.empty()||members.size()>256)return {};
            p.roster.reserve(members.size());
            for(const auto& row:members){if(!row.second)return {};p.roster.emplace_back(row.first,address(row.second));}
        }
        return death_world(now,p,false)?std::optional<DeathPlan>(p):std::nullopt;
    }
    static bool death_observed(const Current& now,const DeathPlan& p){
        return p.time.valid()&&now.body->OXRMP_ManagedFatalObserved()&&now.body->GetLevelDeathTime()==p.time.level_time&&
            now.body->GetGameDeathTime()==p.time.game_time&&now.body->GetfHealth()==-1.f&&
            now.entity->get_health()==-1.f&&now.entity->get_killer_id()==UINT16_MAX&&
            now.entity->m_game_death_time==p.time.game_time&&death_world(now,p,true);
    }
    // Actual target lineage/stock identity for both independent native
    // transaction domains. The caller has freshly reborrowed Current.
    static std::optional<managed_guest_attribution::Target> target_stamp(const MutantImpact& i,const Current& now){
        const auto& t=i.target_;const auto& source=t.source;
        if(!now.body||!now.entity||now.entity->m_tSpawnID==UINT16_MAX)return {};
        managed_guest_attribution::Target target{source.epoch,campaign_native::state().level,private_route_native::scene_serial(&Level()),
            managed_scripted_emission::native_load_serial(),t.incarnation,section_id(now.body->cNameSect().c_str()),t.world,t.frame,now.entity->m_tSpawnID,t.kind,t.destroy_revision};
        return target.valid()?std::optional<managed_guest_attribution::Target>(target):std::nullopt;
    }
    // Both the immediate gear-coupled hit and the already-paid flight
    // have entered the exact ledger mutation and performed the original
    // stock local fatal condition/body first. Complete the SAME actual
    // canonical simulator death and reborrow all required corpse facts.
    static bool complete_native_death(MutantImpact& i,const DeathPlan& death){
        const auto local=current(i,Phase::local_dead);
        if(!local||!death_world(*local,death,false)||local->body->GetLevelDeathTime()!=death.time.level_time||
           local->body->GetGameDeathTime()!=death.time.game_time)return false;
        // Exact stock CSE_ALifeCreatureAbstract::on_death ignores the
        // killer argument, stamps native game time and health=-1; stock
        // simulator on_death then unregisters the exact group member.
        // No game_sv generic killer path or Lua quest callback here.
        auto* game=dynamic_cast<game_sv_Single*>(Level().Server->GetGameState());
        if(!game||!game->custom_sls_default()||&game->alife()!=ai().get_alife())return false;
        game->alife().on_death(local->entity,nullptr);
        const auto corpse=current(i,Phase::corpse);
        return corpse&&death_observed(*corpse,death);
    }
    static std::optional<managed_projectile::MutantCondition> prepare(MutantImpact& i){
        if(i.attempted_)return {};const auto now=current(i);if(!now||now->body->GetfHealth()!=i.target_.health)return {};
        managed_projectile::MutantCondition plan{};
        if(!now->body->OXRMP_PlanGuestCondition(i.actual_,plan)||(plan.terminal()&&!death_preflight(*now)))return {};
        return plan;
    }
    #include "managed_guest_flight_target.inc"
    struct AttributionStamp {managed_guest_attribution::Source source;managed_guest_attribution::Target target;};
    static std::optional<managed_guest_attribution::NativeDeathWitness> death_receipt(const MutantImpact& i,const DeathPlan& death,const AttributionStamp& stamp){
        using managed_guest_attribution::SourceDomain;
        const auto corpse=current(i,Phase::corpse);
        if(!corpse||!death_observed(*corpse,death)||!stamp.source.valid()||!stamp.target.valid()||
           stamp.source.serial!=i.serial_||!stamp.source.transaction.same(i.transaction_)||
           !stamp.source.role.same(i.target_.source.role)||!stamp.source.child.same(i.target_.source.child))return {};
        const auto actual=target_stamp(i,*corpse);
        if(!actual||!(*actual==stamp.target))return {};
        // Sealing a death witness is itself tied to the still-live exact
        // source transaction, never just a matching native corpse.
        if(stamp.source.domain==SourceDomain::flight){
            if(!Level().BulletManager().OXRMP_ManagedFlightAttributionCurrent(stamp.source))return {};
        }else if(stamp.source.domain!=SourceDomain::gear||
                 !guest_transaction_current(i.target_.source,stamp.source.transaction))return {};
        return managed_guest_attribution::NativeDeathWitness(
            {corpse->body->GetGameDeathTime(),corpse->body->GetLevelDeathTime()},stamp.source,stamp.target);
    }
    static std::optional<AttributionStamp> attribution_stamp(const MutantImpact& i,const observer_control::Lease& lease,const Current& now,const lifetime::Mark& tx){
        const auto& t=i.target_;const auto& source=t.source;
        if(!lease.alive()||lease.session()!=source.epoch||lease.world()!=t.world||!i.transaction_.same(tx)||!guest_transaction_current(source,tx)||now.entity->m_tSpawnID==UINT16_MAX)return {};
        managed_guest_attribution::Source src{lease.body_lifetime(),source.role,source.child,i.serial_,tx};
        const auto target=target_stamp(i,now);
        return src.valid()&&target?std::optional<AttributionStamp>(AttributionStamp{src,*target}):std::nullopt;
    }
    static std::optional<managed_guest_attribution::Attempt> reserve(MutantImpact& i,const personal::Binding& member,
            const observer_control::Lease& lease,const managed_projectile::MutantCondition& expected,const lifetime::Mark& tx){
        const auto plan=prepare(i);const auto now=current(i);
        if(!plan||!plan->same(expected)||!now)return {};
        const auto stamp=attribution_stamp(i,lease,*now,tx);
        return stamp?party_rollback::managed_attribution_begin(member,lease,stamp->source,stamp->target,expected.before_health):std::nullopt;
    }
    // Real caller must hold the matching stable attribution reservation.
    // Do not finalize it here: actual PM settlement must also succeed and
    // exact source and target must be reborrowed before the final receipt.
    static managed_projectile::MutantCommit apply(MutantImpact& i,const managed_projectile::MutantCondition& expected,
            const personal::Binding& member,const observer_control::Lease& lease,managed_guest_attribution::Attempt& attribution,const lifetime::Mark& tx,
            std::optional<DeathPlan>* terminal=nullptr){
        using MC=managed_projectile::MutantCommit;
        if(i.attempted_)return MC::denied;
        const auto before=prepare(i);if(!before||!before->same(expected))return MC::denied;
        const auto now=current(i);if(!now||now->body->GetfHealth()!=expected.before_health)return MC::denied;
        if(terminal)terminal->reset();
        auto death=expected.terminal()&&terminal?death_preflight(*now):std::nullopt;
        if(expected.terminal()&&!death)return MC::denied; // no terminal mutation without exact native corpse plan
        const auto stamp=attribution_stamp(i,lease,*now,tx);
        if(!stamp||!managed_guest_attribution::ledger().enter_native_mutation(attribution,member,stamp->source,stamp->target,expected.before_health))return MC::denied;
        i.attempted_=true;
        const auto result=now->body->OXRMP_CommitGuestCondition(i.actual_,expected);
        if(result!=MC::applied){party_rollback::managed_attribution_fault(attribution);return MC::fault;}
        if(death){
            if(!complete_native_death(i,*death)){
                party_rollback::managed_attribution_fault(attribution);return MC::fault;
            }
            *terminal=std::move(death);return MC::applied;
        }
        now->entity->set_health(now->body->GetfHealth());
        if(!now->body->g_Alive()||now->body->GetfHealth()!=expected.after_health||now->entity->get_health()!=expected.after_health||now->entity->get_killer_id()!=UINT16_MAX){
            party_rollback::managed_attribution_fault(attribution);return MC::fault;
        }
        return MC::applied; // ledger still pending until actual stock PM settlement
    }
};
#include "managed_guest_discharge_native.inc"
#include "managed_guest_flight_contact.inc"
#endif
bool resolve_guest_flight_contact(GuestFlightContact& contact) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return FlightTargetReceiver::resolve(contact);
#else
    (void)contact;return false;
#endif
}
DischargeOutcome execute_guest_discharge(const managed_projectile::GuestBirth& source,const SBullet& bullet,const personal::Binding& member,
    const observer_control::Lease& lease,const lifetime::Mark& tx,std::uint32_t wear_before,std::uint32_t wear_after,std::uint8_t rounds,
    bool allow_flight,const DischargeCurrent& current,const DischargeSettle& settle) noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return GuestDischargeReceiver::execute(source,bullet,member,lease,tx,wear_before,wear_after,rounds,allow_flight,current,settle);
#else
    (void)source;(void)bullet;(void)member;(void)lease;(void)tx;(void)wear_before;(void)wear_after;(void)rounds;(void)allow_flight;(void)current;(void)settle;return {};
#endif
}
std::optional<managed_projectile::GuestTargetProbe> probe_guest_target(const managed_projectile::GuestBirth& source,const SBullet& draft) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{const auto first=guest_target_once(source,draft);if(!first)return {};const auto second=guest_target_once(source,draft);return second&&first->same(*second)?second:std::nullopt;}catch(...){return {};}
#else
    (void)source;(void)draft;return {};
#endif
}
void clear() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    hints.clear();
#endif
}
void stock_destroyed() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    auto old=destroy_revision.load(std::memory_order_relaxed);
    while(old!=UINT64_MAX&&!destroy_revision.compare_exchange_weak(old,old+1,std::memory_order_relaxed)){}
#endif
}
void refresh_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    clear();try{
        if(!allowed_world()){guest_probe.reset();return;}
        const auto now=Clock::now();const auto epoch=native::connection_epoch();const auto scene=address(g_pGameLevel);
        // Bounded diagnostics only: discard the actual detached SBullet
        // immediately, no projectile world admission or cached shot grant.
        if(!guest_probe||guest_probe->epoch!=epoch||guest_probe->scene!=scene||now<guest_probe->at||now-guest_probe->at>=std::chrono::milliseconds(250)){
            bool target=false;const bool ready=native_guest_host_runtime::probe_managed_stock_projectile(&target);
            if(!guest_probe||guest_probe->epoch!=epoch||guest_probe->scene!=scene||guest_probe->ready!=ready)
                Msg("OXRMP managed PM: actual stock projectile source %s (world discharge not admitted)",ready?"current":"unavailable");
            if(!guest_probe||guest_probe->epoch!=epoch||guest_probe->scene!=scene||guest_probe->target!=target)
                Msg("OXRMP managed PM: actual first stock trajectory target %s (no hit authority)",target?"current":"unavailable");
            guest_probe=GuestProbe{epoch,scene,now,ready,target};
        }
        std::vector<Frame> observed;bool malformed=false;
        const bool current=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){
            if(observed.size()>=bootstrap::max_managed_guests||!solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||!guest.g_Alive()||!pose.body.health||guest.ID()!=pose.id||entity.ID!=pose.id||
               &guest==g_actor||guest.spatial.node_ptr||Level().Objects.net_Find(guest.ID())||!guest.Visual()){malformed=true;return;}
            auto* ccf=dynamic_cast<CCF_Skeleton*>(guest.GetCForm());if(!ccf||ccf->Owner()!=static_cast<const IGameObject*>(&guest)||!smart_cast<IKinematics*>(guest.Visual())){malformed=true;return;}
            // Every exact physical body participates in nearest contact even
            // if its own condition receiver is currently unavailable.
            ccf->OXRMP_RefreshManagedProjectile(pose.birth,solved.step,Device.dwFrame);
            observed.push_back(Frame{pose,native::connection_epoch(),solved.step,Device.dwFrame,address(g_pGameLevel),Clock::now()});
        });
        if(current&&!malformed&&!observed.empty())hints=std::move(observed);
    }catch(...){clear();}
#endif
}
bool synchronous_owner_frame() noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{return current_hint(true);}catch(...){return false;}
#else
    return false;
#endif
}
bool block_private_discharge(std::uint16_t sender,std::uint16_t weapon) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    // Never let a current private actor or private native CSE child ID take
    // the stock AddBullet/GE_HIT route. The generic server hit path rejects
    // those rows; ordinary NPC/actor0 projectiles remain unchanged. No
    // public net_Find exposure, alias to actor0 or delayed guest pointer.
    if(!g_pGameLevel||!Level().Server)return false;
    auto* server=Level().Server;
    const auto blocked=[&](u16 id){return id!=UINT16_MAX&&
        (Level().Objects.OXRMP_IsHostParticipantID(id)||native_guest_lifecycle::engine_exclude_connect(server,id,server->ID_to_entity(id)));};
    return blocked(sender)||blocked(weapon);
#else
    (void)sender;(void)weapon;return false;
#endif
}
void born(SBullet& bullet) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{observe_stock_shot(bullet);}catch(...){} // independent readback; never blocks stock projectile or hit stamp
    try{if(const auto source=stock_source(bullet))bullet.oxrmp_birth=source->birth;}catch(...){}
#else
    (void)bullet;
#endif
}
std::optional<Candidate> probe(const SBullet& bullet,const collide::ray_defs& ray,float stock_parent_ignore) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    try{
        if(!current_hint(true)||!bullet.oxrmp_birth.valid())return {};
        const auto source=stock_source(bullet);if(!source||!(source->birth==bullet.oxrmp_birth))return {};
        const auto selected=select_private_contact(ray);if(!selected)return {};
        bool ready=false;
        const bool current=native_guest_host_runtime::with_managed_projectile_member(selected->lease,[&](auto& registry,const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            std::optional<Candidate> hit;
            ready=lease.same_lifetime(selected->lease)&&target_current(guest,entity,pose,solved,selected->frame)&&
                geometry(guest,ray,pose,solved,selected->frame,hit)&&hit&&same_candidate(*hit,selected->hit)&&
                registry.managed_projectile_ready(guest,pose,solved.step);
        });
        if(!current||!ready||!current_hint(true))return {};
        const auto live=stock_source(bullet);if(!live||!(live->birth==source->birth))return {};
        // Exact nearest public occlusion is checked in hit_impl immediately
        // before the stock probability/impact call.
        (void)stock_parent_ignore;return selected->hit;
    }catch(...){return {};}
#else
    (void)bullet;(void)ray;(void)stock_parent_ignore;return {};
#endif
}
bool hit_impl(const SBullet& bullet,const collide::ray_defs& ray,const Candidate& candidate,float stock_parent_ignore,
    void* context,ImpactCallback stock_hit) noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool recorded=false;try{
        if(!current_hint(true)||!context||!stock_hit||collision_serial==UINT64_MAX)return false;
        const auto source=stock_source(bullet);if(!source||!(source->birth==bullet.oxrmp_birth))return false;
        const auto selected=select_private_contact(ray);
        if(!selected||!same_candidate(candidate,selected->hit))return false;
        const auto before=stock_source(bullet);
        if(!before||!(before->birth==source->birth)||!nearest(bullet,ray,candidate,*before,stock_parent_ignore))return false;
        (void)native_guest_host_runtime::with_managed_projectile_member(selected->lease,[&](auto& registry,const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!lease.same_lifetime(selected->lease)||!target_current(guest,entity,pose,solved,selected->frame)||!registry.managed_projectile_ready(guest,pose,solved.step))return;
            std::optional<Candidate> actual;
            if(!geometry(guest,ray,pose,solved,selected->frame,actual)||!actual||!same_candidate(candidate,*actual))return;
            collide::rq_result result{};result.set(const_cast<CActor*>(&guest),actual->range,actual->bone);
            const auto impact=stock_hit(context,result,actual->material);if(!impact||!std::isfinite(impact->power)||impact->power<=0.f||!std::isfinite(impact->ap)||impact->ap<0.f||!_valid(impact->direction))return;
            const auto live=stock_source(bullet);if(!live||!(live->birth==source->birth))return;
            // Actual native ObjectHit result from an existing stock projectile.
            // Queue exactly the selected body's typed stock condition; never
            // another role or an arbitrary stock Actor::Hit event.
            recorded=registry.record_managed_projectile(guest,pose,solved.step,++collision_serial,*live->npc,*live->weapon,
                actual->bone,actual->material,impact->power,impact->ap,impact->direction);
        });
    }catch(...){}
    // Once the owner acknowledged the receipt, never replay the ordinary
    // projectile on an error in the read-only post-check.
    return recorded;
#else
    (void)bullet;(void)ray;(void)candidate;(void)stock_parent_ignore;(void)context;(void)stock_hit;return false;
#endif
}
}
