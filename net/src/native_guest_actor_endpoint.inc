bool Endpoint::enable_native_guest_actor_host(){
    if(!p_->server||!p_->dropin||!p_->local_control_address||!is_ready()||
       !p_->observer_expected_current(Clock::now()))return false;
    p_->native_guest_actor_host_enabled=true;return true;
}
void Endpoint::disable_native_guest_actor_host(){
    if(!p_->server||!p_->dropin)return;
    p_->native_guest_actor_host_enabled=false;
    disable_native_guest_role_host();
    for(auto& x:p_->probes)if(x.second.control&&x.second.control->native_guest.source)x.second.control->native_guest.retired=true;
}
std::optional<personal::Binding> Endpoint::native_guest_actor_binding(const observer_control::Lease& lease)const{
    if(is_checkpoint_native_lease(lease))return checkpoint_native_actor_binding(lease);
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin||!p_->local_control_address||!lease.alive())return {};
    const auto now=Clock::now();
    for(const auto& x:p_->probes){const auto& peer=x.second;
        if(!peer.native_guest_capable||!peer.control||!peer.control->lease.same_lifetime(lease))continue;
        const auto& c=*peer.control;const auto& state=c.native_guest;
        if(state.retired||(state.source&&!p_->native_guest_source_current(c,now))||
           !p_->observer_paired(x.first,peer,now)||!p_->observer_action_feedback(c,now))return {};
        return c.actions.binding;
    }
    return {};
}
bool Endpoint::publish_guest_actor(const native_guest_actor::Evidence& proof){
    if(is_checkpoint_native_lease(proof.lease_))return publish_checkpoint_native_actor(proof);
    using namespace native_guest_actor;
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin)return false;
    auto eligible=[&](ENetPeer* peer,Impl::Probe& m,Clock::time_point now){
        if(!m.native_guest_capable||!m.control||!m.control->lease.same_lifetime(proof.lease_))return false;
        auto& c=*m.control;auto& state=c.native_guest;
        if(state.retired)return false;
        if(state.source&&(!p_->native_guest_source_current(c,now)||!p_->observer_paired(peer,m,now))){
            state.retired=true;return false;
        }
        const auto binding=observer_action_binding(c.lease);
        return binding&&observer_action::same(*binding,proof.member_)&&p_->observer_action_feedback(c,now);
    };
    bool nominated=false,sample_game=false;
    const auto before=Clock::now();
    for(auto& x:p_->probes)if(eligible(x.first,x.second,before)){
        nominated=true;const auto& g=x.second.control->native_guest.game;
        sample_game=g.requested&&!g.retired&&(g.attempt_at==Clock::time_point{}||before-g.attempt_at>=Impl::native_guest_refresh);break;
    }
    if(!nominated)return false;
    // The guarded native reads are synchronous on the same owner thread.
    // Do not retain references across either or cache a callback in ENet.
    auto row=proof.inspect();
    const auto game=sample_game&&row?proof.inspect_clock():std::nullopt;
    // Even an invalid/missing clock callback may have changed actual native
    // registry ownership without retiring every mark. Never refresh the prior
    // actor image unless it still resolves AFTER that callback.
    if(sample_game&&row)row=proof.inspect();
    const auto now=Clock::now();
    if(!p_->native_guest_actor_host_enabled||!p_->server||!p_->dropin)return false;
    for(auto& x:p_->probes){
        if(!eligible(x.first,x.second,now))continue;
        auto& c=*x.second.control;auto& s=c.native_guest;
        if(!row||!proof.source_.alive()||!proof.lease_.alive()){
            if(s.source&&s.source->same(proof.source_))s.retired=true;
            return false;
        }
        if(s.source&&(!s.source->same(proof.source_)||!s.identity||!same_identity(*s.identity,*row)))return false;
        // Independent source checks must hold across peers as well as across
        // refreshes of one row. A still-live old native source is reserved
        // even while its role is being retired; only actual native teardown
        // releases it. Reject the conflicting claimant, not the healthy peer.
        for(const auto& other:p_->probes)if(other.first!=x.first&&other.second.control){
            const auto& prior=other.second.control->native_guest;
            if(prior.source&&prior.source->alive()&&prior.identity&&
               (same_party_actor(game_identity(*prior.identity),game_identity(*row))||prior.source->overlaps_native_owner(proof.source_)))return false;
        }
        auto permit=c.input.current(Impl::millis(now));if(!permit)return false;
        if(!s.source)s.source=proof.source_;
        // Identity was compared above; retain the *actual latest* native body
        // observation, not the join position, for scoped nearby world views.
        s.identity=*row;s.verified_at=now;
        // Only a subscriber already receiving a real, current solved body
        // needs 20 Hz. Legacy OV1 and independent OV2/OV4 stay at 4 Hz.
        const bool retained=s.solved_body.sent&&p_->solved_body_live(x.first,x.second,now);
        const bool receipts=s.managed_action.response||s.dialogue.response;
        const auto period=retained&&!receipts?Impl::native_body_refresh:Impl::native_guest_refresh;
        bool published=s.sequence&&now-s.sent_at<period;
        if(!published){
            if(s.sequence==UINT32_MAX){s.retired=true;return false;}
            // Fast OV1+OV8 pairs use the middle lane. Always reserve room
            // for its matching solved row, optional clock and role grant;
            // once the original 250 ms keepalive is due use control room.
            // No new freshness is inferred from an unsent image.
            const bool fast=retained&&s.sequence&&now-s.sent_at<Impl::native_guest_refresh;
            const auto followups=s.solved_body.request?3u:s.game.requested?1u:0u;
            const bool room=fast?probe_pose_room(x.first,256,followups):probe_control_room(x.first,256,followups);
            if(room){
                const Frame f{c.lease.offer().token,permit->key.serial,permit->key.epoch,s.sequence+1,*row};
                if(send_bytes(x.first,wire::encode(f))){++s.sequence;s.sent_at=now;s.announced=*row;published=true;}
            }
        }
        p_->publish_native_guest_game(x.first,x.second,sample_game,game,now);
        return published;
    }
    return false;
}
std::optional<native_guest_actor::View> Endpoint::native_guest_actor_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant)const{
    using namespace native_guest_actor;
    if(!p_->native_guest_actor_requested||!grant||!observer_action::matches(local,verified)||
       !observer_pairing_ready(verified)||!p_->observer_pair_claim||p_->observer_pair_claim->member!=local.player())return {};
    const auto own=observer_control_view(verified);
    const auto& f=p_->native_guest_actor_mirror.view();
    if(!own||own->grant_serial!=grant||!f||!f->row||!(f->token==verified.token)||f->grant!=grant||
       !p_->observer_permit||f->world!=p_->observer_permit->key.epoch||f->row->member!=local.player()||
       Clock::now()-p_->native_guest_actor_received>=Impl::native_guest_view_ttl)return {};
    return View{*f->row,f->grant,f->sequence};
}

bool Endpoint::request_native_guest_game(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    using namespace native_guest_actor;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote||p_->native_guest_game_mirror.retired())return false;
    GameFrame f{GameOp::subscribe,verified.token,grant,own->world,own->sequence,0,game_identity(*own),{}};
    const auto now=Clock::now();
    if(p_->native_guest_game_request){const auto& old=*p_->native_guest_game_request;
        if(!(old.token==f.token&&old.grant==f.grant&&old.world==f.world&&old.identity==f.identity))return false;
        if(p_->native_guest_game_mirror.sequence()||p_->native_guest_game_attempts>=4||
           now-p_->native_guest_game_requested_at<std::chrono::milliseconds(500))return true;
    }
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,game_wire::encode(f)))return bool(p_->native_guest_game_request);
    p_->native_guest_game_request=f;p_->native_guest_game_requested_at=now;++p_->native_guest_game_attempts;return true;
}
std::optional<native_guest_actor::GameView> Endpoint::native_guest_game_view(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant)const{
    using namespace native_guest_actor;
    const auto own=native_guest_actor_view(verified,local,grant);
    const auto& f=p_->native_guest_game_mirror.view();
    if(!own||!f||!f->clock||!p_->native_guest_game_request||!matches_game(*own,*f)||
       Clock::now()-p_->native_guest_game_received>=Impl::native_guest_view_ttl)return {};
    return GameView{f->identity,f->token,f->grant,f->world,f->actor_sequence,f->sequence,*f->clock};
}


bool Endpoint::request_native_npc_identity(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace names=native_npc_identity;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const names::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    const auto now=Clock::now();
    if(p_->native_npc_identity_request){
        if(!names::same_owner(*p_->native_npc_identity_request,scope))return false;
        // A valid but locally skipped catalogue needs a separate bounded
        // same-owner full repair. It cannot be repaired by pulses. Reset the
        // repair budget only after an actually accepted fresh complete image;
        // a succession of discarded generations never extends the budget.
        if(p_->native_npc_identity_mirror.fresh(now))p_->native_npc_identity_repair_attempts=0;
        const bool repair=p_->native_npc_identity_mirror.needs_repair();
        if(p_->native_npc_identity_mirror.retired()||
           (repair?p_->native_npc_identity_repair_attempts>=4:(p_->native_npc_identity_mirror.seen()||p_->native_npc_identity_attempts>=4))||
           now<p_->native_npc_identity_requested_at||now-p_->native_npc_identity_requested_at<std::chrono::milliseconds(700))return true;
    }
    if(!probe_control_room(p_->remote))return false;
    const names::Page request{names::Op::subscribe,scope,0,0,0,{}};
    if(!send_bytes(p_->remote,names::wire::encode(request)))return false;
    p_->native_npc_identity_request=scope;p_->native_npc_identity_requested_at=now;
    if(p_->native_npc_identity_mirror.needs_repair())++p_->native_npc_identity_repair_attempts;
    else ++p_->native_npc_identity_attempts;
    return true;
}
native_npc_identity::View Endpoint::native_npc_identity_view(const bootstrap::Offer& verified)const{
    namespace names=native_npc_identity;
    if(!p_->native_guest_actor_requested||!p_->native_npc_identity_request||!observer_pairing_ready(verified)||!p_->observer_pair_claim||
       !p_->observer_permit||!p_->observer_pair_accepted||!p_->observer_guest_current(verified.token,Clock::now()))return {};
    const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto image=p_->native_npc_identity_mirror.fresh(Clock::now());
    if(!live||!bootstrap::same(*live,verified)||!dropin_snapshot_complete()||!own||!own->row||!image||
       own->grant!=p_->observer_permit->key.serial||own->row->world!=p_->observer_permit->key.epoch||own->row->member!=p_->observer_pair_claim->member||
       !(own->row->offer==verified.token)||Clock::now()-p_->native_guest_actor_received>=Impl::native_guest_view_ttl||
       !names::same_owner(*p_->native_npc_identity_request,image->scope))return {};
    const native_guest_actor::View actor{*own->row,own->grant,own->sequence};
    return names::matches(actor,image->scope)?image:names::View{};
}

bool Endpoint::request_native_agent_roster(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace nr=native_agent_roster;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const nr::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    const auto now=Clock::now();
    if(p_->native_agent_roster_request){
        if(!native_npc_identity::same_owner(*p_->native_agent_roster_request,scope))return false;
        if(p_->native_agent_roster_mirror.seen()||p_->native_agent_roster_attempts>=4||
           now-p_->native_agent_roster_requested_at<std::chrono::milliseconds(700))return true;
    }
    if(!probe_control_room(p_->remote))return false;
    if(!send_bytes(p_->remote,nr::wire::encode({nr::Op::subscribe,scope,0,p_->level(),0,false,{}})))return false;
    p_->native_agent_roster_request=scope;p_->native_agent_roster_requested_at=now;++p_->native_agent_roster_attempts;return true;
}
bool Endpoint::native_agent_roster_supported(const bootstrap::Offer& verified)const{
    const auto live=dropin_offer();
    return p_->native_agent_roster_supported_token&&live&&bootstrap::same(*live,verified)&&dropin_snapshot_complete()&&
        *p_->native_agent_roster_supported_token==verified.token;
}
native_agent_roster::View Endpoint::native_agent_roster_view(const bootstrap::Offer& verified)const{
    if(!native_agent_roster_supported(verified)||!p_->native_agent_roster_guest_current(Clock::now()))return {};
    return p_->native_agent_roster_mirror.fresh(Clock::now());
}

#include "native_world_props_endpoint.inc"
#include "native_guest_role_endpoint.inc"

bool Endpoint::request_native_visual_scene(const bootstrap::Offer& verified,const personal::Binding& local,std::uint64_t grant){
    namespace ns=native_ground_scene;
    const auto own=native_guest_actor_view(verified,local,grant);
    if(!own||!p_->remote)return false;
    const ns::Scope scope{own->offer,own->grant,own->world,own->sequence,native_guest_actor::game_identity(*own)};
    const auto now=Clock::now();
    if(p_->native_visual_scene_request){
        if(!native_npc_identity::same_owner(*p_->native_visual_scene_request,scope))return false;
        if(now<p_->native_visual_scene_requested_at||now-p_->native_visual_scene_requested_at<std::chrono::milliseconds(700))return true;
    }
    // Legacy fallback confirms that format only. If early timed requests
    // crossed a source gap, retry a separate bounded upgrade on this actual
    // owner after legacy receipt. Old hosts keep their original projections.
    const auto op=p_->native_ground_mirror.subscription_candidate(p_->native_visual_scene_attempts,p_->native_visual_scene_upgrade_attempts);
    if(!op)return true;
    if(!probe_control_room(p_->remote)||!send_bytes(p_->remote,ns::wire::encode({*op,scope,0,{}})))return bool(p_->native_visual_scene_request);
    if(!p_->native_visual_scene_request)p_->native_visual_scene_request=scope;
    p_->native_visual_scene_requested_at=now;
    if(p_->native_ground_mirror.sequence())++p_->native_visual_scene_upgrade_attempts;
    else ++p_->native_visual_scene_attempts;
    return true;
}
std::vector<std::array<std::int32_t,3>> Endpoint::native_ground_interests()const{
    std::vector<std::array<std::int32_t,3>> rows;
    if(!p_->server||!p_->dropin||!is_ready()||!p_->ground_open()||!p_->entity_base)return rows;
    const auto now=Clock::now();for(const auto& [peer,probe]:p_->probes)if(p_->native_guest_visual_current(peer,probe,now)){
        const auto& body=probe.control->native_guest.identity->body;
        if(companion_input::valid(body))rows.push_back(body.position);
    }
    return rows;
}
bool Endpoint::observe_native_ground_scene(const native_ground_scene::Rows& actual){
    if(!p_->server||!p_->dropin)return false;
    if(!is_ready()||!p_->ground_open()||!p_->entity_base||!native_ground_scene::valid(actual)){
        p_->native_ground_rows.reset();p_->native_ground_sampled={};return false;
    }
    const auto source=p_->ground_owners.find(id());
    if(source==p_->ground_owners.end()||source->second.canonical.generation!=p_->ground_generation||source->second.canonical.level!=p_->level()||
       source->second.canonical.owner!=id()||Clock::now()-source->second.sampled>=std::chrono::milliseconds(1500)||
       !native_ground_scene::matches_actual(actual,source->second.canonical.drops))return false;
    // Actual stock ground tracker and exact canonical host census both agree.
    // No accepted foreign peer observation can become this native source.
    p_->native_ground_rows=actual;p_->native_ground_sampled=Clock::now();return true;
}
native_ground_scene::View Endpoint::native_ground_scene_view(const bootstrap::Offer& verified)const{
    const auto now=Clock::now();const auto live=dropin_offer();const auto& own=p_->native_guest_actor_mirror.view();const auto f=p_->native_ground_mirror.fresh(now);
    if(!live||!bootstrap::same(*live,verified)||!p_->native_guest_visual_current(now)||!own||!own->row||!f||
       !native_npc_identity::same_owner(*p_->native_visual_scene_request,f->scope))return {};
    const native_guest_actor::View actor{*own->row,own->grant,own->sequence};
    return native_npc_identity::matches(actor,f->scope)?f:native_ground_scene::View{};
}

#include "native_atmosphere_endpoint.inc"
#include "native_solved_body_endpoint.inc"

#include "native_combat_endpoint.inc"

#include "native_npc_perception_endpoint.inc"
#include "native_quest_markers_endpoint.inc"
#include "native_player_names_endpoint.inc"
#include "native_party_sleep_endpoint.inc"
