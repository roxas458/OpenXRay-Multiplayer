// Inside Endpoint::Impl. Ground views are bounded presentation data, not an
// authority over the reporting engine's inventory. One replaceable snapshot per
// owner; one water mark per recipient/owner. No per-frame reliable queue growth.
struct GroundOwner {
    ground_loot::Book observations;
    Clock::time_point sampled{};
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
    for(auto& row:members){row.second.ground_sent.clear();row.second.ground_admit_at={};}
}
void ground_leave(std::uint64_t owner){
    ground_owners.erase(owner);ground_mirror.erase(owner);
    for(auto& row:members)row.second.ground_sent.erase(owner);
}
bool ground_observe(const ground_loot::Frame& f,const Pose& pose,bool fresh){
    if(!ground_open()||f.level!=level()||f.generation!=ground_generation || !roster.count(f.owner))return false;
    auto& row=ground_owners[f.owner];
    if(row.canonical.revision==UINT32_MAX)return false;
    if(!row.observations.accept(f,pose.position,fresh&&pose.health&&valid_pose(pose)))return false;
    row.sampled=Clock::now();
    if(!row.canonical.revision || row.canonical.drops!=row.observations.rows()){
        const auto revision=row.canonical.revision+1;
        row.canonical=f;row.canonical.revision=revision;row.canonical.drops=row.observations.rows();
    }
    return true;
}
void ground_expire(Clock::time_point now){
    for(auto& entry:ground_owners){
        auto& src=entry.second;
        if(!src.canonical.drops.empty() && now-src.sampled>=std::chrono::seconds(6)
           && src.canonical.revision<UINT32_MAX){
            src.canonical.drops.clear();++src.canonical.revision;
        }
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
