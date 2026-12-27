// Included after observer_control_impl; no ordinary player or NPC slot is read.
struct ObserverSceneBody {observer_control::Lease lease;observer_scene::Row row;};
std::vector<ObserverSceneBody> companion_scene_bodies;
Clock::time_point companion_scene_sampled{},companion_scene_received{};
observer_scene::Mirror companion_scene_mirror;
bool companion_scene_requested=false;
bool flush_companion_scene(ENetPeer* peer,Probe& p,Clock::time_point now){
    if(!p.companion_scene_capable||!p.control||!p.offered||!observer_lease_current(peer,p,p.control->lease,now))return true;
    const auto grant=p.control->input.current(millis(now));if(!grant)return true;
    observer_scene::Rows rows;
    if(now-companion_scene_sampled<std::chrono::milliseconds(400)){
        for(const auto& body:companion_scene_bodies){
            // Revalidate EVERY other lease at SEND time, even if a native scan
            // has not yet noticed its departure; never draw stale self or peers.
            if(body.row.visual==grant->key.serial)continue;
            for(const auto& e:probes){const auto& source=e.second;
                if(source.control&&source.control->input.key().serial==body.row.visual&&
                   source.control->lease.same_lifetime(body.lease)&&observer_lease_current(e.first,source,body.lease,now)&&
                   source.control->input.current(millis(now))){rows.push_back(body.row);break;}
            }
        }
    }
    const bool membership=[&]{
        if(p.companion_scene_last.size()!=rows.size())return true;
        for(std::size_t i=0;i<rows.size();++i)if(p.companion_scene_last[i].visual!=rows[i].visual||p.companion_scene_last[i].model!=rows[i].model)return true;
        return false;
    }();
    const auto elapsed=now-p.companion_scene_sent_at;
    if(p.companion_scene_grant==grant->key.serial&&!membership&&
       (elapsed<observer_scene::legacy_presentation_period||(rows==p.companion_scene_last&&elapsed<std::chrono::milliseconds(250))))return true;
    if(p.companion_scene_seq==UINT32_MAX)return false;
    if(!send_bytes(peer,observer_scene::wire::encode({*p.offered,grant->key.serial,p.companion_scene_seq+1,rows})))return false;
    ++p.companion_scene_seq;p.companion_scene_grant=grant->key.serial;p.companion_scene_sent_at=now;p.companion_scene_last=std::move(rows);
    return true;
}
