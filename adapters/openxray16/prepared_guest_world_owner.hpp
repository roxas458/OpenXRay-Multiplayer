#pragma once
#include "prepared_guest_world_order.hpp"
#include "prepared_guest_game_binding.hpp"
#include "xrPhysics/IPHWorld.h"
#include <thread>
extern ENGINE_API bool g_bRendering;
namespace oxrmp::guest_world {
// Actual stock Level/CFORM/List owner. Only a synchronous, explicit proof
// after exact OV2+actor/Game/controller preparation; no generic activation.
class Lease final {
    CLevel& level_;
    IGame_Persistent* persistent_;
    const CInifile* settings_;
    std::thread::id thread_=std::this_thread::get_id();
    lifetime::Mark socket_,scene_,actor_,game_;
    const bool bound_;
#if defined(OXRMP_PREPARED_GUEST_BODY)
    const guest_actor::binding::Scope exact_;
#endif
    u64 serial_{};
    bool retirement_owner()const noexcept{
        return thread_==std::this_thread::get_id()&&g_pGameLevel==&level_&&g_pGamePersistent==persistent_;
    }
    bool owner()const noexcept{return retirement_owner()&&pSettings==settings_;}
    bool context()const noexcept{
        return bound_&&owner()&&!g_bRendering&&persistent_&&settings_&&CallOfPripyatMode&&!ShadowOfChernobylMode&&!ClearSkyMode&&!GEnv.isDedicatedServer&&level_.pLevel&&
            !level_.Server&&!level_.game&&!level_.bReady&&!g_actor&&!(g_ai_space&&g_ai_space->get_alife())&&
            !level_.CurrentEntity()&&!level_.CurrentControlEntity()&&!level_.CurrentViewEntity()&&
            socket_.alive()&&scene_.alive()&&actor_.alive()&&game_.alive()&&!actor_.same(game_);
    }
public:
    Lease(CLevel& level,const guest_actor::binding::Scope& exact,const lifetime::Mark& actor,const lifetime::Mark& game):
        level_(level),persistent_(g_pGamePersistent),settings_(pSettings),socket_(exact.socket),scene_(exact.scene),actor_(actor),game_(game),
        bound_(exact.level_instance==&level&&guest_actor::binding::valid(exact)&&actor.alive()&&game.alive()&&
            !actor.same(game)&&!actor.same(exact.scene)&&!actor.same(exact.socket)&&!game.same(exact.scene)&&!game.same(exact.socket))
#if defined(OXRMP_PREPARED_GUEST_BODY)
        ,exact_(exact)
#endif
        {}
    Lease(const Lease&)=delete;Lease& operator=(const Lease&)=delete;
    ~Lease(){if(serial_)std::abort();} // explicit actor-first/world-last cleanup only
    bool open(){
        if(serial_||!context()||physics_world())return false;
        serial_=oxrmp_prepare_physics_world(&level_.ObjectSpace,&level_.Objects);
        return serial_!=0;
    }
    bool current()const noexcept{
        return serial_&&context()&&oxrmp_prepared_world_exact(serial_,&level_.ObjectSpace,&level_.Objects);
    }
#if defined(OXRMP_PREPARED_GUEST_BODY)
    template<class Verify>
    bool prove_body(guest_actor::Prepared& actor,const guest_game::Seed& seed,const guest_actor::binding::Scope& exact,Verify&& verify){
        if(!current()||!guest_actor::binding::valid(exact)||!guest_actor::binding::same_identity(exact_,exact)||
           exact.host.sequence<exact_.host.sequence||
           (exact.host.sequence==exact_.host.sequence&&(!(exact.host.body==exact_.host.body)||exact.host.pitch!=exact_.host.pitch)))return false;
        // Actual native body is held only inside this synchronous closure.
        return guest_world::prove_body([&]{return actor.open_body(serial_,level_.ObjectSpace,level_.Objects,actor_,game_,seed,exact.host);},
            [&]{return verify();},[&]{return actor.close_body();});
    }
#endif
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    bool hold_body(guest_actor::Prepared& actor,const guest_game::Seed& seed,const guest_actor::binding::Scope& exact){
        return current()&&level_.OXRMP_PreparedGuestFrontend()&&guest_actor::binding::valid(exact)&&guest_actor::binding::same_identity(exact_,exact)&&
            exact.host.sequence>=exact_.host.sequence&&
            (exact.host.sequence!=exact_.host.sequence||(exact.host.body==exact_.host.body&&exact.host.pitch==exact_.host.pitch))&&
            actor.open_body(serial_,level_.ObjectSpace,level_.Objects,actor_,game_,seed,exact.host);
    }
    bool held()const noexcept{
        // The private Actor's actual body_snapshot checks exact native world
        // serial, geometry, registration and physics row. No generic step.
        return serial_&&bound_&&owner()&&!g_bRendering&&persistent_&&settings_&&physics_world()&&level_.OXRMP_PreparedGuestFrontend()&&
            level_.pLevel&&!level_.Server&&!level_.bReady&&!g_actor&&!(g_ai_space&&g_ai_space->get_alife())&&
            !level_.CurrentEntity()&&!level_.CurrentControlEntity()&&!level_.CurrentViewEntity()&&
            socket_.alive()&&scene_.alive()&&actor_.alive()&&game_.alive();
    }
    bool publish_scene_rows(const std::vector<const ISpatial*>& rows)noexcept{
        return held()&&oxrmp_publish_prepared_scene_rows(serial_,&level_.ObjectSpace,&level_.Objects,rows.data(),rows.size());
    }
    bool retire_scene_rows()noexcept{
        return serial_&&retirement_owner()&&oxrmp_retire_prepared_scene_rows(serial_,&level_.ObjectSpace,&level_.Objects);
    }
#endif
    bool close()noexcept{
        if(!serial_||!retirement_owner()||!oxrmp_destroy_prepared_world(serial_,&level_.ObjectSpace,&level_.Objects))return false;
        serial_=0;return true;
    }
};
}
