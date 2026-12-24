bool native_guest_actor_host_enabled=false,native_guest_actor_requested=false;
native_guest_actor::Mirror native_guest_actor_mirror;
Clock::time_point native_guest_actor_received{};
void clear_native_guest_actor(){
    native_guest_actor_mirror={};native_guest_actor_received={};
}
