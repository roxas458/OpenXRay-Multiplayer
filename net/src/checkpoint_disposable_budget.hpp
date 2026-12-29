#pragma once
#include <enet/enet.h>
#include <cstddef>
#include <cstdint>
#include <optional>
#include "probe_reliable_budget.hpp"

namespace oxrmp::checkpoint_disposable_budget {
// A queued logical scene packet can expand into several ENet commands.
// Reserve the conservative MTU-relative count of all its fragments BEFORE
// admitting it. This is a per-peer unsent presentation budget; the
// existing independent reliable control/confirmation budget is unchanged.
inline constexpr bool fits(std::size_t queued,std::size_t limit,std::size_t encoded,std::size_t mtu)noexcept{
    if(queued>limit||mtu<=64||!encoded)return false;
    const auto commands=1+(encoded-1)/(mtu-64);
    return commands<=limit-queued;
}
static_assert(sizeof(ENetProtocolHeader)+sizeof(ENetProtocolSendFragment)+sizeof(enet_uint32)<=64,
              "Presentation MTU reserve includes ENet header and checksum");
static_assert(!fits(23,24,4224,576)&&fits(15,24,4224,576),"Nine fragments must have nine slots");
static_assert(!fits(15,16,4224,1400)&&fits(12,16,4224,1400),"Four fragments must have four slots");
// Only choose the order of two optional snapshots on the next complete
// parent. Prefer the family not serviced; when both/neither were serviced
// alternate. Expensive near detail counts only when that exact page queued.
inline constexpr bool next_death_first(bool prior,bool death_sent,bool near_sent)noexcept{
    return death_sent!=near_sent?!death_sent:!prior;
}
static_assert(!next_death_first(true,true,false)&&next_death_first(false,false,true));
static_assert(!next_death_first(true,false,false)&&next_death_first(false,true,true));
inline bool room(ENetPeer* peer,std::size_t encoded,std::size_t limit)noexcept{
    return peer&&fits(enet_list_size(&peer->outgoingCommands),limit,encoded,peer->mtu);
}
// ENet promotes a disposable packet to ACKed reliable data when that
// channel's 16-bit unreliable counter is exhausted. For a large packet
// reserve its exceptional reliable fragments against the real peer-wide
// pending/sent payload budget, NOT just outgoingCommands or channel zero.
// The latter still needs its ordered span reserve for native proofs.
inline bool rollover_room(const ENetPeer* peer,std::size_t encoded)noexcept{
    // The promoted fragments are on a DISTINCT presentation channel,
    // not in the ordered channel-zero sequence span. Reserve room for
    // real control proof and its follow-ups there instead of charging
    // unrelated fragment ordinals against that span. Aggregate bytes
    // and commands below still reserve the actual exceptional burst.
    if(!probe_control_room(peer,256,2))return false;
    constexpr std::size_t byte_limit=8192,command_limit=24;
    std::size_t bytes=peer->reliableDataInTransit,commands=0;
    if(bytes>byte_limit)return false;
    const auto account=[&](const ENetList& list,bool queued){
        for(auto at=enet_list_begin(&list);at!=enet_list_end(&list);at=enet_list_next(at)){
            const auto* c=reinterpret_cast<const ENetOutgoingCommand*>(at);
            if(!c->packet||!(c->command.header.command&ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE))continue;
            if(++commands>command_limit)return false;
            if(queued){
                if(c->fragmentLength>byte_limit-bytes)return false;
                bytes+=c->fragmentLength;
            }
        }
        return true;
    };
    return account(peer->sentReliableCommands,false)&& // already counted in reliableDataInTransit
        account(peer->outgoingSendReliableCommands,true)&&account(peer->outgoingCommands,true)&&
        encoded<=byte_limit-bytes&&fits(commands,command_limit,encoded,peer->mtu);
}
// Small snapshots can stay truly disposable even at the wrap point:
// signed per-family/per-lane ordinals already reject replay/reordering.
// Only use UNSEQUENCED if definitely one datagram. ENet's fragmented case
// can otherwise turn even an unsequenced packet into acknowledged traffic.
// A denied budget never consumes the native snapshot sequence or prevents
// the next actual owner-frame retry. Normal ordered presentation and OG's
// existing single-datagram fast path remain unchanged.
inline std::optional<enet_uint32> display_flags(ENetPeer* peer,unsigned channel,
        std::size_t encoded,std::size_t limit,bool fast_unsequenced=false)noexcept{
    if(!peer||!peer->channels||channel>=peer->channelCount||!room(peer,encoded,limit))return {};
    const bool wrapped=peer->channels[channel].outgoingUnreliableSequenceNumber==UINT16_MAX;
    if(encoded<=peer->mtu-64u&&(fast_unsequenced||wrapped))return ENET_PACKET_FLAG_UNSEQUENCED;
    if(wrapped&&!rollover_room(peer,encoded))return {};
    return ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT;
}
}
