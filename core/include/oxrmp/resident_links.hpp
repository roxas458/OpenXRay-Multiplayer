#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <array>
#include <cstdint>
namespace oxrmp::resident {
// Local observation of the host's own currently ready loopback sockets. No net codec,
// durable player identity, permission to act, or reference to a stock entity.
struct Link {std::uint64_t id{};lifetime::Mark socket;};
struct Links {std::uint32_t world{};std::array<Link,7> members{};std::size_t size{};};
}
