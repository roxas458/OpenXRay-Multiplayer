#pragma once
#include "oxrmp/native_guest_role.hpp"
#include <cmath>

namespace oxrmp::host_only_rollback {
class Gate;
// Local one-shot evidence, deliberately no wire codec or actor pointer. Once
// consumed, the protected CActor and its role can be retired before QuickLoad.
class ManagedEdge final {
    friend class Gate; friend class ManagedLife;
    bootstrap::BaselineId base_;
    personal::Guid campaign_,player_;
    party_profile::World world_;
    native_guest_role::Scope scope_;
    std::uint64_t role_,step_;
    bool spent_=false;
    ManagedEdge(const bootstrap::BaselineId& b,const personal::Binding& member,party_profile::World world,
                const native_guest_role::Scope& scope,std::uint64_t role,std::uint64_t step)
        :base_(b),campaign_(member.campaign()),player_(member.player()),world_(world),scope_(scope),role_(role),step_(step){}
public:
    ManagedEdge(ManagedEdge&& other)noexcept:base_(other.base_),campaign_(other.campaign_),player_(other.player_),world_(other.world_),
        scope_(other.scope_),role_(other.role_),step_(other.step_),spent_(std::exchange(other.spent_,true)){}
    ManagedEdge(const ManagedEdge&)=delete;
    bool belongs(std::uint64_t epoch,std::uint64_t level,party_profile::World world,
                 std::uint32_t world_epoch,personal::Guid campaign)const noexcept{
        return !spent_&&base_.epoch==epoch&&base_.level==level&&scope_.token.epoch==epoch&&
            world_==world&&scope_.world==world_epoch&&campaign_==campaign;
    }

};
class ManagedLife final {
    friend class Gate;
    struct Alive {
        bootstrap::BaselineId base;
        party_profile::World world;personal::Guid campaign;
        native_guest_role::Scope scope;
        lifetime::Mark role,body;
        std::uint64_t role_id,step;
        std::uint32_t ack;
    };
    std::optional<Alive> last_;
    // Only the already acknowledged native role may retain local clock
    // continuity through a transient missing ACK. This is separate from
    // fresh presence and is never an action, motion, or impact permission.
    struct WoundClock {Alive alive;lifetime::Mark link;};
    std::optional<WoundClock> wound_;
    bool terminal_=false;
public:
    bool observed_positive()const noexcept{return last_&&last_->role.alive()&&last_->body.alive()&&last_->step&&last_->ack;}
    void gap()noexcept{last_.reset();wound_.reset();}
    void ack_gap()noexcept{last_.reset();} // actual owned clock only; hard owner gaps use gap()
    // Called only after the actual durable native wound clock completed on
    // the same still-owned stock body. No peer HP, new ACK or queued damage
    // may create this edge. Both HP samples bracket the synchronous clock.
    std::optional<ManagedEdge> observe_wound_clock(const bootstrap::BaselineId& b,const personal::Binding& member,party_profile::World world,
        const bootstrap::Token& token,std::uint64_t grant,std::uint32_t world_epoch,const native_guest_actor::GameIdentity& identity,
        std::uint64_t role_id,const lifetime::Mark& role,const lifetime::Mark& body,const lifetime::Mark& link,
        std::uint64_t step,bool before_alive,float before,bool after_alive,float after)noexcept{
        if(terminal_||!wound_)return {};
        auto& a=wound_->alive;
        if(!a.role.same(role)||!a.body.same(body)||!wound_->link.same(link)||!(a.base==b)||!(a.world==world)||
           a.campaign!=member.campaign()||a.scope.identity.member!=member.player()||!(a.scope.identity==identity)||
           !(a.scope.token==token)||a.scope.grant!=grant||a.scope.world!=world_epoch||a.role_id!=role_id||step<a.step||
           !before_alive||!std::isfinite(before)||before<=0.f||before>1.f||!std::isfinite(after)||after>1.f||after_alive!=(after>0.f)){
            gap();return {};
        }
        if(after_alive){a.step=step;return {};}
        const bool edge=step>a.step;const auto exact=a.scope;
        gap();terminal_=true;
        if(!edge)return {};
        return ManagedEdge(b,member,world,exact,role_id,step);
    }
    // Called only by the host owner of this individual body. acknowledged is
    // the locally retained exact issued-and-ACKed grant. Neither HP nor native
    // solver step comes from that frame: both are read on the host's CActor.
    std::optional<ManagedEdge> observe(const bootstrap::BaselineId& b,const personal::Binding& member,party_profile::World world,
        const native_guest_role::Scope& exact,std::uint64_t role_id,const lifetime::Mark& role,const lifetime::Mark& body,
        const native_guest_role::Frame& acknowledged,std::uint64_t step,bool actor_alive,float hp,const lifetime::Mark& link={})noexcept{
        if(terminal_)return {};
        if(!role.alive()||!body.alive()||role.same(body)||!world.valid()||!b.generation||!b.level||!b.receipt||
           !checkpoint_size::valid_image(b.byte_count)||b.epoch!=exact.token.epoch||member.player()!=exact.identity.member||
           member.campaign()==personal::Guid{}||!native_guest_role::valid(exact)||
           !native_guest_role::valid(acknowledged)||acknowledged.op!=native_guest_role::Op::acknowledge||
           !native_guest_role::same_owner(exact,acknowledged.scope)||role_id!=acknowledged.solved.role||
           step<acknowledged.solved.step||!std::isfinite(hp)||hp>1.f||actor_alive!=(hp>0.f)){
            gap();return {};
        }
        const bool same=last_&&last_->role.same(role)&&last_->body.same(body)&&last_->base==b&&last_->world==world&&
            last_->campaign==member.campaign()&&native_guest_role::same_owner(last_->scope,exact)&&last_->role_id==role_id&&
            step>=last_->step&&acknowledged.sequence>=last_->ack;
        if(actor_alive){
            last_=Alive{b,world,member.campaign(),exact,role,body,role_id,step,acknowledged.sequence};
            // Live exact lease is additionally required for wound clock
            // continuity. Normal old callers/absence never seed that lane.
            if(link.alive()&&!role.same(link)&&!body.same(link))wound_=WoundClock{*last_,link};
            else wound_.reset();
            return {};
        }
        const bool edge=same;gap();terminal_=true;
        if(!edge)return {};
        return ManagedEdge(b,member,world,exact,role_id,step);
    }
};
}
