#pragma once
#include <memory>
class CLevel;
namespace oxrmp::world_asset {class Match;}
namespace oxrmp::static_surface {
class Ticket;
enum class Outcome {none, cancelled, loaded};
// A one-shot, user-selected test of loading real stock map resources. No ongoing
// player is admitted; application lifecycle owns construction and destruction.
bool queue(std::unique_ptr<Ticket>,const world_asset::Match&);
Outcome last() noexcept;
bool start(CLevel&,const char* server,const char* client);
bool stop(CLevel*) noexcept;
void destroyed(CLevel*) noexcept;
}
