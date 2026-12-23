#pragma once
#include "remote_scene_evidence.hpp"
#include "oxrmp/endpoint.hpp"
#include "Level.h"
#include "game_cl_base.h"
#include "ai_space.h"
#include "clsid_game.h"

namespace oxrmp::remote_tick {
// An explicit *single synchronous object tick*, not a global enable. No game
// code constructs this scope today; in particular pending diagnostic guests
// cannot create a stock scene/birth. Evidence never grants a write or spawn.
// A future caller must arrange an initialized NET queue and drain pre-existing
// stock planner jobs before starting any witnessed remote ticks.
class Scope final {
    inline static thread_local Scope* top_=nullptr;
    Endpoint& endpoint_;
    remote_scene::Evidence evidence_;
    bootstrap::Token ticket_;
    registry_origin::Bound key_;
    const IGameObject* target_;
    Scope* saved_{};
    bool matches(const IGameObject& obj)const noexcept{
        if(target_!=&obj||!g_pGameLevel||!g_ai_space||!obj.Remote()||obj.Local()||obj.getDestroy()||
            !obj.getReady()||key_.origin.kind!=AgentKind::stalker||key_.origin.class_id!=CLSID_AI_STALKER)return false;
        auto& l=Level();
        if(l.Server||!l.game||l.IsDemoPlayStarted()||!l.IsClient()||l.game->Type()!=eGameIDSingle||
            ai().get_alife()||l.Objects.net_Find(obj.ID())!=&obj||l.CurrentEntity()==&obj||l.CurrentViewEntity()==&obj)return false;
        // Exact per-peer OFFER, immutable origin, local slot + registration
        // birth, pending scene owner and current scene object are revalidated
        // by the independent lifetime witness, not inferred from this address.
        return remote_scene::matches(evidence_,endpoint_,ticket_,key_,obj);
    }
    friend bool suppress(const IGameObject&)noexcept;
public:
    Scope(Endpoint& peer,remote_scene::Evidence proof,const bootstrap::Token& ticket,
          const registry_origin::Bound& bound,const IGameObject& target):
        endpoint_(peer),evidence_(std::move(proof)),ticket_(ticket),key_(bound),target_(&target),saved_(top_){top_=this;}
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    ~Scope(){top_=saved_;}
};
inline bool suppress(const IGameObject& obj)noexcept{return Scope::top_&&Scope::top_->matches(obj);}
}
