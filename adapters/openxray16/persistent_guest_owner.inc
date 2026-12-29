// Included inside the trusted static-surface native owner namespace. Exact
// actual CLevel, native Game and protected actual CActor/body survive frames,
// but the host remains the pending typed authority: NEVER stock gameplay
// Ready, local simulation, story actor or stock native packets.
class PersistentFrontend;
thread_local PersistentFrontend* persistent_frontend_owner=nullptr;
class PersistentFrontend final {
public:
    using Scope=guest_actor::binding::Scope;
    using View=native_guest_actor::GameView;
    struct Receipt {Scope actor;View game;std::optional<native_solved_body::Frame> solved;};
private:
    CLevel& level_;
    lifetime::Owner scene_;
    lifetime::Mark remote_scene_;
    const bool remote_{};
    lifetime::Mark scene_mark()const noexcept{return remote_?remote_scene_:scene_.mark();}
    guest_game::binding::Fence fence_;
    std::unique_ptr<guest_actor::Prepared> actor_;
    std::unique_ptr<guest_game::Prepared> game_;
    std::unique_ptr<guest_world::Lease> world_;
    lifetime::Mark actor_birth_,game_birth_,socket_birth_;
    const bool managed_requested_;
    std::optional<native_guest_role::Frame> managed_role_;
    std::optional<native_solved_body::Frame> last_solved_;
    Clock::time_point solved_at_{};
    std::optional<guest_game::Seed> seed_;
    std::optional<native_guest_actor::View> last_host_;
    std::uint32_t last_game_sequence_{};
    std::optional<guest_actor::view_contract::CameraFrame> camera_;
    Clock::time_point wait_{};
    bool active_{},closed_{},scene_rows_dirty_{},managed_current_{},solved_current_{};
    std::optional<Receipt> receipt(Pending& p,std::uint64_t grant){
        std::optional<Receipt> out;
        if(!p.link||!p.link->visit_native_game(grant,[&](const bootstrap::Offer& offer,const party_profile::World& world,
             const std::string& name,const personal::Binding& member,const lifetime::Mark& link,
             const native_guest_actor::View& host,const View& game){
            const native_guest_role::LocalSource own{scene_mark(),actor_birth_,game_birth_,socket_birth_};
            const auto body=managed_requested_&&own.alive()?p.link->solved_body_view(grant,own,member,host,game):std::nullopt;
            out=Receipt{Scope{offer,world,name,member,link,scene_mark(),&level_,grant,host},game,body};
        }))return {};
        if(!out||!out->actor.host.id||out->game.clock.paused||!guest_game::binding::capture(out->actor,out->game)||
           !map_matches(level_,p)||!p.world.current(out->actor.world,&level_))return {};
        return out;
    }
    bool refresh(Receipt& checked,bool withdrawn,Clock::time_point now){
        if(!seed_||!actor_||!game_||!world_||!world_->held()||
           !fence_.refresh(checked.actor,checked.game,actor_birth_,game_birth_)||
           !game_->refresh_frontend(*seed_,checked.game.clock))return false;
        last_game_sequence_=checked.game.sequence;
        if(withdrawn)return false;
        if(checked.solved){
            if(!actor_->refresh_solved_pose(checked.actor.host,*checked.solved))return false;
            if(!last_solved_||checked.solved->sequence>last_solved_->sequence)solved_at_=now;
            last_solved_=checked.solved;solved_current_=true;
        }else if(last_solved_){
            // OV1/OV2 and OV8 may arrive separately. Hold the last genuinely
            // installed solved pose, no standing fallback or predicted path.
            // Never refresh this deadline using a repeated/other stream.
            managed_current_=false;solved_current_=false;return now>=solved_at_&&now-solved_at_<std::chrono::milliseconds(750);
        }else if(!actor_->refresh_registered_pose(checked.actor.host))return false;
        camera_=actor_->camera_frame(checked.actor.host);
        if(!camera_)return false;
        last_host_=checked.actor.host;return true;
    }
    bool reject()noexcept{retire();return false;}
public:
    explicit PersistentFrontend(CLevel& level):level_(level),managed_requested_(native_managed_requested()){}
    PersistentFrontend(CLevel& level,lifetime::Mark install):level_(level),remote_scene_(install),remote_(true),managed_requested_(true){}
    PersistentFrontend(const PersistentFrontend&)=delete;
    ~PersistentFrontend(){clear();}
    bool active()const noexcept{return active_;}
    bool managed()const noexcept{return bool(managed_role_)&&managed_current_&&!closed_;}
    bool solved()const noexcept{return bool(last_solved_)&&!closed_;}
    std::optional<native_guest_role::LocalSource> dialogue_source()const noexcept{
        const native_guest_role::LocalSource owner{scene_mark(),actor_birth_,game_birth_,socket_birth_};
        return managed()&&context(&level_)&&owner.alive()?std::optional<native_guest_role::LocalSource>(owner):std::nullopt;
    }
    std::optional<ManagedViewInput::Receipt> motion_receipt()const noexcept{
        return managed()&&solved_current_&&last_solved_&&last_host_&&context(&level_)?
            std::optional<ManagedViewInput::Receipt>{{*last_host_,*managed_role_}}:std::nullopt;
    }
    // A combat HUD can only display the actual currently installed body
    // image. Cached OV1 or an unacknowledged role is not a health sample.
    std::optional<std::uint16_t> verified_health(Clock::time_point now)const noexcept{
        if(!motion_receipt()||!last_host_||!last_solved_||!last_solved_->sample||
           !native_solved_body::valid(*last_solved_)||!(last_solved_->sample->body==last_host_->body)||
           solved_at_==Clock::time_point{}||now<solved_at_||now-solved_at_>=std::chrono::milliseconds(750))return {};
        const auto hp=last_solved_->sample->body.health;
        return hp&&hp<=1000?std::optional<std::uint16_t>(hp):std::nullopt;
    }
    std::optional<std::uint32_t> verified_psy(Clock::time_point now)const noexcept{
        // Reuse the exact current installed body, owner/ACK and source
        // deadline already required for health; zero psyche is a known value.
        if(!verified_health(now)||!last_solved_->psyche_protocol||!last_solved_->sample->psy_health_bits)return {};
        return last_solved_->sample->psy_health_bits;
    }
    companion_input::Move neutral_observer_wish()const noexcept{
        return last_host_?companion_input::Move{0,0,last_host_->body.yaw,last_host_->pitch}:companion_input::Move{};
    }
    // A modal heartbeat stops all motion. It must not also tell a player
    // crouching behind cover to stand (or switch to the low crouch box).
    // Only the current installed+acknowledged body may supply its posture.
    std::optional<native_guest_motion::Wish> stationary_managed_wish(Clock::time_point now)const noexcept{
        if(!verified_health(now))return {};
        const auto& sample=*last_solved_->sample;
        const auto pace=sample.stance==native_solved_body::Stance::crouch?
            native_guest_motion::Pace::run:native_guest_motion::Pace::walk;
        return native_guest_motion::Wish{{0,0,sample.body.yaw,sample.pitch},pace,
            sample.stance!=native_solved_body::Stance::standing,false,false};
    }
    bool send_motion(Pending& p,std::uint64_t grant,const native_guest_motion::Wish& wish){
        const auto own=dialogue_source();
        return own&&motion_receipt()&&p.link&&p.link->send_managed_motion(grant,*own,*managed_role_,*last_solved_,wish);
    }
    bool managed_frame(Pending& p,std::uint64_t grant){
        if(remote_||managed_requested_!=native_managed_requested())return reject();
        if(!managed_requested_)return true;
        managed_current_=false;
        if(!context(&level_)||!p.link)return reject();
        const native_guest_role::LocalSource own{scene_mark(),actor_birth_,game_birth_,socket_birth_};
        if(!own.alive()||!p.link->request_native_role(grant,own))return reject();
        const auto role=p.link->native_role_view(grant,own);
        if(!role)return managed_role_?reject():context(&level_); // no grant on older/quarantined-only hosts
        if(!context(&level_)||!last_host_||!(role->scope.identity==native_guest_actor::game_identity(*last_host_)))return reject();
        // Ticket polling may have received a newer actor/clock after our local
        // body and Game commit. Wait for the next exact native update before
        // acknowledging that role sequence; never ACK merely decoded state.
        if(last_solved_&&role->solved.role!=last_solved_->solved.role)return reject();
        if(!last_solved_||!solved_current_||role->scope.actor_sequence>last_host_->sequence||role->scope.game_sequence>last_game_sequence_||
           role->solved.step>last_solved_->solved.step)return true;
        if(managed_role_&&(!native_guest_role::follows(managed_role_->scope,role->scope)||role->solved.role!=managed_role_->solved.role||
            role->solved.step<managed_role_->solved.step||role->sequence<managed_role_->sequence))return reject();
        const auto ack=p.link->acknowledge_native_role(grant,own,*role);
        if(ack==Ticket::NativeAckProgress::lost)return reject();
        if(ack==Ticket::NativeAckProgress::pending)return context(&level_); // managed_current_ stays false, no input/actions
        managed_role_=role;managed_current_=true;return context(&level_);
    }
    void release_managed(Pending& p)noexcept{try{if(managed_requested_&&p.link)p.link->release_native_role();}catch(...){/* weak owner retirement and socket close still fence the host */}}

    bool context(const CLevel* level)const noexcept{
        return active_&&!closed_&&persistent_frontend_owner==this&&level==&level_&&scene_mark().alive()&&
            seed_&&camera_&&last_host_&&actor_birth_.alive()&&game_birth_.alive()&&!fence_.retired()&&
            world_&&world_->held()&&game_&&game_->attached_current(*seed_)&&actor_&&actor_->registered();
    }
    std::optional<guest_actor::view_contract::CameraFrame> camera()const noexcept{
        return context(&level_)?camera_:std::nullopt;
    }
    bool begin_scene_rows()noexcept{
        if(!context(&level_))return false;
        scene_rows_dirty_=true;return true;
    }
    bool publish_scene_rows(const std::vector<const ISpatial*>& rows)noexcept{
        // The Scene has just changed its exact owned rows. The old normal
        // tree image is intentionally stale at this sole publication seam.
        // Native body proof validates all other still-held resources and
        // the complete newly supplied actual local normal row set.
        return active_&&!closed_&&world_&&scene_rows_dirty_&&world_->publish_scene_rows(rows)&&context(&level_);
    }
    bool frame(Pending& p,std::uint64_t grant,PairingPhase phase,Clock::time_point now){
        try{
            if(remote_||closed_||!native_persistent_requested()||!level_.OXRMP_PreparedGuestFrontend()||!grant||
               !p.link||!p.link->native_actor_capable()||phase==PairingPhase::disabled||phase==PairingPhase::revoked||
               (!active_&&!cold(level_))||(active_&&!context(&level_)))return reject();
            if(phase!=PairingPhase::paired){if(!actor_&&wait_==Clock::time_point{})return true;return reject();}
            if(wait_==Clock::time_point{})wait_=now+std::chrono::seconds(5);
            if(!p.link->request_native_game(grant)){if(!actor_&&now<wait_)return true;return reject();}
            auto checked=receipt(p,grant);if(!checked){if(!actor_&&now<wait_)return true;return reject();}
            const native_guest_role::LocalSource own{scene_mark(),actor_birth_,game_birth_,socket_birth_};
            return install_or_refresh(std::move(checked),[&]{return receipt(p,grant);},
                managed_requested_&&p.link->solved_body_withdrawn(own),now);
        }catch(...){return reject();}
    }
private:
    // The existing matched native player is the sole resource factory and
    // inverse for both same-PC and authenticated remote routes. A reader
    // must revalidate its own exact live offer/map/link on EACH call.
    template<class Read>
    bool install_or_refresh(std::optional<Receipt> checked,Read&& read,bool withdrawn,Clock::time_point now){
        const char* failure="! OXRMP: prepared native frontend refused: receipt";
        const auto refuse=[&](){if(remote_&&!active_)Msg(failure);return reject();};
        try{
            if(!checked||withdrawn)return refuse();
            if(active_)return refresh(*checked,withdrawn,now)&&context(&level_) ? true:reject();
            failure="! OXRMP: prepared native frontend refused: original-game-clock-seed";
            auto seed=guest_game::binding::capture(checked->actor,checked->game);if(!seed||seed->clock.paused||!seed->actor)return refuse();
            failure="! OXRMP: prepared native frontend refused: actor-game-allocation";
            auto candidate=guest_actor::Prepared::allocate();auto context_resource=guest_game::Prepared::allocate(*seed);
            if(!candidate||!context_resource)return refuse();
            failure="! OXRMP: prepared native frontend refused: resource-birth-and-lease";
            const auto birth=candidate->witness(),game_birth=context_resource->witness(*seed);
            auto checked_again=read();
            if(!birth||!game_birth||!checked_again||!candidate->matches(*birth)||!context_resource->matches(*seed)||
               !fence_.begin(checked->actor,checked->game,*birth,*game_birth)||
               !fence_.refresh(checked_again->actor,checked_again->game,*birth,*game_birth))return refuse();
            actor_=std::move(candidate);game_=std::move(context_resource);seed_=*seed;actor_birth_=*birth;game_birth_=*game_birth;socket_birth_=checked_again->actor.socket;
            failure="! OXRMP: prepared native frontend refused: native-physics-controller";
            if(!actor_->prepare_physics(*game_,*seed_)||!actor_->physics_prepared())return refuse();
            failure="! OXRMP: prepared native frontend refused: refreshed-actor-game-receipt";
            auto fresh=read();
            if(!fresh||!actor_->matches(actor_birth_)||!game_->matches(*seed_)||!fence_.refresh(fresh->actor,fresh->game,actor_birth_,game_birth_))return refuse();
            failure="! OXRMP: prepared native frontend refused: serverless-ode-world";
            auto world=std::make_unique<guest_world::Lease>(level_,fresh->actor,actor_birth_,game_birth_);
            if(!world->open())return refuse();
            world_=std::move(world);
            failure="! OXRMP: prepared native frontend refused: current-native-context";
            auto current=read();
            if(!current||!fence_.refresh(current->actor,current->game,actor_birth_,game_birth_))return refuse();
            failure="! OXRMP: prepared native frontend refused: protected-body";
            if(!world_->hold_body(*actor_,*seed_,current->actor))return refuse();
            failure="! OXRMP: prepared native frontend refused: native-netid-row";
            if(!actor_->register_body(current->actor.host))return refuse();
            failure="! OXRMP: prepared native frontend refused: local-game-attachment";
            if(!game_->attach_frontend(level_,*actor_,*seed_,current->game.clock))return refuse();
            // The owned Game and actor are now actual native objects on this
            // CLevel, still NOT connected/Ready. Reconfirm exact live host
            // owner, update only typed confirmed pose and clock, no local step.
            failure="! OXRMP: prepared native frontend refused: installed-clock-pose";
            auto installed=read();
            if(!installed||!fence_.refresh(installed->actor,installed->game,actor_birth_,game_birth_)||
               !game_->refresh_frontend(*seed_,installed->game.clock)||!actor_->refresh_registered_pose(installed->actor.host))return refuse();
            failure="! OXRMP: prepared native frontend refused: actor-view-model";
            if(!actor_->open_view(true))return refuse();
            camera_=actor_->camera_frame(installed->actor.host);last_host_=installed->actor.host;last_game_sequence_=installed->game.sequence;
            // Publish exact local resource ownership only after model/camera,
            // protected native row and attached Game can be checked together.
            failure="! OXRMP: prepared native frontend refused: local-view-publication";
            if(!camera_||persistent_frontend_owner)return refuse();
            active_=true;persistent_frontend_owner=this;
            if(!context(&level_)){if(remote_)Msg("! OXRMP: prepared native frontend refused: owned-context-readback");return reject();}
            Msg("OXRMP: persistent exact local guest Game/CActor/native body and camera held; quarantine, no Ready");
            return true;
        }catch(...){return refuse();}
    }
public:
#if defined(OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT)
    // Remote actor/Game witnesses come from the separate authenticated
    // canonical live Offer on the actual installed static-map socket. The
    // private checkpoint import does not itself construct a player.
    template<class Read>
    bool remote_frame(Read&& read,Clock::time_point now){
        try{
            if(!remote_||closed_||!scene_mark().alive()||!level_.OXRMP_PreparedGuestFrontend()||
               (!active_&&!cold(level_))||(active_&&!context(&level_)))return reject();
            auto checked=read();
            if(!checked){ // Wait bounded by the outer authenticated owner.
                if(!active_)return true;
                managed_current_=false;solved_current_=false;
                return context(&level_)&&(solved_at_==Clock::time_point{}||
                    (now>=solved_at_&&now-solved_at_<std::chrono::milliseconds(750)));
            }
            return install_or_refresh(std::move(checked),read,false,now);
        }catch(...){return reject();}
    }
    std::optional<native_guest_role::LocalSource> remote_source()const noexcept{
        const native_guest_role::LocalSource own{scene_mark(),actor_birth_,game_birth_,socket_birth_};
        return remote_&&context(&level_)&&own.alive()?std::optional<native_guest_role::LocalSource>(own):std::nullopt;
    }
    bool remote_matches_context(const Receipt& exact)const noexcept{
        return remote_source()&&last_host_&&camera_&&last_game_sequence_==exact.game.sequence&&
            last_host_->sequence==exact.actor.host.sequence&&native_guest_actor::same_identity(*last_host_,exact.actor.host)&&
            last_host_->grant==exact.actor.host.grant&&last_host_->body==exact.actor.host.body&&last_host_->pitch==exact.actor.host.pitch;
    }
    // A grant can be acknowledged only after the actual local CActor/Game
    // and solved native body have been refreshed/read back through the
    // shared install routine. The first ACK alone NEVER arms motion.
    void remote_suspend()noexcept{if(remote_)managed_current_=false;}
    bool remote_exact_feedback(const native_guest_role::Frame& role,const native_solved_body::Frame& body)const noexcept{
        return remote_source()&&last_host_&&last_solved_&&solved_current_&&
            remote_native_motion::valid({role,body})&&
            role.scope.identity==native_guest_actor::game_identity(*last_host_)&&
            role.scope.actor_sequence==last_host_->sequence&&role.scope.game_sequence==last_game_sequence_&&
            last_solved_->sequence==body.sequence&&last_solved_->solved==body.solved&&
            native_guest_motion::exact_scope(last_solved_->scope,body.scope)&&
            last_solved_->sample==body.sample&&last_solved_->psyche_protocol==body.psyche_protocol&&
            (!managed_role_||(native_guest_role::follows(managed_role_->scope,role.scope)&&
                role.sequence>=managed_role_->sequence&&role.solved.role==managed_role_->solved.role&&role.solved.step>=managed_role_->solved.step));
    }
    bool remote_acknowledged(const native_guest_role::Frame& role,const native_solved_body::Frame& body)noexcept{
        if(!remote_exact_feedback(role,body))return false;
        managed_role_=role;managed_current_=true;
        return context(&level_);
    }
#endif
    void retire()noexcept{
        closed_=true;managed_current_=false;solved_current_=false;camera_.reset();last_host_.reset();managed_role_.reset();last_solved_.reset();solved_at_={};last_game_sequence_=0;
        fence_.retire();scene_.retire();
        if(actor_)actor_->invalidate();
        if(game_)game_->invalidate();
    }
    void clear()noexcept{
        retire();
        if(persistent_frontend_owner==this)persistent_frontend_owner=nullptr;
        active_=false;
        // The enclosing Viewer has already stopped/drained renderer work
        // and removed its own spatial rows before the actual owner inverse.
        if(scene_rows_dirty_){if(!world_||!world_->retire_scene_rows())std::abort();scene_rows_dirty_=false;}
        if(actor_)actor_->clear();
        actor_.reset();
        if(game_)game_->clear(); // actor native row/body and view gone before Game detaches
        game_.reset();
        if(world_&&!world_->close())std::abort();
        world_.reset();seed_.reset();actor_birth_={};game_birth_={};socket_birth_={};
    }
    const char* text()const noexcept{if(managed())return "OXRMP: HOST MOVEMENT ROLE  |  SHIFT: RUN  CTRL: CROUCH  SPACE: JUMP";
        if(active_&&!closed_&&managed_requested_)return "OXRMP: WAITING FOR ACTUAL HOST ROLE PROOF";
        return active_&&!closed_?"OXRMP: NATIVE GUEST OWNER (QUARANTINE, NO READY)":
        "OXRMP: WAITING FOR EXACT PAIRED NATIVE OWNER/CLOCK (TEST)";}
};
