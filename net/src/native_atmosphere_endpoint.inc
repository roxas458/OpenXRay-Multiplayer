bool Endpoint::request_native_atmosphere(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace ns=native_atmosphere;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote||!probe_control_room(p_->remote))return false;
    const ns::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    if(p_->native_atmosphere_request&&!ns::same_owner(*p_->native_atmosphere_request,scope))return false;
    if(!p_->native_atmosphere_request){
        if(!send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe,scope,0,{}})))return false;
        p_->native_atmosphere_request=scope;
    }
    // Legacy hosts ignore the extra unknown operation and continue ordinary
    // OV6; only an explicit upgraded subscriber receives contact_snapshot.
    if(!p_->native_atmosphere_contact_requested){
        if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe_contact,scope,0,{}})))return false;
        p_->native_atmosphere_contact_requested=true;
    }
    // New peers can consume the latest presentation without retransmitting it
    // behind authoritative control. Older hosts ignore this optional op.
    if(!p_->native_atmosphere_latest_requested){
        if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe_latest,scope,0,{}})))return false;
        p_->native_atmosphere_latest_requested=true;
    }
    if(!p_->native_atmosphere_idle_requested){
        if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe_idle,scope,0,{}})))return false;
        p_->native_atmosphere_idle_requested=true;
    }
    return true;
}
bool Endpoint::capture_native_atmosphere()const{
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base)return false;
    const auto now=Clock::now();for(const auto& [peer,probe]:p_->probes)if(p_->native_atmosphere_current(peer,probe,now))return true;
    return false;
}
bool Endpoint::observe_native_atmosphere(std::uint32_t world,const native_atmosphere::Sample& actual){
    namespace ns=native_atmosphere;
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base||world!=p_->ground_generation||
       !ns::valid(actual,ns::source_limit)||actual.sky.level!=p_->level())return false;
    // Same exact newly captured host environment as the canonical legacy sky.
    // Calling twice with one revision cannot renew the source lifetime.
    const auto now=Clock::now();
    if(!p_->sky||!(actual.sky==*p_->sky)||now-p_->sky_at>=std::chrono::milliseconds(1200)||
       (p_->native_atmosphere_source&&p_->native_atmosphere_world==world&&actual.sky.revision<=p_->native_atmosphere_source->sky.revision))return false;
    p_->native_atmosphere_source=actual;p_->native_atmosphere_world=world;p_->native_atmosphere_sampled=p_->sky_at;return true;
}
void Endpoint::clear_native_shelter_contacts() noexcept{
    if(!p_->server)return;
    for(auto& x:p_->probes)if(x.second.control)x.second.control->native_guest.atmosphere.contact.reset();
}
bool Endpoint::observe_native_shelter_contact(const observer_control::Lease& lease,const native_guest_actor::Observation& pose,std::uint64_t step,
    const ShelterGuide& guide,bool inside){
    namespace ns=native_atmosphere;namespace ng=native_guest_actor;
    if(!p_->server||!is_ready()||!p_->ground_open()||!lease.alive()||!ng::valid(pose)||!step||!p_->sky||!(p_->sky->shelter==guide)||guide.phase!=ShelterPhase::target)return false;
    const auto now=Clock::now();if(now<p_->sky_at||now-p_->sky_at>=std::chrono::milliseconds(1200))return false;
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->lease.same_lifetime(lease)){
        auto& a=x.second.control->native_guest;auto& stage=a.atmosphere;stage.contact.reset();
        const auto ack=native_guest_role_current(lease);
        if(!stage.contact_requested||!p_->native_atmosphere_current(x.first,x.second,now)||!p_->solved_body_live(x.first,x.second,now)||
           !ack||ack->solved.step>step||!a.identity||!ng::same_identity(*a.identity,pose)||!(a.identity->body==pose.body)||a.identity->pitch!=pose.pitch||
           !a.solved_body.last||a.solved_body.last->solved.step!=step||a.solved_body.last->solved.role!=ack->solved.role||
           !(a.solved_body.last->sample.body==pose.body)||a.solved_body.last->sample.pitch!=pose.pitch)return false;
        const ns::Contact contact{inside?ns::ContactState::inside:ns::ContactState::outside,pose.body.position,ack->solved.role,step,0};
        if(!ns::valid(contact))return false;
        stage.contact=Impl::NativeGuestStage::AtmosphereStage::HostContact{guide,contact,step,now};return true;
    }return false;
}
std::optional<native_atmosphere::Presentation> Endpoint::native_atmosphere_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto& f=p_->native_atmosphere_mirror.view();
    if(!live||!bootstrap::same(*live,verified)||!p_->native_atmosphere_current(now)||!own||!own->row||!f||!f->sample||
       f->sample->sky.level!=verified.base.level||!native_atmosphere::same_owner(*p_->native_atmosphere_request,f->scope)||now<p_->native_atmosphere_received)return {};
    auto view=native_atmosphere::presentation(f,std::chrono::duration_cast<std::chrono::milliseconds>(now-p_->native_atmosphere_received).count(),
        {*own->row,own->grant,own->sequence});
    if(view&&view->contact!=native_atmosphere::ContactState::unknown){
        const auto scope=p_->guest_role_scope(now);const auto grant=p_->native_guest_role_mirror.view();const auto solved=p_->native_solved_body_mirror.view();
        if(!scope||!grant||!solved||!f->contact||!native_guest_role::follows(grant->scope,*scope)||!native_guest_role::follows(solved->scope,*scope)||p_->native_guest_role_ack!=grant->sequence||now-p_->native_guest_role_received>=Impl::native_guest_view_ttl||
           now-p_->native_solved_body_received>=Impl::native_guest_view_ttl||grant->solved.role!=f->contact->role||solved->solved.role!=f->contact->role||
           solved->solved.step<f->contact->step)view->contact=native_atmosphere::ContactState::unknown;
    }
    return view;
}
