// Managed role state. All ENet polling uses copied scalar scopes and weak marks,
// never native controller callbacks. Explicit host opt-in and separate peer ACK.
std::optional<native_guest_role::Scope> host_role_scope(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    namespace ng=native_guest_actor;namespace nr=native_guest_role;
    if(!native_guest_role_host_enabled||!native_guest_actor_host_enabled||!p.native_guest_capable||!p.control||!observer_paired(peer,p,now))return {};
    const auto& c=*p.control;const auto& a=c.native_guest;const auto& g=a.game;
    if(a.retired||!a.sequence||!a.identity||!native_guest_source_current(c,now)||!observer_action_feedback(c,now)||!g.requested||g.retired||!g.sequence||!g.last||
       now<g.verified_at||now-g.verified_at>=native_guest_source_ttl)return {};
    const auto key=c.input.key();const ng::View actor{*a.identity,key.serial,a.sequence};
    const ng::GameView game{ng::game_identity(actor),actor.offer,key.serial,key.epoch,a.sequence,g.sequence,*g.last};
    return nr::scope(actor,game);
}
bool host_role_live(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto current=host_role_scope(peer,p,now);if(!current)return false;
    const auto& r=p.control->native_guest.role;
    return !r.retired&&r.request&&native_guest_role::follows(*r.request,*current)&&r.source&&r.source->alive()&&r.solved&&
        now>=r.verified_at&&now-r.verified_at<native_guest_source_ttl&&now>=r.step_at&&now-r.step_at<native_guest_source_ttl&&
        (!r.sent||(now>=r.ack_at&&r.ack_sequence&&now-r.ack_at<native_guest_view_ttl)||(!r.ack_sequence&&now-r.first_sent<native_guest_view_ttl));
}
void flush_native_guest_role(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace nr=native_guest_role;
    if(!p.control||!p.native_guest_capable)return;
    auto& r=p.control->native_guest.role;if(!r.request)return;
    if((r.source&&!host_role_live(peer,p,now))||!host_role_scope(peer,p,now))r.retired=true;
    if(r.retired)r.motion.retire();
    if(!r.retired||r.withdrawn)return;
    if(!r.sent||r.sent->sequence==UINT32_MAX){r.withdrawn=true;return;}
    if(!probe_control_room(peer))return;
    auto f=*r.sent;f.op=nr::Op::withdraw;++f.sequence;if(send_bytes(peer,nr::wire::encode(f)))r.withdrawn=true;
}
std::optional<native_guest_role::Scope> guest_role_scope(Clock::time_point now)const{
    namespace nr=native_guest_role;namespace ng=native_guest_actor;
    if(!native_guest_role_requested||!native_guest_role_local||!native_guest_role_local->alive()||!observer_pair_accepted||!observer_pair_claim||
       !observer_permit||!observer_guest_current(native_guest_role_requested->token,now))return {};
    const auto& af=native_guest_actor_mirror.view();const auto& gf=native_guest_game_mirror.view();
    if(!af||!af->row||!gf||!gf->clock||af->grant!=observer_permit->key.serial||af->world!=observer_permit->key.epoch||
       af->row->member!=observer_pair_claim->member||now-native_guest_actor_received>=native_guest_view_ttl||now-native_guest_game_received>=native_guest_view_ttl)return {};
    const ng::View actor{*af->row,af->grant,af->sequence};
    if(!ng::matches_game(actor,*gf))return {};
    const ng::GameView game{gf->identity,gf->token,gf->grant,gf->world,gf->actor_sequence,gf->sequence,*gf->clock};
    auto s=nr::scope(actor,game);return s&&nr::follows(*native_guest_role_requested,*s)?s:std::nullopt;
}
bool service_native_guest_role(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nr=native_guest_role;
    if(!observer_loopback(e.peer))return true;
    if(native_guest_motion::wire::prefix(d,n)){
        // Channel 2 is disposable. Only the exact already acknowledged
        // private own role on this same paired loopback socket can submit.
        if(!server||e.channelID!=2||!native_guest_role_host_enabled)return true;
        const auto f=native_guest_motion::wire::decode(d,n);if(!f)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;auto& r=p.control->native_guest.role;
        const auto current=host_role_scope(e.peer,p,now);
        if(!current||!host_role_live(e.peer,p,now)||!nr::follows(f->scope,*current))return true;
        const bool sleeping=sleep_blocks_host(p);
        if(sleeping){sleep_motion_fence(p);return true;}
        const auto received=native_guest_motion::millis(now);
        if(r.ack_sequence&&r.acknowledged&&now>=r.acknowledged->at&&now-r.acknowledged->at<native_guest_view_ttl&&
           native_guest_motion::exact_ack(*f,r.acknowledged->frame)){
            (void)r.motion.push(*f,received);return true;
        }
        // Channel 2 can overtake channel 0 during an ordinary grant rotation.
        // A real issued copy is only a bounded identity witness: no accepted
        // motion exists until the exact independently received ACK below.
        if(f->ack_sequence<=r.ack_sequence)return true;
        for(const auto& issued:r.issued)if(issued&&now>=issued->at&&now-issued->at<native_guest_view_ttl&&
            native_guest_motion::exact_ack(*f,issued->frame)){
            (void)r.motion.stage_before_ack(*f,issued->frame,r.ack_sequence,received);break;
        }
        return true;
    }
    if(e.channelID!=0)return true;
    const auto f=nr::wire::decode(d,n);
    if(server){
        // Client may request/release its own retained context only; cannot
        // choose actor or send active status/solver pose. ACK not evidence.
        if(!f||!native_guest_role_host_enabled)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        auto& r=p.control->native_guest.role;const auto current=host_role_scope(e.peer,p,now);
        if(!current||!nr::follows(f->scope,*current)||r.retired)return true;
        if(f->op==nr::Op::request){if(!r.request)r.request=f->scope;return true;}
        if(!r.request||!nr::follows(*r.request,f->scope))return true;
        if(f->op==nr::Op::release){r.retired=true;r.motion.retire();return true;}
        if(f->op!=nr::Op::acknowledge||!r.sent||!r.solved||!host_role_live(e.peer,p,now)||
           f->solved.role!=r.solved->role||f->solved.step>r.solved->step||f->sequence>r.sent->sequence||f->sequence<=r.ack_sequence)return true;
        // ACK must name an exact actually issued, still-current host grant.
        // Keep only three refreshes (at 250ms cadence, bounded by existing
        // 750ms view TTL); no fabricated scalar ACK extends this role.
        for(const auto& issued:r.issued)if(issued&&now>=issued->at&&now-issued->at<native_guest_view_ttl&&
            f->sequence==issued->frame.sequence&&f->solved==issued->frame.solved&&native_guest_motion::exact_scope(f->scope,issued->frame.scope)){
            // This verified, advancing OV4 receipt belongs to a separately
            // witnessed live native role. A keepalive query or menu preview
            // cannot extend either the socket or its immutable baseline slot.
            if(!probe_host||!probe_host->keep_managed_observation(f->scope.token,millis(p.started),f->scope.grant,f->sequence,millis(now)))return true;
            r.acknowledged=*issued;r.ack_sequence=f->sequence;r.ack_at=now;
            (void)r.motion.confirm_ack(*f,native_guest_motion::millis(now));break;
        }
        return true;
    }
    if(e.peer!=remote||!native_guest_role_requested)return true;
    if(!f)return false;
    const auto current=guest_role_scope(now);if(!current){native_guest_role_mirror.expire();return true;}
    if(!nr::same_owner(f->scope,*native_guest_role_requested)||f->sequence<=native_guest_role_mirror.sequence()||native_guest_role_mirror.retired())return true;
    if(native_guest_role_mirror.view()&&now-native_guest_role_received>=native_guest_view_ttl){native_guest_role_mirror.expire();return true;}
    if(!native_guest_role_mirror.apply(*current,*f))return false;
    native_guest_role_received=now;return true;
}
