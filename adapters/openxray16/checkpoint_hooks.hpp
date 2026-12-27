#pragma once
#include <cstdint>
class NET_Packet;
namespace oxrmp::checkpoints {
// All state and engine I/O are confined to the game owner thread.
void host_saved(); // checked native M_SAVE_GAME, never an attempted or travel save
bool watch_save() noexcept;
bool travel_active() noexcept;
bool gate_exit(NET_Packet&); // true=handled; false=stock route
const char* travel_slot();  // nonnull only for this process's authorized transition
bool requires_shared_world();
bool begin_native_route(NET_Packet&);
bool confirmed_route(NET_Packet&);
bool after_native_route_callback() noexcept;
void travel_outcome(bool);
// Hold only the stock M_CHANGE_LEVEL reconnect for a locally staged arrival.
bool hold_reconnect();
bool take_reconnect();
void update();
void disconnected(const void* scene,bool retiring);
}
