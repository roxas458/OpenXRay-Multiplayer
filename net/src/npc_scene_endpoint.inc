bool Endpoint::capture_npc_models()const{
    if(!p_->server||!p_->dropin||!p_->probe_host||!is_ready())return false;
    for(const auto& kv:p_->probes){const auto& peer=kv.second;
        if(peer.scene&&peer.offered&&peer.query_mark)return true;
    }
    return false;
}
bool Endpoint::observe_npc_models(const std::map<std::uint64_t,std::uint64_t>& models){
    if(!p_->dropin||!p_->server)return false;
    auto withdraw=[&]{
        p_->npc_identity_rows.clear();
        // One explicit empty generation withdraws the last complete projection
        // promptly when a host scan is invalid. If the wire is unavailable the
        // reader's bounded freshness expiry still removes all meshes.
        if(p_->npc_image&&!p_->npc_image->rows.empty()){
            p_->npc_image.reset();
            for(auto& it:p_->probes){it.second.scene_page.reset();it.second.scene_offset=0;}
            if(p_->npc_sequence!=UINT32_MAX){p_->npc_sampled={};p_->npc_observed=Clock::now();
                p_->npc_image=std::make_shared<const npc_scene::Image>(npc_scene::Image{++p_->npc_sequence,{}});}
        }
        return false;
    };
    if(!capture_npc_models()||!p_->entity_base||models.size()>max_campaign_agents||!agent_scan_verified()||
       p_->travel_frozen||p_->ground_blocked||p_->npc_sequence==UINT32_MAX)return withdraw();
    const auto now=Clock::now();
    npc_scene::Rows rows;rows.reserve(models.size());
    native_npc_identity::Rows identities;identities.reserve(models.size());
    for(auto [id,model]:models){
        auto a=p_->campaign.agent(id);
        if(!a||!model||a->life!=AgentLife::alive||a->level!=p_->entity_base->level||!valid_agent(*a))return withdraw();
        rows.push_back({id,model,a->position,a->yaw});
        native_npc_identity::Row identity{id,model,a->section,a->kind,a->story,a->name};
        if(!native_npc_identity::valid(identity))return withdraw();
        identities.push_back(std::move(identity));
    }
    // Unchanged dense scenes need a bounded repair heartbeat, not hundreds of
    // identical reliable rows every scan. This time advances only after the
    // actual complete host census above, never because a transport timer fired.
    p_->npc_identity_rows=std::move(identities);
    if(p_->npc_image&&p_->npc_image->rows==rows){
        p_->npc_observed=now;
        if(now-p_->npc_sampled<std::chrono::milliseconds(500))return true;
    }
    // Never use the pose cadence to postpone a real spawn/despawn, model
    // change or native invisibility transition. All actual rows were already
    // validated above, including the no-longer-alive case.
    if(p_->npc_image&&npc_scene::same_membership(p_->npc_image->rows,rows)&&now-p_->npc_sampled<std::chrono::milliseconds(120))return true;
    p_->npc_observed=now;p_->npc_sampled=now;
    p_->npc_image=std::make_shared<const npc_scene::Image>(npc_scene::Image{++p_->npc_sequence,std::move(rows)});
    return true;
}
npc_scene::View Endpoint::npc_scene_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&!is_ready()&&!id()&&p_->scene_requested?
        p_->npc_mirror.fresh(Clock::now()):npc_scene::View{};
}

std::optional<npc_scene::TimedView> Endpoint::npc_scene_presentation(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    if(!live||!bootstrap::same(*live,verified)||!dropin_snapshot_complete()||is_ready()||id()||!p_->scene_requested)return {};
    return p_->npc_mirror.presentation(Clock::now());
}

bool Endpoint::observe_npc_camera(std::optional<npc_scene::Camera> pose){
    if(!p_->dropin||!p_->server)return false;
    if(!p_->entity_base||!capture_npc_models()||p_->travel_frozen||p_->ground_blocked||
       p_->camera_sequence==UINT32_MAX||(pose&&!npc_scene::valid_camera(*pose)))pose.reset();
    if(!pose&&!p_->camera_pose)return false;
    const auto now=Clock::now();
    if(pose&&p_->camera_pose&&now-p_->camera_sampled<std::chrono::milliseconds(70))return true;
    if(p_->camera_sequence==UINT32_MAX){p_->camera_pose.reset();p_->camera_observed={};return false;}
    ++p_->camera_sequence;p_->camera_pose=pose;p_->camera_sampled=p_->camera_observed=now;return true;
}
std::optional<npc_scene::CameraImage> Endpoint::npc_camera_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&!is_ready()&&!id()&&p_->scene_requested&&
        Clock::now()-p_->camera_received<std::chrono::milliseconds(750)?p_->camera_mirror.view():std::nullopt;
}

bool Endpoint::capture_npc_host()const{
    if(!p_->server||!p_->dropin||!p_->probe_host||!is_ready())return false;
    for(const auto& it:p_->probes){const auto& peer=it.second;
        if(peer.host_preview&&peer.offered&&peer.query_mark)return true;
    }
    return false;
}
bool Endpoint::observe_npc_host(std::optional<npc_scene::HostActor> actor){
    if(!p_->server||!p_->dropin)return false;
    if(!p_->entity_base||!capture_npc_host()||p_->ground_blocked||p_->travel_frozen||
       p_->host_preview_sequence==UINT32_MAX||(actor&&!npc_scene::valid_host(*actor)))actor.reset();
    if(!actor&&!p_->host_preview_actor)return false;
    const auto now=Clock::now();
    if(actor&&p_->host_preview_actor&&actor->model==p_->host_preview_actor->model&&now-p_->host_preview_sampled<npc_scene::host_preview_period)return true;
    if(p_->host_preview_sequence==UINT32_MAX){p_->host_preview_actor.reset();p_->host_preview_sampled={};return false;}
    ++p_->host_preview_sequence;p_->host_preview_actor=actor;p_->host_preview_sampled=now;return true;
}
std::optional<npc_scene::HostImage> Endpoint::npc_host_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&!is_ready()&&!id()&&p_->host_preview_requested&&
        Clock::now()-p_->host_preview_received<std::chrono::milliseconds(750)?p_->host_preview_mirror.view():std::nullopt;
}

bool Endpoint::capture_visual_overlay()const{
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!is_ready())return false;
    const auto now=Clock::now();
    for(const auto& it:p_->probes){const auto& to=it.second;
        if((to.visual_capable||p_->native_guest_visual_current(it.first,to,now)||p_->native_combat_current(it.first,to,now))&&to.control&&p_->observer_lease_current(it.first,to,to.control->lease,now))return true;}
    return false;
}
bool Endpoint::publish_visual_overlay(std::vector<visual_overlay::Row> rows){
    if(!p_->server||!p_->dropin)return false;
    auto clear=[&]{
        if(!p_->visual_rows.empty()&&p_->visual_sequence<UINT32_MAX){++p_->visual_sequence;p_->visual_sampled=Clock::now();}
        p_->visual_rows.clear();p_->native_combat_world_rows.clear();return false;
    };
    if(!capture_visual_overlay()||!p_->entity_base||!p_->ground_open()||p_->travel_frozen||p_->visual_sequence==UINT32_MAX||
       rows.size()>visual_overlay::max_source_rows||!agent_scan_verified())return clear();
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    for(std::size_t i=0;i<rows.size();++i){const auto& r=rows[i];
        if(!visual_overlay::valid(r)||(i&&rows[i-1].id==r.id))return clear();
        if(!r.id){if(!p_->host_preview_actor||p_->host_preview_actor->model!=r.model)return clear();continue;}
        const auto a=p_->campaign.agent(r.id);
        if(!a||a->level!=p_->entity_base->level||a->position!=r.cm||a->yaw!=r.yaw||
           a->life!=(r.kind==visual_overlay::Kind::death?AgentLife::dead:AgentLife::alive))return clear();
    }
    native_combat::Rows combat;combat.reserve(rows.size());
    for(const auto& row:rows)if(auto actual=native_combat::from_world(row))combat.push_back(std::move(*actual));
    // Legacy ON v2/v3 recipients get exactly the old host/action/idle/ID
    // ranking and old wire bound. OV9 is ranked later against its own body.
    ranked_prefix(rows,visual_overlay::max_rows,[](const auto& a,const auto& b){
        return std::make_tuple(a.id!=0,a.kind==visual_overlay::Kind::idle,a.id)<
               std::make_tuple(b.id!=0,b.kind==visual_overlay::Kind::idle,b.id);
    });
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    ++p_->visual_sequence;p_->visual_rows=std::move(rows);p_->native_combat_world_rows=std::move(combat);p_->visual_sampled=Clock::now();return true;
}
std::shared_ptr<const visual_overlay::Frame> Endpoint::visual_overlay_view(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    const auto& view=p_->visual_mirror.view();
    return (p_->visual_requested||p_->native_guest_visual_current(Clock::now()))&&live&&bootstrap::same(*live,verified)&&has_observer_control(verified)&&
       p_->observer_permit&&view&&view->grant==p_->observer_permit->key.serial&&
       Clock::now()-p_->visual_received<std::chrono::milliseconds(500)?view:nullptr;
}

bool Endpoint::capture_corpse_scene()const{
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!is_ready())return false;
    const auto now=Clock::now();
    for(const auto& it:p_->probes){const auto& to=it.second;
        if(p_->corpse_interest(it.first,to,now))return true;
    }
    return false;
}
std::vector<corpse_pose::Position> Endpoint::corpse_scene_interests()const{
    std::vector<corpse_pose::Position> rows;
    if(!p_->server||!p_->dropin||!p_->observer_host_enabled||!is_ready())return rows;
    const auto now=Clock::now();
    for(const auto& [peer,probe]:p_->probes)if(auto center=p_->corpse_interest(peer,probe,now))rows.push_back(*center);
    if(rows.size()>bootstrap::max_guests)rows.clear();
    return rows;
}
bool Endpoint::publish_corpse_scene(corpse_pose::Rows actual){
    if(!p_->server||!p_->dropin)return false;
    auto clear=[&]{
        // An actual invalid/incomplete source may recover before the next
        // transport flush. Never carry its old in-flight prefix across it.
        for(auto& entry:p_->probes)p_->abandon_corpse_pending(entry.second);
        if(p_->corpse_image&&!p_->corpse_image->rows.empty()&&p_->corpse_sequence<UINT32_MAX){
            p_->corpse_sampled=p_->corpse_observed=Clock::now();
            p_->corpse_image=std::make_shared<const corpse_pose::Image>(corpse_pose::Image{++p_->corpse_sequence,{}});
        }
        return false;
    };
    if(!capture_corpse_scene()||!p_->entity_base||!p_->ground_open()||p_->travel_frozen||
       !agent_scan_verified()||p_->corpse_sequence==UINT32_MAX||actual.size()>corpse_pose::max_source_rows)return clear();
    std::sort(actual.begin(),actual.end(),[](const auto& a,const auto& b){return a.id<b.id;});
    for(std::size_t i=0;i<actual.size();++i){const auto& r=actual[i];
        if(!corpse_pose::valid(r)||(i&&actual[i-1].id==r.id))return clear();
        const auto agent=p_->campaign.agent(r.id);
        if(!agent||agent->level!=p_->entity_base->level||agent->life!=AgentLife::dead||agent->position!=r.root_cm)return clear();
    }
    const auto now=Clock::now();
    if(p_->corpse_image&&(now<p_->corpse_observed||now-p_->corpse_observed>=std::chrono::milliseconds(400)))
        for(auto& entry:p_->probes)p_->abandon_corpse_pending(entry.second);
    p_->corpse_observed=now;
    if(p_->corpse_image&&p_->corpse_image->rows==actual&&now-p_->corpse_sampled<std::chrono::milliseconds(400))return true;
    p_->corpse_sampled=now;
    p_->corpse_image=std::make_shared<const corpse_pose::Image>(corpse_pose::Image{++p_->corpse_sequence,std::move(actual)});return true;
}
std::shared_ptr<const corpse_pose::Received> Endpoint::corpse_scene_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();const auto view=p_->corpse_mirror.fresh(now);
    return (p_->corpse_requested||p_->native_guest_visual_current(now))&&has_observer_control(verified)&&view&&view->token==verified.token&&
         p_->observer_permit&&view->grant==p_->observer_permit->key.serial?view:nullptr;
}
