#pragma once
#include "oxrmp/cop_campaign_maps.hpp"
#include "oxrmp/native_guest_actor.hpp"

// Portable fence only, never host/scene evidence. The actual native caller
// constructs Scope from a locally verified map and Ticket's checked live
// NPSB receipt. No arbitrary Scope may instantiate or admit a game object.
namespace oxrmp::guest_actor::binding {
struct Scope {
    bootstrap::Offer offer;
    party_profile::World world;
    std::string level;
    personal::Binding member;
    lifetime::Mark socket,scene;
    const void* level_instance{};
    std::uint64_t control_grant{};
    native_guest_actor::View host;
};
inline bool valid(const Scope& s){
    if(!s.socket.alive()||!s.scene.alive()||s.socket.same(s.scene)||!s.level_instance||!s.world.valid()||
       !observer_action::matches(s.member,s.offer)||!native_guest_actor::valid(s.host)||
       !s.control_grant||s.host.grant!=s.control_grant||!s.host.sequence||!(s.host.offer==s.offer.token)||s.host.member!=s.member.player()||
       !cop_campaign_maps::has_name(s.level)||
       s.offer.target.adapter!="openxray16:"+s.level)return false;
    const auto at=s.offer.target.manifest.rfind(':');
    return at!=std::string::npos&&s.offer.target.manifest==
        party_profile::manifest(s.world,std::string_view(s.offer.target.manifest).substr(at+1));
}
inline bool same_identity(const Scope& a,const Scope& b){
    return bootstrap::same(a.offer,b.offer)&&a.world==b.world&&a.level==b.level&&
        a.level_instance==b.level_instance&&a.socket.same(b.socket)&&a.scene.same(b.scene)&&
        observer_action::same(a.member,b.member)&&a.control_grant==b.control_grant&&
        native_guest_actor::same_identity(a.host,b.host);
}
class Fence final {
    std::optional<Scope> key_;
    lifetime::Mark actor_;
    bool retired_=false;
public:
    Fence()=default;
    Fence(const Fence&)=delete;
    Fence& operator=(const Fence&)=delete;
    bool retired()const noexcept{return retired_;}
    void retire()noexcept{retired_=true;key_.reset();actor_={};}
    // An actor mark is the opaque lifetime of an already-created unregistered
    // Prepared resource. It is not a host identity or a permission to install.
    bool begin(const Scope& s,const lifetime::Mark& actual){
        if(retired_||key_||!valid(s)||!actual.alive()||actual.same(s.socket)||actual.same(s.scene)){retire();return false;}
        key_=s;actor_=actual;return true;
    }
    bool refresh(const Scope& s,const lifetime::Mark& actual){
        if(retired_||!key_||!actor_.same(actual)||!valid(s)||!same_identity(*key_,s)||
           s.host.sequence<key_->host.sequence||
           (s.host.sequence==key_->host.sequence&&
            (!(s.host.body==key_->host.body)||s.host.pitch!=key_->host.pitch))){retire();return false;}
        key_->host=s.host;return true;
    }
};
}
