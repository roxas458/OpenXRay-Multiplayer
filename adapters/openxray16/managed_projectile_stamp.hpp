#pragma once
#include <cstdint>
namespace oxrmp::managed_projectile {
// Non-serialized, comparison-only native birth evidence. No game pointer is
// retained or dereferenced after a stock projectile has entered its flight.
struct Birth {
    std::uint64_t epoch{},destroy_revision{},incarnation{};
    std::uintptr_t scene{},source{},weapon{},source_entity{},weapon_entity{};
    bool valid()const noexcept{return epoch&&destroy_revision&&incarnation&&scene&&source&&weapon&&source_entity&&weapon_entity;}
    bool operator==(const Birth& b)const noexcept{return valid()&&b.valid()&&epoch==b.epoch&&destroy_revision==b.destroy_revision&&incarnation==b.incarnation&&
        scene==b.scene&&source==b.source&&weapon==b.weapon&&source_entity==b.source_entity&&weapon_entity==b.weapon_entity;}
};
}
