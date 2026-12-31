// Included only inside static_surface's private native Level_start owner.
// This consumes the authenticated import as precondition for a *local*
// serverless static map acquisition. The exact authenticated native owner
// may subsequently reuse the prepared guest frontend; no remote checkpoint
// enters the stock save loader, no local simulation or stock Ready.
constexpr char remote_route[]="oxrmp-remote-verified-map-v1"; // fixed local lifecycle sentinel
struct RemotePending final {
    std::unique_ptr<Endpoint> socket;
    remote_checkpoint::VerifiedImport imported;
    mounted_content::Match mounted;
    checkpoint_transfer::LoadReservation reservation;
    lifetime::Owner reservation_owner;
    std::optional<remote_join_menu::ResumeOrigin> resume;
    // Previously admitted exact value origin, advanced to this actual
    // verified candidate, only during a finite replacement map attempt.
    std::optional<remote_join_menu::ResumeOrigin> prior_retry;
    guest_frontend::Reservation frontend{true};
    const std::thread::id thread=std::this_thread::get_id();
    RemotePending(std::unique_ptr<Endpoint> endpoint,remote_checkpoint::VerifiedImport receipt,mounted_content::Match resources,
        checkpoint_transfer::LoadReservation load,lifetime::Owner owner,std::optional<remote_join_menu::ResumeOrigin> continuation,
        std::optional<remote_join_menu::ResumeOrigin> prior)
        :socket(std::move(endpoint)),imported(std::move(receipt)),mounted(std::move(resources)),reservation(std::move(load)),reservation_owner(std::move(owner)),resume(std::move(continuation)),prior_retry(std::move(prior)){}
    RemotePending(RemotePending&&)=default;
    RemotePending(const RemotePending&)=delete;
    bool owner()const noexcept{return thread==std::this_thread::get_id();}
    std::string level()const{return imported.offer().target.adapter.substr(11);}
    bool retry_prior_authority()const noexcept{
        try{
            if(!owner()||!socket||!prior_retry||!resume||Engine.Event.Peek("KERNEL:quit")||Engine.Event.Peek("KERNEL:disconnect")||
               !resume->matches(imported.offer(),imported.manifest().world,imported.member())||
               !prior_retry->observed_candidate(resume->previous,resume->world,resume->member,
                   remote_join_menu::ResumeOrigin::Clock::now())||!imported.private_source_current(saves()))return false;
            // A present contradictory selection is not a lost link. No
            // different token, world, digest or local file starts recovery.
            if(const auto selected=socket->checkpoint_transfer_selection())
                if(!checkpoint_transfer::valid(*selected)||!bootstrap::same(selected->offer,imported.offer())||
                   selected->digest!=imported.digest()||selected->content!=imported.content_digest())return false;
            arm_remote_rejoin(*prior_retry);return true; // bounded value-only; old map must be inversed before it runs
        }catch(...){return false;}
    }
    static std::filesystem::path saves(){
        string_path local{};
        if(!FS.path_exist("$game_saves$")||!FS.update_path(local,"$game_saves$","oxrmp.remote",false))return {};
        return world_asset::file_path(local).parent_path();
    }
    bool scope_current()const noexcept{
        try{
            if(!owner()||!socket)return false;
            const auto selected=socket->checkpoint_transfer_selection();
            return socket->active()&&!socket->id()&&!socket->is_ready()&&selected&&
                checkpoint_transfer::valid(*selected)&&bootstrap::same(selected->offer,imported.offer())&&
                selected->digest==imported.digest()&&selected->content==imported.content_digest()&&
                imported.manifest().world==mounted.witness().world&&mounted.witness().digest==imported.content_digest()&&
                mounted.level()==level()&&stock_name(level());
        }catch(...){return false;}
    }
    bool exact(const checkpoint_transfer::Completed& done)const noexcept{return scope_current()&&imported.receipt_current(done);}
    bool reservation_current()const noexcept{
        try{
            if(!scope_current()||!reservation.live()||!reservation_owner.mark().same(reservation.owner_lifetime())||
               !reservation.link_lifetime().alive())return false;
            const auto live=socket->checkpoint_native_load_reservation();
            return live&&reservation.same(*live)&&live->reservation_serial()==reservation.reservation_serial()&&
                reservation.owner_lifetime().same(live->owner_lifetime())&&reservation.link_lifetime().same(live->link_lifetime())&&
                bootstrap::same(live->offer(),reservation.offer())&&bootstrap::same(reservation.offer(),imported.offer())&&
                remote_checkpoint::same_member(live->member(),reservation.member())&&remote_checkpoint::same_member(reservation.member(),imported.member())&&
                live->digest()==reservation.digest()&&reservation.digest()==imported.digest()&&
                live->content_digest()==reservation.content_digest()&&reservation.content_digest()==imported.content_digest();
        }catch(...){return false;}
    }
    bool retry_prior_load()const noexcept{
        try{
            // The local route still owns its precise reservation mark. Loss
            // of that local owner, or a present but contradictory signed
            // reservation, is not a network retry condition.
            if(!owner()||!socket||!reservation_owner.mark().same(reservation.owner_lifetime()))return false;
            if(!socket->active()||!reservation.link_lifetime().alive())return retry_prior_authority();
            if(const auto selected=socket->checkpoint_transfer_selection()){
                if(!checkpoint_transfer::valid(*selected)||!bootstrap::same(selected->offer,imported.offer())||
                   selected->digest!=imported.digest()||selected->content!=imported.content_digest())return false;
            }else return retry_prior_authority();
            if(!reservation.live())return retry_prior_authority();
            if(!socket->checkpoint_native_load_reservation())return retry_prior_authority();
            return false; // still-present exact/different reservation, never speculate
        }catch(...){return false;}
    }
    bool reserved_disk()const noexcept{
        try{return reservation_current()&&imported.private_source_current(saves())&&reservation_current();}
        catch(...){return false;}
    }
    bool poll_link()noexcept{
        try{
            if(!owner()||!socket)return false;
            for(const auto& message:socket->poll())if(message.kind==Kind::reject)return false;
            return scope_current();
        }catch(...){return false;}
    }
    // Only the pre-load title and post-resume owner may consume generic
    // Completed. During synchronous loading the old proof is fenced.
    std::optional<checkpoint_transfer::Completed> current_receipt()const noexcept{
        try{
            if(!scope_current())return {};
            auto done=socket->received_checkpoint_transfer();return done&&exact(*done)?done:std::nullopt;
        }catch(...){return {};}
    }
    std::optional<checkpoint_transfer::Completed> current()noexcept{return poll_link()?current_receipt():std::nullopt;}
    // Exact bytes in the original immutable package, with no full disk/VFS
    // reread in the short post-challenge network window. The actual scene
    // already completed the full private readback before sending resume.
    bool installed_receipt(const checkpoint_transfer::Completed& done)const noexcept{
        try{return exact(done)&&imported.receipt_bytes_current(done)&&imported.isolated_from(saves())&&done.live();}
        catch(...){return false;}
    }
    bool geometry_current(CLevel& level)const noexcept{
        if(!owner()||g_pGameLevel!=&level||!level.OXRMP_PreparedGuestFrontend()||!level.pLevel||
            !level.ObjectSpace.GetStaticModel()||!level.ObjectSpace.GetStaticModel()->get_tris_count()||
            !FS.path_exist("$level$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan))return false;
        try{
            const char* add=FS.get_path("$level$")->m_Add;if(!add)return false;
            std::string_view folder(add);if(folder.empty()||(folder.back()!='/'&&folder.back()!='\\'))return false;
            folder.remove_suffix(1);
            return remote_entry::same_component(folder,this->level());
        }catch(...){return false;}
    }
    bool map_current(CLevel& level)const noexcept{return cold(level)&&geometry_current(level);}
    bool installed_geometry(CLevel& level)const noexcept{
        try{
            const auto actual=level.name();
            return geometry_current(level)&&actual.c_str()&&remote_entry::same_component(actual.c_str(),this->level());
        }catch(...){return false;}
    }
    bool installed_map(CLevel& level)const noexcept{
        return (cold(level)||guest_frontend::native_context(&level))&&installed_geometry(level);
    }
};
std::optional<RemotePending> remote_pending;
// One native map owner, one install lifetime. It may borrow the existing
// Prepared frontend only from exact authenticated live actor/Game evidence;
// no stock spawn packet, story actor or stock Ready.
class RemoteScene final:public pureFrame,public pureRender,public IInputReceiver {
    CLevel& level_;RemotePending source_;RendererLease renderer_;lifetime::Owner install_;
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
    // Exactly the same existing Prepared CActor/Game/body owner used by
    // the local Viewer, with this real static scene's install lifetime.
    PersistentFrontend persistent_;
    remote_npc_display::Scene camera_scene_;
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
    managed_party_radar::Rows party_radar_;
    remote_native_minimap::Minimap minimap_; // read-only native map, same exact current party rows
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
    environment_render::Resources remote_weather_;
    cop_surge_av::Display remote_surge_av_;
    cop_ambient::Display remote_ambient_;
    std::string weather_status_="OXRMP: HOST ATMOSPHERE UNAVAILABLE (LOCAL SKY)";
    std::string surge_status_;
#endif
    ManagedViewInput input_{true}; // original CoP movement semantics
    ManagedMovementKeys<SDL_NUM_SCANCODES> movement_keys_;
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
    observer_journal_display::View journal_;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    std::optional<remote_native_load_vote::State> load_vote_;
    std::optional<std::pair<std::uint64_t,bool>> load_vote_intent_;
    bool vote_yes_down_{},vote_no_down_{};
    std::uint64_t vote_sent_{};
    std::optional<native_party_sleep::State> sleep_vote_;
    std::optional<std::pair<std::uint64_t,bool>> sleep_vote_intent_;
    std::uint64_t sleep_vote_sent_{};
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
    managed_dialogue_panel::Panel dialogue_;
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
    dialogue_watch_display::View watch_;
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
    ManagedActionPanel inventory_actions_;
    remote_held_hud::IdleHeld held_hud_; // detached original first-eye idle visual only
    remote_native_optic::ScopeMask scope_mask_; // local original stock scope UI only, never inventory authority
    remote_native_quick_hud::QuickHud quick_hud_;
    remote_native_vital_hud::VitalHud vital_hud_; // original HUD children, read-only verified own condition
    bool box_press(int key){
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(inventory_actions_.box_visible()&&((load_vote_&&remote_native_load_vote::active(load_vote_->phase))||
            (sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))){
            inventory_actions_.close_box();input_.focus(false);input_.focus(input_active_&&motion_accepted_&&!closing_);return false;
        }
#endif
        if(inventory_actions_.box_visible()){
            if(key==SDL_SCANCODE_ESCAPE||IsBinded(kUSE,key)){
                inventory_actions_.close_box();input_.focus(false);input_.focus(input_active_&&motion_accepted_&&!closing_);
            }else if(key>=SDL_SCANCODE_1&&key<=SDL_SCANCODE_9)inventory_actions_.box_choose(unsigned(key-SDL_SCANCODE_1),true);
            else if(key==SDL_SCANCODE_0)inventory_actions_.box_choose(9,true);
            else if(key==SDL_SCANCODE_MINUS)inventory_actions_.box_choose(10,true);
            return true; // modal: no gameplay or dialogue keys
        }
        if(!IsBinded(kUSE,key)||closing_||!motion_accepted_||!input_active_||!persistent_.motion_receipt())return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        if(dialogue_.active())return false;
#endif
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        if(watch_.joined())return false;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        if(journal_.visible())return false;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(bag_visible())return false;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if((load_vote_&&remote_native_load_vote::active(load_vote_->phase))||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))return false;
#endif
        if(!inventory_actions_.open_box())return false;
        input_.focus(false);return true;
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
    remote_bag_display::Page bag_page_;
    bool bag_visible()const noexcept{return bag_page_.visible();}
    void bag_focus(bool shown)noexcept{
        input_.focus(false);input_.focus(input_active_&&motion_accepted_&&!shown&&!closing_);
        inventory_actions_.focus(false);
    }
    bool bag_press(int key){
        if(!input_active_||!motion_accepted_||closing_||!persistent_.motion_receipt())return false;
        const bool was=bag_visible();
        if(!was&&!IsBinded(kINVENTORY,key))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        if(!was&&journal_.visible())return true;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        if(!was&&dialogue_.active())return true;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)return false;
        if(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote))return false;
#endif
        const bool consumed=bag_page_.key(key);if(was!=bag_visible())bag_focus(bag_visible());return consumed;
    }
#endif
#endif
    std::optional<bootstrap::Offer> live_offer_;
    std::optional<native_guest_role::Frame> initial_ack_;
    std::optional<remote_native_motion::Feedback> motion_ack_;
    bool native_mount_checked_{},role_requested_{},motion_bound_{},motion_accepted_{},grab_saved_{},old_grab_{},input_active_{};
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
    std::optional<checkpoint_transfer::ContextReservation> context_hold_;
    bool context_requested_{},context_resuming_{},context_ready_{};
#endif
    u32 render_frame_=u32(-1);
    Clock::time_point next_input_{},hard_deadline_{},motion_progress_{};
    unsigned stage_{};
    bool progress(unsigned next,Clock::time_point now)noexcept{
        if(next>stage_){stage_=next;deadline_=std::min(hard_deadline_,now+std::chrono::seconds(30));return true;}
        return false;
    }
    bool live_offer_current()const noexcept{
        try{
            if(!live_offer_||!source_.scope_current()||!install_.mark().alive()||!source_.installed_geometry(level_)||
               !source_.reservation.link_lifetime().alive())return false;
            const auto actual=source_.socket->checkpoint_native_live_offer();
            return actual&&bootstrap::same(*actual,*live_offer_)&&remote_native_motion::matched_offer(source_.imported.offer(),*actual)&&
                source_.reservation.link_lifetime().same(source_.socket->checkpoint_native_live_link_lifetime());
        }catch(...){return false;}
    }
    std::optional<PersistentFrontend::Receipt> native_receipt(const std::optional<remote_native_motion::Feedback>& solved={}){
        if(!live_offer_current()||!source_.current_receipt())return {};
        auto host=solved?source_.socket->checkpoint_native_actor_view(solved->grant.scope):source_.socket->checkpoint_native_actor_view();
        auto game=solved?source_.socket->checkpoint_native_game_view(solved->grant.scope):source_.socket->checkpoint_native_game_view();
        // The latest unscoped descriptor getters name a candidate context,
        // not an independently fresh actor/Game pair. Even initial resource
        // allocation must re-read the exact bounded authenticated context.
        if(!solved&&host&&game){
            const auto context=native_guest_role::scope(*host,*game);if(!context)return {};
            host=source_.socket->checkpoint_native_actor_view(*context);
            game=source_.socket->checkpoint_native_game_view(*context);
        }
        return host&&game?receipt_values(*host,*game,solved):std::nullopt;
    }
    std::optional<PersistentFrontend::Receipt> receipt_values(const native_guest_actor::View& host,const native_guest_actor::GameView& game,
        const std::optional<remote_native_motion::Feedback>& solved={}){
        if(!live_offer_||!host.id||!host.body.health||game.clock.paused||
           !(host.offer==live_offer_->token)||host.member!=source_.imported.member().player())return {};
        PersistentFrontend::Scope scope{*live_offer_,source_.imported.manifest().world,source_.level(),source_.imported.member(),
            source_.reservation.link_lifetime(),install_.mark(),&level_,host.grant,host};
        if(!guest_game::binding::capture(scope,game))return {};
        if(solved&&(!remote_native_motion::valid(*solved)||!native_solved_body::matches(host,game,solved->body)||
           host.sequence!=solved->grant.scope.actor_sequence||game.sequence!=solved->grant.scope.game_sequence))return {};
        return PersistentFrontend::Receipt{std::move(scope),game,solved?std::optional<native_solved_body::Frame>(solved->body):std::nullopt};
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
    bool setup_hold_current(const checkpoint_transfer::ContextReservation& hold)const noexcept{
        try{
            if(!live_offer_current()||!hold.live()||!hold.scene_lifetime().same(install_.mark())||
               !hold.link_lifetime().same(source_.reservation.link_lifetime())||
               !bootstrap::same(hold.offer(),source_.imported.offer())||!bootstrap::same(hold.live_offer(),*live_offer_)||
               !remote_checkpoint::same_member(hold.member(),source_.imported.member()))return false;
            const auto actual=source_.socket->checkpoint_native_context_reservation();
            return actual&&hold.same(*actual)&&actual->reservation_serial()==hold.reservation_serial();
        }catch(...){return false;}
    }
    std::optional<PersistentFrontend::Receipt> held_setup_receipt(){
        // Only this bounded, still-current setup reservation may keep its
        // immutable actor/Game pair during synchronous native construction.
        // Never consult generic Completed or ordinary short-lived getters.
        if(!context_hold_||context_resuming_||!setup_hold_current(*context_hold_))return {};
        return receipt_values(context_hold_->actor(),context_hold_->game());
    }
    bool prepare_held_context(Clock::time_point now){
        if(now>=hard_deadline_||persistent_.active()||context_resuming_||context_ready_||role_requested_){
            join_trace::note("guest: character setup timed out or is out of order");return false;}
        if(!context_requested_){
            if(!native_receipt()){join_trace::note("guest: waiting for the host to send the character");return true;} // actual fresh pair, not pending stationary pose
            if(!source_.socket->reserve_checkpoint_native_context(install_.mark(),true))return true;
            context_requested_=true;return true;
        }
        auto hold=source_.socket->checkpoint_native_context_reservation();
        if(!hold)return true; // signed independent grant, inside existing bounded wait
        if(!setup_hold_current(*hold)||!receipt_values(hold->actor(),hold->game())||!source_.current_receipt()||
           !source_.socket->begin_checkpoint_native_context(*hold,true)){join_trace::note("guest: character loading hold refused");return false;}
        context_hold_.emplace(std::move(*hold));
        // Begin retired ordinary context/Completed liveness. The complete
        // local descriptor census and actual existing native actor factory
        // may take much longer than their normal receipt TTL. No Endpoint
        // polling, role request, input, or renderer activation during hold.
        if(!setup_hold_current(*context_hold_)||!source_.mounted.current_serverless(&level_)||
           !source_.imported.isolated_from(RemotePending::saves())||!setup_hold_current(*context_hold_)){
            join_trace::note("guest: private checkpoint check failed during character setup");return false;}
        if(!persistent_.remote_frame([&]{return held_setup_receipt();},Clock::now())||!persistent_.active()){
            join_trace::note("guest: the local character could not be created");return false;}
        const auto actual=persistent_.remote_source();const auto installed=held_setup_receipt();
        if(!actual||!actual->scene.same(install_.mark())||!actual->socket.same(context_hold_->link_lifetime())||
           !installed||!persistent_.remote_matches_context(*installed)||!setup_hold_current(*context_hold_)||
           !source_.socket->resume_checkpoint_native_context(*context_hold_,true)){
            join_trace::note("guest: resume after character setup refused");return false;}
        context_resuming_=true;native_mount_checked_=true;
        const auto after=Clock::now();assets_at_=after+std::chrono::seconds(2);
        // Actual native resource setup is progress, never a new proof of
        // live host role. The fixed original request + bounded challenge
        // remain; queued old pulses cannot extend either.
        (void)progress(3,after);deadline_=std::min(hard_deadline_,after+std::chrono::seconds(12));
        return true;
    }
    bool refresh_after_setup(Clock::time_point now){
        if(context_ready_)return true;
        if(!context_resuming_||!context_hold_||!persistent_.active()||role_requested_)return false;
        const auto fresh=native_receipt();if(!fresh)return true; // wait for exact fresh challenge actor+Game pair
        const auto old=native_guest_role::scope(context_hold_->actor(),context_hold_->game());
        const auto actual=native_guest_role::scope(fresh->actor.host,fresh->game);
        // Retained setup evidence is not alive authority after resume.
        // Require the independent fresh signed pair from the SAME current
        // native Registry and exact scene/socket, with actual new sequences.
        if(!old||!actual||!native_guest_role::follows(*old,*actual)||actual->actor_sequence<=old->actor_sequence||
           actual->game_sequence<=old->game_sequence||
           !persistent_.remote_frame([&]{return native_receipt();},now)||!persistent_.remote_matches_context(*fresh)){
            join_trace::note("guest: fresh character data does not match the prepared character");return false;}
        context_ready_=true;context_resuming_=false;context_hold_.reset();(void)progress(4,now);
        return true;
    }
    bool waiting_for_setup_challenge()const noexcept{
        return context_resuming_&&context_hold_&&persistent_.active()&&setup_hold_current(*context_hold_);
    }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
    // Same localized complete journal viewer as the old prepared actor,
    // but sourced exclusively by the current authenticated native OR owner.
    // Opening/closing never changes host selection, pauses host or sends
    // a gameplay/task command. Clear held gameplay edges on both boundaries.
    void journal_focus(bool shown)noexcept{
        input_.focus(false);input_.focus(input_active_&&motion_accepted_&&!shown&&!closing_);
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        dialogue_.blur();
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        watch_.leave();
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        inventory_actions_.focus(false);
#endif
    }
    void clear_journal()noexcept{
        const bool was=journal_.visible();journal_.clear();
        if(was)journal_focus(false);
    }
    bool journal_press(int key){
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(observer_journal_display::open_key(key)&&load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)return true;
        if(observer_journal_display::open_key(key)&&sleep_vote_&&native_party_sleep::active(sleep_vote_->vote))return true;
#endif
        if(closing_||!motion_accepted_||!input_active_||!persistent_.motion_receipt())return false;
        const bool was=journal_.visible();
        if(!was&&!observer_journal_display::open_key(key))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        if(!was&&dialogue_.active())return true; // do not hide an exact offered choice
#endif
        (void)journal_.key(key); // while visible all nonjournal gameplay presses are trapped
        if(was!=journal_.visible())journal_focus(journal_.visible());
        return true;
    }
#endif
    // Distinguish an exhausted authenticated feedback lane from a local
    // renderer, model, protected-body/Game or identity failure. The former
    // may use the existing bounded fresh rejoin, but ONLY after an actually
    // installed/ACKed role with its exact durable saved member. No old
    // motion, role, input, socket or local resource authority is revived.
    bool established_feedback_owner()const noexcept{
        try{
            if(!motion_accepted_||(!continuation_armed_&&!source_.prior_retry)||!motion_ack_||!live_offer_||!source_.resume||
               !source_.resume->matches(source_.imported.offer(),source_.mounted.witness().world,source_.imported.member())||
               !persistent_.active()||!source_.installed_map(level_)||!source_.scope_current()||
               !source_.imported.isolated_from(RemotePending::saves())||!renderer_.live()||
               !remote_native_motion::matched_offer(source_.imported.offer(),*live_offer_))return false;
            const auto own=persistent_.remote_source();
            return own&&own->alive()&&own->scene.same(install_.mark())&&own->socket.same(source_.reservation.link_lifetime())&&
                remote_native_motion::valid(*motion_ack_)&&motion_ack_->grant.scope.identity.member==source_.imported.member().player()&&
                motion_ack_->grant.scope.token==live_offer_->token;
        }catch(...){return false;}
    }
    bool feedback_wait(Clock::time_point now,Clock::duration limit,bool absent_wire_proof,bool& authority_lost)const noexcept{
        if(now>=motion_progress_&&now-motion_progress_<limit)return true;
        // A backwards local clock or malformed local/native resource is
        // not an authenticated reconnect reason.
        authority_lost=now>=motion_progress_&&absent_wire_proof&&established_feedback_owner();
        return false;
    }
    bool remote_movement_frame(const std::optional<checkpoint_transfer::NativeReceipt>& approval,Clock::time_point now,bool& authority_lost){
        authority_lost=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
        cop_surge_av::Display::FrameScope surge_frame(remote_surge_av_);
        cop_ambient::Display::FrameScope ambient_frame(remote_ambient_);
#endif
        persistent_.remote_suspend();render_frame_=u32(-1);
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        bag_page_.suspend();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(!motion_accepted_)inventory_actions_.update({},false); // no capability before the actual role
#endif
        const auto offered=source_.socket->checkpoint_native_live_offer();
        if(!offered){
            if(!live_offer_)return true;
            authority_lost=established_feedback_owner(); // exact prior signed live scope lost, not a new wait
            return false;
        }
        if(!remote_native_motion::matched_offer(source_.imported.offer(),*offered)||
           (live_offer_&&!bootstrap::same(*live_offer_,*offered))){join_trace::note("guest: host world snapshot changed");return false;}
        live_offer_=*offered;(void)progress(1,now);
        // Actual signed stationary host body feedback is progress only.
        // Never install a character or acknowledge a role from that pose.
        if(const auto pending=source_.socket->checkpoint_native_pending_feedback_view()){
            if(!checkpoint_transfer::valid(*pending)||!(pending->live==live_offer_->token)){
                join_trace::note("guest: invalid character position from the host");return false;}
            (void)progress(2,now);
        }
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
        if(!persistent_.active())return prepare_held_context(now);
        if(!context_ready_){
            if(!refresh_after_setup(now))return false;
            if(!context_ready_)return true;
        }
#else
        if(!persistent_.active()){
            // No local actor is constructed from a pending pose or a
            // checkpoint acknowledgement. Only the authenticated native
            // descriptor AND authoritative Game sample may enter the
            // existing real local CActor/Game resources.
            if(!native_receipt())return true;
            if(!native_mount_checked_){
                if(!source_.mounted.current_serverless(&level_)||!source_.imported.isolated_from(RemotePending::saves()))return false;
                native_mount_checked_=true;assets_at_=Clock::now()+std::chrono::seconds(2);
                // The independent descriptor census may outlast the short
                // actor/Game context TTL. Do not retry the expensive pass
                // on every frame or use the pre-census actor sample. Poll
                // fresh signed contexts next owner frame, under same Offer.
                return true;
            }
            if(!persistent_.remote_frame([&]{return native_receipt();},now))return false;
            if(!persistent_.active())return true;
            (void)progress(3,now);
        }
#endif
        const auto own=persistent_.remote_source();
        if(!own||!own->scene.same(install_.mark())||!own->socket.same(source_.reservation.link_lifetime()))return false;
        if(!role_requested_){
            if(!source_.socket->request_checkpoint_native_role(*own))return true;
            role_requested_=true;(void)progress(5,now);
        }
        if(!approval){
            if(motion_bound_||motion_accepted_)return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)
            if(const auto late=source_.socket->checkpoint_native_late_first_view(*own)){
                // The new authenticated member has installed the actual
                // prepared actor/Game and queued role interest, but has no
                // active role or starter profile yet. Only the signed actual
                // host trial/new-writer notice can arm a strictly newer retry.
                if(!late->live()||!source_.resume||!source_.resume->matches(late->offer(),source_.mounted.witness().world,late->member())||
                   late->digest()!=source_.imported.digest()||late->content_digest()!=source_.imported.content_digest()||
                   late->minimum_generation()<=source_.imported.offer().base.generation)return false;
                if(!continuation_armed_){
                    if(!continuation_due(now,true))return true;
                    // A queued or refused ACK never permits a later retry
                    // to rely on an earlier protected readback. Re-verify the
                    // actual key on this paced attempt, before the host may
                    // retire the party for the genuine new writer.
                    const bool persisted=source_.socket->persist_checkpoint_transfer_member(true);
                    continuation_persisted_=persisted&&source_.resume->durable();
                    if(!continuation_persisted_)return true;
                    if(source_.prior_retry&&!source_.resume->inherit_retry(*source_.prior_retry,Clock::now()))return false;
                    if(!source_.socket->acknowledge_checkpoint_native_late_first(*own,*late))return true;
                    source_.resume->minimum_generation=late->minimum_generation();continuation_armed_=true;
                }
                return true; // no role/motion/camera or native gameplay before fresh actual common group
            }
#endif
            const auto role=source_.socket->checkpoint_native_role_view(*own);
            const auto body=source_.socket->checkpoint_native_solved_body_view(*own);
            if(!role||!body){join_trace::note("guest: waiting for the host to grant the character role");return true;}
            remote_native_motion::Feedback exact{*role,*body};
            if(!remote_native_motion::valid(exact))return false;
            if(!native_receipt(exact))return true; // bounded stream skew; do not install standing fallback
            if(!persistent_.remote_frame([&]{return native_receipt(exact);},now)||!persistent_.remote_exact_feedback(*role,*body))return false;
            if(!source_.resume||!source_.resume->matches(source_.imported.offer(),source_.mounted.witness().world,source_.imported.member())||
               role->scope.identity.member!=source_.resume->member.player())return false;
            // Host may commit the actual role and immediately make a stock
            // common save, retiring this socket BEFORE the first OR feedback.
            // Therefore persist the real authorized member AFTER the signed
            // native role/body pair was independently installed here, but
            // BEFORE queuing its first OT ACK. A downloaded image, role
            // interest, or pending pose alone never reaches this path.
            if(!continuation_armed_){
                if(!continuation_due(now,true))return true;
                const bool persisted=source_.socket->persist_checkpoint_transfer_member(true);
                continuation_persisted_=persisted&&source_.resume->durable();
                if(!continuation_persisted_)return true; // no ACK, role activation or gameplay with an uncertain key
                // A returning owner must keep exactly its original bounded
                // retry budget until its first real OR install. The current
                // independently verified candidate becomes the retry floor.
                if(source_.prior_retry&&!source_.resume->inherit_retry(*source_.prior_retry,Clock::now()))return false;
            }
            // The Endpoint rechecks the exact still-current role/solved
            // frame AFTER the potentially slow Credential Manager call.
            // If that sample expired or enqueue was refused, no authority
            // or retry intent is fabricated. A fresh role frame can retry.
            if(source_.socket->acknowledge_checkpoint_native_role(*own,*role,*body)){
                initial_ack_=*role;continuation_armed_=true;(void)progress(6,now);
            }
            return true; // durable exact member + ACK queued; NOT native handoff or input
        }
        if(!initial_ack_||!continuation_persisted_||!continuation_armed_||!source_.resume)return false; // no receipt can skip the local durable identity/actual inverse/ACK
        if(!motion_bound_){
            if(!source_.socket->bind_checkpoint_native_motion_guest(*approval,*live_offer_,*own,initial_ack_->scope))return false;
            motion_bound_=true;motion_progress_=now;(void)progress(7,now);
        }
        const auto exact=source_.socket->checkpoint_native_motion_view(*own);
        const auto age_limit=motion_accepted_?remote_native_motion::source_ttl:
            std::chrono::duration_cast<std::chrono::milliseconds>(remote_native_motion::subscribe_timeout);
        if(!exact||!native_receipt(*exact)){
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            load_vote_.reset();load_vote_intent_.reset();sleep_vote_.reset();sleep_vote_intent_.reset();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
            inventory_actions_.update({},false);
#endif
            // Never replay keys or render a stale native pose. The same
            // post-handoff feedback stream has its own strict freshness.
            // Signed OR feedback itself, or its independently signed actor/
            // Game context, may expire while the outer checkpoint receipt is
            // still current. A present but invalid/mismatched context is NOT
            // a network gap and must not enter automatic recovery.
            const bool missing=!exact||
                (live_offer_current()&&source_.current_receipt()&&
                 (!source_.socket->checkpoint_native_actor_view(exact->grant.scope)||
                  !source_.socket->checkpoint_native_game_view(exact->grant.scope)));
            return feedback_wait(now,age_limit,missing,authority_lost);
        }
        if(!persistent_.remote_frame([&]{return native_receipt(*exact);},now)||
           !persistent_.remote_exact_feedback(exact->grant,exact->body))return false;
        // Endpoint deliberately refuses duplicate ACKs. Retain the exact
        // locally installed/previously queued feedback between new samples;
        // never re-arm a different or expired view from that cached ACK.
        if(!motion_ack_||!remote_native_motion::same(*motion_ack_,*exact)){
            if(!source_.socket->acknowledge_checkpoint_native_motion(*own,*exact))
                return feedback_wait(now,age_limit,true,authority_lost);
            motion_ack_=*exact;motion_progress_=now;
        }else if(!feedback_wait(now,remote_native_motion::source_ttl,true,authority_lost))return false;
        if(!persistent_.remote_acknowledged(exact->grant,exact->body))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        (void)source_.socket->request_checkpoint_native_journal(*own);
        // Endpoint supplies only a complete fresh canonical edition or
        // absence. Never preserve a prior/partial local checkpoint book.
        journal_.update(source_.socket->checkpoint_native_journal_view(*own));
#if defined(OXRMP_CHECKPOINT_NATIVE_MARKERS_PRESENT)
        (void)source_.socket->request_checkpoint_native_markers(*own);
        const auto marker_position=persistent_.motion_receipt();
        if(marker_position)journal_.update_markers(source_.socket->checkpoint_native_markers_view(*own),marker_position->host,marker_position->role);
        else journal_.update_markers({}); // no old/local waypoint on source loss
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        load_vote_=source_.socket->checkpoint_native_load_vote_view(*own);
        sleep_vote_=source_.socket->checkpoint_native_sleep_view(*own);
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        if(((load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote)))&&journal_.visible()){
            (void)journal_.key(SDL_SCANCODE_J);journal_focus(false);
        }
#endif
        if(load_vote_&&vote_sent_&&vote_sent_!=load_vote_->ticket)vote_sent_=0;
        if(!load_vote_||load_vote_->phase!=remote_native_load_vote::Phase::voting||
           load_vote_->local!=remote_native_load_vote::Choice::pending||
           (load_vote_intent_&&load_vote_intent_->first!=load_vote_->ticket))load_vote_intent_.reset();
        if(input_active_&&load_vote_intent_&&source_.socket->answer_checkpoint_native_load_vote(*own,load_vote_intent_->first,load_vote_intent_->second)){
            vote_sent_=load_vote_intent_->first;load_vote_intent_.reset();
        }
        if(sleep_vote_&&sleep_vote_sent_&&sleep_vote_sent_!=sleep_vote_->ticket)sleep_vote_sent_=0;
        if(!sleep_vote_||sleep_vote_->vote!=native_party_sleep::Vote::pending||
           (sleep_vote_intent_&&sleep_vote_intent_->first!=sleep_vote_->ticket))sleep_vote_intent_.reset();
        if(input_active_&&sleep_vote_intent_&&source_.socket->answer_checkpoint_native_sleep(*own,sleep_vote_intent_->first,sleep_vote_intent_->second)){
            sleep_vote_sent_=sleep_vote_intent_->first;sleep_vote_intent_.reset();
        }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        (void)source_.socket->request_checkpoint_native_party(*own,identity_native::desired());
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        // Existing managed panel consumes only the exact currently
        // installed role + actual signed acknowledgement, never the
        // checkpoint's cached original task list or unpainted options.
        (void)source_.socket->subscribe_checkpoint_native_dialogue(*approval,*own);
        dialogue_.update(*own,exact->grant,source_.socket->checkpoint_native_dialogue_view(*approval,*own),
            source_.socket->take_checkpoint_native_dialogue_events(*approval,*own),native_guest_motion::millis(now));
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        if(journal_.visible()&&dialogue_.active()){
            // A genuine signed response to the immediately preceding
            // dialogue takes precedence over opening the read-only page.
            (void)journal_.key(SDL_SCANCODE_J);journal_focus(false);
        }
        if(!journal_.visible())
#endif
        if(input_active_)if(const auto intent=dialogue_.take())
            (void)source_.socket->submit_checkpoint_native_dialogue(*approval,*own,intent->verb,intent->token,intent->row);
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        if(dialogue_.active()||!input_active_
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
           ||journal_.visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
           ||(load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)
#endif
           )watch_.leave();
        (void)source_.socket->set_checkpoint_native_dialogue_watch(*own,watch_.joined());
        watch_.update(source_.socket->checkpoint_native_dialogue_watch(*own));
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        // The signed OR feedback has really been installed and its actual
        // local owner ACK sent. Inventory has its own typed exact channel.
        const auto inventory=source_.socket->checkpoint_native_inventory_view(*own);
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(bag_visible()){
            bool close_bag=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
            close_bag=dialogue_.active();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            close_bag=close_bag||(load_vote_&&load_vote_->phase==remote_native_load_vote::Phase::voting)||(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote));
#endif
            if(close_bag){bag_page_.close();bag_focus(false);}
            else{
                (void)source_.socket->subscribe_checkpoint_native_bag(*own);
                bag_page_.update(source_.socket->checkpoint_native_bag_view(*own));
                bag_page_.inventory(inventory);
                if(const auto ticket=bag_page_.local_ticket())bag_page_.local_response(source_.socket->checkpoint_native_bag_action_status(*own,*ticket));
                if(const auto choice=bag_page_.take_local())bag_page_.local_submitted(source_.socket->submit_checkpoint_native_bag_action(*own,*choice));
#if defined(OXRMP_CHECKPOINT_NATIVE_GIFT_PRESENT)
                const auto scene=source_.socket->checkpoint_native_scene_view(*own);
                if(!exact->body.sample)return false; // actual native own position, never a default gift target origin
                bag_page_.update_targets(scene?scene->party:nullptr,exact->body.sample->body.position,scene?scene->host:std::nullopt);
                bag_page_.response(source_.socket->checkpoint_native_gift_view(*own));
                if(const auto choice=bag_page_.take())bag_page_.submitted(source_.socket->submit_checkpoint_native_gift(*own,*choice));
#endif
            }
        }
#endif
        const bool box_was=inventory_actions_.box_visible();
        const bool inventory_focus=input_active_
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
            &&!bag_visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
            &&!journal_.visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
            &&!dialogue_.active()
#endif
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
            &&!watch_.joined() // read-only observer must not consume or mutate inventory
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            &&!(load_vote_&&remote_native_load_vote::active(load_vote_->phase))&&!(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote))
#endif
            ;
        inventory_actions_.focus(inventory_focus);inventory_actions_.update(inventory,bool(inventory)&&inventory_focus);
        if(box_was&&!inventory_actions_.box_visible()){
            input_.focus(false);input_.focus(input_active_&&motion_accepted_&&!closing_
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
                &&!bag_visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                &&!journal_.visible()
#endif
            );
        }
        if(const auto verb=inventory_actions_.take()){
            if(source_.socket->submit_checkpoint_native_inventory(*own,*verb))inventory_actions_.sent(*verb);
        }else
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
            if(!bag_visible())
#endif
            (void)source_.socket->subscribe_checkpoint_native_inventory(*own); // do not preempt a queued player action
#endif
        // The exact approved credential was durably retained before the
        // first native role ACK. Only the actual OR install can reset its
        // prior bounded recovery budget and permit local gameplay.
        if(!source_.resume->matches(source_.imported.offer(),source_.mounted.witness().world,approval->member()))return false;
        if(!motion_accepted_){
            motion_accepted_=true;
            source_.resume->reset_retry();
            if(continuation_armed_)source_.prior_retry.reset(); // exact replacement role owns its new durable origin

            old_grab_=pInput->InputIsGrabbed();grab_saved_=true;pInput->GrabInput(true);input_.focus(input_active_);
            Msg("OXRMP: exact remote native movement installed and acknowledged on local prepared CActor (not stock Ready)");
        }
        if(motion_accepted_&&continuation_armed_)source_.prior_retry.reset();
        input_.focus(movement_allowed());
        const auto actual=persistent_.camera();const auto installed=persistent_.motion_receipt();
        if(!actual||!installed||!input_.activate(*installed))return false;
        std::optional<float> installed_optic;
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        // Retain original local projection only while actual input is held
        // on this acknowledged owner and no modal or unsettled action owns
        // the scene. The precision Wish and native stock host stay unchanged.
        const auto& motion_body=exact->body.sample;
        const bool signed_locomotion=motion_body&&remote_native_held_hud::has_native_motion(*motion_body);
        const bool held_context=inventory_focus&&!inventory_actions_.box_visible()&&!closing_&&movement_allowed()&&
            input_.held_hud_presentation(signed_locomotion)&&motion_body&&remote_native_held_hud::motion_current(*motion_body);
        const bool native_sprint=motion_body&&remote_native_held_hud::sprinting(*motion_body);
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(held_context&&inventory&&inventory->jacket_known&&inventory->jacket_active)
            (void)source_.socket->subscribe_checkpoint_native_bag(*own);
#endif
        const auto presented=held_context?source_.socket->checkpoint_native_inventory_idle_hud_view(*own):std::nullopt;
        const bool leaving_optic=presented&&held_hud_.suppress_optic(*presented); // exact paid reload
        if(inventory_focus&&!inventory_actions_.box_visible()&&!closing_&&input_.precision_held()&&!leaving_optic&&!native_sprint){
            const auto held=source_.socket->checkpoint_native_inventory_optic_view(*own);
            if(held){
                installed_optic=remote_native_optic::installed_fov(*held,g_fov);
                // A fixed original virtual scope is one projection + mask.
                // No bare magnified view on absent/mismatched installed UI.
                if(installed_optic&&remote_native_optic::fixed_scope(*held)&&!scope_mask_.prepare(*held))installed_optic.reset();
            }
        }
#endif
        if(!camera_scene_.apply_remote_prepared_camera(*source_.socket,*live_offer_,own->socket,*actual,installed_optic)||
           !renderer_.camera_ready(true))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        // Original detached first-eye poses use the same signed local
        // source and native movement sample. Precision selects only a local
        // mounted original aim offset paired with a validated local optic.
        if(held_context&&presented){
            const bool aiming=input_.precision_held()&&!leaving_optic&&!native_sprint;
            if((!aiming&&!installed_optic)||(aiming&&installed_optic&&!remote_native_optic::fixed_scope(presented->weapon)))
                (void)held_hud_.prepare(level_,*presented,*actual,*motion_body,aiming);
        }
        if(!installed_optic&&movement_allowed()){
            const auto hp=persistent_.verified_health(now);
            const auto status=source_.socket->checkpoint_native_inventory_hud_view(*own);
            if(hp&&status)(void)vital_hud_.prepare(*hp,*status);
            if(status)(void)quick_hud_.prepare(*status);
        }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)
        // The very same actual private body/CFORM/renderer owns these
        // detached live NPC meshes. No client ALife, Spawn, duplicate
        // actor, unsigned Ticket or disconnected cached roster may add rows.
        if(!persistent_.begin_scene_rows()||!camera_scene_.update_remote(*source_.socket,*live_offer_,*own,*exact))return false;
        auto rows=camera_scene_.registered_remote_rows(*source_.socket,*live_offer_,*own,*exact);
        if(!rows||!guest_actor::scene_rows::normalize(*rows)||!persistent_.publish_scene_rows(*rows))return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        party_radar_=managed_party_radar::capture_checkpoint(*source_.socket,*own,*exact,level_.ObjectSpace.GetBoundingVolume());
        if(exact->body.sample){
            const auto game=source_.socket->checkpoint_native_game_view(exact->grant.scope);
            if(game&&game->sequence==exact->grant.scope.game_sequence){
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                journal_.prepare_native_map(level_,exact->body.sample->body,game->clock,party_radar_,campaign_level_id(live_offer_->target.adapter));
#endif
                if(movement_allowed())(void)minimap_.prepare(level_,exact->body.sample->body,game->clock,party_radar_
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MARKERS_PRESENT)
                    ,journal_.tracked_target(campaign_level_id(live_offer_->target.adapter))
#endif
                    );
            }
        }
#endif
#endif
        if(now>=next_input_){
            next_input_=now+remote_native_motion::wish_period;
            auto intent=movement_allowed()?input_.sample():std::nullopt;
            if(!intent)intent=persistent_.stationary_managed_wish(now);
            if(intent)(void)source_.socket->submit_checkpoint_native_motion(*own,*intent);
        }
        // View + local sky/renderer only. No local story/ticks/AI scheduler,
        // never infer missing NPC/world/action streams from the checkpoint.
        g_pGamePersistent->SpatialSpace.update();g_pGamePersistent->SpatialSpacePhysic.update();
        auto& weather=g_pGamePersistent->Environment();
        if(!weather.CurrentWeather||weather.CurrentWeather->size()<2||!weather.eff_Rain||!weather.eff_LensFlare||!weather.eff_Thunderbolt)return false;
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
        // Subscribe only after exact installed scene, private body and current
        // solved-role ACK above. No generic packets or local game clock.
        weather_status_="OXRMP: HOST ATMOSPHERE UNAVAILABLE (LOCAL SKY)";
        (void)source_.socket->request_checkpoint_native_weather(*own);
        const auto sky=source_.socket->checkpoint_native_weather_view(*own);
        // Both actual host stage and actual installed safe private body are
        // current. Existing native render/sound owners do presentation only.
        if(sky&&sky->state.level==campaign_level_id(live_offer_->target.adapter)&&
           exact->body.sample&&environment_visual_current(sky->state,sky->timing)){
            const auto& cm=exact->body.sample->body.position;
            remote_surge_av_.observe(sky->stage,Fvector().set(cm[0]*.01f,cm[1]*.01f,cm[2]*.01f));
            surge_frame.observed=true;
        }
        // An original final survival receipt remains independent of the
        // live visual weather transition. Never infer it from the stage.
        if(sky&&sky->state.level==campaign_level_id(live_offer_->target.adapter)&&exact->body.sample){
            const auto& cm=exact->body.sample->body.position;
            if(!surge_frame.observed)remote_surge_av_.observe({},Fvector().set(cm[0]*.01f,cm[1]*.01f,cm[2]*.01f));
            remote_surge_av_.observe_final(sky->outcome,exact->body.sample->body.health>0);
            surge_frame.observed=true;
        }
        // Current installed authoritative private body sample, not the host
        // story actor's health or predicted radiation. Phase and receipt age
        // are independent of this visual sky projection.
        surge_status_.clear();
        if(exact->body.sample){const auto hp=unsigned(exact->body.sample->body.health);
            surge_status_="HP "+std::to_string(hp/10)+"."+std::to_string(hp%10)+"%";
        }
        if(const auto psy=persistent_.verified_psy(now)){const auto p=unsigned(std::lround(managed_wound::value(*psy)*1000.f));
            surge_status_+=" | PSY "+std::to_string(p/10)+"."+std::to_string(p%10)+"%";
        }
        if(sky&&sky->state.level==campaign_level_id(live_offer_->target.adapter)){
            if(sky->stage){const auto& e=*sky->stage;
                surge_status_+=" | HOST SURGE "+std::to_string(e.phase)+"s";
                if(e.flags&16)surge_status_+=" FINAL";
                else if(e.flags&8)surge_status_+=" EARTHQUAKE";
                else if(e.flags&4)surge_status_+=" SHOCK";
                else if(e.flags&2)surge_status_+=" RUMBLE";
                else if(e.flags&1)surge_status_+=" WARNING";
            }
            if(sky->outcome){using K=remote_live_weather::OutcomeKind;
                surge_status_+=sky->outcome->kind==K::covered?" | LAST PULSE: COVERED":
                    sky->outcome->kind==K::exposed_final?" | LAST FINAL: PERSONAL EFFECT SETTLED":" | LAST PULSE: PERSONAL EFFECT SETTLED";
            }
        }
        bool projected=false;
        if(sky&&sky->state.level==campaign_level_id(live_offer_->target.adapter)&&
           environment_visual_current(sky->state,sky->timing)){
            // Same native installed descriptor projection as the local Viewer.
            // Only temporary renderer-owned descriptors/time; original
            // local selectors restored before any subsequent game code.
            environment_render::Frame frame(weather,sky->state,sky->timing,remote_weather_);
            if(frame.active()){
                weather.OnFrame();projected=true;
                remote_ambient_.observe(weather,Device.vCameraPosition);
                ambient_frame.observed=true;
                weather_status_="HOST SKY | "+std::to_string(sky->timing.clock_ms/3600000)+":"+
                    (sky->timing.clock_ms/60000%60<10?"0":"")+std::to_string(sky->timing.clock_ms/60000%60);
                if(!sky->state.effect.empty())weather_status_+=" | WFX: "+sky->state.effect;
                if(sky->state.shelter.phase==ShelterPhase::target||sky->state.shelter.phase==ShelterPhase::unlocated)
                    weather_status_+=" | HOST SHELTER OBJECTIVE";
            }
        }
        // Drop any GPU descriptors/hints but retain the value-only bounded
        // retry for a missing installed weather pair. Always run stock sky.
        if(!projected){environment_render::release_shadows(remote_weather_);weather.OnFrame();}
#else
        weather.OnFrame();
#endif
        render_frame_=Device.dwFrame;
        return true;
    }
    bool movement_allowed()const noexcept{
        return motion_accepted_&&input_active_&&!closing_
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
            &&!inventory_actions_.box_visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
            &&!bag_visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
            &&!journal_.visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
            &&!dialogue_.active()
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
            &&!watch_.joined()
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
            &&!(load_vote_&&remote_native_load_vote::active(load_vote_->phase))
            &&!(sleep_vote_&&native_party_sleep::active(sleep_vote_->vote))
#endif
            ;
    }
    static std::optional<ManagedViewInput::Key> movement_key(int key)noexcept{
        using K=ManagedViewInput;
        // Actual configured keyboard bindings, not a parallel hardcoded
        // WASD layout. Mouse/combat/item actions still use their own lanes.
        switch(GetBindedAction(key)){
            case kFWD:return K::forward;
            case kBACK:return K::back;
            case kL_STRAFE:return K::left;
            case kR_STRAFE:return K::right;
            case kACCEL:return K::run_left; // stock walk modifier in this mode
            case kCROUCH:return psActorFlags.test(AF_CROUCH_TOGGLE)?K::crouch_toggle:K::crouch_left;
            case kCROUCH_TOGGLE:return K::crouch_toggle;
            case kSPRINT_TOGGLE:return K::sprint;
            case kJUMP:return K::jump;
            default:return {};
        }
    }
    void keyboard(int key,bool down)noexcept{
        // Retire actual releases even when modal controls now own the key.
        if(!down&&movement_keys_.release(key,input_))return;
        const bool movement_open=movement_allowed();
        if(!movement_open)input_.focus(false);
        const auto bound=movement_key(key);
        if(movement_open&&movement_keys_.key(key,bound,down,input_))return;
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(key==SDL_SCANCODE_F6||key==SDL_SCANCODE_F7){
            const bool yes=key==SDL_SCANCODE_F6;auto& held=yes?vote_yes_down_:vote_no_down_;
            const bool edge=down&&!held;held=down;
            // Host never admits both. During a transient ordered notice
            // gap, conflicting active summaries cannot receive either vote.
            if(load_vote_&&remote_native_load_vote::active(load_vote_->phase)&&sleep_vote_&&native_party_sleep::active(sleep_vote_->vote))return;
            if(edge&&input_active_&&motion_accepted_&&persistent_.motion_receipt()&&load_vote_&&!load_vote_intent_&&
               load_vote_->ticket!=vote_sent_&&load_vote_->phase==remote_native_load_vote::Phase::voting&&load_vote_->local==remote_native_load_vote::Choice::pending)
                load_vote_intent_=std::pair<std::uint64_t,bool>{load_vote_->ticket,yes};
            else if(edge&&input_active_&&motion_accepted_&&persistent_.motion_receipt()&&sleep_vote_&&!sleep_vote_intent_&&
                sleep_vote_->ticket!=sleep_vote_sent_&&sleep_vote_->vote==native_party_sleep::Vote::pending)
                sleep_vote_intent_=std::pair<std::uint64_t,bool>{sleep_vote_->ticket,yes};
            return;
        }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        const bool reply_page=key==SDL_SCANCODE_PAGEUP||key==SDL_SCANCODE_PAGEDOWN;
        const auto page_key=key==SDL_SCANCODE_PAGEUP?managed_dialogue_panel::Panel::previous_page_key:managed_dialogue_panel::Panel::next_page_key;
        // A release still retires a prior own-page press when a read-only
        // watcher starts intercepting the same physical key.
        if(reply_page&&!down)dialogue_.key(page_key,false,managed_dialogue_display::input_frame());
        const bool intro_scroll=key==SDL_SCANCODE_UP||key==SDL_SCANCODE_DOWN;
        const auto intro_key=key==SDL_SCANCODE_UP?managed_dialogue_panel::Panel::previous_opening_key:managed_dialogue_panel::Panel::next_opening_key;
        if(intro_scroll&&!down)dialogue_.key(intro_key,false,managed_dialogue_display::input_frame());
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        if(watch_.input(key,down,motion_accepted_&&input_active_&&persistent_.motion_receipt()&&!dialogue_.active()))return;
        if(watch_.joined()&&(key==SDL_SCANCODE_E||(key>=SDL_SCANCODE_1&&key<=SDL_SCANCODE_8)))return;
#endif
        if(!motion_accepted_||!input_active_||!persistent_.motion_receipt())dialogue_.blur();
        else{
            const auto frame=managed_dialogue_display::input_frame();
            if(intro_scroll&&dialogue_.opening()){dialogue_.key(intro_key,down,frame);return;}
            if(reply_page&&dialogue_.active()){dialogue_.key(page_key,down,frame);return;}
            if(key==SDL_SCANCODE_E){dialogue_.key(0,down,frame);return;}
            if(key>=SDL_SCANCODE_1&&key<=SDL_SCANCODE_8){dialogue_.key(static_cast<unsigned>(key-SDL_SCANCODE_1+1),down,frame);return;}
            if(key==SDL_SCANCODE_ESCAPE){dialogue_.key(9,down,frame);return;}
        }
#endif
        if(!movement_open&&movement_keys_.key(key,bound,down,input_))return;
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        namespace na=native_guest_action;
        if(!motion_accepted_||!input_active_||!persistent_.motion_receipt()
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
           ||dialogue_.active()
#endif
           )inventory_actions_.update({},false);
        // Original active binding and locally loaded slot_N configuration.
        // The detached frontend cannot call CInventory::Eat on a synthetic
        // item or copy host shortcuts. Submit the existing verified OI verb.
        const auto stock_binding=GetBindedAction(key);
        if(stock_binding>=kQUICK_USE_1&&stock_binding<=kQUICK_USE_4){
            if(!movement_allowed())inventory_actions_.update({},false);
            const auto idx=unsigned(stock_binding-kQUICK_USE_1);const auto& configured=ACTOR_DEFS::g_quick_use_slots[idx];
            const auto end=std::find(configured,configured+sizeof(configured),'\0');
            const auto verb=end!=configured+sizeof(configured)?native_quick_use::section(std::string_view(configured,std::size_t(end-configured))):std::optional<na::Verb>{};
            inventory_actions_.quick_press(key,verb.value_or(na::Verb{}),down);return;
        }
        if(stock_binding==kUSE_MEDKIT||stock_binding==kUSE_BANDAGE){
            if(!movement_allowed())inventory_actions_.update({},false);
            inventory_actions_.quick_press(key,stock_binding==kUSE_MEDKIT?na::Verb::use_medkit:na::Verb::use_bandage,down);return;
        }
        if(key==SDL_SCANCODE_C){inventory_actions_.cycle_extended(down);return;}
        if(key==SDL_SCANCODE_Z||key==SDL_SCANCODE_L){inventory_actions_.extended_key(key==SDL_SCANCODE_Z,down);return;}
        if(key==SDL_SCANCODE_O){inventory_actions_.consume_key(down);return;}
        if(key==SDL_SCANCODE_Q){inventory_actions_.expanded_box_key(down);return;}
        if(key==SDL_SCANCODE_V){inventory_actions_.key(na::Verb::take_box_medkit,down);return;}
        if(key==SDL_SCANCODE_M){inventory_actions_.key(na::Verb::take_box_bandage,down);return;}
        if(key==SDL_SCANCODE_APOSTROPHE){inventory_actions_.jacket_active_key(down);return;}
        if(key==SDL_SCANCODE_0){inventory_actions_.jacket_key(down);return;}
        if(key==SDL_SCANCODE_F){inventory_actions_.shared_pickup_key(down);return;}
        if(key==managed_action_display::native_weapon_pickup_key()){inventory_actions_.weapon_pickup_key(down);return;}
        if(key==SDL_SCANCODE_G){inventory_actions_.ammo_pickup_key(down);return;}
        if(key==SDL_SCANCODE_F11){inventory_actions_.weapon_cycle_key(down);return;}
        if(key==SDL_SCANCODE_B){inventory_actions_.weapon_mode_key(down);return;}
        if(key==SDL_SCANCODE_BACKSLASH){inventory_actions_.echo_active_key(down);return;}
        if(key==SDL_SCANCODE_RIGHTBRACKET){inventory_actions_.echo_key(down);return;}
        if(key==SDL_SCANCODE_SEMICOLON){inventory_actions_.medusa_key(down);return;}
        if(key==SDL_SCANCODE_LEFTBRACKET){inventory_actions_.medusa_belt_key(down);return;}
        const auto verb=key==SDL_SCANCODE_H?na::Verb::use_medkit:key==SDL_SCANCODE_K?na::Verb::use_bandage:
            key==SDL_SCANCODE_DELETE?na::Verb::drop_medkit:key==SDL_SCANCODE_INSERT?na::Verb::drop_bandage:key==SDL_SCANCODE_N?na::Verb::pickup_bandage:
            key==SDL_SCANCODE_R?na::Verb::reload_pm:key==SDL_SCANCODE_T?na::Verb::equip_pm:key==SDL_SCANCODE_Y?na::Verb::holster_pm:key==SDL_SCANCODE_U?na::Verb::refresh_weapon:na::Verb{};
        if(verb!=na::Verb{}){inventory_actions_.key(verb,down);return;}
#endif
    }
#endif
    bool acquired_{},registered_{},captured_{},closing_{},resuming_{},requested_{},accepted_{};
    bool continuation_armed_{},continuation_persisted_{};
    unsigned continuation_attempts_{};
    std::chrono::steady_clock::time_point continuation_next_{};
    bool continuation_due(Clock::time_point now,bool pending=false)noexcept{
        if(now<continuation_next_)return false;
        // Saturate the ordinary fast-attempt counter. A still-pending
        // exact role/late-first notice uses the one-second cadence only
        // inside its original bounded setup/link lifetime.
        if(continuation_attempts_<managed_rejoin_timing::credential_fast_attempts)++continuation_attempts_;
        continuation_next_=now+std::chrono::milliseconds(pending?
            managed_rejoin_timing::pending_credential_retry_delay_ms():
            managed_rejoin_timing::credential_retry_delay_ms(continuation_attempts_));
        return true;
    }
    std::chrono::steady_clock::time_point deadline_{},assets_at_{};
    void close(bool authority_lost=false,unsigned line=__builtin_LINE())noexcept{
        if(closing_)return;
        closing_=true;
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
        if(!motion_accepted_)Msg("! OXRMP: remote native startup closed: phase=%u requested=%d accepted=%d authority_lost=%d line=%u",
            stage_,int(requested_),int(accepted_),int(authority_lost),line);
#else
        if(!accepted_)Msg("! OXRMP: remote native startup closed before handoff: requested=%d authority_lost=%d line=%u",
            int(requested_),int(authority_lost),line);
#endif
        if(authority_lost&&!Engine.Event.Peek("KERNEL:quit")){
            if(continuation_armed_&&source_.resume){
                try{arm_remote_rejoin(*source_.resume);}catch(...){}
            }else (void)source_.retry_prior_authority();
        }
        continuation_armed_=false;source_.prior_retry.reset();
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
        remote_ambient_.clear();
        remote_surge_av_.clear(); // no lingering sound while a native owner is closing
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        minimap_.clear();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        scope_mask_.clear();
        quick_hud_.clear();vital_hud_.clear(); // release original UI children while renderer/texture registry still exist
        held_hud_.disarm(); // actual meshes remain owned until all renderer tasks drain in clear()
#endif
        input_.focus(false);(void)renderer_.camera_ready(false);(void)renderer_.finish_render();persistent_.retire();
#endif
        install_.retire();source_.reservation_owner.retire();request_disconnect();
    }
public:
    RemoteScene(CLevel& level,RemotePending&& pending):level_(level),source_(std::move(pending))
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
        ,persistent_(level,install_.mark())
#endif
        {}
    RemoteScene(const RemoteScene&)=delete;
    ~RemoteScene(){clear();}
    bool open(){
        const auto refused=[](const char* stage){Msg("! OXRMP: remote scene open refused at %s",stage);return false;};
        if(!source_.installed_map(level_))return refused("installed-map");
        if(!source_.mounted.current_serverless(&level_))return refused("mounted-content");
        if(!pInput||!Device.b_is_Ready||Device.dwPrecacheFrame||load_screen_renderer.IsActive())return refused("local-render-input-readiness");
        if(!source_.reservation_current()){
            if(source_.imported.private_source_current(RemotePending::saves()))(void)source_.retry_prior_load();
            return refused("held-reservation");
        }
        if(!renderer_.acquire_remote_map())return refused("active-renderer-capability");
        acquired_=true;
        if(!renderer_.camera_ready(false))return refused("renderer-camera-gate");
        // Existing stock texture finalization, with no stock Game.Load,
        // HUD/actor registration, PreCache or stock network stage.
        GEnv.Render->DeferredLoad(FALSE);GEnv.Render->ResourcesDeferredUpload();
        // A genuine load may block the owner for much longer than the old
        // 2.5 second network proof. Verify exact local map/disk custody
        // under the separate bounded reservation and send a fresh signed
        // challenge BEFORE reading any queued network packet.
        if(!source_.installed_map(level_)||!source_.mounted.current_serverless(&level_))return refused("map-after-texture-upload");
        if(!source_.reserved_disk()){
            if(!source_.reservation_current()&&source_.imported.private_source_current(RemotePending::saves()))
                (void)source_.retry_prior_load();
            return refused("private-image-after-texture-upload");
        }
        if(!source_.reservation_current()||!source_.socket->resume_checkpoint_native_load(source_.reservation,install_.mark(),true)){
            (void)source_.retry_prior_load();return refused("fresh-signed-resume"); // exact local resources, signed resume no longer available
        }
        resuming_=true;
        Device.seqFrame.Add(this,REG_PRIORITY_NORMAL+1);Device.seqRender.Add(this,REG_PRIORITY_NORMAL);registered_=true;
        IR_Capture();captured_=true;
        const auto now=std::chrono::steady_clock::now();deadline_=now+std::chrono::seconds(30);assets_at_=now+std::chrono::seconds(2);
        g_pGamePersistent->ShowLoadingScreen(false);
        Msg("OXRMP: verified remote static map locally acquired; waiting for fresh authenticated post-load challenge, no gameplay Ready");
        return true;
    }
    void leave()noexcept{cancel_remote_rejoin();close();}
    void OnFrame()override{
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        minimap_.disarm();
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        journal_.disarm_native_map();
#endif
        party_radar_.clear(); // never display a cached roster after a failed native frame
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        quick_hud_.disarm();vital_hud_.disarm();
        scope_mask_.disarm(); // no cached mask may survive a lost native frame
        held_hud_.disarm(); // no cached first-eye mesh may survive a lost native frame
#endif
        if(closing_)return;
        try{
            const auto now=std::chrono::steady_clock::now();
            if(!resuming_||!install_.mark().alive()||!source_.installed_map(level_)||!renderer_.live()||
                !Device.b_is_Ready||Device.dwPrecacheFrame||!pInput||pInput->CurrentIR()!=this||
                Engine.Event.Peek("KERNEL:disconnect")||Engine.Event.Peek("KERNEL:quit")){
                join_trace::note(!resuming_||!install_.mark().alive()||!source_.installed_map(level_)?"guest: loaded map is no longer current":
                    !renderer_.live()||!Device.b_is_Ready||Device.dwPrecacheFrame?"guest: renderer is not ready":
                    !pInput||pInput->CurrentIR()!=this?"guest: another window or menu took the input":"guest: disconnect requested");
                close();return;}
            if(!source_.poll_link()){close(true);return;}
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
            const bool setup_expired=!motion_accepted_&&now>=deadline_;
#else
            const bool setup_expired=!accepted_&&now>=deadline_;
#endif
            if(setup_expired){
                bool lost=!source_.current_receipt()&&!source_.reservation_current();
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
                if(waiting_for_setup_challenge())lost=false;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
                if(accepted_&&!source_.socket->checkpoint_native_guest_receipt())lost=true;
#endif
                close(lost);return; // present current authority but no real setup is not transport loss
            }
            // Old in-flight signed pulses cannot create Completed while the
            // challenge is pending. No peer packet or elapsed local time
            // alone can reopen the native prepare path.
            const auto done=source_.current_receipt();
            if(!requested_){
                if(!done){
                    if(!source_.reservation_current()){(void)source_.retry_prior_load();close();}
                    return;
                }
                if(!source_.installed_receipt(*done)||!source_.installed_map(level_)){close();return;}
                if(!source_.socket->prepare_checkpoint_native_guest(*done,install_.mark(),true)){
                    close(!source_.current_receipt());return;
                }
                requested_=true;deadline_=now+std::chrono::seconds(30);
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
                hard_deadline_=now+checkpoint_transfer::native_request_timeout;
#endif
                Msg("OXRMP: fresh post-load authenticated receipt verified; checkpoint-native handoff requested");
            }else if(!done){
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
                // No ordinary proof is intentionally available while this
                // exact context reservation is resuming. Keep the actual
                // prepared frontend quarantined, with camera/input denied.
                if(waiting_for_setup_challenge())return;
#endif
                close(accepted_||continuation_armed_||bool(source_.prior_retry));return;
            }
            if(now>=assets_at_
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
                &&(!requested_||context_ready_)
#endif
            ){
                // No image reads or full content hash per frame. The actual
                // scene checked byte/readback under the loading reservation;
                // during this waiting stage periodically recheck the exact
                // descriptor and private directory custody only.
                if(!source_.mounted.current_serverless(&level_)||!source_.imported.isolated_from(RemotePending::saves())){close();return;}
                assets_at_=now+std::chrono::seconds(2);
            }
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
            const auto approved=source_.socket->checkpoint_native_guest_receipt();
            if(approved){
                if(approved->side()!=checkpoint_transfer::NativeSide::guest||!approved->live()||!install_.mark().same(approved->install_lifetime())||
                   !approved->link_lifetime().same(source_.reservation.link_lifetime())||!bootstrap::same(approved->offer(),source_.imported.offer())||
                   !remote_checkpoint::same_member(approved->member(),source_.imported.member())||
                   approved->digest()!=source_.imported.digest()||approved->content_digest()!=source_.imported.content_digest()){
                    close();return;
                }
                if(!accepted_){
                    if(!source_.installed_receipt(*done)||!source_.installed_map(level_)){
                        close();return;
                    }
                    accepted_=true;
                    Msg("OXRMP: exact authenticated remote native handoff receipt retained; gameplay bridge not admitted");
                }
            }else if(accepted_){close(true);return;}
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
            bool feedback_lost=false;
            if(!remote_movement_frame(approved,now,feedback_lost)){close(feedback_lost);return;}
            if(render_frame_!=Device.dwFrame){
                input_.suspend(false);
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                clear_journal(); // exact installed authority absent: no old journal or selection
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
                dialogue_.clear(); // no cached offer/keypress/speech during a lost native role source
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
                watch_.clear();
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
                inventory_actions_.update({},false);
#endif
                if(!renderer_.camera_ready(false)){close();return;}
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)
                // No rendering or input while exact movement authority is
                // skewed; retire scene rows immediately, even if the last
                // received host NPC census has not itself expired yet.
                if(motion_accepted_){
                    if(!persistent_.begin_scene_rows()){close();return;}
                    camera_scene_.withdraw_remote_scene();
                    if(!persistent_.publish_scene_rows({})){close();return;}
                }
#endif
            }
#endif
#endif
        }catch(...){close();}
    }
    void OnRender()override{
        if(closing_||!renderer_.live())return;
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
        if(motion_accepted_&&render_frame_==Device.dwFrame){
            {
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
                cop_surge_av::Display::RenderScope surge_render(remote_surge_av_);
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
                remote_held_hud::Scope held_graph(movement_allowed()&&input_.held_hud_presentation(held_hud_.signed_locomotion())?held_hud_.image():std::optional<remote_held_hud::Image>{});
#endif
                GEnv.Render->BeforeWorldRender();GEnv.Render->Calculate();GEnv.Render->Render();GEnv.Render->AfterWorldRender();
                if(!renderer_.finish_render()){
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
                    if(held_graph.armed())std::abort(); // cannot destroy graph references before actual native drain
#endif
                    close();return;
                }
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
                held_graph.drained();
#endif
            }
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
            // Stock fixed-scope presentation replaces the ordinary in-game
            // indicators only for this exact freshly prepared rendered frame.
            if(scope_mask_.draw(input_.precision_held()))return;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
            if(journal_.visible()){journal_.draw();UI().RenderFont();return;}
#endif
            [[maybe_unused]] bool vitals_drawn=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
            vitals_drawn=vital_hud_.draw(movement_allowed());
            (void)quick_hud_.draw(movement_allowed());
#endif
            if(auto* font=UI().Font().pFontLetterica18Russian){
                [[maybe_unused]] bool minimap_drawn=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
                minimap_drawn=minimap_.draw(movement_allowed(),font);
#endif
                const float hud_top=minimap_drawn?float(Device.dwHeight)*.32f+8.f:25.f;
                const auto old=font->GetColor();font->SetColor(0xffe6d9ba);
                const auto ru=observer_action_display::russian();
                const auto label=journal_view::tr(ru,"Remote movement | game controls | ESC: menu",
                    u8"Удалённое движение | управление игры | ESC: меню");
                const auto bytes=journal_view::font_bytes(label,font->IsMultibyte(),ru);
                if(!minimap_drawn)font->Out(20,25,"%s",bytes.c_str());
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
                font->Out(20.f,hud_top+50.f,"%s",weather_status_.c_str());
                if(!surge_status_.empty())font->Out(20.f,hud_top+70.f,"%s",surge_status_.c_str());
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)
                if(!minimap_drawn)camera_scene_.draw_census_status(font);
                camera_scene_.draw_npc_name(font);
#else
                font->Out(20,115,"%s","HOST NPC CENSUS: UNAVAILABLE");
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
                if(load_vote_){
                    using Phase=remote_native_load_vote::Phase;using Choice=remote_native_load_vote::Choice;
                    const auto text=load_vote_->phase==Phase::voting&&load_vote_->local==Choice::pending?
                        journal_view::tr(ru,"COMMON LOAD: F6 agree / F7 refuse",u8"ОБЩАЯ ЗАГРУЗКА: F6 согласен / F7 отказ"):
                        load_vote_->phase==Phase::unanimous?journal_view::tr(ru,"COMMON LOAD: all agreed",u8"ОБЩАЯ ЗАГРУЗКА: все согласились"):
                        load_vote_->phase==Phase::declined||load_vote_->phase==Phase::cancelled?
                        journal_view::tr(ru,"COMMON LOAD: cancelled",u8"ОБЩАЯ ЗАГРУЗКА: отменено"):
                        journal_view::tr(ru,"COMMON LOAD: waiting for others",u8"ОБЩАЯ ЗАГРУЗКА: ожидаем остальных");
                    const auto label=journal_view::font_bytes(text,font->IsMultibyte(),ru);
                    const auto* map=remote_native_load_vote::stock_map(load_vote_->target.level);
                    const auto destination=map&&std::string_view(map)=="zaton"?journal_view::tr(ru,"Zaton",u8"Затон"):
                        map&&std::string_view(map)=="jupiter"?journal_view::tr(ru,"Jupiter",u8"Юпитер"):
                        map&&std::string_view(map)=="jupiter_underground"?journal_view::tr(ru,"Pripyat-1 Underpass",u8"Путепровод «Припять-1»"):
                        map&&std::string_view(map)=="labx8"?journal_view::tr(ru,"Laboratory X8",u8"Лаборатория X8"):
                        map&&std::string_view(map)=="pripyat"?journal_view::tr(ru,"Pripyat",u8"Припять"):journal_view::tr(ru,"Unknown",u8"Неизвестно");
                    const auto map_label=journal_view::font_bytes(destination,font->IsMultibyte(),ru);
                    font->SetColor(0xffffd78b);font->Out(20.f,hud_top+130.f,"%s | %s | %u/%u",label.c_str(),map_label.c_str(),unsigned(load_vote_->accepted),unsigned(load_vote_->required));
                }
                if(sleep_vote_){
                    using Vote=native_party_sleep::Vote;
                    const auto text=sleep_vote_->vote==Vote::pending?journal_view::tr(ru,"SHARED SLEEP: F6 agree / F7 refuse",u8"ОБЩИЙ СОН: F6 согласен / F7 отказ"):
                        sleep_vote_->vote==Vote::consented?journal_view::tr(ru,"SHARED SLEEP: waiting for host",u8"ОБЩИЙ СОН: ждём хоста"):
                        sleep_vote_->vote==Vote::executing?journal_view::tr(ru,"SHARED SLEEP: in progress",u8"ОБЩИЙ СОН: выполняется"):
                        sleep_vote_->vote==Vote::committed?journal_view::tr(ru,"SHARED SLEEP: completed",u8"ОБЩИЙ СОН: завершён"):
                        journal_view::tr(ru,"SHARED SLEEP: cancelled",u8"ОБЩИЙ СОН: отменён");
                    const auto label=journal_view::font_bytes(text,font->IsMultibyte(),ru);
                    font->SetColor(0xffffd78b);font->Out(20.f,hud_top+(load_vote_?150.f:130.f),"%s | %u h",label.c_str(),unsigned(sleep_vote_->hours));
                }
#endif
                font->SetColor(old);
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
                if(!bag_visible()){
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                float journal_top=hud_top+125.f;
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
                if(load_vote_||sleep_vote_)journal_top=hud_top+(load_vote_&&sleep_vote_?175.f:155.f);
#endif
                [[maybe_unused]] const auto journal_bottom=journal_.draw(journal_top,1u); // compact current objective + J hint
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
                managed_dialogue_display::draw(dialogue_,watch_.joined());
                if(!dialogue_.active())watch_.draw(font,ru);
#else
                managed_dialogue_display::draw(dialogue_);
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
                if(true
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
                   &&!dialogue_.active()
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
                   &&!watch_.joined()
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
                   &&!inventory_actions_.box_visible()
#endif
                   &&!minimap_drawn)managed_party_radar::draw(font,party_radar_,vitals_drawn?std::max(78.f,float(Device.dwHeight)*.20f):78.f);
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
                if(inventory_actions_.box_visible())remote_bag_display::draw_box_menu(inventory_actions_,font);
                else
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                managed_action_display::draw(inventory_actions_,font,journal_bottom,true);
#else
                managed_action_display::draw(inventory_actions_,font,hud_top+114.f,true);
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
                }
                bag_page_.draw(font);
#endif
                UI().RenderFont();
            }
            return;
        }
#endif
        // This is a waiting panel, not a local freecam/spectator. Do not send
        // input wishes or run CLevel::OnRender / stock actor or camera tasks.
        const bool old=psDeviceFlags.test(rsClearBB);psDeviceFlags.set(rsClearBB,true);Device.Clear();psDeviceFlags.set(rsClearBB,old);
        if(auto* font=UI().Font().pFontLetterica18Russian){
            const auto ru=observer_action_display::russian();
            const auto label=
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
                motion_bound_?journal_view::tr(ru,"Waiting for fresh host movement. ESC: menu",u8"Ожидаем свежую синхронизацию движения. ESC: меню"):
                stage_>=3?journal_view::tr(ru,"Native character prepared; waiting for host role. ESC: menu",u8"Персонаж подготовлен; ожидаем роль хоста. ESC: меню"):
#endif
                accepted_?journal_view::tr(ru,"Map and handoff verified; gameplay not connected. ESC: menu",
                u8"Карта и передача подтверждены; игра ещё не подключена. ESC: меню"):
                requested_?journal_view::tr(ru,"Map verified; waiting for host handoff. ESC: menu",u8"Карта проверена; ожидаем подтверждение хоста. ESC: меню"):
                journal_view::tr(ru,"Map loaded; rechecking secure host link. ESC: menu",u8"Карта загружена; проверяем защищённое соединение. ESC: меню");
            const auto bytes=journal_view::font_bytes(label,font->IsMultibyte(),ru);
            const auto old_color=font->GetColor();font->SetColor(0xffe6d9ba);font->Out(20,25,"%s",bytes.c_str());font->SetColor(old_color);UI().RenderFont();
        }
    }
    void IR_OnKeyboardPress(int key)override{
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(box_press(key))return;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(bag_press(key))return;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        if(journal_press(key))return;
#endif
        if(key==SDL_SCANCODE_ESCAPE){
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)&&defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
            if(watch_.joined()){watch_.leave();return;}
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
            if(!closing_&&motion_accepted_&&input_active_&&persistent_.motion_receipt()&&dialogue_.active()){
                dialogue_.key(9,true,managed_dialogue_display::input_frame());return;
            }
#endif
            cancel_remote_rejoin();close();return;
        }
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
        if(!closing_)keyboard(key,true);
#endif
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
    void IR_OnKeyboardRelease(int key)override{
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(inventory_actions_.release_quick(key))return;
#endif
        if(movement_keys_.release(key,input_))return;
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(inventory_actions_.box_visible()){
            if(key>=SDL_SCANCODE_1&&key<=SDL_SCANCODE_9)inventory_actions_.box_choose(unsigned(key-SDL_SCANCODE_1),false);
            else if(key==SDL_SCANCODE_0)inventory_actions_.box_choose(9,false);
            else if(key==SDL_SCANCODE_MINUS)inventory_actions_.box_choose(10,false);
            return;
        }
#endif
        keyboard(key,false);
    }
    void IR_OnMouseMove(int x,int y)override{
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(inventory_actions_.box_visible())return;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(bag_visible()){bag_page_.move(x,y);return;}
#endif
        if(movement_allowed())input_.mouse(x,y);}
    void IR_OnActivate()override{input_active_=true;input_.focus(movement_allowed());}
    void IR_OnDeactivate()override{input_active_=false;input_.focus(false);movement_keys_.clear();
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        load_vote_intent_.reset();sleep_vote_intent_.reset();vote_yes_down_=vote_no_down_=false;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        dialogue_.blur();
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        watch_.leave();
#endif
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        inventory_actions_.focus(false);
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        bag_page_.close();
#endif
        IInputReceiver::IR_OnDeactivate();}
    void IR_OnMousePress(int key)override{
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(inventory_actions_.box_visible())return;
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
        if(bag_visible()){bag_page_.mouse(key);return;} // a gift click is never a gameplay/PM input edge
#endif
        if(key==MOUSE_2&&movement_allowed())input_.key(ManagedViewInput::precision,true);
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(key==MOUSE_1){
            if(closing_||!motion_accepted_||!input_active_||!persistent_.motion_receipt()
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
                ||dialogue_.active()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
                ||journal_.visible()
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_BAG_PRESENT)
                ||bag_visible()
#endif
               )inventory_actions_.update({},false);
            inventory_actions_.trigger(true); // physical edge only, no held replay
        }
#endif
    }
    void IR_OnMouseRelease(int key)override{
        if(key==MOUSE_2)input_.key(ManagedViewInput::precision,false);
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        if(key==MOUSE_1)inventory_actions_.trigger(false);
#endif
    }
#endif
    void clear()noexcept{
        install_.retire();source_.reservation_owner.retire();if(g_bRendering)std::abort();
        if(registered_){Device.seqFrame.Remove(this);Device.seqRender.Remove(this);registered_=false;}
        if(captured_){if(pInput)IR_Release();captured_=false;}
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
#if defined(OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_PARTY_VISUAL_PRESENT)
        minimap_.clear();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        scope_mask_.clear();
        quick_hud_.clear();vital_hud_.clear();
#endif
        input_.focus(false);persistent_.retire();
#if defined(OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT)
        journal_.clear();
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_DIALOGUE_PRESENT)
        dialogue_.clear();
#if defined(OXRMP_CHECKPOINT_DIALOGUE_WATCH_PRESENT)
        watch_.clear();
#endif
#endif
        if(grab_saved_){if(pInput)pInput->GrabInput(old_grab_);grab_saved_=false;}
#endif
        if(acquired_&&!renderer_.finish_render())std::abort();
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)&&defined(OXRMP_CHECKPOINT_NATIVE_MOTION_PRESENT)
#if defined(OXRMP_CHECKPOINT_NATIVE_WEATHER_PRESENT)
        remote_ambient_.clear();
        remote_surge_av_.clear(); // actual level sound scene and renderer still owned
        environment_render::release(remote_weather_); // renderer drained, before environment teardown
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_INVENTORY_PRESENT)
        held_hud_.clear(); // renderer drained, native visual resources still live
#endif
        camera_scene_.clear();persistent_.clear(); // renderer drained; actor first, Game then private world
#endif
        source_.socket.reset(); // exact authenticated link retired before map destruction
        if(acquired_){renderer_.clear();acquired_=false;}
        if(g_pGamePersistent)g_pGamePersistent->ShowLoadingScreen(false);
    }
};
std::unique_ptr<RemoteScene> remote_scene;
