bool native_guest_actor_host_enabled=false,native_guest_actor_requested=false;
native_guest_actor::Mirror native_guest_actor_mirror;
Clock::time_point native_guest_actor_received{};
std::optional<native_guest_actor::GameFrame> native_guest_game_request;
native_guest_actor::GameMirror native_guest_game_mirror;
Clock::time_point native_guest_game_received{};
void clear_native_guest_actor(){
    native_guest_actor_mirror={};native_guest_actor_received={};
    native_guest_game_request.reset();native_guest_game_mirror={};native_guest_game_received={};
}
