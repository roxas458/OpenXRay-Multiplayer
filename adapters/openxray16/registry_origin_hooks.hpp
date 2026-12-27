#pragma once
#include "registry_origin.hpp"
#include <cstddef>
namespace oxrmp::origin {
// Used only while the exact opt-in host stock writer is running.
// This scope is not a guest loader and cannot switch a single gameplay owner.
class WriterPass {
    std::uint64_t serial_{};
public:
    explicit WriterPass(bool verified_host_capture,bool explicit_menu_host=false) noexcept;
    ~WriterPass();
    WriterPass(const WriterPass&)=delete;WriterPass& operator=(const WriterPass&)=delete;
};
bool writer_verified(const party_profile::World&,std::uint64_t epoch,std::uint64_t level,std::uint32_t generation,
                     std::uint64_t receipt,std::uint64_t byte_count,std::uint32_t object_count) noexcept;
bool capture_verified(const Profile&,const party_profile::World&,const party_profile::Guid& campaign,
                      const bootstrap::BaselineId&) noexcept;
void invalidate() noexcept;
void native_load_fence() noexcept;
struct Inspection {
    registry_origin::Bound match;
    bool local_owner{}; // true => stock net_Import is forbidden. No write operation is exposed here.
};
}
class CGameObject;
namespace oxrmp::origin {
void load_input(const void* bytes,std::size_t count) noexcept;
void stock_load_completed() noexcept;
std::optional<registry_origin::Scope> current_scope() noexcept;
std::optional<Inspection> inspect(const registry_origin::Scope&,CGameObject& current) noexcept;
}
