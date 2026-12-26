bool native_guest_dialogue_enabled=false,native_guest_dialogue_subscribed=false;
bool native_guest_host_speech_requested=false,native_guest_host_speech_seen=false;
std::uint32_t native_guest_dialogue_ordinal{},native_guest_dialogue_host_seq{},native_guest_dialogue_event_seq{};
Clock::time_point native_guest_dialogue_sent{},native_guest_dialogue_received{},native_guest_dialogue_subscribed_at{};
unsigned native_guest_dialogue_subscribe_attempts{},native_guest_host_speech_attempts{};
Clock::time_point native_guest_host_speech_sent{};
std::optional<native_guest_dialogue::Reply> native_guest_dialogue_reply;
std::optional<native_guest_dialogue::Request> native_guest_dialogue_outstanding;
std::optional<native_guest_dialogue::Outcome> native_guest_dialogue_before;
std::deque<native_guest_dialogue::Event> native_guest_dialogue_guest_events,native_guest_dialogue_host_events;
void clear_native_guest_dialogue(){
    native_guest_host_speech_requested=native_guest_host_speech_seen=false;native_guest_host_speech_attempts=0;native_guest_host_speech_sent={};
    native_guest_dialogue_subscribed=false;native_guest_dialogue_ordinal=native_guest_dialogue_event_seq=0;
    native_guest_dialogue_sent={};native_guest_dialogue_received={};native_guest_dialogue_subscribed_at={};native_guest_dialogue_subscribe_attempts=0;native_guest_dialogue_reply.reset();
    native_guest_dialogue_outstanding.reset();native_guest_dialogue_before.reset();native_guest_dialogue_guest_events.clear();
}
