#pragma once
#include "oxrmp/native_guest_game.hpp"
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/native_solved_body.hpp"

namespace oxrmp::checkpoint_native_role_wire {
namespace ng=native_guest_actor;namespace nr=native_guest_role;namespace ns=native_solved_body;
struct Context{ng::Frame actor;ng::GameFrame game;};
inline bool valid(const Context& c){
    if(!ng::valid(c.actor)||!c.actor.row||!ng::valid(c.game)||c.game.op!=ng::GameOp::context||!c.game.clock)return false;
    const ng::View own{*c.actor.row,c.actor.grant,c.actor.sequence};
    return ng::matches_game(own,c.game)&&c.game.actor_sequence==own.sequence;
}
inline ng::View actor(const Context& c){return {*c.actor.row,c.actor.grant,c.actor.sequence};}
inline ng::GameView game(const Context& c){const auto& g=c.game;return {g.identity,g.token,g.grant,g.world,g.actor_sequence,g.sequence,*g.clock};}
inline std::optional<nr::Scope> scope(const Context& c){return valid(c)?nr::scope(actor(c),game(c)):std::nullopt;}
inline Bytes encode(const Context& c){
    if(!valid(c))return {};
    auto bytes=ng::wire::encode(c.actor);const auto clock=ng::game_wire::encode(c.game);
    if(bytes.empty()||clock.empty())return {};
    bytes.insert(bytes.end(),clock.begin(),clock.end());return bytes;
}
inline std::optional<Context> decode(const Bytes& bytes){
    constexpr auto actor_size=ng::wire::header+ng::wire::row_size;
    constexpr auto clock_size=ng::game_wire::header+ng::game_wire::clock_size;
    if(bytes.size()!=actor_size+clock_size)return {};
    const auto actor=ng::wire::decode(bytes.data(),actor_size);
    const auto clock=ng::game_wire::decode(bytes.data()+actor_size,clock_size);
    if(!actor||!clock)return {};
    Context out{*actor,*clock};
    return valid(out)&&encode(out)==bytes?std::optional<Context>(out):std::nullopt;
}
inline bool same_solved(const ns::Frame& a,const ns::Frame& b){
    return ns::valid(a)&&ns::valid(b)&&a.op==ns::Op::snapshot&&b.op==ns::Op::snapshot&&
        nr::same_owner(a.scope,b.scope)&&a.scope.actor_sequence==b.scope.actor_sequence&&a.scope.game_sequence==b.scope.game_sequence&&
        a.sequence==b.sequence&&a.solved==b.solved&&a.sample==b.sample&&a.psyche_protocol==b.psyche_protocol;
}
}
