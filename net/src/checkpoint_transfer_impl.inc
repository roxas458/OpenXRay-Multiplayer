// Dedicated authenticated checkpoint-only mode. No ordinary OX/OB
// dispatch, Ready, gameplay authority, filename or native load command.
bool checkpoint_only=false;
ENetHost* checkpoint_listener=nullptr;
struct CheckpointAttachment{
    lifetime::Mark owner;Profile target;bootstrap::BaselineId base;party_profile::Guid campaign;std::uint32_t generation{};
    std::thread::id thread;
};
std::optional<CheckpointAttachment> checkpoint_attachment;
static bool checkpoint_same_profile(const Profile& a,const Profile& b)noexcept{
    return a.game==b.game&&a.protocol==b.protocol&&a.adapter==b.adapter&&a.manifest==b.manifest;
}
std::uint64_t checkpoint_session{},checkpoint_serial{};
struct CheckpointSource{
    Profile target;party_profile::Guid campaign;bootstrap::BaselineId base;
    checkpoint_transfer::Digest digest,content;std::shared_ptr<const Bytes> bytes;lifetime::Mark native;
};
std::optional<CheckpointSource> checkpoint_source;
std::optional<bootstrap::BaselineId> checkpoint_last_base;
std::vector<remote_member_auth::CredentialPtr> checkpoint_approved;
enum class CheckpointNativePhase{idle,requested,approved,awaiting_ack,acknowledged,confirming,active};
struct CheckpointNativeOwner{
    CheckpointNativePhase phase=CheckpointNativePhase::idle;
    std::uint64_t request_serial{};
    lifetime::Mark owner;std::optional<lifetime::Owner> pending;
    Clock::time_point changed{},heartbeat{};
    std::shared_ptr<checkpoint_transfer::LiveProof> proof;
    bool current(Clock::time_point now)const noexcept{
        namespace ct=checkpoint_transfer;
        if(phase==CheckpointNativePhase::idle)return true;
        if(!request_serial||changed==Clock::time_point{}||now<changed)return false;
        if(phase==CheckpointNativePhase::active)return owner.alive()&&proof&&proof->live();
        // Host pending approval has a distinct long UI budget. Once a local
        // native owner is bound, the short ACK/confirmation budget applies.
        if(phase!=CheckpointNativePhase::requested&&!owner.alive())return false;
        return now-changed<(phase==CheckpointNativePhase::requested?ct::native_request_timeout:ct::idle_timeout);
    }
};
enum class CheckpointLoadPhase{idle,requested,grant_pending,granted,loading,resuming,awaiting_ack,finished};
struct CheckpointLoadOwner{
    CheckpointLoadPhase phase=CheckpointLoadPhase::idle;
    std::uint64_t serial{};
    lifetime::Mark route,install;
    std::optional<lifetime::Owner> reservation;
    Clock::time_point deadline{},challenge_deadline{};
    Bytes challenge;
    bool held()const noexcept{return phase==CheckpointLoadPhase::loading||phase==CheckpointLoadPhase::resuming||phase==CheckpointLoadPhase::awaiting_ack;}
    bool reserved()const noexcept{return phase!=CheckpointLoadPhase::idle&&phase!=CheckpointLoadPhase::finished;}
    bool exposed()const noexcept{return phase==CheckpointLoadPhase::granted||held();}
    bool current(Clock::time_point now,bool guest)const noexcept{
        namespace ct=checkpoint_transfer;
        if(phase==CheckpointLoadPhase::idle)return true;
        if(guest&&(!route.alive()||((phase==CheckpointLoadPhase::resuming||phase==CheckpointLoadPhase::finished)&&!install.alive())))return false;
        if(phase==CheckpointLoadPhase::finished)return true;
        if(!serial||now>=deadline||deadline-now>ct::native_load_timeout)return false;
        return (phase!=CheckpointLoadPhase::resuming&&phase!=CheckpointLoadPhase::awaiting_ack)||(challenge_deadline!=Clock::time_point{}&&now<challenge_deadline);
    }
};
// Only an authenticated, already completed checkpoint peer in its exact
// one-shot reservation can hold ENet through a synchronous native loader.
// Once that reservation ends, restore the pinned defaults immediately.
static void checkpoint_load_timeout(ENetPeer* peer,bool reserved)noexcept{
    if(!peer)return;
    const auto ms=static_cast<enet_uint32>(std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::native_load_timeout).count());
    if(reserved)enet_peer_timeout(peer,ENET_PEER_TIMEOUT_LIMIT,ms,ms);
    else enet_peer_timeout(peer,0,0,0);
}
struct CheckpointPeer{
    lifetime::Owner link;
    Clock::time_point started{},activity{},pulse{};
    checkpoint_transfer::Phase phase=checkpoint_transfer::Phase::waiting;
    std::optional<checkpoint_transfer::Selection> selected;
    std::unique_ptr<remote_member_auth::Host> auth;
    std::uint64_t serial{},offset{},received_serial{};bool confirmed{};
    CheckpointNativeOwner native;CheckpointLoadOwner load;
};
std::map<ENetPeer*,CheckpointPeer> checkpoint_peers;
checkpoint_transfer::ClientHello checkpoint_local;
std::optional<checkpoint_transfer::Selection> checkpoint_selected;
std::unique_ptr<remote_member_auth::Guest> checkpoint_guest_auth;
remote_member_auth::CredentialPtr checkpoint_guest_credential;
std::optional<lifetime::Owner> checkpoint_link;
checkpoint_transfer::Phase checkpoint_phase=checkpoint_transfer::Phase::waiting;
Clock::time_point checkpoint_activity{};
std::uint64_t checkpoint_received_serial{},checkpoint_received_bytes{},checkpoint_sent_serial{};
CheckpointNativeOwner checkpoint_native;CheckpointLoadOwner checkpoint_load;
std::shared_ptr<Bytes> checkpoint_receiving;
checkpoint_digest::Sha256 checkpoint_receive_hash;
std::uint64_t checkpoint_receive_receipt=14695981039346656037ull;
std::shared_ptr<const Bytes> checkpoint_image;
std::shared_ptr<checkpoint_transfer::LiveProof> checkpoint_live;
bool checkpoint_attached_current()const noexcept{
    if(!checkpoint_listener||!checkpoint_attachment||checkpoint_only||!host||!server||relay||
       !local_control_address||self!=1||!session||!sent_ready||!ground_open()||travel_frozen||dialogue_blocked)return false;
    const auto& a=*checkpoint_attachment;
    if(!a.owner.alive()||a.thread!=std::this_thread::get_id()||a.generation!=ground_generation||
       !checkpoint_same_profile(a.target,profile))return false;
    // The launcherless Shared Campaign host is an ordinary Session. Its
    // independent native writer/epoch owner supplies the exact attachment
    // scope; do not activate any legacy drop-in observer capability.
    if(!dropin)return !probe_host;
    // The old optional native probe path has a stricter already-published
    // stock snapshot. Never weaken it to the ordinary writer-only condition.
    return probe_host&&entity_base&&a.base==*entity_base&&a.campaign==entity_campaign;
}
bool checkpoint_server_active()const noexcept{return host&&server&&(checkpoint_only||checkpoint_attached_current());}
ENetHost* checkpoint_socket()const noexcept{return checkpoint_only?host:checkpoint_listener;}
bool checkpoint_source_current()const noexcept{
    if(!checkpoint_server_active()||!checkpoint_source||!checkpoint_source->native.alive()||!checkpoint_source->bytes)return false;
    return checkpoint_only||(checkpoint_source->base==checkpoint_attachment->base&&
        checkpoint_source->campaign==checkpoint_attachment->campaign&&checkpoint_same_profile(checkpoint_source->target,checkpoint_attachment->target));
}
void checkpoint_revoke()noexcept{
    for(auto& row:checkpoint_peers)enet_peer_disconnect_now(row.first,0);
    checkpoint_peers.clear();checkpoint_source.reset();
}
void checkpoint_stop_attached()noexcept{
    if(!checkpoint_listener)return;
    checkpoint_revoke();enet_host_destroy(checkpoint_listener);checkpoint_listener=nullptr;
    checkpoint_attachment.reset();checkpoint_last_base.reset();checkpoint_approved.clear();checkpoint_session=checkpoint_serial=0;
}
void checkpoint_drop(ENetPeer* peer){
    checkpoint_peers.erase(peer);enet_peer_disconnect_now(peer,0);
}
bool checkpoint_client_current(Clock::time_point now)const noexcept{
    namespace ct=checkpoint_transfer;
    if(server||!checkpoint_link||!checkpoint_link->mark().alive()||now<started||now-started>=ct::hard_timeout||
       checkpoint_activity==Clock::time_point{}||now<checkpoint_activity||
       !checkpoint_native.current(now)||!checkpoint_load.current(now,true)||
       (checkpoint_native.phase!=CheckpointNativePhase::idle&&!checkpoint_native.owner.alive()))return false;
    if(checkpoint_phase==ct::Phase::complete){
        // A held loading reservation is NOT a fresh Completed. It only
        // keeps this dedicated transport around for the exact post-load proof.
        if(checkpoint_load.held())return checkpoint_load.reservation&&checkpoint_load.reservation->mark().alive();
        return checkpoint_live&&checkpoint_live->live();
    }
    const auto age=now-checkpoint_activity;
    // The title may need a bounded asynchronous target-level scan or local
    // invitation import before it explicitly authorizes authentication.
    return checkpoint_phase==ct::Phase::selected?age<std::chrono::seconds(120):age<ct::idle_timeout;
}
static remote_member_auth::Scope checkpoint_scope(const checkpoint_transfer::Selection& selected){
    return {selected.offer,checkpoint_transfer::auth_content(selected)};
}
static bool checkpoint_binding(const personal::Binding& b,const bootstrap::Offer& o){
    return b.manifest()==o.target.manifest&&b.campaign()==o.campaign&&b.player()!=b.campaign()&&b.player()!=personal::Guid{};
}
const remote_member_auth::Grant* checkpoint_host_grant(const CheckpointPeer& row)const{
    return row.auth&&row.selected&&checkpoint_source_current()?
        row.auth->grant(checkpoint_scope(*row.selected),row.link.mark()):nullptr;
}
const remote_member_auth::Grant* checkpoint_guest_grant()const{
    return checkpoint_guest_auth&&checkpoint_selected&&checkpoint_link?
        checkpoint_guest_auth->grant(checkpoint_scope(*checkpoint_selected),checkpoint_link->mark()):nullptr;
}
static bool checkpoint_peer_address(const ENetPeer* peer){
    char address[16]{};
    return peer&&enet_address_get_host_ip(&peer->address,address,sizeof address)==0&&local_ipv4(address);
}
bool checkpoint_signed_send(ENetPeer* peer,CheckpointPeer& row,const remote_member_auth::Grant& grant,
        checkpoint_transfer::Op op,const Bytes& bytes,bool& sent){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;sent=false;
    if(!row.selected||row.serial==UINT64_MAX)return false;
    ct::Data frame{op,row.selected->offer.token,row.serial+1,row.offset,bytes};
    const auto body=ct::wire::payload(frame);if(body.empty())return false;
    if(!bulk_room(peer,body.size()+32))return true; // do not build a queued unbounded file
    const auto tag=grant.sign(ra::Direction::host_to_guest,frame.serial,body.data(),body.size());
    if(!tag)return false;frame.tag=*tag;
    if(!send_bytes(peer,ct::wire::encode(frame)))return false;
    ++row.serial;row.activity=Clock::now();sent=true;return true;
}
bool checkpoint_signed_receive(const checkpoint_transfer::Data& frame,const remote_member_auth::Grant& grant,
        remote_member_auth::Direction direction)const{
    const auto body=checkpoint_transfer::wire::payload(frame);
    return !body.empty()&&grant.verify(direction,frame.serial,body.data(),body.size(),frame.tag);
}
bool checkpoint_select(ENetPeer* peer,CheckpointPeer& row,const checkpoint_transfer::ClientHello& hello){
    namespace ct=checkpoint_transfer;
    if(row.selected||!checkpoint_source_current()||!ct::world_matches(hello.world,checkpoint_source->target)||
       checkpoint_serial>=UINT64_MAX-1)return false;
    const auto& src=*checkpoint_source;const auto ordinal=++checkpoint_serial;
    bootstrap::Offer offer{{checkpoint_session,src.base.epoch,ordinal+1,ordinal},src.target,src.base,
        0,0,src.base.receipt,src.campaign,bootstrap::Basis::checkpoint_bound};
    ct::Selection selection{offer,src.digest,src.content};
    if(!ct::valid(selection)||!send_bytes(peer,ct::wire::selection(selection)))return false;
    row.selected=std::move(selection);row.phase=ct::Phase::selected;row.activity=Clock::now();return true;
}
bool checkpoint_host_frame(ENetPeer* peer,CheckpointPeer& row,const std::uint8_t* d,std::size_t n){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;const auto now=ct::now_ms();
    if(!checkpoint_source_current()||!row.native.current(Clock::now())||!row.load.current(Clock::now(),false))return false;
    if(auto hello=ct::wire::hello(d,n))return checkpoint_select(peer,row,*hello);
    if(!row.selected)return false;
    if(ra::wire::prefix(d,n)){
        const auto frame=ra::wire::decode(d,n);if(!frame||!(frame->token==row.selected->offer.token))return false;
        if(frame->op==ra::Op::hello&&!row.auth&&row.phase==ct::Phase::selected){
            ra::CredentialPtr chosen;
            for(const auto& local:checkpoint_approved)if(local&&local->binding().player()==frame->member&&
               checkpoint_binding(local->binding(),row.selected->offer)){
                if(chosen)return false;chosen=local;
            }
            if(!chosen)return false; // no peer-selected credential lookup or enrollment
            row.auth=std::make_unique<ra::Host>(chosen,checkpoint_scope(*row.selected),row.link.mark(),true,now);
            const auto response=row.auth->challenge(*frame,now);
            if(!response||!send_bytes(peer,ra::wire::encode(*response)))return false;
            row.activity=Clock::now();return true;
        }
        if(frame->op==ra::Op::response&&row.auth&&row.phase==ct::Phase::selected){
            const auto response=row.auth->confirm(*frame,now);
            const auto* grant=checkpoint_host_grant(row);if(!response||!grant)return false;
            // Another authenticated socket already owns this stable member.
            // An unproved claim never reserves a credential or displaces it.
            for(const auto& other:checkpoint_peers)if(other.first!=peer){
                const auto* existing=checkpoint_host_grant(other.second);
                if(existing&&existing->binding().player()==grant->binding().player())return false;
            }
            if(!reserve_checkpoint_member(grant->binding(),row.link.mark())||!send_bytes(peer,ra::wire::encode(*response)))return false;
            row.phase=ct::Phase::authenticated;row.activity=Clock::now();return true;
        }
        return false;
    }
    const auto frame=ct::wire::decode(d,n);const auto* grant=checkpoint_host_grant(row);
    if(!frame||!grant||row.received_serial==UINT64_MAX||frame->serial!=row.received_serial+1||
       !(frame->token==row.selected->offer.token)||frame->offset!=row.selected->offer.base.byte_count||
       !checkpoint_signed_receive(*frame,*grant,ra::Direction::guest_to_host))return false;
    const auto at=Clock::now();auto& native=row.native;auto& load=row.load;
    if(frame->op==ct::Op::complete){
        if(row.phase!=ct::Phase::verified||frame->serial!=1)return false;
        row.phase=ct::Phase::complete;
    }else{
        // The completed checkpoint alone never starts this transition.
        // Authenticated member claims still require exact local approval.
        if(row.phase!=ct::Phase::complete||!row.confirmed||!native.current(at)||!load.current(at,false))return false;
        if(frame->op==ct::Op::load_reserve){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::idle)return false;
            load.serial=frame->serial;load.deadline=at+ct::native_load_timeout;load.phase=CheckpointLoadPhase::grant_pending;
        }else if(frame->op==ct::Op::load_started){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::granted)return false;
            load.phase=CheckpointLoadPhase::loading; // no more ordinary freshness pulses in this hold
        }else if(frame->op==ct::Op::load_resume){
            const auto challenge=ct::load_challenge(frame->bytes);
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::loading||
               !challenge||challenge->reservation!=load.serial||!load.challenge.empty())return false;
            load.challenge=frame->bytes;load.challenge_deadline=std::min(load.deadline,at+ct::native_load_challenge_timeout);
            load.phase=CheckpointLoadPhase::resuming;
        }else if(frame->op==ct::Op::load_recheck_ack){
            if(native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::awaiting_ack||
               load.challenge.empty()||frame->bytes!=load.challenge)return false;
            load.phase=CheckpointLoadPhase::finished;load.challenge.clear();checkpoint_load_timeout(peer,false);
        }else if(frame->op==ct::Op::native_request){
            if(native.phase!=CheckpointNativePhase::idle||load.reserved())return false;
            native.pending.emplace();native.phase=CheckpointNativePhase::requested;native.request_serial=frame->serial;native.changed=at;
        }else if(frame->op==ct::Op::native_ack){
            if(native.phase!=CheckpointNativePhase::awaiting_ack||!native.owner.alive())return false;
            native.phase=CheckpointNativePhase::acknowledged;native.changed=at;
        }else if(frame->op==ct::Op::native_keepalive){
            if((native.phase!=CheckpointNativePhase::confirming&&native.phase!=CheckpointNativePhase::active)||
               !native.owner.alive()||!native.proof)return false;
            if(native.phase==CheckpointNativePhase::active&&!native.proof->live())return false;
            if(native.phase==CheckpointNativePhase::confirming){
                native.phase=CheckpointNativePhase::active;native.changed=at;
            }
            native.proof->at.store(now,std::memory_order_release);
        }else return false;
    }
    row.received_serial=frame->serial;row.activity=at;return true;
}
bool checkpoint_guest_signed_send(checkpoint_transfer::Op op,const remote_member_auth::Grant& grant,const Bytes& payload={}){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
    if(!checkpoint_selected||!checkpoint_image||checkpoint_sent_serial==UINT64_MAX)return false;
    ct::Data frame{op,checkpoint_selected->offer.token,checkpoint_sent_serial+1,checkpoint_selected->offer.base.byte_count,payload};
    const auto body=ct::wire::payload(frame);
    const auto tag=grant.sign(ra::Direction::guest_to_host,frame.serial,body.data(),body.size());
    if(!tag)return false;frame.tag=*tag;
    if(!bulk_room(remote,body.size()+32)||!send_bytes(remote,ct::wire::encode(frame)))return false;
    ++checkpoint_sent_serial;return true;
}
bool checkpoint_guest_frame(const std::uint8_t* d,std::size_t n){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;const auto now=ct::now_ms();
    if(auto selection=ct::wire::selection(d,n)){
        if(checkpoint_phase!=ct::Phase::waiting||checkpoint_selected||!ct::world_matches(checkpoint_local.world,selection->offer.target))return false;
        // Only presented metadata. The title must perform exact mounted
        // content verification and explicit local invitation/credential
        // selection before authorize_checkpoint_transfer may send a proof.
        checkpoint_selected=std::move(*selection);checkpoint_phase=ct::Phase::selected;checkpoint_activity=Clock::now();return true;
    }
    if(!checkpoint_selected||!checkpoint_guest_auth)return false;
    if(ra::wire::prefix(d,n)){
        const auto frame=ra::wire::decode(d,n);if(!frame||checkpoint_phase!=ct::Phase::selected)return false;
        if(frame->op==ra::Op::challenge){
            const auto response=checkpoint_guest_auth->answer(*frame,now);
            if(!response||!send_bytes(remote,ra::wire::encode(*response)))return false;
            checkpoint_activity=Clock::now();return true;
        }
        if(frame->op==ra::Op::finish&&checkpoint_guest_auth->finish(*frame,now)&&checkpoint_guest_grant()){
            checkpoint_phase=ct::Phase::authenticated;checkpoint_activity=Clock::now();return true;
        }return false;
    }
    const auto frame=ct::wire::decode(d,n);const auto* grant=checkpoint_guest_grant();
    if(!frame||!grant||!(frame->token==checkpoint_selected->offer.token)||
       checkpoint_received_serial==UINT64_MAX||frame->serial!=checkpoint_received_serial+1||
       !checkpoint_signed_receive(*frame,*grant,ra::Direction::host_to_guest))return false;
    const auto total=checkpoint_selected->offer.base.byte_count;
    if(frame->op==ct::Op::begin){
        if(checkpoint_phase!=ct::Phase::authenticated||frame->offset||!checkpoint_size::valid_image(total))return false;
        checkpoint_receiving=std::make_shared<Bytes>();checkpoint_receiving->reserve(static_cast<std::size_t>(total));
        checkpoint_phase=ct::Phase::receiving;
    }else if(frame->op==ct::Op::chunk){
        if(checkpoint_phase!=ct::Phase::receiving||!checkpoint_receiving||frame->offset!=checkpoint_received_bytes||
           checkpoint_received_bytes>=total)return false;
        const auto left=total-checkpoint_received_bytes,expected=std::min<std::uint64_t>(ct::chunk_bytes,left);
        if(frame->bytes.size()!=expected)return false;
        if(!checkpoint_receive_hash.update(frame->bytes.data(),frame->bytes.size()))return false;
        for(auto byte:frame->bytes){checkpoint_receive_receipt^=byte;checkpoint_receive_receipt*=1099511628211ull;}
        checkpoint_receiving->insert(checkpoint_receiving->end(),frame->bytes.begin(),frame->bytes.end());
        checkpoint_received_bytes+=expected;
    }else if(frame->op==ct::Op::end){
        if(checkpoint_phase!=ct::Phase::receiving||!checkpoint_receiving||frame->offset!=total||checkpoint_received_bytes!=total||
           checkpoint_receiving->size()!=total||!ct::valid_header(*checkpoint_receiving)||
           checkpoint_receive_receipt!=checkpoint_selected->offer.base.receipt||
           checkpoint_receive_hash.finish()!=checkpoint_selected->digest)return false;
        checkpoint_image=std::move(checkpoint_receiving); // immutable only after actual full image verification
        ct::Data complete{ct::Op::complete,checkpoint_selected->offer.token,1,total};
        const auto body=ct::wire::payload(complete);
        const auto tag=grant->sign(ra::Direction::guest_to_host,complete.serial,body.data(),body.size());
        if(!tag)return false;complete.tag=*tag;
        if(!send_bytes(remote,ct::wire::encode(complete)))return false;
        checkpoint_sent_serial=complete.serial;
        checkpoint_phase=ct::Phase::verified; // wait exact authenticated host confirmation
    }else if(frame->op==ct::Op::confirmed){
        if(checkpoint_phase!=ct::Phase::verified||!checkpoint_image||frame->offset!=total)return false;
        checkpoint_live=std::make_shared<ct::LiveProof>();checkpoint_live->at.store(now,std::memory_order_release);
        checkpoint_phase=ct::Phase::complete;
    }else if(frame->op==ct::Op::pulse){
        if(checkpoint_phase!=ct::Phase::complete||frame->offset!=total)return false;
        if(checkpoint_load.held()){
            // A valid ordered pre-stall pulse can cross the start request.
            // Consume its signed sequence for continuity, NEVER its age.
            if(!checkpoint_load.current(Clock::now(),true)||checkpoint_live)return false;
        }else{
            if(!checkpoint_live||!checkpoint_live->live())return false;
            if(checkpoint_native.phase==CheckpointNativePhase::active){
                if(!checkpoint_native.current(Clock::now()))return false;
                checkpoint_native.proof->at.store(now,std::memory_order_release);
            }
            checkpoint_live->at.store(now,std::memory_order_release);
        }
    }else if(frame->op==ct::Op::load_granted){
        auto& load=checkpoint_load;
        if(checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           checkpoint_native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::requested||
           !load.current(Clock::now(),true)||!load.reservation||frame->offset!=total)return false;
        load.phase=CheckpointLoadPhase::granted;checkpoint_load_timeout(remote,true);
    }else if(frame->op==ct::Op::load_rechecked){
        auto& load=checkpoint_load;
        if(checkpoint_phase!=ct::Phase::complete||checkpoint_live||
           checkpoint_native.phase!=CheckpointNativePhase::idle||load.phase!=CheckpointLoadPhase::resuming||
           !load.current(Clock::now(),true)||!load.reservation||frame->offset!=total||
           load.challenge.empty()||frame->bytes!=load.challenge||
           !checkpoint_guest_signed_send(ct::Op::load_recheck_ack,*grant,load.challenge))return false;
        // The host did not know this CNG nonce before the actual post-load
        // local owner existed. Only its exact signed echo creates NEW proof.
        checkpoint_live=std::make_shared<ct::LiveProof>();checkpoint_live->at.store(now,std::memory_order_release);
        load.phase=CheckpointLoadPhase::finished;load.reservation.reset();load.challenge.clear();
        checkpoint_load_timeout(remote,false);
    }else if(frame->op==ct::Op::native_approved||frame->op==ct::Op::native_confirmed){
        auto& native=checkpoint_native;const auto at=Clock::now();
        if(checkpoint_phase!=ct::Phase::complete||!checkpoint_live||!checkpoint_live->live()||
           frame->offset!=total||!native.current(at)||!native.owner.alive())return false;
        if(frame->op==ct::Op::native_approved){
            if(native.phase!=CheckpointNativePhase::requested||
               !checkpoint_guest_signed_send(ct::Op::native_ack,*grant))return false;
            native.phase=CheckpointNativePhase::acknowledged;native.changed=at;
        }else{
            if(native.phase!=CheckpointNativePhase::acknowledged||native.proof)return false;
            native.proof=std::make_shared<ct::LiveProof>();
            if(!checkpoint_guest_signed_send(ct::Op::native_keepalive,*grant))return false;
            native.proof->at.store(now,std::memory_order_release);
            native.phase=CheckpointNativePhase::active;native.changed=native.heartbeat=at;
        }
    }else return false;
    checkpoint_received_serial=frame->serial;checkpoint_activity=Clock::now();return true;
}
bool service_checkpoint_transfer(const ENetEvent& e){
    namespace ct=checkpoint_transfer;
    try{
        // A primary loopback ENetPeer is never a checkpoint peer, even if
        // its packet has a matching magic. The attached host has its own
        // actual ENetHost and only this dedicated dispatcher may read it.
        if(!e.peer||e.peer->host!=checkpoint_socket()){
            if(e.type==ENET_EVENT_TYPE_RECEIVE&&e.packet)enet_packet_destroy(e.packet);
            return false;
        }
        if(e.type==ENET_EVENT_TYPE_CONNECT){
            if(server){
                if(e.data!=ct::capability||!checkpoint_peer_address(e.peer)||!checkpoint_source_current()||
                   checkpoint_peers.size()>=bootstrap::max_managed_guests){checkpoint_drop(e.peer);return true;}
                auto& row=checkpoint_peers[e.peer];row.started=row.activity=Clock::now();return true;
            }
            return e.peer==remote&&send_bytes(remote,ct::wire::hello(checkpoint_local));
        }
        if(e.type==ENET_EVENT_TYPE_DISCONNECT){
            if(!server)return false;
            checkpoint_peers.erase(e.peer);return true;
        }
        if(e.type!=ENET_EVENT_TYPE_RECEIVE)return true;
        std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> packet(e.packet,&enet_packet_destroy);
        if(!packet||e.channelID!=0||packet->dataLength>ct::packet_limit){
            if(server){checkpoint_drop(e.peer);return true;}return false;
        }
        if(server){
            const auto it=checkpoint_peers.find(e.peer);
            if(it==checkpoint_peers.end()||!checkpoint_host_frame(e.peer,it->second,packet->data,packet->dataLength))checkpoint_drop(e.peer);
            return true;
        }
        return e.peer==remote&&checkpoint_guest_frame(packet->data,packet->dataLength);
    }catch(...){if(server){checkpoint_drop(e.peer);return true;}return false;}
}
void flush_checkpoint_transfer(Clock::time_point now){
    namespace ct=checkpoint_transfer;
    if(!checkpoint_source_current()){checkpoint_revoke();return;}
    for(auto it=checkpoint_peers.begin();it!=checkpoint_peers.end();){
        auto current=it++;auto* peer=current->first;auto& row=current->second;
        try{
            const auto allowed=row.phase==ct::Phase::selected&&!row.auth?std::chrono::seconds(120):ct::idle_timeout;
            if(now<row.started||now-row.started>=ct::hard_timeout||now<row.activity||
               (!row.load.reserved()&&now-row.activity>=allowed)||!row.load.current(now,false)||
               !row.native.current(now)||peer->state!=ENET_PEER_STATE_CONNECTED){checkpoint_drop(peer);continue;}
            if(row.phase==ct::Phase::waiting||row.phase==ct::Phase::selected)continue;
            const auto* grant=checkpoint_host_grant(row);if(!grant){checkpoint_drop(peer);continue;}
            bool sent=false;
            if(row.phase==ct::Phase::authenticated){
                if(!checkpoint_signed_send(peer,row,*grant,ct::Op::begin,{},sent)){checkpoint_drop(peer);continue;}
                if(!sent)continue;row.phase=ct::Phase::receiving;
            }
            if(row.phase==ct::Phase::receiving){
                const auto& image=*checkpoint_source->bytes;
                bool failed=false;
                // Even a very fast LAN never queues an entire save. Both
                // the per-poll work and actual ENet reliable span are bounded.
                for(unsigned budget=0;budget<6&&row.offset<image.size();++budget){
                    if(!checkpoint_source_current()){failed=true;break;}
                    const auto size=std::min<std::uint64_t>(ct::chunk_bytes,image.size()-row.offset);
                    Bytes part(image.begin()+static_cast<std::size_t>(row.offset),image.begin()+static_cast<std::size_t>(row.offset+size));
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::chunk,part,sent)){failed=true;break;}
                    if(!sent)break;row.offset+=size;
                }
                if(failed){checkpoint_drop(peer);continue;}
                if(row.offset==image.size()){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::end,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent)row.phase=ct::Phase::verified;
                }
            }
            if(row.phase==ct::Phase::complete&&!row.load.held()&&(!row.confirmed||now>=row.pulse+std::chrono::milliseconds(500))){
                if(!checkpoint_signed_send(peer,row,*grant,row.confirmed?ct::Op::pulse:ct::Op::confirmed,{},sent)){checkpoint_drop(peer);continue;}
                if(sent){row.confirmed=true;row.pulse=Clock::now();}
            }
            auto& native=row.native;
            if(row.phase==ct::Phase::complete&&row.confirmed){
                auto& load=row.load;
                if(load.phase==CheckpointLoadPhase::grant_pending){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::load_granted,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){load.phase=CheckpointLoadPhase::granted;checkpoint_load_timeout(peer,true);}
                }else if(load.phase==CheckpointLoadPhase::resuming){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::load_rechecked,load.challenge,sent)){checkpoint_drop(peer);continue;}
                    // Preserve only this reserved ENet timeout until the
                    // authenticated guest proves it consumed the fresh echo.
                    if(sent)load.phase=CheckpointLoadPhase::awaiting_ack;
                }
                if(native.phase==CheckpointNativePhase::approved){
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::native_approved,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){native.phase=CheckpointNativePhase::awaiting_ack;native.changed=Clock::now();}
                }else if(native.phase==CheckpointNativePhase::acknowledged){
                    if(!native.proof)native.proof=std::make_shared<ct::LiveProof>();
                    if(!checkpoint_signed_send(peer,row,*grant,ct::Op::native_confirmed,{},sent)){checkpoint_drop(peer);continue;}
                    if(sent){native.phase=CheckpointNativePhase::confirming;native.changed=Clock::now();}
                    // Only the guest's first authenticated heartbeat makes
                    // the matched host receipt usable, not this outbound send.
                }
            }
        }catch(...){checkpoint_drop(peer);}
    }
}
bool flush_checkpoint_native_guest(Clock::time_point now){
    namespace ct=checkpoint_transfer;
    auto& native=checkpoint_native;
    if(native.phase!=CheckpointNativePhase::active)return true;
    if(!native.current(now)||!native.owner.alive())return false;
    if(now<native.heartbeat+std::chrono::milliseconds(500))return true;
    const auto* grant=checkpoint_guest_grant();if(!grant)return false;
    if(!bulk_room(remote,ct::wire::signed_header+32))return true;
    if(!checkpoint_guest_signed_send(ct::Op::native_keepalive,*grant))return false;
    native.heartbeat=Clock::now();return true;
}
void poll_attached_checkpoint_transfer()noexcept{
    if(!checkpoint_listener)return;
    if(!checkpoint_attached_current()){checkpoint_stop_attached();return;}
    try{
        ENetEvent event{};
        for(unsigned budget=0;budget<32;++budget){
            const auto rc=enet_host_service(checkpoint_listener,&event,0);
            if(rc<0){checkpoint_stop_attached();return;}
            if(!rc)break;
            if(!service_checkpoint_transfer(event)){checkpoint_stop_attached();return;}
        }
        if(!checkpoint_attached_current()){checkpoint_stop_attached();return;}
        flush_checkpoint_transfer(Clock::now());enet_host_flush(checkpoint_listener);
    }catch(...){checkpoint_stop_attached();}
}
