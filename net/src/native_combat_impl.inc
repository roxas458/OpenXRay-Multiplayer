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
    return row&&row->row&&now>=native_guest_actor_received&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*row->row,row->grant,row->sequence},*native_combat_request);
}
std::optional<Clock::time_point> managed_combat_current(ENetPeer* peer,const Probe& probe,const native_combat::ManagedSample& source,Clock::time_point now)const{
    if(!probe.control||!probe.control->lease.same_lifetime(source.lease)||!host_role_live(peer,probe,now))return {};
    const auto& a=probe.control->native_guest;const auto& role=a.role;
    if(!a.identity||!a.source||!a.source->alive()||!role.acknowledged||!role.solved||
       role.acknowledged->frame.solved.role!=role.solved->role||role.acknowledged->frame.solved.step>source.step||
       !native_guest_actor::same_identity(*a.identity,source.actor)||!(a.identity->body==source.actor.body)||a.identity->pitch!=source.actor.pitch)return {};
    // OV4 follows the last *sent* OV8 anchor at its own cadence. A newly
    // observed native body is often ahead before that grant (or a congested
    // outgoing packet) rotates. For visuals only, accept its exact latest
    // independently witnessed local solved sample; no ACK is minted and no
    // input or effect is allowed at this newer step. Never let a stale OV8
    // subscriber fall back to a role-only position source.
    const auto& body=a.solved_body;
    if(body.request){
        if(!solved_body_live(peer,probe,now)||!body.last||body.last->solved.role!=role.solved->role||
           body.last->solved.step!=source.step||!(body.last->sample.body==source.actor.body)||body.last->sample.pitch!=source.actor.pitch)return {};
        return (std::min)(a.verified_at,body.verified_at);
    }
    if(role.solved->step!=source.step)return {}; // unchanged exact legacy role witness
    return (std::min)(a.verified_at,role.step_at);
}
bool shot_source_current(const native_combat::Shot& shot,Clock::time_point now)const{
    namespace nc=native_combat;
    if(!nc::valid(shot)||!ground_open()||travel_frozen||!entity_base||now<visual_sampled||now-visual_sampled>=std::chrono::milliseconds(nc::source_ttl_ms)||
       !agent_roster_host.complete||agent_roster_host.epoch!=ground_generation||now<agent_roster_sampled||now-agent_roster_sampled>=std::chrono::seconds(3))return false;
    // The local current held-weapon observation must still agree. A shot
    // may outlive its short fire state, but cannot attach to replaced gear.
    if(!std::any_of(native_combat_world_rows.begin(),native_combat_world_rows.end(),[&](const auto& row){
        return row.domain==shot.domain&&row.id==shot.id&&row.model==shot.model&&row.held==shot.held&&row.stock.held_model==shot.held_model&&row.addons==shot.addons&&row.stock.health;}))return false;
    if(shot.domain==nc::Domain::host)return host_preview_actor&&host_preview_actor->model==shot.model&&now>=host_preview_sampled&&
        now-host_preview_sampled<std::chrono::milliseconds(nc::source_ttl_ms);
    const auto actor=campaign.agent(shot.id);
    if(!actor||actor->level!=entity_base->level||actor->life!=AgentLife::alive||!actor->health||!npc_image||now<npc_observed||now-npc_observed>=std::chrono::milliseconds(600))return false;
    return std::any_of(npc_image->rows.begin(),npc_image->rows.end(),[&](const auto& row){return row.id==shot.id&&row.model==shot.model;});
}
void expire_native_combat_shots(Clock::time_point now){
    while(!native_combat_shots.empty()&&(now<native_combat_shots.front().at||now-native_combat_shots.front().at>=std::chrono::milliseconds(native_combat::shot_ttl_ms)))native_combat_shots.pop_front();
}
bool flush_native_combat_shots(ENetPeer* peer,Probe& p,const native_combat::Scope& scope,Clock::time_point now){
    namespace nc=native_combat;
    auto& actor=p.control->native_guest;auto& stage=actor.combat;
    if(!stage.shots_requested)return true;
    expire_native_combat_shots(now);unsigned budget=0;
    for(const auto& event:native_combat_shots){
        if(event.shot.serial<=stage.shot_cursor)continue;
        auto shot=event.shot;const auto age=std::chrono::duration_cast<std::chrono::milliseconds>(now-event.at).count();
        double d2=0.;for(unsigned axis=0;axis<3;++axis){const auto d=double(shot.cm[axis])-actor.identity->body.position[axis];d2+=d*d;}
        if(now<event.at||age<0||age>=nc::shot_ttl_ms||d2>16000.*16000.||!shot_source_current(shot,now)){
            stage.shot_cursor=shot.serial;continue; // never wait to revive a stale or unrelated source
        }
        if(budget>=2)break;
        shot.source_age_ms=std::uint16_t(age);
        if(stage.shots_disposable){
            // Channel 2 hosts only an optional presentation edge. Unlike
            // reliable channel zero, a lost discharge must not retransmit
            // behind quest/action traffic after its stock action has ended.
            if(!stage.last||!stage.last_scope||!stage.sequence||!nc::same_owner(*stage.last_scope,scope))break;
            const bool anchored=std::any_of(stage.last->begin(),stage.last->end(),[&](const auto& row){return nc::shot_subject(row,shot);});
            if(!anchored){
                // The actual AddBullet observation can precede its next
                // real clip scan. Give it that one later publication, never
                // attach it to a subsequently unrelated or absent holder.
                if(stage.sent<event.at)break;
                stage.shot_cursor=shot.serial;continue;
            }
            // No disposable shot is allowed to fill an unreliable backlog
            // or reserve reliable scene/control bytes. Consume it once even
            // when the bounded visual lane has no room.
            stage.shot_cursor=shot.serial;
            // ENet upgrades a wrapped unreliable sequence to reliable;
            // skip this optional edge instead of silently retransmitting it.
            if(peer->channelCount<=2||!peer->channels||peer->channels[2].outgoingUnreliableSequenceNumber==UINT16_MAX||
               enet_list_size(&peer->outgoingCommands)>=24)continue;
            const auto encoded=nc::wire::encode(nc::ShotReceipt{*stage.last_scope,shot,stage.sequence});
            if(peer->mtu<=64||encoded.size()>peer->mtu-64u||!send_bytes(peer,encoded,2))continue;
        }else{
            if(!probe_scene_room(peer,nc::wire::shot_size))break; // deployed reliable observation
            const auto encoded=nc::wire::encode(nc::ShotReceipt{scope,shot});
            if(!send_bytes(peer,encoded))return false;
            stage.shot_cursor=shot.serial;
        }
        ++budget;
    }
    return true;
}
bool flush_native_combat(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace nc=native_combat;
    if(!native_combat_current(peer,p,now)||!ground_open()||travel_frozen)return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.combat;
    const auto key=c.input.key();const nc::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(scope.world!=ground_generation)return true;
    // Current actor/clip snapshots keep priority over optional readback. A
    // burst of stock discharges cannot starve the companion/held state needed
    // to render those receipts; ordered channel zero publishes changed state
    // before the events which may match it.
    if(stage.sequence==UINT32_MAX)return true;
    if(now-stage.considered<std::chrono::milliseconds(80))return flush_native_combat_shots(peer,p,scope,now);
    if(!probe_scene_room(peer,stage.weapon_mount?nc::wire::mount_limit:stage.reload_phase?nc::wire::phase_limit:nc::wire::legacy_limit))return true;
    stage.considered=now; // at most one full local relevance ranking per 80ms
    nc::Rows rows;
    if(now>=visual_sampled&&now-visual_sampled<std::chrono::milliseconds(nc::source_ttl_ms)&&agent_roster_host.complete&&agent_roster_host.epoch==ground_generation&&
       now-agent_roster_sampled<std::chrono::seconds(3)){
        for(const auto& row:native_combat_world_rows){
            if(row.domain==nc::Domain::host){if(!host_preview_actor||now<host_preview_sampled||now-host_preview_sampled>=std::chrono::milliseconds(nc::source_ttl_ms)||host_preview_actor->model!=row.model||host_preview_actor->cm!=row.cm||host_preview_actor->yaw!=row.yaw)continue;}
            else {const auto a=campaign.agent(row.id);if(!a||a->level!=c.lease.offer().base.level||a->position!=row.cm||a->yaw!=row.yaw||a->health!=row.stock.health||
                     a->life!=(row.stock.kind==nc::Kind::death?AgentLife::dead:AgentLife::alive))continue;}
            rows.push_back(row);
        }
    }
    if(now>=native_managed_combat_sampled&&now>=companion_scene_sampled&&
       now-native_managed_combat_sampled<std::chrono::milliseconds(nc::source_ttl_ms)&&now-companion_scene_sampled<std::chrono::milliseconds(nc::source_ttl_ms)){
        for(const auto& source:native_managed_combat_rows){
            // Overlay is attached only to an existing current other managed
            // private visual, never a new body, recipient self or a stale grant.
            if(source.row.id==c.input.key().serial||now<source.source_at||now-source.source_at>=std::chrono::milliseconds(nc::source_ttl_ms))continue;
            const bool body=std::any_of(companion_scene_bodies.begin(),companion_scene_bodies.end(),[&](const auto& b){
                return b.lease.same_lifetime(source.actual.lease)&&b.row.visual==source.row.id&&b.row.model==source.row.model&&b.row.cm==source.row.cm&&b.row.yaw==source.row.yaw;});
            if(!body)continue;
            for(const auto& [other,probe]:probes){if(managed_combat_current(other,probe,source.actual,now)){rows.push_back(source.row);break;}}
        }
    }
    // Use the actual host-owned recipient position, never a peer-provided
    // relevance center. The row set remains one bounded legacy OV9 frame.
    // Older explicitly negotiated formats keep their exact bytes and
    // heartbeat comparison; new local observations are never silently sent.
    if(!stage.reload_phase)for(auto& row:rows)row.stock.reload_phase.reset();
    if(!stage.weapon_mount)for(auto& row:rows)row.stock.weapon_mount.reset();
    rows=stage.weapon_mount?nc::recipient_rows(std::move(rows),actor.identity->body.position,true):
        nc::recipient_rows(std::move(rows),actor.identity->body.position);
    const bool unchanged=stage.last&&(stage.timed?nc::same_visual_state(*stage.last,rows):*stage.last==rows);
    if(now-stage.sent<std::chrono::milliseconds(80)||(unchanged&&now-stage.sent<std::chrono::milliseconds(250)))return flush_native_combat_shots(peer,p,scope,now);
    nc::Frame frame{stage.weapon_mount?nc::Op::weapon_mount_snapshot:stage.reload_phase?nc::Op::reload_phase_snapshot:stage.timed?nc::Op::timed_snapshot:nc::Op::snapshot,scope,stage.sequence+1,rows,{}};
    if(stage.timed)for(const auto& row:rows){
        // The visual and the body must both have been actually sampled;
        // choose the older timestamp when the observation uses both sources.
        auto sampled=row.domain==nc::Domain::companion?(std::min)(native_managed_combat_sampled,companion_scene_sampled):
            row.domain==nc::Domain::host?(std::min)(visual_sampled,host_preview_sampled):visual_sampled;
        if(row.domain==nc::Domain::companion){
            const auto source=std::find_if(native_managed_combat_rows.begin(),native_managed_combat_rows.end(),[&](const auto& held){return held.row.id==row.id;});
            if(source==native_managed_combat_rows.end())return true;
            // Do not renew another guest's older observation simply because
            // some other body supplied a new image in this same frame.
            sampled=(std::min)(sampled,source->source_at);
        }
        const auto age=std::chrono::duration_cast<std::chrono::milliseconds>(now-sampled).count();
        if(now<sampled||age<0||age>=nc::source_ttl_ms)return true;
        frame.source_age_ms.push_back(std::uint16_t(age));
    }
    if(!send_bytes(peer,nc::wire::encode(frame)))return false;
    ++stage.sequence;stage.last=rows;stage.last_scope=scope;stage.sent=now;return flush_native_combat_shots(peer,p,scope,now);
}
bool service_native_combat(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace nc=native_combat;
    if(!observer_loopback(e.peer))return true;
    if(nc::wire::shot_prefix(d,n)){
        if(server)return true; // no peer-authored projectile observation
        const bool latest=nc::wire::latest_shot_prefix(d,n);
        if((latest?(e.channelID!=2||!native_combat_latest_shots_requested||!e.packet||(e.packet->flags&ENET_PACKET_FLAG_RELIABLE)):
           (e.channelID!=0||!native_combat_shots_requested))||e.peer!=remote||!native_combat_current(now))return true;
        const auto event=nc::wire::shot(d,n);if(!event)return false;
        if(!nc::same_owner(*native_combat_request,event->scope)||event->shot.serial<=native_combat_guest_shot_serial)return true;
        const auto& own=native_guest_actor_mirror.view();
        if(!own||!own->row||(!latest&&!native_npc_identity::matches({*own->row,own->grant,own->sequence},event->scope)))return true;
        native_combat_guest_shot_serial=event->shot.serial;
        // Channel 2 can overtake its ordered anchor; retain the exact
        // numeric observation only until matching current OV1 and timed
        // snapshot arrive. A newer received snapshot invalidates it.
        if(latest&&native_combat_mirror.sequence()>event->snapshot_sequence)return true;
        if(native_combat_guest_shots.size()>=nc::shot_queue_limit)native_combat_guest_shots.pop_front();
        native_combat_guest_shots.emplace_back(now,*event);
        native_combat_retry.observe(latest?nc::Op::latest_shot_receipt:nc::Op::shot_receipt);return true;
    }
    if(e.channelID!=0)return true;
    const auto f=nc::wire::decode(d,n);
    if(server){
        if(!f||!nc::subscription(f->op)||!native_guest_actor_host_enabled)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)){
            auto& stage=a.combat;
            if(!stage.request)stage.request=f->scope;
            const bool latest=f->op==nc::Op::subscribe_shots_latest;
            if(f->op==nc::Op::subscribe_reload_phase&&nc::same_owner(*stage.request,f->scope)&&!stage.reload_phase){
                stage.reload_phase=true;stage.timed=true;stage.last.reset();stage.last_scope.reset();
            }
            if(f->op==nc::Op::subscribe_weapon_mount&&nc::same_owner(*stage.request,f->scope)&&!stage.weapon_mount){
                stage.weapon_mount=true;stage.reload_phase=true;stage.timed=true;stage.last.reset();stage.last_scope.reset();
            }
            if((f->op==nc::Op::subscribe_timed||f->op==nc::Op::subscribe_shots||latest)&&nc::same_owner(*stage.request,f->scope)&&!stage.timed){stage.timed=true;stage.last.reset();stage.last_scope.reset();}
            if((f->op==nc::Op::subscribe_shots||latest)&&nc::same_owner(*stage.request,f->scope)&&!stage.shots_requested){
                stage.shots_requested=true;stage.shot_cursor=native_combat_shot_serial; // only actual future births
            }
            if(latest&&nc::same_owner(*stage.request,f->scope)&&!stage.shots_disposable){
                stage.shots_disposable=true;stage.last.reset();stage.last_scope.reset(); // new actual timed anchor first, no replay
                stage.shot_cursor=native_combat_shot_serial;
            }
        }
        return true;
    }
    if(e.peer!=remote||!native_combat_current(now))return true;
    if(!f)return false;
    if(nc::subscription(f->op)||(f->op==nc::Op::timed_snapshot&&!native_combat_timed_requested)||
       (nc::reload_phase_snapshot(f->op)&&!native_combat_reload_phase_requested)||
       (nc::weapon_mount_snapshot(f->op)&&!native_combat_weapon_mount_requested)||
       (native_combat_mirror.mounted()&&!nc::weapon_mount_snapshot(f->op)&&f->op!=nc::Op::withdraw)||
       (native_combat_mirror.phased()&&f->op==nc::Op::timed_snapshot)||
       (native_combat_mirror.timed()&&f->op==nc::Op::snapshot)||!nc::same_owner(*native_combat_request,f->scope)||f->sequence<=native_combat_mirror.sequence())return true;
    const auto& own=native_guest_actor_mirror.view();if(!own||!own->row)return true;
    if(!native_combat_mirror.apply({*own->row,own->grant,own->sequence},*f))return false;
    native_combat_received=now;native_combat_retry.observe(f->op);return true;
}
