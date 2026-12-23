// Fields are owner-thread only. Never queue a history of poses per subscriber;
// at most one latest record and a terminal tombstone per verified host image.
std::optional<bootstrap::BaselineId> entity_base;party_profile::Guid entity_campaign{};
std::optional<entity_probe::Stalker> entity_row;std::uint32_t entity_seq=0;
bool entity_retired=false,entity_requested=false;
entity_probe::Mirror entity_mirror;
bool matching_source(const entity_probe::Source& s)const{
    if(!probe_host||!entity_base||!(s.base==*entity_base)||s.campaign!=entity_campaign||
       ground_blocked||travel_frozen||!s.world.valid())return false;
    const auto at=profile.manifest.rfind(':');
    return at!=std::string::npos&&party_profile::manifest(s.world,std::string_view(profile.manifest).substr(at+1))==profile.manifest;
}
bool flush_entity(ENetPeer* peer,Probe& m){
    if(!m.entity_subscribed||!m.offered||!entity_row||m.entity_sent==entity_seq||(!m.entity_sent&&entity_retired))return true;
    const auto op=entity_retired?entity_probe::Op::despawn:m.entity_sent?entity_probe::Op::update:entity_probe::Op::create;
    if(!send_bytes(peer,entity_probe::wire::encode({op,*m.offered,entity_seq,*entity_row})))return false;
    m.entity_sent=entity_seq;return true;
}
