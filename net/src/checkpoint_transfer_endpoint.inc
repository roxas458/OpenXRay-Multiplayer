bool Endpoint::listen_checkpoint_transfer(std::uint16_t port,const Profile& profile,std::uint64_t session,const char* ip,
        const std::vector<remote_member_auth::CredentialPtr>& approved,bool consent){
    namespace ra=remote_member_auth;namespace ct=checkpoint_transfer;const bool already_active=active();
    try{
        if(!consent||!session||approved.empty()||approved.size()>bootstrap::max_managed_guests||
           !bootstrap::campaign_profile(profile)||!checkpoint_host_ipv4(ip)||active())return false;
        for(std::size_t n=0;n<approved.size();++n){
            const auto& credential=approved[n];
            if(!credential||credential->role()!=ra::Role::host||!credential->durable()||
               credential->binding().manifest()!=profile.manifest||
               credential->binding().campaign()!=approved.front()->binding().campaign())return false;
            for(std::size_t j=0;j<n;++j)if(approved[j]->binding().player()==credential->binding().player())return false;
        }
        // This is a separate exact-address listener; never enable native
        // observer or ordinary Session membership on the remote socket.
        if(!listen_impl(port,profile,ip,false,ct::channel_count,true))return false;
        p_->checkpoint_only=true;p_->dropin=true;p_->self=0;p_->session.reset();
        p_->checkpoint_session=session;p_->checkpoint_approved=approved;
        p_->host->maximumPacketSize=checkpoint_transfer::packet_limit;return true;
    }catch(...){if(!already_active&&active())close();return false;}
}
bool Endpoint::connect_checkpoint_transfer(std::uint16_t port,const char* ip,const party_profile::World& world,bool consent){
    namespace ct=checkpoint_transfer;const bool already_active=active();
    try{
        if(!consent||!world.valid()||!checkpoint_guest_ipv4(ip)||active())return false;
        // The title has no host map or campaign label yet. This internal
        // profile is only for ENet setup; the typed Hello contains world GUIDs.
        const Profile internal{Game::call_of_pripyat,"openxray16:checkpoint",party_profile::manifest(world,"remote-preflight"),wire_version};
        if(!connect_with_data(port,internal,ip,ct::capability,ct::channel_count,true))return false;
        p_->checkpoint_only=true;p_->dropin=true;p_->checkpoint_local={world};p_->checkpoint_link.emplace();
        p_->checkpoint_activity=Clock::now();p_->host->maximumPacketSize=ct::packet_limit;return true;
    }catch(...){if(!already_active&&active())close();return false;}
}
bool Endpoint::attach_checkpoint_transfer_listener(std::uint16_t port,const Profile& target,party_profile::Guid campaign,
        const bootstrap::BaselineId& base,std::uint64_t session,const char* ip,
        const std::vector<remote_member_auth::CredentialPtr>& approved,lifetime::Mark owner,bool consent){
    namespace ra=remote_member_auth;namespace ct=checkpoint_transfer;const bool already_attached=p_->checkpoint_listener!=nullptr;
    try{
        if(!consent||!active()||!p_->server||p_->relay||p_->checkpoint_only||p_->checkpoint_listener||
           !p_->local_control_address||!is_ready()||id()!=1||!p_->session||!p_->ground_open()||p_->travel_frozen||p_->dialogue_blocked||
           !owner.alive()||!port||!session||!checkpoint_host_ipv4(ip)||!bootstrap::campaign_profile(target)||
           !Impl::checkpoint_same_profile(target,p_->profile)||!bootstrap::valid_base(target,base)||campaign==party_profile::Guid{}||
           approved.empty()||approved.size()>bootstrap::max_managed_guests)return false;
        if(p_->dropin){
            if(!p_->probe_host||!p_->entity_base||!(base==*p_->entity_base)||campaign!=p_->entity_campaign)return false;
        }else if(p_->probe_host)return false;
        // Exact immutable local writer scope and approved stable membership.
        // No remote peer claim and no secondary Session or observer Probe.
        for(std::size_t n=0;n<approved.size();++n){
            const auto& credential=approved[n];
            if(!credential||credential->role()!=ra::Role::host||!credential->durable()||
               credential->binding().manifest()!=target.manifest||credential->binding().campaign()!=campaign)return false;
            for(std::size_t j=0;j<n;++j)if(approved[j]->binding().player()==credential->binding().player())return false;
        }
        Impl::CheckpointAttachment attached{owner,target,base,campaign,p_->ground_generation,std::this_thread::get_id()};
        auto roster=approved;
        // Fix display slots for this attachment once. An explicitly added
        // new member appends a previously unused slot, never relabels a live
        // stable member. A later real writer/attachment is a new lifetime.
        std::sort(roster.begin(),roster.end(),[](const auto& a,const auto& b){
            return a->binding().player()<b->binding().player();
        });
        const auto vpn=local_ipv4(ip)?std::optional<checkpoint_vpn::Binding>{}:checkpoint_vpn::local(ip);
        if(!local_ipv4(ip)&&!vpn)return false;
        ENetAddress address{};address.port=port;
        if(enet_address_set_host_ip(&address,ip)!=0)return false;
        if(p_->native_control_port==port&&std::strcmp(ip,"127.0.0.1")==0)return false;
        std::unique_ptr<ENetHost,decltype(&enet_host_destroy)> listener(
            enet_host_create(&address,bootstrap::max_managed_guests,ct::channel_count,0,0),&enet_host_destroy);
        if(!listener)return false;
        ENetAddress bound{};
        if(enet_socket_get_address(listener->socket,&bound)!=0||bound.host!=address.host||bound.port!=address.port||
           listener->address.host!=bound.host||listener->address.port!=bound.port||
           (vpn&&!checkpoint_vpn::bind(listener.get(),*vpn)))return false;
        listener->maximumPacketSize=ct::packet_limit;listener->maximumWaitingData=64*1024;
        if(!owner.alive()||!p_->ground_open()||attached.generation!=p_->ground_generation)return false;
        p_->checkpoint_attachment.emplace(std::move(attached));p_->checkpoint_approved=std::move(roster);
        p_->checkpoint_session=session;p_->checkpoint_serial=0;p_->checkpoint_last_base.reset();
        p_->checkpoint_vpn_scope=vpn;p_->checkpoint_vpn_checked={};
        p_->checkpoint_listener=listener.release();
        if(!p_->checkpoint_attached_current()){p_->checkpoint_stop_attached();return false;}
        return true;
    }catch(...){
        if(!already_attached&&!p_->checkpoint_only){
            if(p_->checkpoint_listener)p_->checkpoint_stop_attached();
            else if(p_->checkpoint_attachment){ // failed before the local ENetHost was published
                p_->checkpoint_attachment.reset();p_->checkpoint_last_base.reset();p_->checkpoint_approved.clear();
                p_->checkpoint_session=p_->checkpoint_serial=0;
            }
        }
        return false;
    }
}
bool Endpoint::attached_checkpoint_transfer_listener(const lifetime::Mark& owner)const noexcept{
    return active()&&p_->checkpoint_attached_current()&&p_->checkpoint_attachment->owner.same(owner);
}
bool Endpoint::append_attached_checkpoint_member(const lifetime::Mark& owner,const lifetime::Mark& source,
        const remote_member_auth::CredentialPtr& approved,bool consent,std::uint64_t pending_pair)noexcept{
    namespace ra=remote_member_auth;
    try{
        const auto now=Clock::now();
        if(!consent||!attached_checkpoint_transfer_listener(owner)||p_->dropin||!p_->checkpoint_source_current()||
           !source.alive()||!p_->checkpoint_source->native.same(source)||source.same(owner)||
           !approved||approved->role()!=ra::Role::host||!approved->durable()||
           p_->checkpoint_approved.empty()||p_->checkpoint_approved.size()>=bootstrap::max_managed_guests||
           checkpoint_native_load_vote_active()||p_->checkpoint_sleep_active()||
           !p_->checkpoint_load_vote_controls_clear(now)||!p_->members.empty()||!p_->probes.empty())return false;
        // Every connected native reader must be a complete already-active
        // actual role; never alter approval during a pending trial, load,
        // rejoin, sleep, or another partially established member.
        if(!p_->checkpoint_peers.empty()){
            const auto current=p_->checkpoint_load_vote_cohort(now,true,pending_pair);
            if(!current||(!pending_pair&&current->size()!=p_->checkpoint_peers.size()))return false;
        }else{
            if(pending_pair)return false;
            for(std::size_t i=0;i<p_->checkpoint_listener->peerCount;++i)
                if(p_->checkpoint_listener->peers[i].state!=ENET_PEER_STATE_DISCONNECTED)return false;
        }
        for(std::size_t i=0;i<p_->host->peerCount;++i)if(p_->host->peers[i].state!=ENET_PEER_STATE_DISCONNECTED)return false;
        const auto& binding=approved->binding();
        const auto& published=*p_->checkpoint_source;
        if(binding.campaign()!=published.campaign||binding.manifest()!=published.target.manifest||binding.player()==personal::Guid{}||
           binding.player()==binding.campaign())return false;
        for(const auto& old:p_->checkpoint_approved)
            if(!old||old->binding().player()==binding.player())return false; // no replacement/rotation
        // Re-read the exact protected local vault row, not a peer's name,
        // an untrusted ID, or an old Credential whose local record vanished.
        const auto fresh=ra::load(ra::Role::host,published.target,published.campaign,binding.player(),true);
        if(!fresh||!fresh->durable()||!observer_action::same(fresh->binding(),binding))return false;
        if(!attached_checkpoint_transfer_listener(owner)||!p_->checkpoint_source_current()||!source.same(p_->checkpoint_source->native))return false;
        p_->checkpoint_approved.push_back(fresh); // value-only append; no old offer/peer/role/source change
        return true;
    }catch(...){return false;}
}
bool Endpoint::pump_attached_checkpoint_transfer_listener(const lifetime::Mark& owner)noexcept{
    if(!p_->checkpoint_listener||!p_->checkpoint_attachment||
       p_->checkpoint_attachment->thread!=std::this_thread::get_id()||
       !p_->checkpoint_attachment->owner.same_retirement_origin(owner))return false;
    if(!attached_checkpoint_transfer_listener(owner)){p_->checkpoint_stop_attached();return false;}
    p_->poll_attached_checkpoint_transfer();return attached_checkpoint_transfer_listener(owner);
}
std::size_t Endpoint::attached_checkpoint_transfer_peer_count(const lifetime::Mark& owner)const noexcept{
    if(!attached_checkpoint_transfer_listener(owner)||!p_->checkpoint_source_current())return 0;
    try{
        std::size_t total=0;const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            // The public roster and transport must agree after long native
            // sessions, including expiry of a previously authenticated peer.
            if(item.first->host==p_->checkpoint_listener&&p_->checkpoint_host_row_current(item.first,row,now)&&
               p_->checkpoint_host_grant(row))++total;
        }
        return total; // actual authenticated checkpoint readers, not actors/players
    }catch(...){return 0;}
}
std::size_t Endpoint::attached_checkpoint_native_active_count(const lifetime::Mark& owner)const noexcept{
    if(!attached_checkpoint_transfer_listener(owner)||!p_->checkpoint_source_current())return 0;
    try{
        std::size_t total=0;const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers)
            if(item.first->host==p_->checkpoint_listener&&p_->checkpoint_host_row_current(item.first,item.second,now)&&
               p_->checkpoint_host_grant(item.second)&&p_->checkpoint_native_host_continuation(item.first,item.second,now))++total;
        return total; // current host-certified native roles, not reserved invitations
    }catch(...){return 0;}
}
bool Endpoint::stop_attached_checkpoint_transfer_listener(const lifetime::Mark& owner)noexcept{
    if(!p_->checkpoint_listener||!p_->checkpoint_attachment||
       p_->checkpoint_attachment->thread!=std::this_thread::get_id()||
       !p_->checkpoint_attachment->owner.same_retirement_origin(owner))return false;
    // Exact retired owner can clean up its own listener but cannot publish,
    // service, or stop another attachment.
    p_->checkpoint_stop_attached();return true;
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
           !credential||credential->role()!=ra::Role::guest||!Impl::checkpoint_binding(credential->binding(),selected.offer)||
           (p_->checkpoint_guest_pairing&&(p_->checkpoint_pairing_credential!=credential||
             !p_->checkpoint_same_pair_route(p_->remote,p_->checkpoint_guest_pair_route))))return false;
        auto auth=std::make_unique<ra::Guest>(credential,Impl::checkpoint_scope(selected),p_->checkpoint_link->mark(),true,ct::now_ms());
        const auto hello=auth->hello(ct::now_ms());
        if(!hello||!send_bytes(p_->remote,ra::wire::encode(*hello)))return false;
        p_->checkpoint_guest_credential=credential;p_->checkpoint_guest_auth=std::move(auth);
        p_->checkpoint_activity=Clock::now();enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
bool Endpoint::begin_checkpoint_ip_pairing(const checkpoint_transfer::Selection& selected,
        const checkpoint_transfer::Digest& observed,bool consent){
    namespace ra=remote_member_auth;namespace ct=checkpoint_transfer;
    try{
        if(!consent||!active()||!p_->checkpoint_only||p_->server||p_->checkpoint_phase!=ct::Phase::selected||
           p_->checkpoint_guest_auth||p_->checkpoint_guest_pairing||!p_->checkpoint_selected||!ct::same(selected,*p_->checkpoint_selected)||
           !p_->checkpoint_client_current(Clock::now())||observed!=selected.content||!ct::world_matches(p_->checkpoint_local.world,selected.offer.target)||
           !p_->checkpoint_link)return false;
        const auto route=p_->checkpoint_pair_route(p_->remote);if(!route)return false;
        auto pair=std::make_unique<ra::pairing::Exchange>(ra::Role::guest,Impl::checkpoint_scope(selected),selected.digest,p_->checkpoint_link->mark(),ct::now_ms());
        const auto request=pair->request(ct::now_ms());
        if(!request||!send_bytes(p_->remote,ra::pairing::wire::encode(*request)))return false;
        p_->checkpoint_guest_pairing=std::move(pair);p_->checkpoint_guest_pair_route=route;enet_host_flush(p_->host);return true;
    }catch(...){return false;}
}
std::string Endpoint::checkpoint_ip_pairing_code()const{
    try{return active()&&p_->checkpoint_guest_pairing?
        p_->checkpoint_guest_pairing->comparison(checkpoint_transfer::now_ms()):std::string{};}
    catch(...){return {};}
}
remote_member_auth::CredentialPtr Endpoint::checkpoint_ip_pairing_credential()const{
    return active()?p_->checkpoint_pairing_credential:remote_member_auth::CredentialPtr{};
}
std::vector<remote_member_auth::PairingRequest> Endpoint::pending_checkpoint_ip_pairings(const lifetime::Mark& host_owner)const{
    try{
        std::vector<remote_member_auth::PairingRequest> out;
        if(!attached_checkpoint_transfer_listener(host_owner)||!p_->checkpoint_source_current())return out;
        const auto now=Clock::now();const auto ticks=checkpoint_transfer::now_ms();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;
            if(!row.pairing_id||!row.pairing||row.pairing_member||row.auth||!p_->checkpoint_host_row_current(item.first,row,now)||
               !p_->checkpoint_same_pair_route(item.first,row.pairing_route))continue;
            const auto code=row.pairing->comparison(ticks);if(code.empty())continue;
            char address[16]{};if(enet_address_get_host_ip(&item.first->address,address,sizeof address)!=0)continue;
            out.push_back({row.pairing_id,address,code});
        }
        return out;
    }catch(...){return {};}
}
bool Endpoint::approve_checkpoint_ip_pairing(const lifetime::Mark& host_owner,std::uint64_t id,
        const remote_member_auth::CredentialPtr& cred,bool consent)noexcept{
    namespace ra=remote_member_auth;
    try{
        if(!consent||!id||!cred||cred->role()!=ra::Role::host||!cred->durable()||
           !attached_checkpoint_transfer_listener(host_owner)||!p_->checkpoint_source_current())return false;
        const auto member=cred->binding().player();
        ra::CredentialPtr authoritative;
        for(const auto& candidate:p_->checkpoint_approved)
            if(candidate&&observer_action::same(candidate->binding(),cred->binding())){
                if(authoritative)return false;
                authoritative=candidate;
            }
        if(!authoritative)return false;
        for(const auto& row:p_->checkpoint_peers){
            if(row.second.pairing_member&&*row.second.pairing_member==member)return false;
            const auto grant=p_->checkpoint_host_grant(row.second);if(grant&&grant->binding().player()==member)return false;
        }
        for(auto& item:p_->checkpoint_peers){
            auto& row=item.second;
            if(row.pairing_id!=id)continue;
            if(!row.pairing||row.pairing_member||row.auth||!row.selected||
               !p_->checkpoint_host_row_current(item.first,row,Clock::now())||!p_->checkpoint_same_pair_route(item.first,row.pairing_route)||
               row.pairing->comparison(checkpoint_transfer::now_ms()).empty())return false;
            const auto approved=row.pairing->approve(authoritative,true,checkpoint_transfer::now_ms());
            if(!approved||!send_bytes(item.first,ra::pairing::wire::encode(*approved)))return false;
            row.pairing_member=member;enet_host_flush(p_->checkpoint_listener);return true;
        }
        return false;
    }catch(...){return false;}
}
bool Endpoint::decline_checkpoint_ip_pairing(const lifetime::Mark& host_owner,std::uint64_t id,bool consent)noexcept{
    try{
        if(!consent||!id||!attached_checkpoint_transfer_listener(host_owner))return false;
        for(auto& item:p_->checkpoint_peers)if(item.second.pairing_id==id&&!item.second.pairing_member&&!item.second.auth){
            p_->checkpoint_drop(item.first);return true; // exact pending socket only, no member changes
        }
        return false;
    }catch(...){return false;}
}
bool Endpoint::publish_checkpoint_transfer(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId& base,
        const checkpoint_transfer::Digest& content,std::shared_ptr<const Bytes> image,lifetime::Mark native_source){
    return publish_checkpoint_transfer_impl(target,campaign,base,content,std::move(image),native_source,nullptr);
}
bool Endpoint::publish_attached_checkpoint_transfer(const lifetime::Mark& owner,const Profile& target,party_profile::Guid campaign,
        const bootstrap::BaselineId& base,const checkpoint_transfer::Digest& content,std::shared_ptr<const Bytes> image,lifetime::Mark native_source){
    return publish_checkpoint_transfer_impl(target,campaign,base,content,std::move(image),native_source,&owner);
}
bool Endpoint::publish_checkpoint_transfer_impl(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId& base,
        const checkpoint_transfer::Digest& content,std::shared_ptr<const Bytes> image,lifetime::Mark native_source,const lifetime::Mark* owner){
    namespace ct=checkpoint_transfer;
    try{
        if(!active()||!p_->checkpoint_server_active())return false;
        if(owner){
            if(!attached_checkpoint_transfer_listener(*owner))return false;
            const auto& attached=*p_->checkpoint_attachment;
            if(!Impl::checkpoint_same_profile(target,attached.target)||!(base==attached.base)||
               campaign!=attached.campaign||native_source.same(*owner)){
                p_->checkpoint_stop_attached();return false;
            }
        }else if(!p_->checkpoint_only)return false;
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
        if(!active()||!p_->checkpoint_server_active()||!p_->checkpoint_source_current())return rows;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;const auto& native=row.native;
            if(item.first->host!=p_->checkpoint_socket()||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||native.phase!=Impl::CheckpointNativePhase::requested||!native.pending||!native.current(now))continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            const auto source=p_->checkpoint_source->native;
            const auto attached=p_->checkpoint_attachment?p_->checkpoint_attachment->owner:source;
            rows.push_back(ct::NativeRequest(*row.selected,grant->binding(),native.request_serial,row.link.mark(),native.pending->mark(),
                source,attached,native.changed));
        }
        // Deterministic independent stable members, never ENet addresses/slots.
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.member().player()<b.member().player();});
        return rows;
    }catch(...){return {};}
}
bool Endpoint::approve_checkpoint_native_guest(const checkpoint_transfer::NativeRequest& request,lifetime::Mark owner,bool consent){
    namespace ct=checkpoint_transfer;
    try{
        if(!consent||!active()||!p_->checkpoint_server_active()||!owner.alive()||!request.live()||
           !p_->checkpoint_source_current()||owner.same(p_->checkpoint_source->native)||
           (p_->checkpoint_attachment&&owner.same(p_->checkpoint_attachment->owner))||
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
            if(target||item.first->host!=p_->checkpoint_socket()||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||row.late_first||native.phase!=Impl::CheckpointNativePhase::requested||!native.current(now)||
               native.request_serial!=request.request_serial()||native.changed!=request.requested_||!native.pending||
               !native.pending->mark().same(request.pending_)||!ct::same(*row.selected,request.selected_))return false;
            const auto* grant=p_->checkpoint_host_grant(row);
            if(!grant||!observer_action::same(grant->binding(),request.member_))return false;
            if(p_->checkpoint_listener&&(!row.pending_link||!row.pending_link->armed||!row.pending_link->confirmed||
               !p_->checkpoint_pending_link_open(row,now)||!row.pending_link->actor.role_source||
               !row.pending_link->actor.role_source->role_lifetime_matches(owner)||
               !checkpoint_native_role_current(*row.pending_link->armed)))return false; // actual native role/source and independently installed ACK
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
            link,native.owner,link,link,native.proof);
    }catch(...){return {};}
}
std::vector<checkpoint_transfer::NativeReceipt> Endpoint::checkpoint_native_host_receipts()const{
    namespace ct=checkpoint_transfer;
    std::vector<ct::NativeReceipt> rows;
    try{
        if(!active()||!p_->checkpoint_server_active()||!p_->checkpoint_source_current())return rows;
        const auto now=Clock::now();
        for(const auto& item:p_->checkpoint_peers){
            const auto& row=item.second;const auto& native=row.native;
            if(item.first->host!=p_->checkpoint_socket()||item.first->state!=ENET_PEER_STATE_CONNECTED||
               !row.selected||row.phase!=ct::Phase::complete||
               !row.confirmed||native.phase!=Impl::CheckpointNativePhase::active||!native.current(now))continue;
            const auto* grant=p_->checkpoint_host_grant(row);if(!grant)continue;
            const auto source=p_->checkpoint_source->native;
            const auto attached=p_->checkpoint_attachment?p_->checkpoint_attachment->owner:source;
            rows.push_back(ct::NativeReceipt(ct::NativeSide::host,*row.selected,grant->binding(),native.request_serial,
                row.link.mark(),native.owner,source,attached,native.proof));
        }
        std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.member().player()<b.member().player();});
        return rows;
    }catch(...){return {};}
}
