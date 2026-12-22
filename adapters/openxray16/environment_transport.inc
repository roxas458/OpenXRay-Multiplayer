namespace oxrmp::native {
bool observe_environment(const EnvironmentState& s){return is_host()&&endpoint->observe_environment(s);}
std::optional<EnvironmentState> environment(){return session_ready()&&!hosting?endpoint->environment():std::nullopt;}
}
