bool native_npc_perception_host_current(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    if(!p.native_guest_capable||!p.control||!native_guest_actor_host_enabled)return false;
    const auto& c=*p.control;const auto& a=c.native_guest;
    return a.perception.request&&!a.retired&&a.identity&&a.sequence&&observer_paired(peer,p,now)&&native_guest_source_current(c,now)&&
        native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},*a.perception.request);
}
bool native_npc_perception_guest_current(Clock::time_point now)const{
    if(!native_guest_actor_requested||!native_npc_perception_request||!observer_permit||!observer_pair_accepted||!observer_pair_claim||
       !observer_guest_current(native_npc_perception_request->token,now)||native_npc_perception_request->grant!=observer_permit->key.serial||
       native_npc_perception_request->world!=observer_permit->key.epoch||native_npc_perception_request->identity.member!=observer_pair_claim->member)return false;
    const auto& frame=native_guest_actor_mirror.view();
    return frame&&frame->row&&now>=native_guest_actor_received&&now-native_guest_actor_received<native_guest_view_ttl&&
        native_npc_identity::matches({*frame->row,frame->grant,frame->sequence},*native_npc_perception_request);
}
bool perception_target_current(const native_guest_actor::GameIdentity& target,Clock::time_point now)const{
    for(const auto& [peer,p]:probes){
        if(!p.control||!p.native_guest_capable||!observer_paired(peer,p,now))continue;
        const auto& c=*p.control;const auto& a=c.native_guest;
        if(!a.retired&&a.identity&&a.sequence&&native_guest_source_current(c,now)&&host_role_live(peer,p,now)&&a.role.acknowledged&&a.role.solved&&
           now>=a.role.acknowledged->at&&now-a.role.acknowledged->at<native_guest_view_ttl&&native_guest_actor::game_identity(*a.identity)==target)return true;
    }
    return false;
}
bool flush_native_npc_perception(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace np=native_npc_perception;
    if(!native_npc_perception_host_current(peer,p,now))return true;
    auto& c=*p.control;auto& actor=c.native_guest;auto& stage=actor.perception;
    if(stage.sequence==UINT32_MAX)return true;
    const auto op=stage.sight?np::Op::sight_snapshot:stage.global?np::Op::global_snapshot:stage.parts?np::Op::parts_snapshot:stage.stalker?np::Op::stalker_snapshot:stage.cycles?np::Op::cycle_snapshot:np::Op::snapshot;
    np::Rows rows;std::uint16_t age=0;
    if(ground_open()&&!travel_frozen&&native_npc_perception_world==ground_generation&&entity_base&&npc_image&&now>=npc_observed&&now-npc_observed<std::chrono::milliseconds(600)&&
       now>=native_npc_perception_sampled&&now-native_npc_perception_sampled<std::chrono::milliseconds(550)){
        age=std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-native_npc_perception_sampled).count());
        std::vector<std::pair<double,np::Row>> ranked;
        for(const auto& source:native_npc_perception_source){
            // Validate again against the current authoritative live mesh
            // identity. A corpse, retired NPC or superseded target is not idle.
            auto current=source;
            if(source.managed&&!perception_target_current(*source.managed,now)){
                auto cycle=np::cycle_only(source);if(!cycle)continue;current=std::move(*cycle);
            }
            const bool cycles=stage.cycles&&age<np::cycle_ttl_ms;
            const auto projected=np::for_recipient(current,native_guest_actor::game_identity(*actor.identity),cycles,stage.stalker,stage.parts,stage.global,stage.sight);
            if(!np::valid(projected))continue; // a cycle-only stalker row has no legacy target projection
            const auto pose=std::lower_bound(npc_image->rows.begin(),npc_image->rows.end(),source.id,[](const auto& r,std::uint64_t id){return r.id<id;});
            const auto a=campaign.agent(source.id);
            if(pose==npc_image->rows.end()||pose->id!=source.id||pose->model!=source.model||!a||a->life!=AgentLife::alive||a->level!=entity_base->level)continue;
            double d=0.;for(unsigned axis=0;axis<3;++axis){const double dx=double(pose->cm[axis])-actor.identity->body.position[axis];d+=dx*dx;}
            if(d<=16000.*16000.)ranked.emplace_back(d,projected);
        }
        std::sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b){return std::tie(a.first,a.second.id)<std::tie(b.first,b.second.id);});
        // A multi-part row is an indivisible actual observation. Keep a
        // nearest prefix within one ordinary scene packet, never silently
        // truncate its partitions or fragment an old cycle receipt.
        std::size_t bytes=np::wire::header;
        for(const auto& r:ranked){
            const auto width=np::wire::row_size(op,r.second);
            if(rows.size()==np::max_rows||width>np::wire::limit-bytes)break;
            bytes+=width;rows.push_back(r.second);
        }
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    }
    if(now-stage.sent<std::chrono::milliseconds(120)||(stage.sequence&&stage.last==rows&&now-stage.sent<std::chrono::milliseconds(300)))return true;
    const auto key=c.input.key();np::Scope scope{c.lease.offer().token,key.serial,key.epoch,actor.sequence,native_guest_actor::game_identity(*actor.identity)};
    if(scope.world!=ground_generation)return true;
    const auto bytes=np::wire::encode({op,scope,stage.sequence+1,age,rows});
    if(bytes.empty()||!send_bytes(peer,bytes))return false;
    ++stage.sequence;stage.last=std::move(rows);stage.sent=now;return true;
}
bool service_native_npc_perception(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace np=native_npc_perception;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=np::wire::decode(d,n);
    if(server){
        if(!f||!np::subscription(f->op)||!native_guest_actor_host_enabled)return true;
        auto it=probes.find(e.peer);if(it==probes.end()||!it->second.native_guest_capable||!it->second.control)return true;
        auto& p=it->second;auto& c=*p.control;auto& a=c.native_guest;
        if(a.retired||!a.identity||!a.sequence||!observer_paired(e.peer,p,now)||!native_guest_source_current(c,now))return true;
        if(native_npc_identity::matches({*a.identity,c.input.key().serial,a.sequence},f->scope)){
            auto& stage=a.perception;
            if(!stage.request)stage.request=f->scope;
            if(np::same_owner(*stage.request,f->scope)&&
               ((f->op==np::Op::subscribe_cycles&&!stage.cycles)||(f->op==np::Op::subscribe_stalker&&!stage.stalker)||
                (f->op==np::Op::subscribe_parts&&!stage.parts)||(f->op==np::Op::subscribe_global&&!stage.global)||
                (f->op==np::Op::subscribe_sight&&!stage.sight))){
                // A negotiated upgrade is monotone for this exact owner. It
                // owns the same sequence, but refresh immediately once.
                stage.cycles=true;stage.stalker=stage.stalker||f->op==np::Op::subscribe_stalker||f->op==np::Op::subscribe_parts||f->op==np::Op::subscribe_global||f->op==np::Op::subscribe_sight;
                stage.parts=stage.parts||f->op==np::Op::subscribe_parts||f->op==np::Op::subscribe_global||f->op==np::Op::subscribe_sight;
                stage.global=stage.global||f->op==np::Op::subscribe_global||f->op==np::Op::subscribe_sight;
                stage.sight=stage.sight||f->op==np::Op::subscribe_sight;stage.sent={};
            }
        }
        return true;
    }
    if(e.peer!=remote||!native_npc_perception_guest_current(now))return true;
    if(!f)return false;
    if(np::subscription(f->op)||(np::cycle_snapshot(f->op)&&!native_npc_perception_cycles_requested)||(np::stalker_snapshot(f->op)&&!native_npc_perception_stalker_requested)||(f->op==np::Op::parts_snapshot&&!native_npc_perception_parts_requested)||(f->op==np::Op::global_snapshot&&!native_npc_perception_global_requested)||(f->op==np::Op::sight_snapshot&&!native_npc_perception_sight_requested)||f->sequence<=native_npc_perception_mirror.sequence()||!np::same_owner(*native_npc_perception_request,f->scope))return true;
    const auto& own=native_guest_actor_mirror.view();
    if(!native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return true;
    return native_npc_perception_mirror.apply({*own->row,own->grant,own->sequence},*f,now);
}
