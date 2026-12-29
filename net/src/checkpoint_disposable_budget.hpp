#pragma once
#include <enet/enet.h>
#include <cstddef>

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
}
