#pragma once
#include "dropin_local_package.hpp"
namespace oxrmp::origin {
// Observation only: this scope never loads a file, admits a peer or gives
// write authority. The stock loader must independently consume the SAME bytes,
// complete its registry walk, register its actor and return a success callback.
// Not called by the current menu: guest gameplay admission is deliberately off.
class ImportObservation {
    std::uint64_t serial_{};
public:
    ImportObservation(const std::filesystem::path& guest_saves,const dropin_local::Staged&) noexcept;
    ~ImportObservation();
    ImportObservation(const ImportObservation&)=delete;ImportObservation& operator=(const ImportObservation&)=delete;
};
}
