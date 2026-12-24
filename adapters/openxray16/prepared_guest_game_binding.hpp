#pragma once
#include "prepared_guest_game_seed.hpp"
#include "prepared_guest_binding.hpp"
#include "oxrmp/native_guest_game.hpp"

namespace oxrmp::guest_game::binding {
using Scope=guest_actor::binding::Scope;
using View=native_guest_actor::GameView;
// Native construction capture is current local evidence only. Caller still
// proves this Scope from the exact Ticket, actual loaded map and actual actor.
inline std::optional<Seed> capture(const Scope& s,const View& game){
    if(!guest_actor::binding::valid(s)||!native_guest_actor::valid(game.clock)||!game.sequence||
       !(game.offer==s.offer.token)||game.grant!=s.control_grant||game.world!=s.host.world||
       !game.actor_sequence||game.actor_sequence>s.host.sequence||
       !(native_guest_actor::game_identity(s.host)==static_cast<const native_guest_actor::GameIdentity&>(game)))return {};
    Seed out{game.id,game.native_client,game.clock};
    return valid(out)?std::optional<Seed>(out):std::nullopt;
}
class Fence final {
    std::optional<Scope> key_;
    std::optional<View> last_;
    std::optional<Seed> captured_;
    lifetime::Mark actor_,game_;
    bool retired_{};
public:
    Fence()=default;Fence(const Fence&)=delete;Fence& operator=(const Fence&)=delete;
    bool retired()const noexcept{return retired_;}
    std::optional<Seed> captured()const noexcept{
        if(retired_||!key_||!actor_.alive()||!game_.alive()||!key_->socket.alive()||!key_->scene.alive())return {};
        return captured_;
    }
    void retire()noexcept{retired_=true;key_.reset();last_.reset();captured_.reset();actor_={};game_={};}
    bool begin(const Scope& s,const View& game,const lifetime::Mark& actor,const lifetime::Mark& resource){
        const auto seed=capture(s,game);
        if(retired_||key_||!seed||!actor.alive()||!resource.alive()||actor.same(s.socket)||actor.same(s.scene)||resource.same(actor)||resource.same(s.socket)||resource.same(s.scene)){retire();return false;}
        key_=s;last_=game;captured_=*seed;actor_=actor;game_=resource;return true;
    }
    bool refresh(const Scope& s,const View& game,const lifetime::Mark& actor,const lifetime::Mark& resource){
        if(retired_||!key_||!last_||!actor_.same(actor)||!game_.same(resource)||!capture(s,game)||!guest_actor::binding::same_identity(*key_,s)||
           s.host.sequence<key_->host.sequence||
           (s.host.sequence==key_->host.sequence&&(!(s.host.body==key_->host.body)||s.host.pitch!=key_->host.pitch))||
           game.sequence<last_->sequence||game.actor_sequence<last_->actor_sequence||
           !native_guest_actor::follows(last_->clock,game.clock)||game.clock.difficulty!=captured_->clock.difficulty||
           (game.sequence==last_->sequence&&(game.actor_sequence!=last_->actor_sequence||!(game.clock==last_->clock)))){retire();return false;}
        key_->host=s.host;last_=game;return true;
    }
};
}
