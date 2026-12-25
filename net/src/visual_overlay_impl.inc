std::vector<visual_overlay::Row> visual_rows; // unchanged legacy bounded projection
native_combat::Rows native_combat_world_rows; // bounded actual local census, separately ranked per recipient
Clock::time_point visual_sampled{},visual_received{};
visual_overlay::Mirror visual_mirror;
std::uint32_t visual_sequence{};
bool visual_requested=false;
bool flush_visual_overlay(ENetPeer* peer,Probe& p,Clock::time_point now){
    const bool native=native_guest_visual_current(peer,p,now);
    if((!p.visual_capable&&!native)||!p.control||!p.offered||!observer_lease_current(peer,p,p.control->lease,now))return true;
    const auto grant=p.control->input.current(millis(now));if(!grant)return true;
    if(p.visual_grant!=grant->key.serial){
        // A successor body can receive a new grant on the SAME exact offer.
        // Do not relabel an already cached observation for that new body: wait
        // for the next real host scan after this grant is current.
        p.visual_grant=grant->key.serial;p.visual_sent=visual_sequence;return true;
    }
    if(p.visual_sent==visual_sequence||!visual_sequence)return true;
    auto rows=now-visual_sampled<std::chrono::milliseconds(400)?visual_rows:std::vector<visual_overlay::Row>{};
    const visual_overlay::Frame frame{*p.offered,grant->key.serial,visual_sequence,std::move(rows)};
    if(!send_bytes(peer,native?visual_overlay::wire::encode_extended(frame):visual_overlay::wire::encode(frame)))return false;
    p.visual_sent=visual_sequence;return true;
}
