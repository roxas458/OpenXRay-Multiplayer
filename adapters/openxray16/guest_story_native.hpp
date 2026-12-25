#pragma once
#include "guest_story_scope.hpp"
class CGameObject;
class CInventoryOwner;
class CActor;class CSE_ALifeCreatureActor;class xrClientData;class CLevel;
namespace oxrmp::native_guest{class Registry;}
namespace oxrmp::guest_story::native {
// A distinct managed role has private actual native owner evidence. No
// arbitrary caller can mint it or substitute a wire Ready/OV4 receipt.
class ManagedEvidence final {
    friend class ::oxrmp::native_guest::Registry;
    Scope scope_;lifetime::Mark role_,controller_;const std::thread::id thread_;
    Book::Witness owner_,body_,action_,motion_;
    ManagedEvidence(Scope s,lifetime::Mark role,lifetime::Mark controller,Book::Witness owner,Book::Witness body,Book::Witness action,Book::Witness motion={})
        :scope_(std::move(s)),role_(role),controller_(controller),thread_(std::this_thread::get_id()),owner_(std::move(owner)),body_(std::move(body)),action_(std::move(action)),motion_(std::move(motion)){}
    bool anchored(const Scope& s)const noexcept{
        if(thread_!=std::this_thread::get_id()||s.role!=Role::managed_host_participant||!valid(s)||!same_owner_scope(scope_,s)||
           !role_.alive()||!controller_.alive()||role_.same(controller_))return false;
        for(const auto& mark:{s.scene_life,s.actor_life,s.owner_life,s.lease_life})if(role_.same(mark)||controller_.same(mark))return false;
        return true;
    }
public:
    const Scope& scope()const noexcept{return scope_;}
    bool provisioned(const Scope& s)const noexcept{try{return anchored(s)&&owner_&&owner_(s)&&anchored(s);}catch(...){return false;}}
    bool controller(const Scope& s)const noexcept{try{return provisioned(s)&&body_&&body_(s)&&provisioned(s);}catch(...){return false;}}
    // Contact/solver + acknowledged recipient motion is a separate capability.
    // In particular a motion-only role cannot enter the stock story domain.
    bool motion(const Scope& s)const noexcept{try{return controller(s)&&motion_&&motion_(s)&&controller(s);}catch(...){return false;}}
    bool admitted(const Scope& s)const noexcept{try{return controller(s)&&action_&&action_(s)&&controller(s);}catch(...){return false;}}
};
std::optional<Book::Ticket> claim_managed(ManagedEvidence)noexcept;
// Exact actual protected host actor/body/controller owner. Before OV4 ACK
// this is exclusively a provisioning/zero-input/solver observation witness.
std::optional<Scope> verified_managed_controller_scope(const Book::Ticket&,const Book::Witness&)noexcept;
std::optional<Scope> verified_managed_motion_scope(const Book::Ticket&,const Book::Witness&)noexcept;
struct HostActorView{
    Scope scope;CActor* actor{};CInventoryOwner* inventory_owner{};CSE_ALifeCreatureActor* entity{};xrClientData* client{};CLevel* level{};
};
// Revalidate on the owner thread immediately around native use. No lifetime
// extension or raw stock permission: managed path requires genuine ACK/body.
std::optional<HostActorView> verified_host_actor(const Book::Ticket&,const Book::Witness&)noexcept;
// Read-only for typed NPC contact; additionally requires an installed guest
// relation profile and acknowledged moving body. Never used by general
// admission, enter(), inventory mutation, damage or checkpoint ownership.
std::optional<HostActorView> verified_managed_dialogue_contact(const Book::Ticket&,const Book::Witness&)noexcept;
// No active caller. A future admitted owner must independently prove exact
// live campaign/peer/world/lease, then these checks prove the native actor and
// its actual independent registered inventory owner. A detached Prepared
// CActor/CSE, wire Ready or OJ/NPSB cannot satisfy registration.
std::optional<Book::Ticket> claim(Scope,const Book::Witness& admission_current)noexcept;
// Read-only exact active role; rechecks actual native registration around
// the independent admission witness. Not a request to admit or mutate.
std::optional<Scope> verified_scope(const Book::Ticket&,const Book::Witness& admission_current)noexcept;
bool enter(const Book::Ticket&,const Book::Witness& admission_current)noexcept;
void leave(const Book::Ticket&)noexcept;
bool release(const Book::Ticket&)noexcept;
bool active()noexcept;
bool blocked_object(const CGameObject*)noexcept;
bool blocked_owner(const CInventoryOwner*)noexcept;
}
