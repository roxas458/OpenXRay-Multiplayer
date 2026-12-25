#pragma once
#include <memory>
class CLevel;
class IGame_Level;
namespace oxrmp::world_asset {class Match;}
namespace oxrmp::static_surface {
class Ticket;
enum class Outcome {none, cancelled, loaded, spectator_closed, spectator_unavailable, control_closed, control_unavailable};
// A one-shot map test or explicit matching-renderer-only spectator. No ongoing
// player is admitted; application lifecycle owns construction and destruction.
bool queue(std::unique_ptr<Ticket>,const world_asset::Match&);
Outcome last() noexcept;
bool start(CLevel&,const char* server,const char* client);
bool stop(CLevel*) noexcept;
bool owned(const IGame_Level*) noexcept;
void leave();
// Cold title-menu pump only; user input can cancel a pending automatic rejoin.
void rejoin_tick() noexcept;
void cancel_rejoin() noexcept;
void cleanup(CLevel*) noexcept;
void destroyed(CLevel*) noexcept;
}
