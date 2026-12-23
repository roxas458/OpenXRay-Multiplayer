// Separate ENet mode, separate peers: a package preflight never acquires
// Session membership, a gameplay player id, permissions, a roster entry or a
// ready signal. Even an OB ACK/Admit (or a legacy OX ready) cannot change that.
bool dropin=false;
std::optional<bootstrap::Host> probe_host;
std::optional<bootstrap::Guest> probe_guest;
struct Probe {
    std::uint64_t id{};
    std::optional<Profile> requested;
    std::optional<bootstrap::Token> offered;
    Clock::time_point started=Clock::now(),lease{};
};
std::map<ENetPeer*,Probe> probes;
std::optional<bootstrap::Offer> remote_offer;
Clock::time_point last_probe_frame{};
static std::uint64_t millis(Clock::time_point now){return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();}
void probe_left(ENetPeer* peer){
    auto it=probes.find(peer);
    if(it!=probes.end()){if(probe_host)probe_host->leave(it->second.id);probes.erase(it);}
}
void drop_probe(ENetPeer* p){probe_left(p);enet_peer_disconnect_now(p,0);}
void revoke_probes(){
    if(!probe_host)return;
    for(auto it=probes.begin();it!=probes.end();){
        auto curr=it++;auto& x=curr->second;
        if(!x.offered)continue;
        if(!send_bytes(curr->first,bootstrap::wire::control(bootstrap::wire::Control::revoke,*x.offered))){drop_probe(curr->first);continue;}
        x.offered.reset();
    }
    enet_host_flush(host);
}
void invalidate_probe(){if(probe_host){probe_host->fence();revoke_probes();}}
bool service_probe(const ENetEvent& e){
    using namespace bootstrap;
    const auto now=Clock::now();
    if(e.type==ENET_EVENT_TYPE_CONNECT){
        if(server){
            if(!probe_host||probes.size()>=max_guests||!next){drop_probe(e.peer);return true;}
            auto& peer=probes[e.peer];peer.id=next++;
            return true;
        }
        return send_bytes(remote,wire::request(profile));
    }
    if(e.type==ENET_EVENT_TYPE_DISCONNECT){
        if(!server)return false;
        probe_left(e.peer);return true;
    }
    if(e.type!=ENET_EVENT_TYPE_RECEIVE)return true;
    std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> pkt(e.packet,enet_packet_destroy);
    if(!pkt||e.channelID!=0){if(server){drop_probe(e.peer);return true;}return false;}
    const auto* d=pkt->data;const auto n=pkt->dataLength;
    if(server){
        auto it=probes.find(e.peer);
        // No production path accepts peer claims of native install. Staging
        // does not prove that the private actor inventory has been isolated.
        auto req=wire::requested(d,n);
        if(it==probes.end()||it->second.requested||!req||!compatible_world(profile,*req)){drop_probe(e.peer);return true;}
        it->second.requested=std::move(*req);return true;
    }
    const auto valid_control=[&](wire::Control c){auto t=wire::controlled(d,n,c);return t&&remote_offer&&remote_offer->token==*t;};
    if(valid_control(wire::Control::revoke)){
        if(probe_guest)probe_guest->fence();
        remote_offer.reset();last_probe_frame={};return true;
    }
    if(valid_control(wire::Control::lease)){last_probe_frame=now;return true;}
    auto f=wire::unpack(d,n);if(!f)return false;
    if(auto o=std::get_if<Offer>(&*f)){
        if(!probe_guest)probe_guest.emplace(o->token.session,o->token.peer);
        if(!probe_guest->begin(*o,profile))return false;
        remote_offer=*o;last_probe_frame=now;return true;
    }
    if(auto row=std::get_if<Piece>(&*f)){
        if(!probe_guest||!remote_offer||!probe_guest->receive(*row))return false;
        last_probe_frame=now;return true;
    }
    return false;
}
void flush_probes(Clock::time_point now){
    using namespace bootstrap;
    if(!probe_host)return;
    for(auto it=probes.begin();it!=probes.end();){
        auto curr=it++;auto* peer=curr->first;auto& m=curr->second;
        if(now-m.started>=std::chrono::milliseconds(pending_ms)){drop_probe(peer);continue;}
        if(!m.requested||travel_frozen||ground_blocked||!sent_ready)continue;
        auto writable=[&]{return peer->reliableDataInTransit<12288&&enet_list_size(&peer->outgoingCommands)<24;};
        if(!writable())continue;
        if(!m.offered){
            auto o=probe_host->offer(m.id,*m.requested,millis(now));if(!o)continue;
            if(!send_bytes(peer,wire::pack(*o))){drop_probe(peer);continue;}
            m.offered=o->token;m.lease=now;
        }
        bool failed=false;
        for(unsigned i=0;i<8&&writable();++i){
            auto row=probe_host->next(m.id);if(!row)break;
            if(!send_bytes(peer,wire::pack(*row))){failed=true;break;}
        }
        if(failed){drop_probe(peer);continue;}
        if(writable()&&now-m.lease>=std::chrono::milliseconds(600)){
            if(!send_bytes(peer,wire::control(wire::Control::lease,*m.offered))){drop_probe(peer);continue;}
            m.lease=now;
        }
    }
}
