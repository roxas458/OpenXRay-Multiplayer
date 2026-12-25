#pragma once
#include <enet/enet.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace oxrmp::probe_budget {
// ENet's pinned implementation puts nonempty reliable payload in
// outgoingSendReliableCommands, not outgoingCommands. Bytes in transit
// excludes those queued commands (and timed-out retransmissions until sent).
// Track the oldest unresolved channel-zero reliable sequence as well: ENet
// may ACK later commands before dispatch, so queued+sent byte counts alone
// do not constrain the receiver's blocked ordered span.
enum class Lane{scene,pose,control};
struct Usage{std::size_t pending{},pending_bytes{},span{},bytes{};};
inline Usage inspect(const ENetPeer* peer){
    Usage use;if(!peer||!peer->channelCount||!peer->channels)return use;
    use.bytes=peer->reliableDataInTransit;
    const auto tail=peer->channels[0].outgoingReliableSequenceNumber;
    auto visit=[&](const ENetList& list,bool pending){
        for(auto at=enet_list_begin(&list);at!=enet_list_end(&list);at=enet_list_next(at)){
            const auto* c=reinterpret_cast<const ENetOutgoingCommand*>(at);
            if(c->command.header.channelID!=0||!(c->command.header.command&ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE))continue;
            use.span=std::max(use.span,std::size_t(std::uint16_t(tail-c->reliableSequenceNumber))+1);
            if(pending){++use.pending;use.pending_bytes+=c->fragmentLength;}
        }
    };
    visit(peer->sentReliableCommands,false);
    visit(peer->outgoingSendReliableCommands,true);
    visit(peer->outgoingCommands,true);
    use.bytes+=use.pending_bytes;return use;
}
// All lanes are the SAME ordered channel. No receipt overtakes a previously
// queued frame, no channel/format changes. Lower-priority traffic just stops
// filling it sooner, leaving room before the next owner-frame/poll.
inline bool room(const ENetPeer* peer,Lane lane,std::size_t encoded,std::size_t followups=0){
    if(!peer||!peer->channelCount||!peer->channels||peer->mtu<=64||!encoded||followups>4)return false;
    const auto use=inspect(peer);
    const std::size_t byte_limit=lane==Lane::scene?8192:lane==Lane::pose?10240:12288;
    const std::size_t lane_limit=lane==Lane::scene?14:lane==Lane::pose?18:24;
    // Half of the 64 KiB receive waiting-data budget, as on the established
    // campaign bulk path. Each additional fragment costs at most one MTU.
    const std::size_t sequence_limit=std::min(lane_limit,std::size_t(32u*1024u/peer->mtu));
    const std::size_t payload=peer->mtu-64u;
    if(encoded>byte_limit||use.bytes>byte_limit)return false;
    const auto required=encoded+followups*256u;
    const auto commands=(encoded+payload-1)/payload+followups;
    return required<=byte_limit-use.bytes&&use.span<=sequence_limit&&commands<=sequence_limit-use.span;
}
}
namespace oxrmp {
inline bool probe_scene_room(const ENetPeer* p,std::size_t bytes=1200){return probe_budget::room(p,probe_budget::Lane::scene,bytes);}
inline bool probe_pose_room(const ENetPeer* p,std::size_t bytes=256,std::size_t followups=0){return probe_budget::room(p,probe_budget::Lane::pose,bytes,followups);}
inline bool probe_control_room(const ENetPeer* p,std::size_t bytes=256,std::size_t followups=0){return probe_budget::room(p,probe_budget::Lane::control,bytes,followups);}
}
