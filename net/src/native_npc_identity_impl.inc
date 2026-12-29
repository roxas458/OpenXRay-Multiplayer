// Optional OV3 name catalogue for the exact current own native NPSB actor.
// Host derives identity from same complete actual ON image; the client may
// subscribe, but cannot supply a name, entity, source path or gameplay verb.
std::optional<native_npc_identity::Rows> native_npc_identity_near(const native_guest_actor::Observation& own,Clock::time_point now)const{
    namespace names=native_npc_identity;
    if(!npc_image||npc_identity_rows.size()!=npc_image->rows.size()||now<npc_observed||now-npc_observed>=std::chrono::milliseconds(600)||ground_blocked||travel_frozen)return {};
    using Near=std::pair<double,const names::Row*>;
    std::vector<Near> nearby;nearby.reserve(npc_identity_rows.size());
    for(std::size_t n=0;n<npc_identity_rows.size();++n){
        const auto& id=npc_identity_rows[n];const auto& pose=npc_image->rows[n];
        if(id.id!=pose.id||id.model!=pose.model||!names::valid(id))return {};
        double sq=0.;for(unsigned axis=0;axis<3;++axis){const auto d=double(pose.cm[axis])-own.body.position[axis];sq+=d*d;}
        // Renderer shows at most 32 NPCs within 150m. Keep bounded margin
        // for its local camera height/interpolation; never invent missing labels.
        if(sq<=16000.0*16000.0)nearby.emplace_back(sq,&id);
    }
    ranked_prefix(nearby,names::max_rows,[](const auto& a,const auto& b){return std::tie(a.first,a.second->id)<std::tie(b.first,b.second->id);});
    names::Rows out;out.reserve(nearby.size());for(const auto& item:nearby)out.push_back(*item.second);
    std::sort(out.begin(),out.end(),[](const auto& a,const auto& b){return a.id<b.id;});return out;
}
bool flush_native_npc_identity(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace names=native_npc_identity;
    if(!p.native_guest_capable||!p.control)return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.names;
    if(!stage.requested||actor.retired||!actor.identity||!actor.sequence||!native_guest_actor_host_enabled||
       !observer_paired(peer,p,now)||!native_guest_source_current(c,now))return true; // OV1 withdrawal independently fences this stream
    const auto key=c.input.key();
    const names::Scope current{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(!stage.scope||!names::same_owner(*stage.scope,current))return true;
    const auto fresh=native_npc_identity_near(*actor.identity,now);
    const names::Rows empty;const auto& candidate=fresh?*fresh:empty;
    // A moving recipient can change near-set ordering before any dense
    // catalogue completes. Preserve an immutable cursor while its actual
    // host identity rows still exist unchanged; mere relevance changes do
    // not invalidate names. Actual rename/despawn/model withdrawal does.
    if(stage.pending&&(!fresh||!names::still_exact(*stage.pending,npc_identity_rows)||now-stage.started>=std::chrono::milliseconds(1100))){stage.pending.reset();stage.offset=0;}
    if(!stage.pending){
        // Unchanged names use a tiny pulse bound to a strictly newer actual
        // native actor receipt; do not rebuild or flicker a full 64-row image.
        // An aborted newer prefix reset the guest view. A pulse for the
        // older completed catalogue cannot repair that partial generation.
        if(stage.last&&*stage.last==candidate&&names::can_pulse(stage.sequence,stage.last_complete)){
            if(!fresh)return true;
            if(!stage.repair_requested){
                if(now-stage.sent<std::chrono::milliseconds(700)||current.actor_sequence<=stage.scope->actor_sequence)return true;
                const names::Page pulse{names::Op::pulse,current,stage.sequence,0,0,{}};
                if(!send_bytes(peer,names::wire::encode(pulse)))return false;
                stage.scope=current;stage.sent=now;return true;
            }
        }
        if(stage.sequence==UINT32_MAX)return true;
        // A same-owner read-only repair never restarts an in-flight cursor
        // or remints an old label lifetime. Send the next genuine sample.
        if(fresh)stage.repair_requested=false;
        ++stage.sequence;stage.pending=candidate;stage.offset=0;stage.started=now;stage.scope=current;
    }
    // Independent paged names stay on the bulk lane, below host movement/clock/body.
    for(unsigned n=0;n<2;++n){
        const auto& rows=*stage.pending;const auto end=std::min<std::size_t>(rows.size(),stage.offset+names::page_size);
        const names::Page packet{names::Op::snapshot,*stage.scope,stage.sequence,std::uint16_t(rows.size()),stage.offset,{rows.begin()+stage.offset,rows.begin()+end}};
        const auto bytes=names::wire::encode(packet);
        if(bytes.empty())return false;
        if(!probe_scene_room(peer,bytes.size()))break;
        if(!send_bytes(peer,bytes))return false;
        stage.offset=std::uint16_t(end);
        if(end==rows.size()){stage.last=std::move(stage.pending);stage.pending.reset();stage.last_complete=stage.sequence;stage.sent=now;break;}
    }
    return true;
}
bool service_native_npc_identity(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace names=native_npc_identity;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=names::wire::decode(d,n);
    if(f&&f->op==names::Op::snapshot_community)return true; // checkpoint-only metadata, never accepted as plain OV3
    if(server){
        if(!f||f->op!=names::Op::subscribe||!native_guest_actor_host_enabled)return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        const native_guest_actor::View own{*a.identity,c.input.key().serial,a.sequence};
        if(!names::matches(own,f->scope))return true;
        auto& stage=a.names;
        if(!stage.requested){stage.requested=true;stage.scope=f->scope;}
        else if(stage.scope&&names::same_owner(*stage.scope,f->scope)&&!stage.pending&&!stage.repair_requested&&stage.last&&
                names::can_pulse(stage.sequence,stage.last_complete)&&
                (stage.repair_at==Clock::time_point{}||(now>=stage.repair_at&&now-stage.repair_at>=std::chrono::milliseconds(700)))){
            stage.repair_requested=true;stage.repair_at=now;
        }
        return true;
    }
    // Only after our explicit exact-local subscription; legacy peers never
    // receive OV3, and a delayed old grant/birth cannot resurrect labels.
    if(!native_guest_actor_requested||e.peer!=remote||!native_npc_identity_request)return true;
    if(!f)return false;
    if(f->op==names::Op::subscribe||!observer_guest_current(f->scope.token,now)||!observer_permit||
       f->scope.grant!=observer_permit->key.serial||f->scope.world!=observer_permit->key.epoch||!observer_pair_accepted||!observer_pair_claim||
       !names::same_owner(*native_npc_identity_request,f->scope))return true;
    const auto& own_frame=native_guest_actor_mirror.view();
    if(!own_frame||!own_frame->row||now-native_guest_actor_received>=native_guest_view_ttl)return true;
    const native_guest_actor::View own{*own_frame->row,own_frame->grant,own_frame->sequence};
    if(f->sequence<native_npc_identity_mirror.sequence()||(f->sequence==native_npc_identity_mirror.sequence()&&!f->offset&&f->op!=names::Op::pulse)||native_npc_identity_mirror.retired())return true;
    if(!native_npc_identity_mirror.apply(own,*f,now))return f->op==names::Op::pulse; // stale pulse is ignorable, never freshens the image
    return true;
}
