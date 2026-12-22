#pragma once
#include "oxrmp/environment.hpp"
namespace oxrmp::native {
bool observe_environment(const EnvironmentState&);
std::optional<EnvironmentState> environment();
}
