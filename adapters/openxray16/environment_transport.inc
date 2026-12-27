namespace oxrmp::native {
bool observe_environment(const EnvironmentState& s,const remote_live_weather::HostExtras& extra){return is_host()&&endpoint->observe_environment(s,extra);}
bool capture_native_atmosphere(){return is_host()&&endpoint->capture_native_atmosphere();}
bool publish_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample& s){return is_host()&&endpoint->observe_native_atmosphere(world,s);}
void clear_native_shelter_contacts() noexcept{if(is_host())endpoint->clear_native_shelter_contacts();}
bool observe_native_shelter_contact(const observer_control::Lease& lease,const native_guest_actor::Observation& pose,std::uint64_t step,const ShelterGuide& guide,bool inside){
    return is_host()&&endpoint->observe_native_shelter_contact(lease,pose,step,guide,inside);
}
std::optional<EnvironmentState> environment(){return session_ready()&&!hosting?endpoint->environment():std::nullopt;}
}
