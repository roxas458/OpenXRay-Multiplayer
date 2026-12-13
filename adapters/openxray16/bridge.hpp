#pragma once
namespace oxrmp::native {
using Logger=void(*)(const char*);
void tick(Logger,const char* level,const float* position,const float* look) noexcept;
void stop() noexcept;
}
