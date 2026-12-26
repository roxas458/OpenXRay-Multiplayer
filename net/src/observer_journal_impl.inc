// Exact, host-only journal projection to pending observer sockets. This is
// deliberately separate from gameplay journal membership and controller leases.
observer_journal::Mirror observer_journal_mirror;
bool journal_requested=false;
Clock::time_point observer_journal_received{};
bool send_observer_journal(ENetPeer* peer,Probe& p,observer_journal::Frame f){
    if(!p.offered||p.journal_sequence==UINT32_MAX)return false;
    f.token=*p.offered;f.sequence=p.journal_sequence+1;
    if(!send_bytes(peer,observer_journal::wire::encode(f)))return false;
    p.journal_sequence=f.sequence;return true;
}
bool flush_observer_journal(ENetPeer* peer,Probe& p,Clock::time_point now){
    using namespace observer_journal;
    if(!p.journal_capable||!p.offered||!p.query_mark||now-p.last_response>=probe_ttl||
       !probe_host->emitted(*p.offered)||!ground_open())return true;
    auto& cursor=p.observer_journal;
    const auto current=journal_host.book();
    // The host game-thread capture refreshes even if the task rows did not
    // change. An omitted or absent capture is unavailable, NOT an empty book.
    if(!current||current->omitted||current->epoch!=ground_generation||now-journal_observed>=probe_ttl||
       (p.journal_epoch&&p.journal_epoch!=current->epoch)){
        if(cursor.active||cursor.sent){Frame f;f.part=Part::withdraw;if(!send_observer_journal(peer,p,f))return false;cursor={};}
        p.journal_supersession={};return true;
    }
    if(now<cursor.next)return true;
    cursor.next=now+std::chrono::milliseconds(25);
    // Stop obsolete rows immediately when the actual canonical revision
    // changes. A short stable replacement interval avoids repeated headers
    // while host task callbacks settle. No extra wire op is needed.
    if(!p.journal_supersession.ready(cursor.active,current,now))return true;
    if(!cursor.active&&cursor.sent==current){
        if(now-p.journal_pulse>=std::chrono::milliseconds(600)){
            Frame f;f.part=Part::pulse;f.epoch=current->epoch;f.revision=current->revision;
            if(!send_observer_journal(peer,p,f))return false;
            p.journal_pulse=now;
        }
        return true;
    }
    if(!cursor.active||cursor.active!=current){
        // Use the last completely queued edition, not the abandoned
        // partial generation, as the diff base. Ordered channel zero
        // delivers earlier old rows before this strictly newer header.
        auto h=journal_plan(level(),cursor.sent,current);if(!valid_journal_header(h))return false;
        Frame f;f.part=Part::header;f.header=h;if(!send_observer_journal(peer,p,f))return false;
        cursor.active=current;cursor.header=h;cursor.pos=h.prefix;p.journal_epoch=current->epoch;
    }
    const auto end=cursor.header.count-cursor.header.suffix;
    // Allow room for the rest of the observer's camera and scene traffic.
    // Only the actual current immutable edition may spend bulk capacity.
    for(unsigned budget=0;budget<2&&cursor.pos<end&&probe_scene_room(peer);++budget){
        Frame f;f.part=Part::row;f.row={level(),cursor.active->revision,cursor.pos,cursor.active->rows[cursor.pos],cursor.active->epoch};
        if(!send_observer_journal(peer,p,f))return false;
        ++cursor.pos;
    }
    if(cursor.pos==end){cursor.sent=std::move(cursor.active);cursor.header={};cursor.pos=0;p.journal_pulse=now;}
    return true;
}
