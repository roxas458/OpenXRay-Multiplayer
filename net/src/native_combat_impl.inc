// Exact native recipient observation only; no native callback in ENet poll.
bool native_combat_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return false;
    const auto& c=*p.control;const auto& a=c.native_guest;
    if(!a.combat.request||a.retired||!a.identity||!a.sequence||!observer_paired(peer,p,now)||!native_guest_source_current(c,now))return false;
    return native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},*a.combat.request);
}
bool native_combat_current(Clock::time_point now)const{
    if(!native_guest_actor_requested||!native_combat_request||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(native_combat_request->token,now)||native_combat_request->grant!=observer_permit->key.serial||
       native_combat_request->world!=observer_permit->key.epoch||native_combat_request->identity.member!=observer_pair_claim->member)return false;
    const auto& row=native_guest_actor_mirror.view();
    return row&&row->row&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*row->row,row->grant,row->sequence},*native_combat_request);
}
bool managed_combat_current(ENetPeer* peer,const Probe& probe,const native_combat::ManagedSample& source,Clock::time_point now)const{
    if(!probe.control||!probe.control->lease.same_lifetime(source.lease)||!host_role_live(peer,probe,now))return false;
    const auto& a=probe.control->native_guest;const auto& role=a.role;
    return a.identity&&a.source&&a.source->alive()&&role.acknowledged&&role.solved&&role.solved->step==source.step&&
        native_guest_actor::same_identity(*a.identity,source.actor)&&a.identity->body==source.actor.body&&a.identity->pitch==source.actor.pitch;
}
bool flush_native_combat(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace nc=native_combat;
    if(!native_combat_current(peer,p,now)||!ground_open()||travel_frozen)return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.combat;
    if(stage.sequence==UINT32_MAX)return true;
    nc::Rows rows;
    if(now-visual_sampled<std::chrono::milliseconds(400)&&agent_roster_host.complete&&agent_roster_host.epoch==ground_generation&&
       now-agent_roster_sampled<std::chrono::seconds(3)){
        for(const auto& actual:visual_rows)if(auto row=nc::from_world(actual)){
            if(row->domain==nc::Domain::host){if(!host_preview_actor||now-host_preview_sampled>=std::chrono::milliseconds(400)||host_preview_actor->model!=row->model||host_preview_actor->cm!=row->cm||host_preview_actor->yaw!=row->yaw)continue;}
            else {const auto a=campaign.agent(row->id);if(!a||a->level!=c.lease.offer().base.level||a->position!=row->cm||a->yaw!=row->yaw||a->health!=row->stock.health||
                     a->life!=(row->stock.kind==nc::Kind::death?AgentLife::dead:AgentLife::alive))continue;}
            rows.push_back(*row);
        }
    }
    if(now-native_managed_combat_sampled<std::chrono::milliseconds(400)&&now-companion_scene_sampled<std::chrono::milliseconds(400)){
        for(const auto& source:native_managed_combat_rows){
            // Overlay is attached only to an existing current other managed
            // private visual, never a new body, recipient self or a stale grant.
            if(source.row.id==c.input.key().serial)continue;
            const bool body=std::any_of(companion_scene_bodies.begin(),companion_scene_bodies.end(),[&](const auto& b){
                return b.lease.same_lifetime(source.actual.lease)&&b.row.visual==source.row.id&&b.row.model==source.row.model&&b.row.cm==source.row.cm&&b.row.yaw==source.row.yaw;});
            if(!body)continue;
            for(const auto& [other,probe]:probes){if(managed_combat_current(other,probe,source.actual,now)){rows.push_back(source.row);break;}}
        }
    }
    // Host and actual managed peers first, then observed active NPC clips,
    // then ordinary held visuals. Keep a single bounded receipt under MTU.
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return std::tuple(a.domain==nc::Domain::npc,a.stock.kind==nc::Kind::idle,a.key())<
        std::tuple(b.domain==nc::Domain::npc,b.stock.kind==nc::Kind::idle,b.key());});
    if(rows.size()>nc::max_rows)rows.resize(nc::max_rows);
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.key()<b.key();});
    if(now-stage.sent<std::chrono::milliseconds(80)||(stage.last&&*stage.last==rows&&now-stage.sent<std::chrono::milliseconds(250)))return true;
    const auto key=c.input.key();const nc::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(scope.world!=ground_generation)return true;
    if(!send_bytes(peer,nc::wire::encode({nc::Op::snapshot,scope,stage.sequence+1,rows})))return false;
    ++stage.sequence;stage.last=rows;stage.sent=now;return true;
}
bool service_native_combat(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nc=native_combat;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=nc::wire::decode(d,n);
    if(server){
        if(!f||f->op!=nc::Op::subscribe||!native_guest_actor_host_enabled)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)&&!a.combat.request)a.combat.request=f->scope;
        return true;
    }
    if(e.peer!=remote||!native_combat_current(now))return true;
    if(!f)return false;
    if(f->op==nc::Op::subscribe||!nc::same_owner(*native_combat_request,f->scope)||f->sequence<=native_combat_mirror.sequence())return true;
    const auto& own=native_guest_actor_mirror.view();if(!own||!own->row)return true;
    if(!native_combat_mirror.apply({*own->row,own->grant,own->sequence},*f))return false;
    native_combat_received=now;return true;
}
