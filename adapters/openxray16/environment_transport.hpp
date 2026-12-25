#pragma once
#include "oxrmp/environment.hpp"
#include "oxrmp/native_atmosphere.hpp"
namespace oxrmp::native {
bool observe_environment(const EnvironmentState&);
bool capture_native_atmosphere();
bool publish_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample&);
void clear_native_shelter_contacts() noexcept;
bool observe_native_shelter_contact(const observer_control::Lease&,const native_guest_actor::Observation&,std::uint64_t step,const ShelterGuide&,bool inside);
std::optional<EnvironmentState> environment();
}
