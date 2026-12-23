#pragma once
#include "party_rollback_file.hpp"
namespace oxrmp::party_rollback {
// Distinguishes our main-thread deferred event from every ordinary/solo QuickLoad.
constexpr std::uint64_t tag=UINT64_C(0x4f58524d00000000);
void saved_bytes(const char* local_slot,bool exclusive,const std::uint32_t* header,const void* compressed,std::size_t count) noexcept;
bool authorize(const char* local_slot,std::uint64_t ticket);
party_disk::Pinned loading(const char* local_slot) noexcept;
bool recovery_image(const char* slot,const void* bytes,std::size_t n) noexcept;
void loaded(const char* slot,const party_disk::Pinned& bytes,bool recovery_match) noexcept;
void event_ended() noexcept;
void host_save_completed();
void tick();
void reset() noexcept;
bool begin_travel();
bool blocks_travel() noexcept;
bool awaiting_actor() noexcept;
bool recovery_required() noexcept;
bool actions_blocked() noexcept;
bool loot_snapshot_only() noexcept;
}
