bool Endpoint::capture_checkpoint_native_party()const noexcept{
    try{
        if(!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current())return false;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)if(item.first->host==p_->checkpoint_listener&&
            item.first->state==ENET_PEER_STATE_CONNECTED&&item.second.control.party_subscription&&
            p_->checkpoint_scene_host_open(item.second,now))return true;
        return false;
    }catch(...){return false;}
}
std::optional<std::uint8_t> Endpoint::checkpoint_native_member_slot(const observer_control::Lease& lease,const personal::Binding& member)const noexcept{
    try{
        if(!active()||!p_->checkpoint_attached_current()||!p_->checkpoint_source_current())return {};
        const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_scene_host_open(*row,Clock::now())||!row->control.lane||
           !observer_action::same(row->control.lane->member,member))return {};
        std::optional<std::uint8_t> slot;
        for(std::size_t n=0;n<p_->checkpoint_approved.size();++n){
            const auto& credential=p_->checkpoint_approved[n];
            if(!credential||n>=bootstrap::max_managed_guests)return {};
            if(observer_action::same(credential->binding(),member)){
                if(slot)return {};slot=std::uint8_t(n+2);
            }
        }
        return slot;
    }catch(...){return {};}
}
std::string Endpoint::checkpoint_native_member_nickname(const observer_control::Lease& lease,const personal::Binding& member)const{
    namespace pn=native_player_names;
    try{
        if(!checkpoint_native_member_slot(lease,member))return {};
        const auto* row=p_->checkpoint_remote_peer(lease);
        if(!row||!p_->checkpoint_scene_host_open(*row,Clock::now())||!row->control.lane||
           !observer_action::same(row->control.lane->member,member))return {};
        const auto& own=row->control.party_subscription;
        auto ack=row->control.lane->acknowledged->frame;ack.op=native_guest_role::Op::acknowledge;
        if(!own||!pn::valid(*own)||!pn::follows(own->ack,ack)||!valid_nickname(own->nickname))return {};
        return own->nickname;
    }catch(...){return {};}
}
void Endpoint::publish_checkpoint_native_party(bool complete,const std::vector<remote_live_scene::party::Source>& actual,
        std::uint64_t actual_host_model,const std::string& actual_host_name,std::uint64_t actual_host_community){
    namespace rp=remote_live_scene::party;namespace rs=remote_live_scene;
    namespace os=observer_scene;namespace nc=native_combat;namespace pn=native_player_names;
    try{
        if(!capture_checkpoint_native_party())return;
        const auto now=Clock::now();
        // Display slots are derived from the exact approved stable member
        // roster, not a recycled ENet index or a peer's chosen nickname.
        std::vector<personal::Guid> approved;
        for(const auto& credential:p_->checkpoint_approved)if(credential){
            const auto stable=credential->binding().player();
            if(std::find(approved.begin(),approved.end(),stable)!=approved.end()){complete=false;break;}
            approved.push_back(stable);
        }else{complete=false;break;}
        // The attached listener assigned its original sorted stable slots
        // when it was published. A later local approval only appends.
        if(approved.empty()||approved.size()>bootstrap::max_managed_guests||actual.size()>bootstrap::max_managed_guests||
           !valid_nickname(actual_host_name))complete=false;
        struct Row {
            observer_control::Lease lease;os::Row pose;rp::Stamp stamp;
            std::optional<nc::Row> gear;std::string nickname;std::uint16_t age{};std::uint64_t community{};
        };
        std::vector<Row> rows;
        if(complete)for(const auto& source:actual){
            if(!rp::valid(source)){complete=false;break;}
            if(source.at==Clock::time_point{}||now<source.at||now-source.at>=std::chrono::milliseconds(rp::source_ttl_ms))continue;
            const auto* row=p_->checkpoint_remote_peer(source.lease);
            if(!row||!p_->checkpoint_scene_host_open(*row,now)||!row->native.owner.same(source.role))continue;
            const auto& lane=*row->control.lane;const auto& proof=lane.acknowledged->frame;
            if(!observer_action::same(lane.member,source.member)||!rs::same_grant(proof,source.acknowledged)||
               !(lane.scope.identity==native_guest_actor::game_identity(source.actor))||
               source.solved.solved.role!=lane.solved.role||source.solved.solved.step<lane.solved.step||
               (source.solved.solved.step==lane.solved.step&&!(source.solved.sample.body==lane.sample.body)))continue;
            const auto slot=checkpoint_native_member_slot(source.lease,source.member);
            if(!slot){complete=false;break;}
            Row visual{source.lease,os::Row{proof.scope.grant,source.model,source.actor.body.position,source.actor.body.yaw,
                source.solved.sample.moving,source.direction},rp::Stamp{*slot,source.actor.birth,source.solved.solved.role,source.solved.solved.step,source.action,source.gait,source.torso,source.detector,source.reload_phase},
                {},{},std::uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now-source.at).count())};
            visual.community=source.community; // same exact solved native owner, not the name proposal
            // Each other member's name was supplied on their own exact
            // authenticated OR role, never by the viewing guest.
            if(row->control.party_subscription){
                auto ack=proof;ack.op=native_guest_role::Op::acknowledge;
                const auto& identity=*row->control.party_subscription;
                if(pn::follows(identity.ack,ack))visual.nickname=identity.nickname;
            }
            if(source.gear){
                const auto& g=*source.gear;
                nc::Row gear{nc::Domain::companion,visual.pose.visual,visual.stamp.birth,visual.stamp.role,visual.stamp.step,
                    visual.pose.model,g.held,g.stock,g.addons,visual.pose.cm,visual.pose.yaw};
                if(nc::valid(gear))visual.gear=std::move(gear); // unavailable actual gear never leaves old gun visible
            }
            if(!visual.gear)visual.stamp.action={};
            if(!visual.gear)visual.stamp.reload_phase.reset();
            if(!visual.gear)visual.stamp.torso={};
            if(!visual.gear)visual.stamp.detector={};
            for(const auto& old:rows)if(old.pose.visual==visual.pose.visual||old.stamp.slot==*slot||
               old.stamp.birth==visual.stamp.birth||old.stamp.role==visual.stamp.role||old.lease.same_lifetime(source.lease)){complete=false;break;}
            if(!complete)break;
            rows.push_back(std::move(visual));
        }
        if(!complete)rows.clear();
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.pose.visual<b.pose.visual;});
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;auto& state=row.control;
            if(item.first->host!=p_->checkpoint_listener||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !state.party_subscription||state.party_sequence==UINT32_MAX||!p_->checkpoint_scene_host_open(row,now))continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            const auto& lane=*state.lane;const auto& proof=lane.acknowledged->frame;
            auto acknowledged=proof;acknowledged.op=native_guest_role::Op::acknowledge;
            if(!pn::follows(state.party_subscription->ack,acknowledged))continue;
            rp::Frame frame{rp::Op::snapshot,row.selected->offer.token,row.native.request_serial,
                std::uint64_t(state.party_sequence)+1,proof};
            const auto serial=std::uint32_t(frame.serial);
            frame.complete=complete;frame.poses=os::Frame{proof.scope.token,proof.scope.grant,serial,{}};
            frame.gear=nc::Frame{nc::Op::timed_snapshot,rs::scope(proof.scope),serial,{},{}};
            frame.names=pn::Frame{acknowledged,pn::Op::snapshot_community,state.party_subscription->proposal,serial,state.party_subscription->nickname,{}};
            if(actual_host_model&&(!actual_host_name.empty()||actual_host_community)&&valid_nickname(actual_host_name))
                frame.names->rows.push_back({0,actual_host_model,actual_host_name,actual_host_community});
            std::vector<std::pair<std::uint64_t,std::uint64_t>> membership;
            for(const auto& visual:rows){
                if(visual.lease.same_lifetime(lane.lease)){frame.own_action=visual.stamp.action;continue;} // never render own guest as another player
                frame.poses->rows.push_back(visual.pose);frame.stamps.push_back(visual.stamp);
                membership.emplace_back(visual.pose.visual,visual.pose.model);
                frame.source_age_ms=(std::max)(frame.source_age_ms,visual.age);
                if(visual.gear){frame.gear->rows.push_back(*visual.gear);frame.gear->source_age_ms.push_back(visual.age);}
                if(!visual.nickname.empty()||visual.community)frame.names->rows.push_back({visual.pose.visual,visual.pose.model,visual.nickname,visual.community});
            }
            // Death, group rollback, role removal or outfit replacement
            // bypasses the normal pacing. An old body may not linger as a
            // standing ghost if the actual independently owned role vanished.
            if(state.party_sequence&&state.party_complete==complete&&state.party_membership==membership&&
               now-state.party_sent<rp::period)continue;
            if(rp::valid(frame)&&p_->checkpoint_party_send(item.first,*grant,std::move(frame))){
                ++state.party_sequence;state.party_sent=now;state.party_complete=complete;state.party_membership=std::move(membership);
            }
        }
    }catch(...){/* Display cannot retire or activate a real owner. */}
}
bool Endpoint::request_checkpoint_native_party(const native_guest_role::LocalSource& owner,const std::string& nickname){
    namespace rp=remote_live_scene::party;namespace pn=native_player_names;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();
        if(!receipt||!valid_nickname(nickname)||!p_->checkpoint_scene_guest_open(now)||!p_->checkpoint_motion_guest->owner.same(owner))return false;
        auto& local=*p_->checkpoint_motion_guest;const bool changed=!local.party_subscription||local.party_subscription->nickname!=nickname;
        if(!changed){
            const auto shown=local.party_mirror.fresh(now);
            if(shown&&shown->names&&shown->names->proposal==local.party_subscription->proposal&&shown->names->nickname==nickname)return true;
            if(now>=local.party_requested_at&&now-local.party_requested_at<std::chrono::seconds(1))return true;
        }
        if(local.party_request_serial==UINT64_MAX||(local.party_subscription&&changed&&local.party_subscription->proposal==UINT32_MAX))return false;
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return false;
        auto ack=local.acknowledged->grant;ack.op=native_guest_role::Op::acknowledge;
        const auto proposal=local.party_subscription?local.party_subscription->proposal+unsigned(changed):1u;
        rp::Frame frame{rp::Op::subscribe,receipt->offer().token,receipt->request_serial(),local.party_request_serial+1,local.acknowledged->grant};
        frame.names=pn::Frame{ack,pn::Op::subscribe,proposal,0,nickname,{}};
        if(!p_->checkpoint_party_send(p_->remote,*grant,frame))return false;
        local.party_subscription=*frame.names;++local.party_request_serial;local.party_requested_at=now;return true;
    }catch(...){return false;}
}

std::shared_ptr<const remote_live_scene::PartyProjection> Endpoint::checkpoint_native_party_view(const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();
    if(!checkpoint_native_guest_receipt()||!p_->checkpoint_scene_guest_open(now)||!p_->checkpoint_motion_guest->owner.same(owner))return {};
    const auto& local=*p_->checkpoint_motion_guest;
    if(!local.party_subscription)return {};
    const auto party=local.party_mirror.fresh(now);
    if(party&&party->names&&party->names->proposal==local.party_subscription->proposal&&
       party->names->nickname==local.party_subscription->nickname&&
       native_player_names::follows(local.party_subscription->ack,party->names->ack)){
        auto role=party->names->ack;role.op=native_guest_role::Op::grant;
        if(remote_live_scene::follows_grant(role,local.acknowledged->grant))return party;
    }
    return {};
}
