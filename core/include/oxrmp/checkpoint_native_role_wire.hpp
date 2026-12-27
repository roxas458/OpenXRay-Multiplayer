#pragma once
#include "oxrmp/checkpoint_digest.hpp"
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
inline Bytes scope_bytes(const nr::Scope& exact){return nr::wire::encode({nr::Op::request,exact,0,{}});}
inline std::optional<nr::Scope> held_scope(const Bytes& bytes){
    const auto row=nr::wire::decode(bytes.data(),bytes.size());
    return row&&row->op==nr::Op::request&&nr::wire::encode(*row)==bytes?std::optional<nr::Scope>(row->scope):std::nullopt;
}
// Signed pending-first continuity intent. The actual new checkpoint has
// NOT been written. Promise only a strictly newer same-host generation,
// never speculative bytes, receipt, enrolled profile or role authority.
struct LateFirst{nr::Scope scope;std::uint64_t request{};std::uint32_t minimum_generation{};checkpoint_digest::Digest nonce{};};
inline Bytes late_first_bytes(const LateFirst& f){
    if(!f.request||!f.minimum_generation||!checkpoint_digest::valid(f.nonce))return {};
    auto bytes=scope_bytes(f.scope);if(bytes.empty())return {};
    bootstrap::wire::codec::put(bytes,f.request,8);bootstrap::wire::codec::put(bytes,f.minimum_generation,4);
    bytes.insert(bytes.end(),f.nonce.begin(),f.nonce.end());return bytes;
}
inline std::optional<LateFirst> late_first(const Bytes& b){
    if(b.size()!=nr::wire::size+8+4+32)return {};
    const auto scope=held_scope(Bytes(b.begin(),b.begin()+nr::wire::size));if(!scope)return {};
    bootstrap::wire::codec::Reader r{b.data()+nr::wire::size,b.size()-nr::wire::size};
    LateFirst f{*scope,r.get(8),std::uint32_t(r.get(4))};std::copy(r.d,r.d+32,f.nonce.begin());
    return late_first_bytes(f)==b?std::optional<LateFirst>(f):std::nullopt;
}
struct Refresh{nr::Scope original;std::uint64_t reservation{};checkpoint_digest::Digest nonce{};std::optional<Context> context;};
inline Bytes refresh_bytes(const Refresh& f){
    if(!f.reservation||!checkpoint_digest::valid(f.nonce))return {};
    auto bytes=scope_bytes(f.original);if(bytes.empty())return {};
    bootstrap::wire::codec::put(bytes,f.reservation,8);bytes.insert(bytes.end(),f.nonce.begin(),f.nonce.end());
    if(f.context){
        const auto next=scope(*f.context);
        if(!next||!nr::follows(f.original,*next)||next->actor_sequence<=f.original.actor_sequence||next->game_sequence<=f.original.game_sequence)return {};
        const auto encoded=encode(*f.context);if(encoded.empty())return {};
        bytes.insert(bytes.end(),encoded.begin(),encoded.end());
    }
    return bytes;
}
inline std::optional<Refresh> refresh(const Bytes& bytes,bool context){
    constexpr auto header=nr::wire::size+8+32;
    constexpr auto context_bytes=ng::wire::header+ng::wire::row_size+ng::game_wire::header+ng::game_wire::clock_size;
    if(bytes.size()!=header+(context?context_bytes:0))return {};
    const Bytes initial(bytes.begin(),bytes.begin()+nr::wire::size);const auto original=held_scope(initial);if(!original)return {};
    bootstrap::wire::codec::Reader r{bytes.data()+nr::wire::size,bytes.size()-nr::wire::size};
    Refresh out{*original,r.get(8)};std::copy(r.d,r.d+32,out.nonce.begin());
    if(context){out.context=decode(Bytes(bytes.begin()+header,bytes.end()));if(!out.context)return {};}
    return refresh_bytes(out)==bytes?std::optional<Refresh>(out):std::nullopt;
}
inline bool same_solved(const ns::Frame& a,const ns::Frame& b){
    return ns::valid(a)&&ns::valid(b)&&a.op==ns::Op::snapshot&&b.op==ns::Op::snapshot&&
        nr::same_owner(a.scope,b.scope)&&a.scope.actor_sequence==b.scope.actor_sequence&&a.scope.game_sequence==b.scope.game_sequence&&
        a.sequence==b.sequence&&a.solved==b.solved&&a.sample==b.sample&&a.psyche_protocol==b.psyche_protocol;
}
}
