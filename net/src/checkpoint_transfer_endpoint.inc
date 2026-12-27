bool Endpoint::listen_checkpoint_transfer(std::uint16_t port,const Profile& profile,std::uint64_t session,const char* ip,
        const std::vector<remote_member_auth::CredentialPtr>& approved,bool consent){
    namespace ra=remote_member_auth;const bool already_active=active();
    try{
        if(!consent||!session||approved.empty()||approved.size()>bootstrap::max_managed_guests||
           !bootstrap::campaign_profile(profile)||!local_ipv4(ip)||active())return false;
        for(std::size_t n=0;n<approved.size();++n){
            const auto& credential=approved[n];
            if(!credential||credential->role()!=ra::Role::host||!credential->durable()||
               credential->binding().manifest()!=profile.manifest||
               credential->binding().campaign()!=approved.front()->binding().campaign())return false;
            for(std::size_t j=0;j<n;++j)if(approved[j]->binding().player()==credential->binding().player())return false;
        }
        // This is a separate exact-address listener; never enable native
        // observer or ordinary Session membership on the remote socket.
        if(!listen_impl(port,profile,ip,false))return false;
        p_->checkpoint_only=true;p_->dropin=true;p_->self=0;p_->session.reset();
        p_->checkpoint_session=session;p_->checkpoint_approved=approved;
        p_->host->maximumPacketSize=checkpoint_transfer::packet_limit;return true;
    }catch(...){if(!already_active&&active())close();return false;}
}
bool Endpoint::connect_checkpoint_transfer(std::uint16_t port,const char* ip,const party_profile::World& world,bool consent){
    namespace ct=checkpoint_transfer;const bool already_active=active();
    try{
        if(!consent||!world.valid()||!local_ipv4(ip)||active())return false;
        // The title has no host map or campaign label yet. This internal
        // profile is only for ENet setup; the typed Hello contains world GUIDs.
        const Profile internal{Game::call_of_pripyat,"openxray16:checkpoint",party_profile::manifest(world,"remote-preflight"),wire_version};
        if(!connect_with_data(port,internal,ip,ct::capability))return false;
        p_->checkpoint_only=true;p_->dropin=true;p_->checkpoint_local={world};p_->checkpoint_link.emplace();
        p_->checkpoint_activity=Clock::now();p_->host->maximumPacketSize=ct::packet_limit;return true;
    }catch(...){if(!already_active&&active())close();return false;}
}
std::optional<checkpoint_transfer::Selection> Endpoint::checkpoint_transfer_selection()const{
    if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(Clock::now()))return {};
    return p_->checkpoint_selected; // deliberately NOT an authentication or install proof
}
bool Endpoint::authorize_checkpoint_transfer(const checkpoint_transfer::Selection& selected,
        const checkpoint_transfer::Digest& observed,const remote_member_auth::CredentialPtr& credential,bool consent){
    namespace ct=checkpoint_transfer;namespace ra=remote_member_auth;
    try{
        if(!consent||!active()||!p_->checkpoint_only||p_->server||p_->checkpoint_phase!=ct::Phase::selected||
           p_->checkpoint_guest_auth||!p_->checkpoint_selected||!ct::same(selected,*p_->checkpoint_selected)||
           !p_->checkpoint_client_current(Clock::now())||observed!=selected.content||!ct::world_matches(p_->checkpoint_local.world,selected.offer.target)||
           !credential||credential->role()!=ra::Role::guest||!Impl::checkpoint_binding(credential->binding(),selected.offer))return false;
        auto auth=std::make_unique<ra::Guest>(credential,Impl::checkpoint_scope(selected),p_->checkpoint_link->mark(),true,ct::now_ms());
        const auto hello=auth->hello(ct::now_ms());
        if(!hello||!send_bytes(p_->remote,ra::wire::encode(*hello)))return false;
        p_->checkpoint_guest_credential=credential;p_->checkpoint_guest_auth=std::move(auth);
        p_->checkpoint_activity=Clock::now();enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::publish_checkpoint_transfer(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId& base,
        const checkpoint_transfer::Digest& content,std::shared_ptr<const Bytes> image,lifetime::Mark native_source){
    namespace ct=checkpoint_transfer;
    try{
        if(!active()||!p_->checkpoint_only||!p_->server)return false;
        if(p_->checkpoint_source_current()){
            const auto& old=*p_->checkpoint_source;
            if(old.base==base&&old.bytes==image&&old.native.same(native_source)&&old.content==content&&old.campaign==campaign&&
               old.target.game==target.game&&old.target.protocol==target.protocol&&old.target.manifest==target.manifest&&old.target.adapter==target.adapter)return true;
        }
        // A changed/refused local publication is a fence too. Do not retain
        // a superseded checkpoint just because its replacement was invalid.
        p_->checkpoint_revoke();
        if(!native_source.alive()||!image||p_->checkpoint_approved.empty()||
           p_->checkpoint_approved.front()->binding().campaign()!=campaign||!bootstrap::compatible_world(target,p_->profile)||
           !bootstrap::valid_base(target,base)||!checkpoint_digest::valid(content)||image->size()!=base.byte_count||!ct::valid_header(*image)||
           (p_->checkpoint_last_base&&!bootstrap::newer(base,*p_->checkpoint_last_base)))return false;
        if(ct::fingerprint(image->data(),image->size())!=base.receipt)return false;
        const auto sha=checkpoint_digest::sha256(image->data(),image->size());
        if(!checkpoint_digest::valid(sha)||!native_source.alive())return false;
        // A new native checkpoint invalidates every old immutable offer and
        // authenticated grant synchronously. No peer can choose a local path.
        p_->checkpoint_source.emplace(Impl::CheckpointSource{target,campaign,base,sha,content,std::move(image),native_source});
        p_->checkpoint_last_base=base;return true;
    }catch(...){return false;}
}
void Endpoint::fence_checkpoint_transfer(){
    if(!p_->checkpoint_only)return;
    if(p_->server)p_->checkpoint_revoke();else close();
}
checkpoint_transfer::Progress Endpoint::checkpoint_transfer_progress()const noexcept{
    namespace ct=checkpoint_transfer;
    if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(Clock::now()))return {ct::Phase::offline,0,0};
    return {p_->checkpoint_phase,p_->checkpoint_received_bytes,p_->checkpoint_selected?p_->checkpoint_selected->offer.base.byte_count:0};
}
std::optional<bootstrap::Offer> Endpoint::checkpoint_transfer_offer()const{
    const auto selected=checkpoint_transfer_selection();
    return selected&&p_->checkpoint_guest_grant()?std::optional<bootstrap::Offer>(selected->offer):std::nullopt;
}
std::optional<checkpoint_transfer::Completed> Endpoint::received_checkpoint_transfer()const{
    namespace ct=checkpoint_transfer;
    try{
        if(!active()||!p_->checkpoint_only||p_->server||p_->checkpoint_phase!=ct::Phase::complete||
           !p_->checkpoint_client_current(Clock::now())||!p_->checkpoint_selected||!p_->checkpoint_image||
           !p_->checkpoint_live||!p_->checkpoint_link)return {};
        const auto* grant=p_->checkpoint_guest_grant();
        if(!grant||!Impl::checkpoint_binding(grant->binding(),p_->checkpoint_selected->offer))return {};
        return ct::Completed(*p_->checkpoint_selected,grant->binding(),p_->checkpoint_image,p_->checkpoint_live,p_->checkpoint_link->mark());
    }catch(...){return {};}
}
bool Endpoint::persist_checkpoint_transfer_member(bool confirmed){
    const auto completed=received_checkpoint_transfer();
    if(!confirmed||!completed||!completed->live()||!p_->checkpoint_guest_credential)return false;
    const auto* grant=p_->checkpoint_guest_grant();
    return grant&&remote_member_auth::persist_guest(p_->checkpoint_guest_credential,*grant,true);
}

bool Endpoint::reserve_checkpoint_native_load(const checkpoint_transfer::Completed& completed,lifetime::Mark route,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        const auto now=Clock::now();
        if(!consent||!active()||!p_->checkpoint_only||p_->server||!route.alive()||
           p_->checkpoint_load.phase!=Impl::CheckpointLoadPhase::idle||p_->checkpoint_native.phase!=Impl::CheckpointNativePhase::idle||
           p_->checkpoint_phase!=ct::Phase::complete||!p_->checkpoint_client_current(now)||
           !completed.live()||!p_->checkpoint_selected||!p_->checkpoint_link||
           !completed.link_.same(p_->checkpoint_link->mark())||route.same(completed.link_)||
           !ct::same(completed.selected_,*p_->checkpoint_selected)||completed.image_!=p_->checkpoint_image||
           completed.proof_.lock()!=p_->checkpoint_live)return false;
        const auto* grant=p_->checkpoint_guest_grant();
        if(!grant||!observer_action::same(grant->binding(),completed.member_))return false;
        lifetime::Owner reservation;
        if(!p_->checkpoint_guest_signed_send(ct::Op::load_reserve,*grant))return false;
        auto& load=p_->checkpoint_load;
        load.reservation.emplace(std::move(reservation));load.route=std::move(route);
        load.serial=p_->checkpoint_sent_serial;load.deadline=now+ct::native_load_timeout;
        load.phase=Impl::CheckpointLoadPhase::requested;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::optional<checkpoint_transfer::LoadReservation> Endpoint::checkpoint_native_load_reservation()const{
    namespace ct=checkpoint_transfer;
    try{
        if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(Clock::now())||
           !p_->checkpoint_selected||!p_->checkpoint_link||p_->checkpoint_phase!=ct::Phase::complete)return {};
        const auto& load=p_->checkpoint_load;
        const auto* grant=p_->checkpoint_guest_grant();
        if(!grant||!load.exposed()||!load.reservation||!load.route.alive())return {};
        ct::LoadReservation reserved(*p_->checkpoint_selected,grant->binding(),load.serial,p_->checkpoint_link->mark(),
            load.route,load.reservation->mark(),load.deadline);
        return reserved.live()?std::optional<ct::LoadReservation>(std::move(reserved)):std::nullopt;
    }catch(...){return {};}
}
bool Endpoint::begin_checkpoint_native_load(const checkpoint_transfer::LoadReservation& reserved,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        if(!consent||p_->checkpoint_load.phase!=Impl::CheckpointLoadPhase::granted)return false;
        const auto exact=checkpoint_native_load_reservation();const auto completed=received_checkpoint_transfer();
        const auto* grant=p_->checkpoint_guest_grant();
        if(!exact||!exact->same(reserved)||!completed||!completed->live()||!grant||
           !p_->checkpoint_guest_signed_send(ct::Op::load_started,*grant))return false;
        p_->checkpoint_load.phase=Impl::CheckpointLoadPhase::loading;
        // Every old copied Completed becomes unusable at this local route
        // boundary, before CLevel constructor or any synchronous map upload.
        p_->checkpoint_live->at.store(0,std::memory_order_release);p_->checkpoint_live.reset();
        enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::resume_checkpoint_native_load(const checkpoint_transfer::LoadReservation& reserved,lifetime::Mark install,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        auto& load=p_->checkpoint_load;const auto now=Clock::now();
        if(!consent||load.phase!=Impl::CheckpointLoadPhase::loading||p_->checkpoint_live||
           !install.alive()||install.same(reserved.link_)||install.same(reserved.owner_)||install.same(reserved.reservation_))return false;
        const auto exact=checkpoint_native_load_reservation();const auto* grant=p_->checkpoint_guest_grant();
        if(!exact||!exact->same(reserved)||!grant||!load.current(now,true)||!load.challenge.empty())return false;
        // Fresh cryptographic nonce is minted only after the actual native
        // owner has acquired its installed resources, before polling stale traffic.
        const auto nonce=remote_member_auth::fresh_challenge();if(!nonce)return false;
        auto challenge=ct::challenge_bytes({load.serial,*nonce});
        if(challenge.empty()||!p_->checkpoint_guest_signed_send(ct::Op::load_resume,*grant,challenge))return false;
        load.install=std::move(install);load.challenge=std::move(challenge);
        load.challenge_deadline=std::min(load.deadline,now+ct::native_load_challenge_timeout);
        load.phase=Impl::CheckpointLoadPhase::resuming;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::prepare_checkpoint_native_guest(const checkpoint_transfer::Completed& installed,lifetime::Mark owner,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        const auto now=Clock::now();
        if(!consent||!active()||!p_->checkpoint_only||p_->server||!owner.alive()||
           p_->checkpoint_native.phase!=Impl::CheckpointNativePhase::idle||p_->checkpoint_load.reserved()||
           (p_->checkpoint_load.phase==Impl::CheckpointLoadPhase::finished&&!p_->checkpoint_load.install.same(owner))||
           p_->checkpoint_phase!=ct::Phase::complete||!p_->checkpoint_client_current(now)||
           !installed.live()||!p_->checkpoint_selected||!p_->checkpoint_link||
           !installed.link_.same(p_->checkpoint_link->mark())||owner.same(installed.link_)||
           !ct::same(installed.selected_,*p_->checkpoint_selected)||installed.image_!=p_->checkpoint_image||
           installed.proof_.lock()!=p_->checkpoint_live)return false;
        const auto* grant=p_->checkpoint_guest_grant();
        if(!grant||!observer_action::same(grant->binding(),installed.member_)||
           !p_->checkpoint_guest_signed_send(ct::Op::native_request,*grant))return false;
        auto& native=p_->checkpoint_native;
        native.request_serial=p_->checkpoint_sent_serial;native.owner=std::move(owner);
        native.changed=now;native.phase=Impl::CheckpointNativePhase::requested;
        enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::vector<checkpoint_transfer::NativeRequest> Endpoint::checkpoint_native_guest_requests()const{
    namespace ct=checkpoint_transfer;
    std::vector<ct::NativeRequest> rows;
    try{
        if(!active()||!p_->checkpoint_only||!p_->server||!p_->checkpoint_source_current())return rows;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;const auto& native=row.native;
            if(item.first->state!=ENET_PEER_STATE_CONNECTED||!row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||native.phase!=Impl::CheckpointNativePhase::requested||!native.pending||!native.current(now))continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            rows.push_back(ct::NativeRequest(*row.selected,grant->binding(),native.request_serial,row.link.mark(),native.pending->mark(),native.changed));
        }
        // Deterministic independent stable members, never ENet addresses/slots.
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.member().player()<b.member().player();});
        return rows;
    }catch(...){return {};}
}
bool Endpoint::approve_checkpoint_native_guest(const checkpoint_transfer::NativeRequest& request,lifetime::Mark owner,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        if(!consent||!active()||!p_->checkpoint_only||!p_->server||!owner.alive()||!request.live()||
           !p_->checkpoint_source_current()||owner.same(p_->checkpoint_source->native)||
           owner.same(request.link_)||owner.same(request.pending_))return false;
        const auto now=Clock::now();
        Impl::CheckpointPeer* target=nullptr;
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;auto& native=row.native;
            // Each exact native member must supply an independent owner.
            // A host-global or reused per-body mark cannot approve another.
            if(native.owner.same(owner)||row.link.mark().same(owner)||
               (native.pending&&native.pending->mark().same(owner)))return false;
            if(!row.link.mark().same(request.link_))continue;
            if(target||item.first->state!=ENET_PEER_STATE_CONNECTED||!row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||native.phase!=Impl::CheckpointNativePhase::requested||!native.current(now)||
               native.request_serial!=request.request_serial()||native.changed!=request.requested_||!native.pending||
               !native.pending->mark().same(request.pending_)||!ct::same(*row.selected,request.selected_))return false;
            const auto* grant=p_->checkpoint_host_grant(row);
            if(!grant||!observer_action::same(grant->binding(),request.member_))return false;
            target=&row;
        }
        if(!target||!owner.alive()||!request.live())return false;
        auto& native=target->native;
        native.owner=std::move(owner);native.phase=Impl::CheckpointNativePhase::approved;native.changed=now;
        native.pending.reset(); // local approval one-shot: old copied requests immediately expire
        return true;
    }catch(...){return false;}
}
std::optional<checkpoint_transfer::NativeReceipt> Endpoint::checkpoint_native_guest_receipt()const{
    namespace ct=checkpoint_transfer;
    try{
        if(!active()||!p_->checkpoint_only||p_->server||!p_->checkpoint_client_current(Clock::now())||
           !p_->checkpoint_selected||!p_->checkpoint_link||p_->checkpoint_phase!=ct::Phase::complete)return {};
        const auto& native=p_->checkpoint_native;const auto* grant=p_->checkpoint_guest_grant();
        if(!grant||native.phase!=Impl::CheckpointNativePhase::active||!native.owner.alive()||
           !native.proof||!native.proof->live())return {};
        const auto link=p_->checkpoint_link->mark();
        return ct::NativeReceipt(ct::NativeSide::guest,*p_->checkpoint_selected,grant->binding(),native.request_serial,
            link,native.owner,link,native.proof);
    }catch(...){return {};}
}
std::vector<checkpoint_transfer::NativeReceipt> Endpoint::checkpoint_native_host_receipts()const{
    namespace ct=checkpoint_transfer;
    std::vector<ct::NativeReceipt> rows;
    try{
        if(!active()||!p_->checkpoint_only||!p_->server||!p_->checkpoint_source_current())return rows;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;const auto& native=row.native;
            if(item.first->state!=ENET_PEER_STATE_CONNECTED||!row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||native.phase!=Impl::CheckpointNativePhase::active||!native.current(now))continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            rows.push_back(ct::NativeReceipt(ct::NativeSide::host,*row.selected,grant->binding(),native.request_serial,
                row.link.mark(),native.owner,p_->checkpoint_source->native,native.proof));
        }
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.member().player()<b.member().player();});
        return rows;
    }catch(...){return {};}
}
