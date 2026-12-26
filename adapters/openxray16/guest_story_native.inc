// Included once in optional matched actor_communication.cpp. Never called by
// Prepared/observer admission; no stock story mutation or actor replacement.
#include "guest_story_native.hpp"
#include "campaign_world.hpp"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
#include "CharacterPhysicsSupport.h"
#include "managed_relation_native.hpp"
#include "PHMovementControl.h"
#include "ActorCondition.h"
#include "xrPhysics/IPHWorld.h"
extern ENGINE_API bool g_bRendering;
#endif
namespace oxrmp::guest_story::native {
namespace {
Book& book(){static Book value;return value;}
// One genuine provisioning/controller/contact evidence per exact Book
// ticket. A role replacement or foreign ticket cannot inherit a proof.
struct ProofRecord{Book::Ticket ticket;ManagedEvidence proof;};
struct ProofSlot{bool reserved=false;std::optional<ProofRecord> record;};
std::array<ProofSlot,bootstrap::max_managed_guests>& managed_proofs(){static std::array<ProofSlot,bootstrap::max_managed_guests> value;return value;}
std::mutex& proof_lock(){static std::mutex value;return value;}
struct ProofReservation final{
    ProofSlot* slot=nullptr;
    ProofReservation(){
        std::lock_guard<std::mutex> lock(proof_lock());
        for(auto& row:managed_proofs())if(!row.reserved&&!row.record){row.reserved=true;slot=&row;break;}
    }
    ProofReservation(const ProofReservation&)=delete;ProofReservation& operator=(const ProofReservation&)=delete;
    ~ProofReservation(){if(slot){std::lock_guard<std::mutex> lock(proof_lock());slot->reserved=false;}}
    void remember(const Book::Ticket& ticket,ManagedEvidence proof){
        std::lock_guard<std::mutex> lock(proof_lock());
        slot->record.emplace(ProofRecord{ticket,std::move(proof)});
    }
};
std::optional<ManagedEvidence> proof_for(const Book::Ticket& ticket){
    std::lock_guard<std::mutex> lock(proof_lock());
    for(const auto& row:managed_proofs())if(row.record&&row.record->ticket.same_claim_id(ticket))return row.record->proof;
    return {};
}
void erase_proof(const Book::Ticket& ticket){
    std::lock_guard<std::mutex> lock(proof_lock());
    for(auto& row:managed_proofs())if(row.record&&row.record->ticket.same_claim_id(ticket)){row.record.reset();return;}
}
// Do not cache actual engine pointers across callbacks. Protected IGameObject
// is compared to the exact private map pointer BEFORE dereferencing it.
std::optional<HostActorView> registered_managed(const Scope& s){
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    if(!valid(s)||s.role!=Role::managed_host_participant||!s.managed||!g_pGameLevel||s.scene!=&Level()||!Level().name().c_str()||
       s.profile.adapter!=std::string("openxray16:")+Level().name().c_str()||!Level().bReady||!Level().game||!Level().Server||!g_ai_space||
       !g_actor||g_actor->ID()!=0||g_actor->getDestroy()||!g_actor->getReady()||Level().CurrentControlEntity()!=g_actor||Level().Objects.net_Find(0)!=g_actor)return {};
    auto* row=static_cast<IGameObject*>(const_cast<void*>(s.managed->row));
    if(!row||!Level().Objects.OXRMP_IsHostParticipantID(s.native_actor)||!Level().Objects.OXRMP_ExactHostParticipant(row)||Level().Objects.net_Find(s.native_actor))return {};
    auto* actor=smart_cast<CActor*>(row);
    if(!actor||actor!=s.actor||actor==g_actor||static_cast<CGameObject*>(actor)!=s.object||actor->ID()!=s.native_actor||actor->getDestroy()||
       actor->getReady()||actor->is_spawned()||actor->Local()||actor->processing_enabled()||!actor->g_Alive()||actor->H_Parent()||
       Level().CurrentControlEntity()==actor||Level().CurrentEntity()==actor||Level().CurrentViewEntity()==actor)return {};
    auto* owner=smart_cast<CInventoryOwner*>(actor);
    if(!owner||owner!=s.info_owner||&owner->inventory()!=s.inventory||owner->inventory().GetOwner()!=owner||&owner->inventory()==&g_actor->inventory())return {};
    auto* sim=ai().get_alife();if(!sim||!sim->initialized()||!(campaign_world::capture()==s.world))return {};
    auto& server=*Level().Server;auto* story=sim->graph().actor();auto* local=server.GetServerClient();
    if(!story||story->ID!=0||server.ID_to_entity(0)!=story||sim->objects().object(0,true)!=story||!local||!local->flags.bLocal||!local->flags.bConnected||
       story->owner!=local||story->owner->owner!=story||server.ID_to_client(local->ID)!=local||!story->can_save()||!story->m_bALifeControl||
       !story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER))return {};
    auto* entity=dynamic_cast<CSE_ALifeCreatureActor*>(server.ID_to_entity(s.native_actor));ClientID id;id.set(s.native_client);
    auto* client=server.ID_to_client(id);
    if(!entity||entity==story||entity->ID!=s.native_actor||!client||client==local||client!=s.native_owner||entity->owner!=client||client->owner!=entity||
       client->server!=&server||client->flags.bLocal||client->flags.bConnected||client->net_Ready||client->net_Accepted||client->net_PassUpdates||
       entity->m_bALifeControl||entity->can_save()||entity->s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)||
       entity->ID_Parent!=UINT16_MAX||sim->objects().object(s.native_actor,true))return {};
    return HostActorView{s,actor,owner,entity,client,&Level()};
#else
    (void)s;return {}; // Never synthesize a managed role in the ordinary kit.
#endif
}
bool active_managed_body(const Scope& s){
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    const auto host=registered_managed(s);if(!host||Device.Paused())return false;
    auto* actor=host->actor;auto* support=actor->character_physics_support();auto* movement=support?support->movement():nullptr;
    auto* body=movement?movement->PHCharacter():nullptr;u64 step{};
    return !g_bRendering&&movement&&body&&movement->ParentObject()==static_cast<IGameObject*>(actor)&&!movement->PHCapture()&&
        actor->conditions().OXRMP_MotionConditionLoaded(actor)&&oxrmp_active_guest_motion_body(&host->level->ObjectSpace,&host->level->Objects,body,actor,step);
#else
    (void)s;return false;
#endif
}
enum class Access{provision,motion,actions};
bool managed_controller(const Book::Ticket& ticket,const Scope& s,const Book::Witness& actual,Access mode){
    // Copy evidence; callbacks may synchronously tear down the native owner
    // and clear its static slot. Weak marks and native registration are
    // revalidated after every callback on the same thread.
    const auto selected=proof_for(ticket);
    if(!selected||!same_owner_scope(selected->scope(),s)||!registered_managed(s)||!actual)return false;
    const auto& proof=*selected;
    if(!active_managed_body(s)||!proof.controller(s)||!actual(s)||!active_managed_body(s))return false;
    const bool allowed=mode==Access::actions?proof.admitted(s):mode==Access::motion?proof.motion(s):proof.controller(s);
    if(!allowed||!active_managed_body(s))return false;
    const auto latest=proof_for(ticket);const auto current=book().current(ticket);
    return latest&&current&&same_owner_scope(latest->scope(),s)&&same_owner_scope(*current,s);
}
bool registered(const Scope& s){
    if(s.role==Role::managed_host_participant)return false; // separate actual owner path
    if(!live(s)||!g_pGameLevel||s.scene!=&Level()||!Level().name().c_str()||
       s.profile.adapter!=std::string("openxray16:")+Level().name().c_str()||!Level().bReady||!Level().game)return false;
    auto* actor=smart_cast<CActor*>(Level().Objects.net_Find(s.native_actor));
    if(!actor||!actor->getReady()||actor->getDestroy()||!actor->g_Alive()||s.actor!=actor||s.object!=static_cast<CGameObject*>(actor)||
       actor->ID()!=s.native_actor)return false;
    auto* owner=smart_cast<CInventoryOwner*>(actor);
    if(!owner||s.info_owner!=owner||s.inventory!=&owner->inventory()||owner->inventory().GetOwner()!=owner)return false;
    if(s.role==Role::local_frontend){
        // Client's actual Game ID / local player, current control and view,
        // registered independent actor and inventory, never actor0 or ALife.
        auto& game=*Level().game;
        if(Level().Server||!g_ai_space||ai().get_alife()||g_actor!=actor||Level().CurrentControlEntity()!=actor||
           Level().CurrentViewEntity()!=actor||!game.local_player||game.local_player!=s.native_owner||
           game.local_svdpnid.value()!=s.native_client||game.local_player->GameID!=s.native_actor)return false;
        const auto player=game.players.find(game.local_svdpnid);
        return player!=game.players.end()&&player->second==game.local_player;
    }
    if(s.role!=Role::host_participant||!Level().Server||!g_ai_space||!g_actor||g_actor==actor||g_actor->ID()!=0||
       Level().CurrentControlEntity()!=g_actor||Level().Objects.net_Find(0)!=g_actor||g_actor->getDestroy()||!g_actor->getReady())return false;
    auto* sim=ai().get_alife();if(!sim||!(campaign_world::capture()==s.world))return false;
    auto& server=*Level().Server;auto* story=sim->graph().actor();auto* companion=dynamic_cast<CSE_ALifeCreatureActor*>(server.ID_to_entity(s.native_actor));
    if(!story||story->ID!=0||server.ID_to_entity(0)!=story||sim->objects().object(0,true)!=story||!story->owner||story->owner->owner!=story||
       server.ID_to_client(story->owner->ID)!=story->owner||!companion||typeid(*companion)!=typeid(CSE_ALifeCreatureActor)||
       companion==story||companion->ID!=s.native_actor||sim->objects().object(s.native_actor,true)||companion->m_bALifeControl||
       !companion->owner||companion->owner==story->owner||companion->owner!=s.native_owner||companion->owner->owner!=companion||
       companion->owner->ID.value()!=s.native_client||!companion->owner->flags.bConnected||
       server.ID_to_client(companion->owner->ID)!=companion->owner)return false;
    return true;
}
bool detached(const Scope& s){
    // Native lifetime owner must retire actor_fence AND clear stock registry,
    // view/control. A reused ID/address or uncleared global actor never thaws.
    if(s.actor_life.alive()||g_actor==s.actor)return false;
    if(!g_pGameLevel||s.scene!=&Level())return !s.scene_life.alive();
    if(s.role==Role::managed_host_participant){
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        // Ordinary lookup intentionally hides this row; it must really be
        // erased. An ID reused by any native object refuses release.
        if(Level().Objects.OXRMP_IsHostParticipantID(s.native_actor)||Level().Objects.net_Find(s.native_actor))return false;
#else
        return false;
#endif
    }else if(smart_cast<CGameObject*>(Level().Objects.net_Find(s.native_actor))==s.object)return false;
    return smart_cast<CActor*>(Level().CurrentControlEntity())!=s.actor&&smart_cast<CActor*>(Level().CurrentViewEntity())!=s.actor;
}
}
std::optional<Book::Ticket> claim_managed(ManagedEvidence proof)noexcept{
    static_assert(std::is_nothrow_move_constructible_v<ManagedEvidence>);
    try{
        const auto scope=proof.scope();if(!registered_managed(scope))return {};
        ProofReservation reservation;if(!reservation.slot)return {};
        // This is deny-only, before activating the real native body. It is
        // NOT verified_scope for actions. Only actual managed host resources
        // from the private Registry can ever install the exclusion.
        auto t=book().install(scope,[&](const Scope& exact){return registered_managed(exact)&&proof.provisioned(exact)&&registered_managed(exact);});
        if(t)reservation.remember(*t,std::move(proof));
        return t;
    }catch(...){return {};}
}
std::optional<Book::Ticket> claim(Scope s,const Book::Witness& admission_current)noexcept{
    if(s.role==Role::managed_host_participant)return {}; // cannot use the ordinary verifier as a managed claim
    try{return book().install(std::move(s),[&](const Scope& exact){return registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return {};}
}
std::optional<Scope> verified_managed_controller_scope(const Book::Ticket& ticket,const Book::Witness& current)noexcept{
    try{return book().verified(ticket,[&](const Scope& exact){return exact.role==Role::managed_host_participant&&managed_controller(ticket,exact,current,Access::provision);});}catch(...){return {};}
}
std::optional<Scope> verified_managed_motion_scope(const Book::Ticket& ticket,const Book::Witness& current)noexcept{
    try{return book().verified(ticket,[&](const Scope& exact){return exact.role==Role::managed_host_participant&&managed_controller(ticket,exact,current,Access::motion);});}catch(...){return {};}
}
std::optional<Scope> verified_scope(const Book::Ticket& ticket,const Book::Witness& admission_current)noexcept{
    try{return book().verified(ticket,[&](const Scope& exact){return exact.role==Role::managed_host_participant?managed_controller(ticket,exact,admission_current,Access::actions):
        registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return {};}
}
std::optional<HostActorView> verified_host_actor(const Book::Ticket& ticket,const Book::Witness& admission_current)noexcept{
    try{
        const auto s=verified_scope(ticket,admission_current);if(!s||!host_role(*s))return {};
        if(s->role==Role::managed_host_participant)return registered_managed(*s);
        if(!registered(*s))return {};
        auto* actor=smart_cast<CActor*>(Level().Objects.net_Find(s->native_actor));auto* owner=smart_cast<CInventoryOwner*>(actor);
        auto* entity=dynamic_cast<CSE_ALifeCreatureActor*>(Level().Server->ID_to_entity(s->native_actor));
        if(!actor||!owner||!entity||!entity->owner)return {};
        return HostActorView{*s,actor,owner,entity,entity->owner,&Level()};
    }catch(...){return {};}
}
std::optional<HostActorView> verified_managed_dialogue_contact(const Book::Ticket& ticket,const Book::Witness& current)noexcept{
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
    try{
        const auto scope=verified_managed_motion_scope(ticket,current);if(!scope)return {};
        auto host=registered_managed(*scope);if(!host||!host->actor||!host->entity)return {};
        const auto seed=managed_relation::source(*host->entity);
        return seed&&managed_relation::matches(*host->actor,*seed)?host:std::nullopt;
    }catch(...){return {};}
#else
    (void)ticket;(void)current;return {};
#endif
}
bool enter(const Book::Ticket& ticket,const Book::Witness& admission_current)noexcept{
    try{return book().enter(ticket,[&](const Scope& exact){return exact.role==Role::managed_host_participant?managed_controller(ticket,exact,admission_current,Access::actions):
        registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return false;}
}
void leave(const Book::Ticket& ticket)noexcept{book().leave(ticket);}
bool release(const Book::Ticket& ticket)noexcept{try{
    const auto s=book().current(ticket);if(!s||!book().release(ticket,&detached))return false;
    if(s->role==Role::managed_host_participant)erase_proof(ticket);
    return true;
}catch(...){return false;}}
bool active()noexcept{return book().active();}
bool blocked_object(const CGameObject* object)noexcept{return book().blocked_object(object);}
bool blocked_owner(const CInventoryOwner* owner)noexcept{return book().blocked_owner(owner);}
}
