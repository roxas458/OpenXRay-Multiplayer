// Explicit, separate local intent state. A candidate member is never an OX
// player. Both processes must have independent local configuration.
bool observer_actions_guest=false;
std::vector<personal::Binding> observer_actions_expected;
Clock::time_point observer_actions_at{};
std::optional<observer_action::Frame> observer_pair_claim,observer_action_pending;
bool observer_pair_accepted=false,observer_pair_answered=false;
static constexpr std::size_t observer_pair_attempt_limit=8;
std::array<companion_input::Permit,observer_pair_attempt_limit> observer_pair_sent_permits{};
std::size_t observer_pair_attempts=0;
Clock::time_point observer_pair_started{},observer_pair_sent_at{};
std::uint32_t observer_action_sequence=0;
Clock::time_point observer_action_sent{},observer_action_received{};
std::optional<observer_action::Receipt> observer_action_result;
void clear_observer_action_guest(){
    clear_native_guest_actor();
    observer_pair_claim.reset();observer_action_pending.reset();observer_pair_accepted=observer_pair_answered=false;
    observer_pair_sent_permits={};observer_pair_attempts=0;observer_pair_started=observer_pair_sent_at={};
    observer_action_sequence=0;observer_action_sent=observer_action_received={};observer_action_result.reset();
}
void unpair_observer_guest(){
    clear_native_guest_actor();
    observer_pair_accepted=false;observer_action_pending.reset();observer_action_result.reset();
}
