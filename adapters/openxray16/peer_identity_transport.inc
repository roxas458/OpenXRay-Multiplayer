namespace oxrmp::native {
std::map<std::uint64_t,PartyIdentity> peer_identities(){return session_ready()?endpoint->identities():std::map<std::uint64_t,PartyIdentity>{};}
std::string peer_name(std::uint64_t id){
    auto names=peer_identities();auto it=names.find(id);const auto fallback="P"+std::to_string(id);
    if(it==names.end()||it->second.nickname.empty()||!valid_nickname(it->second.nickname))return fallback;
    for(const auto& row:names)if(row.first!=id&&row.second.nickname==it->second.nickname)return it->second.nickname+" ("+fallback+")";
    return it->second.nickname;
}
std::string session_latency(){
    if(!session_ready())return {};
    const auto stats=endpoint->link_stats();if(!stats.available)return {};
    return std::to_string(stats.rtt_ms)+" / "+std::to_string(stats.jitter_ms);
}
void publish_identity(const PartyIdentity& desired){
    if(!session_ready()||!valid_party_identity(desired))return;
    static std::uint64_t last_epoch=0;static Clock::time_point next{};
    const auto now=Clock::now();if(last_epoch!=epoch){last_epoch=epoch;next={};}
    if(now<next)return;
    next=now+std::chrono::milliseconds(1200);
    const auto roster=endpoint->identities();const auto i=roster.find(endpoint->id());
    if(i!=roster.end()&&i->second.nickname==desired.nickname&&i->second.faction==desired.faction)return;
    endpoint->set_identity(desired); // retry only while desired differs from the host's confirmed state
}
}
