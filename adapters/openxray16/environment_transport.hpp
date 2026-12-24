#pragma once
#include "oxrmp/environment.hpp"
#include "oxrmp/native_atmosphere.hpp"
namespace oxrmp::native {
bool observe_environment(const EnvironmentState&);
bool capture_native_atmosphere();
bool publish_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample&);
std::optional<EnvironmentState> environment();
}
