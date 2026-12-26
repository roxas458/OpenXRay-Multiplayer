// Included inside the trusted static-surface native owner namespace. Exact
// actual CLevel, native Game and protected actual CActor/body survive frames,
// but the host remains the pending typed authority: NEVER stock gameplay
// Ready, local simulation, story actor or stock native packets.
class PersistentFrontend;
thread_local PersistentFrontend* persistent_frontend_owner=nullptr;
class PersistentFrontend final {
    using Scope=guest_actor::binding::Scope;
    using View=native_guest_actor::GameView;
    struct Receipt {Scope actor;View game;std::optional<native_solved_body::Frame> solved;};
    CLevel& level_;
    lifetime::Owner scene_;
    guest_game::binding::Fence fence_;
    std::unique_ptr<guest_actor::Prepared> actor_;
    std::unique_ptr<guest_game::Prepared> game_;
    std::unique_ptr<guest_world::Lease> world_;
    lifetime::Mark actor_birth_,game_birth_,socket_birth_;
    const bool managed_requested_=native_managed_requested();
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
            const native_guest_role::LocalSource own{scene_.mark(),actor_birth_,game_birth_,socket_birth_};
            const auto body=managed_requested_&&own.alive()?p.link->solved_body_view(grant,own,member,host,game):std::nullopt;
            out=Receipt{Scope{offer,world,name,member,link,scene_.mark(),&level_,grant,host},game,body};
        }))return {};
        if(!out||!out->actor.host.id||out->game.clock.paused||!guest_game::binding::capture(out->actor,out->game)||
           !map_matches(level_,p)||!p.world.current(out->actor.world,&level_))return {};
        return out;
    }
    bool refresh(Receipt& checked,Pending& p,Clock::time_point now){
        if(!seed_||!actor_||!game_||!world_||!world_->held()||
           !fence_.refresh(checked.actor,checked.game,actor_birth_,game_birth_)||
           !game_->refresh_frontend(*seed_,checked.game.clock))return false;
        last_game_sequence_=checked.game.sequence;
        const native_guest_role::LocalSource own{scene_.mark(),actor_birth_,game_birth_,socket_birth_};
        if(managed_requested_&&p.link->solved_body_withdrawn(own))return false;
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
    explicit PersistentFrontend(CLevel& level):level_(level){}
    PersistentFrontend(const PersistentFrontend&)=delete;
    ~PersistentFrontend(){clear();}
    bool active()const noexcept{return active_;}
    bool managed()const noexcept{return bool(managed_role_)&&managed_current_&&!closed_;}
    bool solved()const noexcept{return bool(last_solved_)&&!closed_;}
    std::optional<native_guest_role::LocalSource> dialogue_source()const noexcept{
        const native_guest_role::LocalSource owner{scene_.mark(),actor_birth_,game_birth_,socket_birth_};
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
    bool send_motion(Pending& p,std::uint64_t grant,const native_guest_motion::Wish& wish){
        const auto own=dialogue_source();
        return own&&motion_receipt()&&p.link&&p.link->send_managed_motion(grant,*own,*managed_role_,*last_solved_,wish);
    }
    bool managed_frame(Pending& p,std::uint64_t grant){
        if(managed_requested_!=native_managed_requested())return reject();
        if(!managed_requested_)return true;
        managed_current_=false;
        if(!context(&level_)||!p.link)return reject();
        const native_guest_role::LocalSource own{scene_.mark(),actor_birth_,game_birth_,socket_birth_};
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
        return active_&&!closed_&&persistent_frontend_owner==this&&level==&level_&&scene_.mark().alive()&&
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
            if(closed_||!native_persistent_requested()||!level_.OXRMP_PreparedGuestFrontend()||!grant||
               !p.link||!p.link->native_actor_capable()||phase==PairingPhase::disabled||phase==PairingPhase::revoked||
               (!active_&&!cold(level_))||(active_&&!context(&level_)))return reject();
            if(phase!=PairingPhase::paired){if(!actor_&&wait_==Clock::time_point{})return true;return reject();}
            if(wait_==Clock::time_point{})wait_=now+std::chrono::seconds(5);
            if(!p.link->request_native_game(grant)){if(!actor_&&now<wait_)return true;return reject();}
            auto checked=receipt(p,grant);if(!checked){if(!actor_&&now<wait_)return true;return reject();}
            if(active_)return refresh(*checked,p,now)&&context(&level_) ? true:reject();
            auto seed=guest_game::binding::capture(checked->actor,checked->game);if(!seed||seed->clock.paused||!seed->actor)return reject();
            auto candidate=guest_actor::Prepared::allocate();auto context_resource=guest_game::Prepared::allocate(*seed);
            if(!candidate||!context_resource)return reject();
            const auto birth=candidate->witness(),game_birth=context_resource->witness(*seed);
            auto checked_again=receipt(p,grant);
            if(!birth||!game_birth||!checked_again||!candidate->matches(*birth)||!context_resource->matches(*seed)||
               !fence_.begin(checked->actor,checked->game,*birth,*game_birth)||
               !fence_.refresh(checked_again->actor,checked_again->game,*birth,*game_birth))return reject();
            actor_=std::move(candidate);game_=std::move(context_resource);seed_=*seed;actor_birth_=*birth;game_birth_=*game_birth;socket_birth_=checked_again->actor.socket;
            if(!actor_->prepare_physics(*game_,*seed_)||!actor_->physics_prepared())return reject();
            auto fresh=receipt(p,grant);
            if(!fresh||!actor_->matches(actor_birth_)||!game_->matches(*seed_)||!fence_.refresh(fresh->actor,fresh->game,actor_birth_,game_birth_))return reject();
            auto world=std::make_unique<guest_world::Lease>(level_,fresh->actor,actor_birth_,game_birth_);
            if(!world->open())return reject();
            world_=std::move(world);
            auto current=receipt(p,grant);
            if(!current||!fence_.refresh(current->actor,current->game,actor_birth_,game_birth_)||
               !world_->hold_body(*actor_,*seed_,current->actor)||!actor_->register_body(current->actor.host)||
               !game_->attach_frontend(level_,*actor_,*seed_,current->game.clock))return reject();
            // The owned Game and actor are now actual native objects on this
            // CLevel, still NOT connected/Ready. Reconfirm exact live host
            // owner, update only typed confirmed pose and clock, no local step.
            auto installed=receipt(p,grant);
            if(!installed||!fence_.refresh(installed->actor,installed->game,actor_birth_,game_birth_)||
               !game_->refresh_frontend(*seed_,installed->game.clock)||!actor_->refresh_registered_pose(installed->actor.host)||
               !actor_->open_view(true))return reject();
            camera_=actor_->camera_frame(installed->actor.host);last_host_=installed->actor.host;last_game_sequence_=installed->game.sequence;
            // Publish exact local resource ownership only after model/camera,
            // protected native row and attached Game can be checked together.
            if(!camera_||persistent_frontend_owner)return reject();
            active_=true;persistent_frontend_owner=this;
            if(!context(&level_))return reject();
            Msg("OXRMP: persistent exact local guest Game/CActor/native body and camera held; quarantine, no Ready");
            return true;
        }catch(...){return reject();}
    }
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
