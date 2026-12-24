#pragma once
#include "oxrmp/endpoint.hpp"
#include "static_surface_mode.hpp"
#include "dropin_member_binding.hpp"
#include "observer_action_panel.hpp"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string_view>
namespace oxrmp::dropin_menu {class Probe;}
namespace oxrmp::static_surface {
// A successful file check can retain a single exact observation socket for an
// explicitly requested surface validation. This is NOT a gameplay admission.
class Ticket final {
    friend class dropin_menu::Probe;
    std::unique_ptr<Endpoint> socket_;
    bootstrap::Offer offer_;
    lifetime::Mark link_;
    party_profile::World world_;
    std::string level_;
    Profile local_profile_;
    personal::Guid local_campaign_;
    bool control_capability_=false, control_sent_=false, action_capability_=false,native_actor_capability_=false;
    std::optional<personal::Binding> action_binding_;
    std::uint64_t action_grant_{};
    bool actions_revoked_=false,paired_once_=false,game_sent_=false,identity_sent_=false,visual_scene_sent_=false;
    std::chrono::steady_clock::time_point next_binding_check_{},pairing_deadline_{};
    bool grant_current(std::uint64_t expected)const{
        if(!control_sent_||!control_requested()||!expected||!socket_||!link_.alive()||
           !link_.same(socket_->dropin_link_lifetime()))return false;
        const auto view=socket_->observer_control_view(offer_);
        return view&&view->grant_serial==expected&&socket_->has_observer_control(offer_);
    }
    std::optional<personal::Binding> local_binding()const{
        // This profile and campaign are from the locally verified manifest,
        // never the peer's advertised player identity.
        return dropin_member::configured_binding(local_profile_,local_campaign_);
    }
    static bool same_binding(const personal::Binding& a,const personal::Binding& b){
        return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
    }
    bool binding_still_current(){
        if(actions_revoked_||!action_binding_)return false;
        const auto now=local_binding();
        next_binding_check_=std::chrono::steady_clock::now()+std::chrono::seconds(1);
        if(!now||!same_binding(*now,*action_binding_)){actions_revoked_=true;action_binding_.reset();return false;}
        return true;
    }
    Ticket(std::unique_ptr<Endpoint> socket,bootstrap::Offer offer,party_profile::World world,std::string level,bool control,bool actions,bool native_actor,Profile local,personal::Guid campaign):
        socket_(std::move(socket)),offer_(std::move(offer)),link_(socket_->dropin_link_lifetime()),world_(world),level_(std::move(level)),local_profile_(std::move(local)),local_campaign_(campaign),control_capability_(control),action_capability_(actions),native_actor_capability_(native_actor){}
public:
    Ticket(const Ticket&)=delete;Ticket& operator=(const Ticket&)=delete;
    const party_profile::World& world()const{return world_;}
    const std::string& level()const{return level_;}
    bool current(){
        if(!socket_||!link_.alive())return false;
        for(const auto& event:socket_->poll())if(event.kind==Kind::reject)return false;
        auto now=socket_->dropin_offer();
        return now&&socket_->active()&&socket_->dropin_snapshot_complete()&&link_.same(socket_->dropin_link_lifetime())&&bootstrap::same(*now,offer_);
    }
    bool control_capable()const noexcept{return control_capability_;}
    bool native_actor_capable()const noexcept{return native_actor_capability_;}
    // A native descriptor is not a gameplay ID or a spawn request. Expose it
    // only in the same frame as the current, locally re-read confirmed pairing
    // and exact control grant. Actual loaded map proof remains the caller's
    // independent native obligation.
    template<class Visitor>bool visit_native_actor(std::uint64_t expected_grant,Visitor&& inspect){
        if(!native_actor_requested()||!native_actor_capability_||!paired_once_||!current()||
           socket_->ready()||socket_->id()||action_grant_!=expected_grant||
           !grant_current(expected_grant)||!binding_still_current()||
           !socket_->observer_pairing_ready(offer_))return false;
        const auto row=socket_->native_guest_actor_view(offer_,*action_binding_,expected_grant);
        if(!row||!link_.same(socket_->dropin_link_lifetime()))return false;
        inspect(static_cast<const bootstrap::Offer&>(offer_),static_cast<const party_profile::World&>(world_),
            static_cast<const std::string&>(level_),static_cast<const personal::Binding&>(*action_binding_),
            static_cast<const lifetime::Mark&>(link_),*row);
        return true;
    }
    // OV2 is a separate exact own-row subscription, never admission/Ready.
    // It uses the same verified file/marker/pairing/grant/OV1 checks above.
    bool request_native_game(std::uint64_t grant){
        if(!native_game_requested())return false;
        bool sent=false;
        if(!visit_native_actor(grant,[&](const auto&,const auto&,const auto&,const personal::Binding& local,const auto&,const auto&){
            // Retry only before the Endpoint accepted the local subscription;
            // never enqueue a second request or reuse another grant.
            if(!game_sent_)game_sent_=socket_->request_native_guest_game(offer_,local,grant);
            // Optional OV3 metadata; absence on older host never blocks the
            // actual OV2/Game resource. Only exact same native owner requests.
            if(!identity_sent_)identity_sent_=socket_->request_native_npc_identity(offer_,local,grant);
            if(!visual_scene_sent_)visual_scene_sent_=socket_->request_native_visual_scene(offer_,local,grant);
            sent=game_sent_;
        }))return false;
        return sent;
    }
    template<class Visitor>bool visit_native_game(std::uint64_t grant,Visitor&& inspect){
        if(!native_game_requested()||!game_sent_)return false;
        bool seen=false;
        if(!visit_native_actor(grant,[&](const bootstrap::Offer& offer,const party_profile::World& world,const std::string& level,
            const personal::Binding& local,const lifetime::Mark& link,const native_guest_actor::View& actor){
            const auto view=socket_->native_guest_game_view(offer,local,grant);
            if(!view||!link.same(socket_->dropin_link_lifetime()))return;
            inspect(offer,world,level,local,link,actor,*view);seen=true;
        }))return false;
        return seen;
    }
    bool request_native_role(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_))return false;
        bool sent=false;return visit_native_game(grant,[&](const auto&,const auto&,const auto&,const personal::Binding& local,const auto&,const auto&,const auto&){
            sent=socket_->request_native_guest_role(offer_,local,grant,owner);
        })&&sent;
    }
    std::optional<native_guest_role::Frame> native_role_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_))return {};
        std::optional<native_guest_role::Frame> frame;
        if(!visit_native_game(grant,[&](const auto&,const auto&,const auto&,const personal::Binding& local,const auto&,const auto&,const auto&){
            frame=socket_->native_guest_role_view(offer_,local,grant,owner);
        }))return {};
        return frame;
    }
    bool acknowledge_native_role(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->acknowledge_native_guest_role(offer_,*action_binding_,grant,owner);
    }
    void release_native_role(){if(socket_)socket_->release_native_guest_role();}
    // Called only by the locally verified map owner AFTER installing geometry.
    bool request_observer_control(){
        if(!enabled()||!control_requested()||!control_capability_||!current())return false;
        if(control_sent_)return true;
        control_sent_=socket_->request_observer_control(offer_);return control_sent_;
    }
    bool send_observer_control(const companion_input::Move& input,std::uint64_t expected_grant){
        return grant_current(expected_grant)&&socket_->submit_observer_control(offer_,input);
    }
    bool request_observer_pairing(std::uint64_t expected_grant){
        if(!actions_requested()||!action_capability_||actions_revoked_||!grant_current(expected_grant))return false;
        if(action_binding_){
            if(action_grant_!=expected_grant||!binding_still_current())return false;
            return true; // one local grant request; never replay a pairing claim
        }
        const auto bound=local_binding();
        if(!bound||!socket_->request_observer_pairing(offer_,*bound))return false;
        action_binding_=*bound;action_grant_=expected_grant;
        const auto now=std::chrono::steady_clock::now();
        next_binding_check_=now+std::chrono::seconds(1);
        pairing_deadline_=now+std::chrono::seconds(5);
        return true;
    }
    ActionView action_view(std::uint64_t expected_grant){
        if(!actions_requested()||!action_capability_||!grant_current(expected_grant))return {};
        if(actions_revoked_)return {PairingPhase::revoked,{}};
        if(!action_binding_)return {PairingPhase::unpaired,{}};
        if(action_grant_!=expected_grant||
           (std::chrono::steady_clock::now()>=next_binding_check_&&!binding_still_current())){
            actions_revoked_=true;action_binding_.reset();return {PairingPhase::revoked,{}};
        }
        if(!socket_->observer_pairing_ready(offer_)){
            if(paired_once_||std::chrono::steady_clock::now()>=pairing_deadline_){
                actions_revoked_=true;action_binding_.reset();return {PairingPhase::revoked,{}};
            }
            return {PairingPhase::requested,{}};
        }
        paired_once_=true;
        return {PairingPhase::paired,socket_->observer_action_receipt(offer_)};
    }
    bool send_observer_action(observer_action::Kind kind,std::uint64_t expected_grant){
        using observer_action::Kind;
        if(!observer_action::valid(kind)||!actions_requested()||!action_capability_||
           action_grant_!=expected_grant||!grant_current(expected_grant)||
           !binding_still_current()||!socket_->observer_pairing_ready(offer_))return false;
        // E / I are targetless use and inspection. G / F are the only scoped
        // host-private medkit operations; require a current confirmed count
        // before even requesting them (the host must validate again).
        if(kind==Kind::drop_medkit||kind==Kind::pickup_medkit){
            const auto view=socket_->observer_action_receipt(offer_);
            if(!view||!view->inventory_known||view->medkits!=(kind==Kind::drop_medkit?1:0)||
               !observer_action::valid(view->kind,{view->result,view->medkits,view->inventory_known}))return false;
        }
        return socket_->submit_observer_action(offer_,kind);
    }
    template<class Visitor>bool visit(Visitor&& inspect){
        if(!current())return false;
        inspect(static_cast<const Endpoint&>(*socket_),static_cast<const bootstrap::Offer&>(offer_));return true;
    }
};
}
