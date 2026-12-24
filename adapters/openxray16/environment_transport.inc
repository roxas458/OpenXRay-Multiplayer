namespace oxrmp::native {
bool observe_environment(const EnvironmentState& s){return is_host()&&endpoint->observe_environment(s);}
bool capture_native_atmosphere(){return is_host()&&endpoint->capture_native_atmosphere();}
bool publish_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample& s){return is_host()&&endpoint->observe_native_atmosphere(world,s);}
std::optional<EnvironmentState> environment(){return session_ready()&&!hosting?endpoint->environment():std::nullopt;}
}
