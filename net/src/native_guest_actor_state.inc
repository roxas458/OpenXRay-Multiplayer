bool native_guest_actor_host_enabled=false,native_guest_actor_requested=false;
native_guest_actor::Mirror native_guest_actor_mirror;
Clock::time_point native_guest_actor_received{};
std::optional<native_guest_actor::GameFrame> native_guest_game_request;
native_guest_actor::GameMirror native_guest_game_mirror;
Clock::time_point native_guest_game_received{};
std::optional<native_npc_identity::Scope> native_npc_identity_request;
native_npc_identity::Mirror native_npc_identity_mirror;
Clock::time_point native_npc_identity_received{};
bool native_guest_role_host_enabled=false;
std::optional<native_guest_role::Scope> native_guest_role_requested;
std::optional<native_guest_role::LocalSource> native_guest_role_local;
native_guest_role::Mirror native_guest_role_mirror;
Clock::time_point native_guest_role_received{};
std::uint32_t native_guest_role_ack{},native_guest_motion_seq{};
Clock::time_point native_guest_motion_sent{};
std::optional<native_npc_identity::Scope> native_visual_scene_request;
native_ground_scene::Mirror native_ground_mirror;
Clock::time_point native_ground_received{};
std::optional<native_ground_scene::Rows> native_ground_rows;
Clock::time_point native_ground_sampled{};
void clear_native_guest_actor(){
    native_guest_role_requested.reset();native_guest_role_local.reset();native_guest_role_mirror={};native_guest_role_received={};native_guest_role_ack=0;native_guest_motion_seq=0;native_guest_motion_sent={};
    native_guest_actor_mirror={};native_guest_actor_received={};
    native_guest_game_request.reset();native_guest_game_mirror={};native_guest_game_received={};
    native_npc_identity_request.reset();native_npc_identity_mirror={};native_npc_identity_received={};
    if(native_visual_scene_request){visual_mirror={};visual_received={};corpse_mirror={};corpse_received={};}
    native_visual_scene_request.reset();native_ground_mirror={};native_ground_received={};
}
