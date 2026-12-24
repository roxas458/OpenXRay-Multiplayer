#pragma once
#include "native_arrival_writer.hpp"
namespace oxrmp::checkpoints {
// Exact stock change_level/oxrmp_write owner-stack witness. Only an
// explicitly frozen private source uses the final boolean veto; these hooks
// do not admit a guest or publish a shared baseline.
void begin_arrival_witness(const char* slot) noexcept;
bool finish_arrival_witness(bool native_success) noexcept;
save_world_witness::Scope arrival_writer_scope(const char* slot) noexcept;
void arrival_writer_serialized(const char* slot,const void* bytes,std::size_t n,
    const host_save_baseline::SourceFacts& facts) noexcept;
void arrival_writer_saved(const char* slot,const std::uint32_t* header,const void* compressed,std::size_t count) noexcept;
}
