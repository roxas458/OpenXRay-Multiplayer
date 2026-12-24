#pragma once
#include "native_arrival_writer.hpp"
namespace oxrmp::checkpoints {
// Diagnostic observer only. These calls are confined to the actual stock
// change_level/oxrmp_write owner stack; none authorizes travel, carries private
// state, publishes an arrival or promotes a pending peer.
void begin_arrival_witness(const char* slot) noexcept;
void finish_arrival_witness(bool native_success) noexcept;
save_world_witness::Scope arrival_writer_scope(const char* slot) noexcept;
void arrival_writer_serialized(const char* slot,const void* bytes,std::size_t n,
    const host_save_baseline::SourceFacts& facts) noexcept;
void arrival_writer_saved(const char* slot,const std::uint32_t* header,const void* compressed,std::size_t count) noexcept;
}
