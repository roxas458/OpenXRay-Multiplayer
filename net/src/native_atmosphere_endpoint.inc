bool Endpoint::request_native_atmosphere(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace ns=native_atmosphere;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote||enet_list_size(&p_->remote->outgoingCommands)>=24)return false;
    const ns::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    if(p_->native_atmosphere_request)return ns::same_owner(*p_->native_atmosphere_request,scope);
    if(!send_bytes(p_->remote,ns::wire::encode({ns::Op::subscribe,scope,0,{}})))return false;
    p_->native_atmosphere_request=scope;return true;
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
std::optional<native_atmosphere::Presentation> Endpoint::native_atmosphere_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto& f=p_->native_atmosphere_mirror.view();
    if(!live||!bootstrap::same(*live,verified)||!p_->native_atmosphere_current(now)||!own||!own->row||!f||!f->sample||
       f->sample->sky.level!=verified.base.level||!native_atmosphere::same_owner(*p_->native_atmosphere_request,f->scope)||now<p_->native_atmosphere_received)return {};
    if(!native_npc_identity::matches({*own->row,own->grant,own->sequence},f->scope))return {};
    return native_atmosphere::presentation(f,std::chrono::duration_cast<std::chrono::milliseconds>(now-p_->native_atmosphere_received).count());
}
