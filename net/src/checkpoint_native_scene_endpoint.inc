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
        const std::optional<npc_scene::HostActor>& host,const std::vector<visual_overlay::Row>& actions,
        const remote_live_scene::NativeDeathSamples& dying,const corpse_pose::Rows& corpses,const party_gait::HostAnimation& host_animation,const party_gadget::Host& host_gadgets,
        const native_npc_identity::Communities& communities){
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
        p_->checkpoint_scene_models=complete?models:std::map<std::uint64_t,std::uint64_t>{};
        p_->checkpoint_scene_model_world=complete?p_->ground_generation:0;
        p_->checkpoint_scene_model_at=complete?now:Clock::time_point{};
        if(!complete)p_->checkpoint_scene_cycles={};
        std::map<std::uint64_t,native_combat::Row> stock;
        if(complete&&actions.size()<=visual_overlay::max_source_rows){
            bool unique=true;
            for(const auto& action:actions){
                const auto observed=native_combat::from_world(action);if(!observed||observed->stock.kind==visual_overlay::Kind::death)continue;
                if(observed->domain==native_combat::Domain::host){
                    if(!host||observed->model!=host->model||observed->cm!=host->cm||observed->yaw!=host->yaw)continue;
                }else{
                    const auto a=p_->campaign.agent(observed->id);const auto model=models.find(observed->id);
                    if(!a||model==models.end()||observed->model!=model->second||observed->cm!=a->position||
                       observed->yaw!=a->yaw||observed->stock.health!=a->health||a->life!=AgentLife::alive)continue;
                }
                if(!stock.emplace(observed->id,*observed).second){unique=false;break;}
            }
            if(!unique)stock.clear();
        }
        auto animation=host&&complete&&party_gait::valid(host_animation)?host_animation:party_gait::HostAnimation{};
        if(host_animation.torso.hold!=party_gait::Hold::unknown){
            const auto gear=stock.find(0);
            const bool exact_empty=animation.torso.hold==party_gait::Hold::empty&&gear==stock.end();
            const bool exact_armed=animation.torso.slot&&gear!=stock.end()&&gear->second.held==animation.held&&
                gear->second.stock.held_model==animation.held_model&&gear->second.addons==animation.addons&&
                gear->second.stock.kind==native_combat::Kind::idle&&!gear->second.stock.clip&&!gear->second.stock.zoom;
            if(!exact_empty&&!exact_armed){animation.torso={};animation.held=animation.held_model=0;animation.addons=0;}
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
                auto nearest=rs::nearest_living(actual,lane.sample.body.position);
                frame.living=std::move(nearest);frame.host=host;frame.host_animation=animation;
                if(host&&party_gadget::valid(host_gadgets))frame.host_gadgets=host_gadgets;
            }
            if(p_->checkpoint_scene_send(item.first,*grant,frame)){
                ++state.scene_sequence;state.scene_sent=now;state.scene_complete=complete;
                if(!complete)continue;
                // Both read-only families share one peer's remaining ENet slots.
                // Neither a queued far page nor a rejected send earns a near turn.
                const auto death_before=state.death_sequence,near_before=state.detail_near_sequence;
                const auto send_death=[&]{p_->checkpoint_scene_death_publish(item.first,row,*grant,frame,dying,corpses,now);};
                const auto send_detail=[&]{p_->checkpoint_scene_detail_publish(item.first,row,*grant,frame,stock,communities,now);};
                if(state.death_first){send_death();send_detail();}
                else{send_detail();send_death();}
                if(state.death_subscription&&state.detail_subscription)
                    state.death_first=checkpoint_disposable_budget::next_death_first(state.death_first,
                        state.death_sequence!=death_before,state.detail_near_sequence!=near_before);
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
        const auto current=local.scene_mirror.fresh(now);
        if(local.scene_subscription&&current){
            namespace rd=remote_live_scene::detail;
            // Do not request metadata before an actual signed complete OY
            // image. Retry this independent read intent when no OD arrives.
            if(!local.detail_subscription||(!local.detail_mirror.sequence()&&
               now>=local.detail_requested_at&&now-local.detail_requested_at>=std::chrono::seconds(1))){
                const auto* grant=p_->checkpoint_guest_grant();
                if(grant&&local.detail_request_serial!=UINT64_MAX){
                    rd::Frame request{rd::Op::subscribe,receipt->offer().token,receipt->request_serial(),
                        local.detail_request_serial+1,current->roster->sequence,local.acknowledged->grant};
                    if(p_->checkpoint_scene_detail_send(p_->remote,*grant,std::move(request))){
                        if(!local.detail_subscription)local.detail_subscription=local.acknowledged->grant;
                        ++local.detail_request_serial;local.detail_requested_at=now;
                    }
                }
            }
            namespace death=remote_live_scene::death;
            if(!local.death_subscription||(!local.death_mirror.sequence()&&
               now>=local.death_requested_at&&now-local.death_requested_at>=std::chrono::seconds(1))){
                const auto* grant=p_->checkpoint_guest_grant();
                if(grant&&local.death_request_serial!=UINT64_MAX){
                    death::Frame request{death::Op::subscribe,receipt->offer().token,receipt->request_serial(),
                        local.death_request_serial+1,current->roster->sequence,local.acknowledged->grant};
                    if(p_->checkpoint_scene_death_send(p_->remote,*grant,std::move(request))){
                        if(!local.death_subscription)local.death_subscription=local.acknowledged->grant;
                        ++local.death_request_serial;local.death_requested_at=now;
                    }
                }
            }
            return true;
        }
        if(local.scene_subscription&&now>=local.scene_requested_at&&now-local.scene_requested_at<std::chrono::seconds(1))return true;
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
    auto& local=*p_->checkpoint_motion_guest;
    auto scene=local.scene_mirror.fresh(now);
    if(scene&&local.detail_subscription)scene->detail=local.detail_mirror.fresh(*scene,now);
    if(scene&&local.death_subscription)scene->death=local.death_mirror.fresh(*scene,now);
    if(scene)scene->party=checkpoint_native_party_view(owner);
    return scene;
}
