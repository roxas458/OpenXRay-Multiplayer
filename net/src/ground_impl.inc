// Inside Endpoint::Impl. Ground views are bounded presentation data, not an
// authority over the reporting engine's inventory. One replaceable snapshot per
// owner; one water mark per recipient/owner. No per-frame reliable queue growth.
struct GroundOwner {
    ground_loot::Book observations;
    Clock::time_point sampled{},next_canonical{};
    ground_loot::Frame canonical{};
};
std::map<std::uint64_t,GroundOwner> ground_owners;
std::map<std::uint64_t,ground_loot::Frame> ground_mirror;
bool ground_blocked=false;
std::uint32_t ground_generation{},ground_local_revision{},guest_ground_floor{};
ground_loot::List ground_sent;
Clock::time_point ground_local_at{};
bool ground_open() const {
    return sent_ready && !ground_blocked && (ground_generation&1u) &&
           (server || ground_generation>guest_ground_floor) && party_profile::is_campaign(profile);
}
void ground_clear(){
    ground_owners.clear();ground_mirror.clear();ground_sent.clear();ground_local_at={};ground_local_revision=0;
    native_ground_rows.reset();native_ground_sampled={};
    native_atmosphere_source.reset();native_atmosphere_world=0;native_atmosphere_sampled={};
    native_managed_combat_rows.clear();native_managed_combat_sampled={};
    native_npc_perception_source.clear();native_npc_perception_world=0;native_npc_perception_sampled={};
    for(auto& row:members)row.second.ground_sent.clear();
}
void ground_leave(std::uint64_t owner){
    ground_owners.erase(owner);ground_mirror.erase(owner);
    for(auto& row:members)row.second.ground_sent.erase(owner);
}
// Process ordered observations before rate limiting publication. A queued
// withdrawal is just as authoritative about absence as a queued addition;
// do not silently discard it because another report arrived in the same poll.
// Only the latest verified state is promoted to the visible/canonical view.
void ground_promote(std::uint64_t owner,GroundOwner& row,Clock::time_point now,bool immediate=false){
    if(row.canonical.revision==UINT32_MAX||(!immediate&&now<row.next_canonical))return;
    if(!row.canonical.revision||row.canonical.drops!=row.observations.rows()){
        row.canonical={level(),ground_generation,row.canonical.revision+1,owner,row.observations.rows()};
        row.next_canonical=now+std::chrono::milliseconds(100);
    }
}
bool ground_observe(const ground_loot::Frame& f,const Pose& pose,bool fresh,bool local_source=false){
    if(!ground_open()||f.level!=level()||f.generation!=ground_generation || !roster.count(f.owner)||local_source!=(f.owner==self)||(local_source&&!server))return false;
    auto& row=ground_owners[f.owner];
    if(row.canonical.revision==UINT32_MAX)return false;
    if(!(local_source?row.observations.accept_host(f):row.observations.accept(f,pose.position,fresh&&pose.health&&valid_pose(pose))))return false;
    row.sampled=Clock::now();
    // The local host API already limits its own sampling and expects immediate
    // visibility. Remote owners are promoted once, after all pending events.
    if(f.owner==self)ground_promote(f.owner,row,row.sampled,true);
    return true;
}
void ground_tick(Clock::time_point now){
    for(auto& entry:ground_owners){
        auto& src=entry.second;
        if(now-src.sampled>=std::chrono::seconds(6)){
            if(!src.canonical.drops.empty()&&src.canonical.revision<UINT32_MAX){
                src.canonical.drops.clear();++src.canonical.revision;
            }
        }else if(ground_open())ground_promote(entry.first,src,now);
    }
}
void ground_flush(ENetPeer* peer,Member& dest){
    if(!sent_ready||!dest.ready||!party_profile::is_campaign(profile)||
       peer->reliableDataInTransit>=12288||enet_list_size(&peer->outgoingCommands)>=32)return;
    if(dest.ground_gate_sent!=ground_generation){
        Message gate{Kind::ground_gate,1};gate.ground.level=level();gate.ground.generation=ground_generation;
        if(!send(peer,gate))return;
        dest.ground_gate_sent=ground_generation;dest.ground_sent.clear();
    }
    if(!ground_open())return;
    for(const auto& src:ground_owners){
        const auto& f=src.second.canonical;
        if(!f.revision||f.owner==dest.id)continue;
        auto& mark=dest.ground_sent[f.owner];
        if(mark==f.revision)continue;
        Message s{Kind::ground_snapshot,1};s.ground=f;
        if(!send(peer,s))return;
        mark=f.revision;
    }
}
