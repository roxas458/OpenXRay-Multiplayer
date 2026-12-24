// Native Viewer owner helper. Included only with the explicit full-engine
// Game role; never attaches stock Game/HUD or activates an ODE body.
// An additional matched world fixture may prove one quiescent native solver.
class PreparedGameBinding final {
    using Scope=guest_actor::binding::Scope;
    using View=native_guest_actor::GameView;
    struct Receipt {Scope actor;View game;};
    const bool physics_=native_physics_requested();
#if defined(OXRMP_PREPARED_GUEST_WORLD)
    const bool world_=native_world_requested();
#if defined(OXRMP_PREPARED_GUEST_BODY)
    const bool body_=native_body_requested();
#endif
#endif
    guest_game::binding::Fence fence_;
    std::unique_ptr<guest_game::Prepared> resource_;
    Clock::time_point wait_{};
    std::uint32_t last_sequence_{};
    std::optional<Receipt> receipt(CLevel& level,Pending& p,const Scope& current){
        std::optional<Receipt> out;
        if(!p.link->visit_native_game(current.control_grant,[&](const bootstrap::Offer& offer,const party_profile::World& world,
            const std::string& name,const personal::Binding& member,const lifetime::Mark& link,
            const native_guest_actor::View& host,const View& game){
            out=Receipt{Scope{offer,world,name,member,link,current.scene,&level,current.control_grant,host},game};
        }))return {};
        if(!out||!guest_actor::binding::same_identity(current,out->actor)||out->actor.host.sequence<current.host.sequence||
           (out->actor.host.sequence==current.host.sequence&&(!(out->actor.host.body==current.host.body)||out->actor.host.pitch!=current.host.pitch))||
           !guest_game::binding::capture(out->actor,out->game)||(physics_&&out->game.clock.paused))return {};
        return out;
    }
    bool reject()noexcept{retire();return false;}
public:
    bool frame(CLevel& level,Pending& p,const Scope& current,guest_actor::Prepared& actor,Clock::time_point now){
        try{
            if(!native_game_requested()||physics_!=native_physics_requested()||fence_.retired()||!level_matches(level,p))return reject();
#if defined(OXRMP_PREPARED_GUEST_WORLD)
            if(world_!=native_world_requested())return reject();
#if defined(OXRMP_PREPARED_GUEST_BODY)
            if(body_!=native_body_requested())return reject();
#endif
#endif
            const auto birth=actor.witness();if(!birth)return reject();
            if(wait_==Clock::time_point{})wait_=now+std::chrono::seconds(5);
            if(!p.link->request_native_game(current.control_grant)){
                if(!resource_&&now<wait_)return true;
                return reject();
            }
            const auto checked=receipt(level,p,current);
            if(!checked){if(!resource_&&now<wait_)return true;return reject();}
            if(!level_matches(level,p)||((!resource_||last_sequence_!=checked->game.sequence)&&
               !p.world.current(checked->actor.world,&level)))return reject();
            if(!resource_){
                const auto seed=guest_game::binding::capture(checked->actor,checked->game);if(!seed)return reject();
                auto context=guest_game::Prepared::allocate(*seed);if(!context)return reject();
                // The native Game is a captured sample, not a local clock.
                // A fresher OV2 may advance while allocating, but must be the
                // very same native owner and monotonic campaign clock.
                const auto game_birth=context->witness(*seed);
                const auto fresh=receipt(level,p,current);
                if(!fresh||!game_birth||!context->matches(*seed)||!actor.matches(*birth)||!level_matches(level,p)||!p.world.current(fresh->actor.world,&level)||
                   !fence_.begin(checked->actor,checked->game,*birth,*game_birth)||!fence_.refresh(fresh->actor,fresh->game,*birth,*game_birth))return reject();
                // Retain the Game before extending the exact existing actor,
                // so a late withdrawal can revoke the Game witness immediately
                // and defer actor-first C++ cleanup to the Viewer owner.
                resource_=std::move(context);last_sequence_=fresh->game.sequence;
                if(physics_){
                    if(!actor.prepare_physics(*resource_,*seed))return reject();
                    const auto again=receipt(level,p,current);
                    if(!again||!actor.physics_prepared()||!actor.matches(*birth)||!level_matches(level,p)||!p.world.current(again->actor.world,&level)||
                       !fence_.refresh(again->actor,again->game,*birth,*game_birth))return reject();
                    last_sequence_=again->game.sequence;
#if defined(OXRMP_PREPARED_GUEST_WORLD)
                    if(world_){
                        // Actual exact local CFORM/material and owner proof,
                        // one synchronous solver check. No world stays active
                        // across a frame and no CActor body is ever created.
                        guest_world::Lease lease(level,again->actor,*birth,*game_birth);
                        const bool complete=guest_world::prove(lease,actor,*resource_,[&]{
                            const auto latest=receipt(level,p,current);
                            if(!native_world_requested()||!latest||!p.world.current(latest->actor.world,&level)||
                                !birth->alive()||!game_birth->alive()||!fence_.refresh(latest->actor,latest->game,*birth,*game_birth))return false;
#if defined(OXRMP_PREPARED_GUEST_BODY)
                            if(body_){
                                if(!native_body_requested())return false;
                                return lease.prove_body(actor,*seed,latest->actor,[&]{
                                    const auto still=receipt(level,p,current);
                                    return native_body_requested()&&still&&p.world.current(still->actor.world,&level)&&
                                        birth->alive()&&game_birth->alive()&&fence_.refresh(still->actor,still->game,*birth,*game_birth)&&
                                        actor.body_snapshot(still->actor.host).has_value();
                                });
                            }
#endif
                            return true;
                        });
#if defined(OXRMP_PREPARED_GUEST_BODY)
                        if(body_)Msg(complete?"OXRMP: exact host foot/orientation native actor body proof, body removed before actor/Game/world, no player":
                            "OXRMP: exact local native actor body proof refused or changed, no player");
                        else
#endif
                        Msg(complete?"OXRMP: exact loaded map native quiescent solver proof complete, actor/Game resources retired before world, no player":
                            "OXRMP: quiescent native solver proof refused or changed, no player");
                        return reject(); // close this explicit one-shot test to title
                    }
#endif
                }
                Msg("OXRMP: exact OV2 sampled native Game context prepared, no stock Game install or player");
            }else{
                const auto seed=fence_.captured();if(!seed)return reject();
                const auto game_birth=resource_->witness(*seed);
                if(!game_birth||(physics_&&!actor.physics_prepared())||!actor.matches(*birth)||
                   !fence_.refresh(checked->actor,checked->game,*birth,*game_birth))return reject();
                last_sequence_=checked->game.sequence;
            }
            return true;
        }catch(...){return reject();}
    }
    const char* text()const noexcept{
        if(fence_.retired())return "OXRMP: NATIVE GAME CLOCK FENCED (TEST)";
        if(!resource_)return "OXRMP: WAITING FOR EXACT HOST GAME CLOCK (TEST)";
        return physics_?"OXRMP: NATIVE GAME + CONTROLLER RESOURCES (NO BODY)":"OXRMP: NATIVE GAME SNAPSHOT RESOURCE (NOT PLAYER)";
    }
    void retire()noexcept{fence_.retire();if(resource_)resource_->invalidate();}
    // The calling actor owner must destroy the dependent actor first.
    void clear()noexcept{retire();resource_.reset();}
};
