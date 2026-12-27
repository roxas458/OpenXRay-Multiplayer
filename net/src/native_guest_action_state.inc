native_guest_action::Caps native_guest_action_enabled{};
bool native_guest_action_readonly{},native_guest_action_scoped{};
std::uint32_t native_guest_action_ordinal{};
std::uint64_t native_guest_action_discharge_highwater{};
std::uint8_t native_guest_action_subscribe_attempts{},native_guest_action_upgrade_attempts{};
Clock::time_point native_guest_action_subscribed_at{},native_guest_action_sent{};
std::optional<native_guest_action::Request> native_guest_action_outstanding;
std::optional<native_guest_action::Receipt> native_guest_action_response;
void clear_native_guest_action(){
    native_guest_action_ordinal=0;native_guest_action_discharge_highwater=0;native_guest_action_subscribe_attempts=0;native_guest_action_upgrade_attempts=0;native_guest_action_subscribed_at={};native_guest_action_sent={};
    native_guest_action_outstanding.reset();native_guest_action_response.reset();
}
