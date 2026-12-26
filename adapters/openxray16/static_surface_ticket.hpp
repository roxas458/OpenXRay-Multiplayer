#pragma once
#include "oxrmp/endpoint.hpp"
#include "static_surface_mode.hpp"
#include "dropin_member_binding.hpp"
#include "managed_rejoin.hpp"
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
    std::filesystem::path transfer_;
    std::uint16_t port_{};
    std::optional<personal::Binding> required_rejoin_member_,required_initial_member_;
    std::optional<dropin_local::Manifest> required_rejoin_manifest_,required_initial_manifest_;
    std::optional<managed_rejoin::Origin> required_explicit_origin_;
    bool control_capability_=false, control_sent_=false, action_capability_=false,native_actor_capability_=false;
    std::optional<personal::Binding> action_binding_;
    std::uint64_t action_grant_{};
    bool actions_revoked_=false,paired_once_=false,game_sent_=false,solved_body_sent_=false,combat_sent_=false;
    std::chrono::steady_clock::time_point next_binding_check_{},pairing_deadline_{},next_pairing_retry_{};
    bool grant_current(std::uint64_t expected)const{
        if(!control_sent_||!control_requested()||!expected||!socket_||!link_.alive()||
           !link_.same(socket_->dropin_link_lifetime()))return false;
        const auto view=socket_->observer_control_view(offer_);
        return view&&view->grant_serial==expected&&socket_->has_observer_control(offer_);
    }
    std::optional<personal::Binding> local_binding()const{
        // This profile and campaign are from the locally verified manifest,
        // never the peer's advertised player identity.
        if(!dropin_local::opt_in()||dropin_local::configured()!=transfer_)return {};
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
    Ticket(std::unique_ptr<Endpoint> socket,bootstrap::Offer offer,party_profile::World world,std::string level,bool control,bool actions,bool native_actor,Profile local,personal::Guid campaign,std::filesystem::path transfer,std::uint16_t port):
        socket_(std::move(socket)),offer_(std::move(offer)),link_(socket_->dropin_link_lifetime()),world_(world),level_(std::move(level)),local_profile_(std::move(local)),local_campaign_(campaign),transfer_(std::move(transfer)),port_(port),control_capability_(control),action_capability_(actions),native_actor_capability_(native_actor){}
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
    // Capture only after the actual retained local Game/body has ACKed the
    // managed role. This is a local retry intent, never a new host grant.
    std::optional<managed_rejoin::Origin> rejoin_origin(const native_guest_role::Frame& installed){
        if(!native_managed_requested()||!native_actor_capability_||!paired_once_||!action_binding_||
           actions_revoked_||!grant_current(installed.scope.grant)||!binding_still_current()||
           !socket_->observer_pairing_ready(offer_))return {};
        return managed_rejoin::origin(offer_,world_,*action_binding_,transfer_,port_,installed);
    }
    bool authorize_rejoin(managed_rejoin::Retry& retry,const dropin_local::Manifest& expected,std::uint64_t now){
        const auto* prior=retry.source();
        if(!native_auto_rejoin_requested()||!prior||!native_actor_capability_||required_rejoin_member_||required_initial_member_||
           !retry.live(now)||!current())return false;
        const auto local=local_binding();
        if(!local||!managed_rejoin::candidate(*prior,expected,*local,transfer_,port_)||
           !managed_rejoin::matches(*prior,expected,offer_)||!managed_rejoin::durable_returning(*prior,expected))return false;
        required_rejoin_member_=*local;required_rejoin_manifest_=expected;
        if(!retry.reserve_queue(expected,offer_,now)){required_rejoin_member_.reset();required_rejoin_manifest_.reset();return false;}
        return true;
    }
    // Called only by the explicit checked Join button, once the title has
    // verified the host package and matching mounted assets. This records
    // an intent; there is still no pairing/control traffic from the title.
    bool authorize_initial_pairing()noexcept{
        try{
            const auto* role=std::getenv("OXRMP_MODE");
            if(!role||std::string_view(role)!="client"||!native_managed_requested()||!control_capability_||
               !action_capability_||!native_actor_capability_||required_initial_member_||required_rejoin_member_||
               control_sent_||action_binding_||!current()||socket_->id()||socket_->is_ready())return false;
            // The deterministic manifest was already independently read and
            // hashed by FileCheck for this exact offer. Recheck the still-live
            // committed identity and current protected local member, never a
            // nickname, remote identity or newly created profile.
            const auto checked=dropin_local::describe(offer_.target,world_,offer_.campaign,offer_.base);
            const auto actual=dropin_local::discover(transfer_);const auto member=local_binding();
            if(!checked||!actual||!dropin_local::same(*checked,*actual)||!member||!observer_action::matches(*member,offer_))return false;
            // A fresh user Join is not the automatic epoch-based successor
            // path. The earlier real managed member (if any) must still have
            // its exact sealed group in this new, independently checked offer.
            if(managed_rejoin::explicit_history().unavailable())return false;
            if(const auto* prior=managed_rejoin::explicit_history().prior()){
                if(!managed_rejoin::explicit_returning(*prior,*actual,*member,transfer_,port_,offer_))return false;
                required_explicit_origin_=*prior;
            }
            required_initial_member_=*member;required_initial_manifest_=*actual;return true;
        }catch(...){required_initial_member_.reset();required_initial_manifest_.reset();required_explicit_origin_.reset();return false;}
    }
    bool automatic_pairing()const noexcept{return required_rejoin_member_.has_value()||required_initial_member_.has_value();}
    bool managed_pairing_authorized()const noexcept{return !native_managed_requested()||automatic_pairing();}
    bool initial_pairing_still_current()const{
        if(!required_initial_member_)return true;
        const auto m=dropin_local::discover(transfer_);const auto member=local_binding();
        return native_managed_requested()&&required_initial_manifest_&&m&&member&&
            dropin_local::same(*m,*required_initial_manifest_)&&same_binding(*member,*required_initial_member_)&&observer_action::matches(*member,offer_)&&
            (!required_explicit_origin_||managed_rejoin::explicit_returning(*required_explicit_origin_,*m,*member,transfer_,port_,offer_));
    }
    bool rejoin_still_current()const {
        if(!required_rejoin_member_)return true;
        const auto m=dropin_local::discover(transfer_);const auto local=local_binding();
        return native_auto_rejoin_requested()&&required_rejoin_manifest_&&m&&local&&
            dropin_local::same(*m,*required_rejoin_manifest_)&&same_binding(*local,*required_rejoin_member_);
    }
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
            // Endpoint owns bounded same-owner read-only retries until an
            // actual received clock image. Never retry an action or another grant.
            game_sent_=socket_->request_native_guest_game(offer_,local,grant);
            // Optional OV3 metadata; absence on older host never blocks the
            // actual OV2/Game resource. Only exact same native owner requests.
            // Each optional subscription owns its bounded, exact-owner retry.
            socket_->request_native_npc_identity(offer_,local,grant);
            socket_->request_native_agent_roster(offer_,local,grant);
            if(native_persistent_requested())socket_->request_native_world_props(offer_,local,grant);
            socket_->request_native_visual_scene(offer_,local,grant);
            socket_->request_native_atmosphere(offer_,local,grant);
            if(!combat_sent_)combat_sent_=socket_->request_native_combat(offer_,local,grant);
            socket_->request_native_npc_perception(offer_,local,grant);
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
            if(sent)solved_body_sent_=socket_->request_native_solved_body(offer_,local,grant,owner);
        })&&sent;
    }
    // Called inside visit_native_game's exact current owner callback. Do not
    // poll a second time: the solved image must match THAT OV1/OV2 receipt.
    std::optional<native_solved_body::Frame> solved_body_view(std::uint64_t grant,const native_guest_role::LocalSource& owner,
        const personal::Binding& local,const native_guest_actor::View& actor,const native_guest_actor::GameView& game)const{
        if(!native_managed_requested()||!solved_body_sent_||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||
           !action_binding_||!same_binding(*action_binding_,local))return {};
        const auto frame=socket_->native_solved_body_view(offer_,local,grant,owner);
        return frame&&native_solved_body::matches(actor,game,*frame)?frame:std::nullopt;
    }
    bool solved_body_withdrawn(const native_guest_role::LocalSource& owner)const noexcept{
        return socket_&&socket_->native_solved_body_withdrawn(owner);
    }
    std::optional<native_guest_role::Frame> native_role_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_))return {};
        std::optional<native_guest_role::Frame> frame;
        if(!visit_native_game(grant,[&](const auto&,const auto&,const auto&,const personal::Binding& local,const auto&,const auto&,const auto&){
            frame=socket_->native_guest_role_view(offer_,local,grant,owner);
        }))return {};
        return frame;
    }
    bool send_managed_motion(std::uint64_t grant,const native_guest_role::LocalSource& owner,
        const native_guest_role::Frame& installed,const native_solved_body::Frame& solved,const native_guest_motion::Wish& wish){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current()||
           !native_guest_role::valid(installed)||installed.op!=native_guest_role::Op::grant||
           !native_solved_body::valid(solved)||solved.op!=native_solved_body::Op::snapshot||!native_guest_motion::valid(wish)||
           !native_guest_role::follows(installed.scope,solved.scope)||installed.solved.role!=solved.solved.role||installed.solved.step>solved.solved.step)return false;
        // Don't poll here or silently select a newer grant/pose than the
        // actual installed native Game/body/camera which authorized input.
        const auto role=socket_->native_guest_role_view(offer_,*action_binding_,grant,owner);
        const auto body=socket_->native_solved_body_view(offer_,*action_binding_,grant,owner);
        if(!role||!body||role->sequence!=installed.sequence||!(role->solved==installed.solved)||
           !native_guest_motion::exact_scope(role->scope,installed.scope)||body->sequence!=solved.sequence||
           !(body->solved==solved.solved)||!native_guest_motion::exact_scope(body->scope,solved.scope)||!(*body->sample==*solved.sample))return false;
        return socket_->submit_native_guest_motion(offer_,*action_binding_,grant,owner,wish);
    }
    enum class NativeAckProgress {accepted,pending,lost};
    NativeAckProgress acknowledge_native_role(std::uint64_t grant,const native_guest_role::LocalSource& owner,
        const native_guest_role::Frame& installed){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current()||
           !native_guest_role::valid(installed)||installed.op!=native_guest_role::Op::grant)return NativeAckProgress::lost;
        // No poll/implicit newer grant here: the actual installed body and
        // Game were verified immediately before this attempt. If reliable
        // queue pressure prevents one ACK, retain only the same fresh exact
        // role for a neutral next frame. The host's original TTL is unchanged.
        const auto exact_current=[&]{const auto actual=socket_->native_guest_role_view(offer_,*action_binding_,grant,owner);
            return actual&&actual->sequence==installed.sequence&&actual->solved==installed.solved&&
                native_guest_motion::exact_scope(actual->scope,installed.scope);};
        if(!exact_current())return NativeAckProgress::lost;
        if(socket_->acknowledge_native_guest_role(offer_,*action_binding_,grant,owner))return NativeAckProgress::accepted;
        return grant_current(grant)&&binding_still_current()&&exact_current()?NativeAckProgress::pending:NativeAckProgress::lost;
    }
    bool subscribe_native_party_sleep(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->subscribe_native_party_sleep(offer_,*action_binding_,grant,owner);
    }
    std::optional<native_party_sleep::State> native_party_sleep_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return {};
        return socket_->native_party_sleep_view(offer_,*action_binding_,grant,owner);
    }
    bool native_party_sleep_answered()const{return socket_&&socket_->native_party_sleep_answered();}
    bool answer_native_party_sleep(std::uint64_t grant,const native_guest_role::LocalSource& owner,std::uint64_t ticket,bool yes){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->answer_native_party_sleep(offer_,*action_binding_,grant,owner,ticket,yes);
    }
    bool subscribe_native_player_names(std::uint64_t grant,const native_guest_role::LocalSource& owner,const std::string& nickname){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->subscribe_native_player_names(offer_,*action_binding_,grant,owner,nickname);
    }
    bool subscribe_native_quest_markers(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->subscribe_native_quest_markers(offer_,*action_binding_,grant,owner);
    }
    native_quest_markers::View native_quest_marker_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return {};
        return socket_->native_quest_markers_view(offer_,*action_binding_,grant,owner);
    }
    bool subscribe_native_dialogue(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->subscribe_native_guest_dialogue(offer_,*action_binding_,grant,owner);
    }
    std::optional<native_guest_dialogue::Outcome> native_dialogue_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return {};
        return socket_->native_guest_dialogue_view(offer_,*action_binding_,grant,owner);
    }
    bool send_native_dialogue(std::uint64_t grant,const native_guest_role::LocalSource& owner,native_guest_dialogue::Verb verb,std::uint64_t token,std::uint8_t row){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->submit_native_guest_dialogue(offer_,*action_binding_,grant,owner,verb,token,row);
    }
    std::vector<native_guest_dialogue::Event> native_dialogue_events(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return {};
        return socket_->take_native_guest_dialogue_events(offer_,*action_binding_,grant,owner);
    }
    bool subscribe_managed_action(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return false;
        return socket_->subscribe_native_guest_action(offer_,*action_binding_,grant,owner);
    }
    std::optional<native_guest_action::Outcome> managed_action_view(std::uint64_t grant,const native_guest_role::LocalSource& owner){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current())return {};
        return socket_->native_guest_action_view(offer_,*action_binding_,grant,owner);
    }
    bool send_managed_action(std::uint64_t grant,const native_guest_role::LocalSource& owner,
        const native_guest_role::Frame& installed,native_guest_action::Verb verb){
        if(!native_managed_requested()||!owner.alive()||!owner.socket.same(link_)||!grant_current(grant)||!binding_still_current()||
           !native_guest_role::valid(installed)||installed.op!=native_guest_role::Op::grant)return false;
        // No extra poll, no decoded-only role: this is the same actually
        // installed and acknowledged native actor/body receipt as movement.
        const auto actual=socket_->native_guest_role_view(offer_,*action_binding_,grant,owner);
        if(!actual||actual->sequence!=installed.sequence||!(actual->solved==installed.solved)||
           !native_guest_motion::exact_scope(actual->scope,installed.scope))return false;
        return socket_->submit_native_guest_action(offer_,*action_binding_,grant,owner,verb);
    }
    void release_native_role(){if(socket_)socket_->release_native_guest_role();}
    // Called only by the locally verified map owner AFTER installing geometry.
    bool request_observer_control(){
        if(!enabled()||!control_requested()||!control_capability_||!managed_pairing_authorized()||!current()||!rejoin_still_current()||!initial_pairing_still_current())return false;
        if(control_sent_)return true;
        control_sent_=socket_->request_observer_control(offer_);return control_sent_;
    }
    bool send_observer_control(const companion_input::Move& input,std::uint64_t expected_grant){
        return grant_current(expected_grant)&&socket_->submit_observer_control(offer_,input);
    }
    bool request_observer_pairing(std::uint64_t expected_grant){
        if(!actions_requested()||!action_capability_||actions_revoked_||!managed_pairing_authorized()||!grant_current(expected_grant)||!rejoin_still_current()||!initial_pairing_still_current())return false;
        if(action_binding_){
            if(action_grant_!=expected_grant||!binding_still_current())return false;
            return true; // one local candidate intent; only exact nonmutating transport retry below
        }
        const auto bound=local_binding();
        if(!bound||(required_rejoin_member_&&!same_binding(*bound,*required_rejoin_member_))||
           (required_initial_member_&&!same_binding(*bound,*required_initial_member_))||
           !socket_->request_observer_pairing(offer_,*bound))return false;
        action_binding_=*bound;action_grant_=expected_grant;
        const auto now=std::chrono::steady_clock::now();
        next_binding_check_=now+std::chrono::seconds(1);
        pairing_deadline_=now+std::chrono::seconds(5);next_pairing_retry_=now+std::chrono::milliseconds(200);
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
            const auto now=std::chrono::steady_clock::now();
            if(paired_once_||now>=pairing_deadline_){
                actions_revoked_=true;action_binding_.reset();return {PairingPhase::revoked,{}};
            }
            // A WAN-delayed initial claim can outlive its short control
            // permit. Only the same explicitly requested managed profile is
            // retried, after rereading the durable member and checked offer;
            // no mutation or new enrollment/intent is replayed.
            if(native_managed_requested()&&now>=next_pairing_retry_){
                next_pairing_retry_=now+std::chrono::milliseconds(200);
                if(!binding_still_current()||!rejoin_still_current()||!initial_pairing_still_current()){
                    actions_revoked_=true;action_binding_.reset();return {PairingPhase::revoked,{}};
                }
                (void)socket_->retry_observer_pairing(offer_,*action_binding_);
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
