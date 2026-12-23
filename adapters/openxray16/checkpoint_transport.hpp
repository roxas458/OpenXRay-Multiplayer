#pragma once
#include "oxrmp/checkpoint_wire.hpp"
#include <utility>
namespace oxrmp::native {
bool sync_freeze_travel(const std::vector<std::uint64_t>&);
void sync_thaw_travel();
std::vector<std::uint64_t> sync_members();
std::vector<std::pair<std::uint64_t,SyncFrame>> sync_take();
bool sync_send(std::uint64_t recipient,const SyncFrame&);
std::uint64_t sync_self();
void sync_expect_arrival(std::uint64_t level);
}
