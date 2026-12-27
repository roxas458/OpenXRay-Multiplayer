bool Endpoint::capture_checkpoint_native_scene()const noexcept{
    try{
        if(!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current())return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
            item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.scene_subscription&&
            p_->checkpoint_scene_host_open(item.second,now))return true;
        return false;
    }catch(...){return false;}
}
void Endpoint::publish_checkpoint_native_scene(bool complete,const std::map<std::uint64_t,std::uint64_t>& models,
        const std::optional<npc_scene::HostActor>& host){
    namespace rs=remote_live_scene;namespace ar=native_agent_roster;
    try{
        if(!capture_checkpoint_native_scene())return;
        const auto now=Clock::now();
        // This is the actual complete bidirectional native census just
        // submitted in this owner frame, not the transferred save's old rows.
        complete=complete&&agent_scan_verified()&&p_->native_agent_roster_actual&&
            p_->native_agent_roster_world==p_->ground_generation&&now>=p_->native_agent_roster_sampled&&
            now-p_->native_agent_roster_sampled<std::chrono::milliseconds(ar::source_ttl_ms)&&
            ar::exact(*p_->native_agent_roster_actual,p_->campaign.agents(),p_->level())&&
            models.size()<=max_campaign_agents&&(!host||npc_scene::valid_host(*host));
        npc_scene::Rows actual;
        if(complete){
            actual.reserve(models.size());
            for(const auto& [id,model]:models){
                const auto a=p_->campaign.agent(id);
                if(!a||a->life!=AgentLife::alive||a->level!=p_->level()||!valid_agent(*a)||!model){complete=false;break;}
                npc_scene::Row row{id,model,a->position,a->yaw};
                if(!npc_scene::valid(row)){complete=false;break;}actual.push_back(row);
            }
        }
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;auto& state=row.control;
            if(item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !state.scene_subscription||!p_->checkpoint_scene_host_open(row,now)||state.scene_sequence==UINT32_MAX)continue;
            const auto& lane=*state.lane;const auto& proof=lane.acknowledged->frame;
            if(!rs::follows_grant(*state.scene_subscription,proof))continue;
            if(state.scene_sequence&&state.scene_complete==complete&&now-state.scene_sent<rs::period)continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            rs::Frame frame{rs::Op::snapshot,row.selected->offer.token,row.native.request_serial,
                std::uint64_t(state.scene_sequence)+1,proof};
            const auto age=complete?std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-p_->native_agent_roster_sampled).count()):std::uint16_t(0);
            frame.roster=ar::Frame{ar::Op::snapshot,rs::scope(proof.scope),std::uint32_t(frame.serial),p_->level(),age,
                complete,complete?*p_->native_agent_roster_actual:ar::Rows{}};
            if(complete){
                // Local relevance is computed from this real independently
                // solved owner, not a peer-declared viewpoint. Keep all life
                // rows; only the expensive living mesh subset is budgeted.
                auto nearest=actual;const auto pos=lane.sample.body.position;
                auto dist=[&](const npc_scene::Row& r){double square=0;for(unsigned i=0;i<3;++i){
                    const auto delta=double(r.cm[i])-double(pos[i]);square+=delta*delta;}return square;};
                std::sort(nearest.begin(),nearest.end(),[&](const auto& a,const auto& b){
                    const auto x=dist(a),y=dist(b);return x==y?a.id<b.id:x<y;});
                if(nearest.size()>rs::max_living)nearest.resize(rs::max_living);
                std::sort(nearest.begin(),nearest.end(),[](const auto& a,const auto& b){return a.id<b.id;});
                frame.living=std::move(nearest);frame.host=host;
            }
            if(p_->checkpoint_scene_send(item.first,*grant,std::move(frame))){
                ++state.scene_sequence;state.scene_sent=now;state.scene_complete=complete;
            }
        }
    }catch(...){/* Optional read-only display never retires the native owner. */}
}
bool Endpoint::request_checkpoint_native_scene(const native_guest_role::LocalSource& owner){
    namespace rs=remote_live_scene;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();
        if(!receipt||!p_->checkpoint_scene_guest_open(now)||!p_->checkpoint_motion_guest->owner.same(owner))return false;
        auto& local=*p_->checkpoint_motion_guest;
        if(local.scene_subscription&&(local.scene_mirror.fresh(now)||
            (now>=local.scene_requested_at&&now-local.scene_requested_at<std::chrono::seconds(1))))return true;
        if(local.scene_request_serial==UINT64_MAX)return false;
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return false;
        rs::Frame frame{rs::Op::subscribe,receipt->offer().token,receipt->request_serial(),
            local.scene_request_serial+1,local.acknowledged->grant};
        if(!p_->checkpoint_scene_send(p_->remote,*grant,std::move(frame)))return false;
        if(!local.scene_subscription)local.scene_subscription=local.acknowledged->grant;
        ++local.scene_request_serial;local.scene_requested_at=now;return true;
    }catch(...){return false;}
}
std::optional<remote_live_scene::Presentation> Endpoint::checkpoint_native_scene_view(const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();
    if(!checkpoint_native_guest_receipt()||!p_->checkpoint_scene_guest_open(now)||
       !p_->checkpoint_motion_guest->owner.same(owner)||!p_->checkpoint_motion_guest->scene_subscription)return {};
    return p_->checkpoint_motion_guest->scene_mirror.fresh(now);
}
