#pragma once
namespace oxrmp::native {
using Logger=void(*)(const char*);
void tick(Logger) noexcept;
void stop() noexcept;
}
