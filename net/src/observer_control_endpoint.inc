bool Endpoint::enable_observer_control_host(){
    if(!p_->server||!p_->dropin||!p_->probe_host||!is_ready()||!p_->local_control_address)return false;
    p_->observer_host_enabled=true;return true;
}
observer_control::Links Endpoint::observer_control_links()const{
    observer_control::Links out{};
    if(!p_->observer_host_enabled||!p_->server||!ground_generation())return out;
    out.world=ground_generation();const auto now=Clock::now();
    for(const auto& x:p_->probes){const auto& peer=x.second;
        if(!peer.control_link||!p_->observer_offer_current(x.first,peer,now))continue;
        if(out.size>=out.members.size())return {};
        out.members[out.size++]={*peer.control_offer,peer.control_link->mark(),out.world};
    }
    return out;
}
bool Endpoint::arm_observer_control(const observer_control::Lease& lease){
    if(!p_->observer_host_enabled||!p_->server||!p_->dropin||!lease.alive())return false;
    const auto now=Clock::now();
    for(auto& x:p_->probes){auto& m=x.second;
        if(!p_->observer_lease_current(x.first,m,lease,now))continue;
        if(m.control)return m.control->lease.same_lifetime(lease);
        if((m.prior_control&&m.prior_control->alive())||p_->observer_serial==UINT64_MAX)return false;
        const companion_input::Key key{lease.offer().token.session,++p_->observer_serial,lease.world()};
        m.control.emplace(Impl::BoundObserverInput{lease,companion_input::Slot(key)});m.prior_control=lease;return true;
    }
    return false;
}
bool Endpoint::observer_control_active(const observer_control::Lease& lease)const{
    if(!p_->server||!p_->dropin||!lease.alive())return false;
    const auto now=Clock::now();
    for(const auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)&&p_->observer_lease_current(x.first,x.second,lease,now))return true;
    return false;
}
std::optional<companion_input::Move> Endpoint::read_observer_control(const observer_control::Lease& lease){
    if(!observer_control_active(lease))return {};
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        const auto i=x.second.control->input.take(Impl::millis(Clock::now()));return i?i->move:std::nullopt;
    }
    return {};
}
bool Endpoint::retire_observer_control(const observer_control::Lease& lease){
    if(!p_->server||!p_->dropin)return false;
    for(auto& x:p_->probes)if(x.second.control&&
        (x.second.control->lease.same_lifetime(lease)||(x.second.native_guest_capable&&
            x.second.control->lease.same_retirement_lifetime(lease)))){
        p_->retire_observer(x.first,x.second);return true;
    }
    return false;
}
bool Endpoint::publish_observer_feedback(const observer_control::Lease& lease,const companion_input::BodyPose& body,std::int16_t pitch){
    using namespace companion_input;
    if(!valid(body)||pitch<-8900||pitch>8900||!observer_control_active(lease))return false;
    const auto now=Clock::now();
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        auto& r=*x.second.control;
        r.observed_body=body;r.observed_body_at=now; // actual owner frame, not network cadence
        if(r.feedback_seq==UINT32_MAX||(r.feedback_seq&&now-r.feedback_at<std::chrono::milliseconds(50))||
           enet_list_size(&x.first->outgoingCommands)>=24)return false;
        auto permit=r.input.current(Impl::millis(now));if(!permit)return false;
        if(!send_bytes(x.first,observer_control::wire::encode({lease.offer().token,{Op::feedback,*permit,r.feedback_seq+1,{},body},pitch}),2))return false;
        ++r.feedback_seq;r.feedback_at=now;return true;
    }
    return false;
}
bool Endpoint::request_observer_control(const bootstrap::Offer& verified){
    const auto live=dropin_offer();
    if(!p_->observer_guest_enabled||!live||!bootstrap::same(*live,verified)||!dropin_snapshot_complete()||
       !p_->observer_loopback(p_->remote)||is_ready()||id())return false;
    if(p_->observer_requested)return *p_->observer_requested==verified.token;
    if(!send_bytes(p_->remote,observer_control::wire::encode({verified.token,{companion_input::Op::hello}})))return false;
    p_->observer_requested=verified.token;return true;
}
bool Endpoint::has_observer_control(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();
    return p_->remote_offer&&bootstrap::same(*p_->remote_offer,verified)&&p_->observer_guest_current(verified.token,now)&&
        p_->observer_permit&&now>=p_->observer_permit_at&&now-p_->observer_permit_at<std::chrono::milliseconds(companion_input::window_ms);
}
bool Endpoint::submit_observer_control(const bootstrap::Offer& verified,const companion_input::Move& move){
    using namespace companion_input;const auto now=Clock::now();
    if(!has_observer_control(verified)||!valid(move)||p_->observer_move_seq==UINT32_MAX||
       (p_->observer_move_seq&&now-p_->observer_move_at<std::chrono::milliseconds(20))||
       enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    if(!send_bytes(p_->remote,observer_control::wire::encode({verified.token,{Op::move,*p_->observer_permit,p_->observer_move_seq+1,move}}),2))return false;
    ++p_->observer_move_seq;p_->observer_move_at=now;return true;
}
std::optional<observer_control::View> Endpoint::observer_control_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();
    return has_observer_control(verified)&&p_->observer_view&&now>=p_->observer_view_at&&now-p_->observer_view_at<std::chrono::milliseconds(companion_input::hold_ms)?p_->observer_view:std::nullopt;
}

bool Endpoint::publish_observer_scene(const std::vector<observer_scene::Observation>& actual){
    if(!p_->server||!p_->dropin)return false;
    auto clear=[&]{p_->companion_scene_bodies.clear();p_->companion_scene_sampled={};return false;};
    if(!p_->observer_host_enabled||!p_->ground_open()||p_->travel_frozen||actual.size()>bootstrap::max_guests)return clear();
    const auto now=Clock::now();
    std::vector<Impl::ObserverSceneBody> bodies;
    for(const auto& x:actual){
        if(!x.model||!companion_input::valid(x.body)||x.direction>Direction::right||!x.lease.alive())return clear();
        bool found=false;
        for(const auto& peer:p_->probes){
            if(!peer.second.control||!peer.second.control->lease.same_lifetime(x.lease)||
               !p_->observer_lease_current(peer.first,peer.second,x.lease,now))continue;
            const auto serial=peer.second.control->input.key().serial;
            bodies.push_back({x.lease,{serial,x.model,x.body.position,x.body.yaw,x.moving,x.direction}});found=true;break;
        }
        if(!found)return clear();
    }
    std::sort(bodies.begin(),bodies.end(),[](const auto& a,const auto& b){return a.row.visual<b.row.visual;});
    for(std::size_t i=1;i<bodies.size();++i)if(bodies[i-1].row.visual==bodies[i].row.visual)return clear();
    p_->companion_scene_bodies=std::move(bodies);p_->companion_scene_sampled=now;return true;
}
std::optional<observer_scene::Frame> Endpoint::observer_scene_view(const bootstrap::Offer& verified)const{
    const auto& view=p_->companion_scene_mirror.view();
    return p_->companion_scene_requested&&has_observer_control(verified)&&view&&view->token==verified.token&&
         p_->observer_permit&&view->grant==p_->observer_permit->key.serial&&
         Clock::now()-p_->companion_scene_received<std::chrono::milliseconds(750)?view:std::nullopt;
}

std::optional<observer_scene::TimedFrame> Endpoint::observer_scene_presentation(const bootstrap::Offer& verified)const{
    // Same owner-thread exact current offer/permit/fresh membership check as
    // the existing scene view. Nothing arrives or is polled during this read.
    auto frame=observer_scene_view(verified);if(!frame)return {};
    const auto received=p_->companion_scene_received,now=Clock::now();
    if(received==Clock::time_point{}||now<received||now-received>=std::chrono::milliseconds(750))return {};
    return observer_scene::TimedFrame{std::move(*frame),received};
}
