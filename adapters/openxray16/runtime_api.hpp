#pragma once
class CActor;
namespace oxrmp::runtime {
// Implemented in the patched Level.cpp translation unit only.
void frame(CActor*,const char*);
void shutdown() noexcept;
}
