#pragma once
#include "detached_stalker_observer.hpp"
#include "remote_scene_evidence.hpp"
#include "Level.h"
#include "ai_space.h"
#include "game_cl_base.h"
#include "ai/stalker/ai_stalker.h"

namespace oxrmp::remote_stalker {
// Result is always a reason NOT to dispatch; there is no success, packet,
// scene write, AI tick, health setter or game-ready handle in this interface.
enum class Block { no_client_world, no_source, missing_target, no_scene_lifetime, incompatible_updates };
constexpr Block stock_dispatch(){return Block::incompatible_updates;}

// Read-only engine-thread diagnostic. Checking a local slot/class/address is
// necessary, never sufficient to establish the client's scene birth. The
// standalone host checkpoint observation cannot grant a client object lifetime.
namespace detail {
template<class Proof> Block boundary(const Endpoint& peer,const Profile& local,const detached_stalker::Permit& p,const IGameObject* explicit_target,Proof&& proof){
    if(!g_pGameLevel)return Block::no_client_world;
    auto& l=Level();
    if(l.Server||!l.game||l.IsDemoPlayStarted()||!l.IsClient()||l.game->Type()!=eGameIDSingle||
        !g_ai_space||ai().get_alife())return Block::no_client_world;
    const auto& b=p.origin;const auto offer=peer.dropin_offer();const auto f=peer.entity_view();
    const auto split=local.manifest.rfind(':');
    if(peer.is_ready()||peer.id()||!peer.dropin_snapshot_complete()||!offer||!f||
        !(offer->token==f->token)||!b.scope.valid()||!registry_origin::valid(b.origin)||b.origin.kind!=AgentKind::stalker||
        p.revision!=b.scope.base.generation||!(p.installed_world==b.scope.world)||p.installed_level!=f->row.level||
        p.story_actor==UINT16_MAX||!p.level_node_count||f->row.node>=p.level_node_count||p.section!=b.origin.section||
        !bootstrap::valid_base(local,b.scope.base)||
        !(offer->base==b.scope.base)||offer->campaign!=b.scope.campaign||split==std::string::npos||
        party_profile::manifest(b.scope.world,std::string_view(local.manifest).substr(split+1))!=local.manifest||
        !bootstrap::compatible_world(offer->target,local)||offer->target.adapter!=local.adapter||
        !entity_probe::valid(f->row)||f->row.ordinal!=b.origin.ordinal||f->row.entity!=b.origin.server||
        f->row.class_id!=CLSID_AI_STALKER||f->row.class_id!=b.origin.class_id||
        f->row.spawn!=b.origin.spawn||f->row.section!=b.origin.section)return Block::no_source;
    const auto* graph=ai().get_game_graph();
    if(!graph||!graph->valid_vertex_id(f->row.graph)||graph->vertex(f->row.graph)->level_id()!=p.installed_level)return Block::no_source;
    const auto& guid=graph->header().guid();const auto& levels=graph->header().levels();const auto it=levels.find(p.installed_level);
    if(guid.g[0]!=b.scope.world.graph[0]||guid.g[1]!=b.scope.world.graph[1]||it==levels.end()||
        !it->second.name().size()||local.adapter!=std::string("openxray16:")+it->second.name().c_str())return Block::no_source;
    // A verified client object slot can differ from the host server ID.
    // The supplied reference belongs to this synchronous native observation.
    auto* entry=l.Objects.net_Find(explicit_target?explicit_target->ID():f->row.entity);
    if(explicit_target&&entry!=explicit_target)return Block::missing_target;
    auto* obj=entry?entry->cast_stalker():nullptr;
    if(!obj||!obj->Remote()||obj->Local()||obj->getDestroy()||!obj->getReady()||
        obj->story_id()!=UINT32_MAX||obj->GetClassId()!=CLSID_AI_STALKER||
        obj->ID()==p.story_actor||obj->ID()==p.guest_actor||
        static_cast<IGameObject*>(obj)==l.CurrentEntity()||static_cast<IGameObject*>(obj)==l.CurrentViewEntity()||
        !obj->cNameSect().c_str()||b.origin.section!=obj->cNameSect().c_str())return Block::missing_target;
    // The local CObjectList registration lifetime is not proven by a host save
    // ordinal, nor by pointer equality. No custom importer or stock dispatch.
    return proof(*obj,offer->token,b)?stock_dispatch():Block::no_scene_lifetime;
}
}
inline Block target_boundary(const Endpoint& peer,const Profile& local,const detached_stalker::Permit& p){
    return detail::boundary(peer,local,p,nullptr,[](const IGameObject&,const bootstrap::Token&,const registry_origin::Bound&){return false;});
}
// A genuine native lifetime merely refines the reason for refusal. Even
// with positive evidence the stock format is incompatible. No scene entry
// point is called or exposed.
inline Block target_boundary(const Endpoint& peer,const Profile& local,const detached_stalker::Permit& p,
                            const IGameObject& current,const remote_scene::Evidence& evidence){
    return detail::boundary(peer,local,p,&current,[&](const IGameObject& obj,const bootstrap::Token& t,const registry_origin::Bound& b){
        return remote_scene::matches(evidence,peer,t,b,obj);
    });
}
// Numeric preview uses stock interpolation off-scene. The explicit ratio is a
// display sample, NOT a fabricated host timestamp. Never append to an NPC's NET
// queue. Its stock lerp does not interpolate torso roll; do not advertise roll.
struct Point {float x,y,z,body_yaw,look_yaw,look_pitch;};
class Preview {
    detached_stalker::Observer observer_;
    std::optional<bootstrap::Token> token_;std::optional<registry_origin::Bound> origin_;
    std::uint32_t sequence_=0;
    using Key=CCustomMonster::net_update;
    std::optional<Key> older_,latest_;
    void clear(){token_.reset();origin_.reset();sequence_=0;older_.reset();latest_.reset();}
public:
    std::optional<Point> sample(const Endpoint& peer,const CGameGraph& graph,const Profile& local,
        const detached_stalker::Permit& p,float ratio){
        if(!std::isfinite(ratio)||ratio<0.f||ratio>1.f)return {};
        const auto frame=peer.entity_view();
        if(!frame){clear();return {};}
        if(!token_||!(*token_==frame->token)||!origin_||!registry_origin::same_origin(*origin_,p.origin))clear();
        std::optional<Point> out;
        const bool ok=observer_.visit(peer,graph,local,p,[&](const CSE_ALifeHumanStalker& n){
            if(std::abs(n.o_model)>PI_MUL_2||std::abs(n.o_torso.yaw)>PI_MUL_2||
                std::abs(n.o_torso.pitch)>PI_MUL_2)return;
            if(!latest_||sequence_!=frame->sequence){
                Key next;next.p_pos=n.o_Position;next.o_model=n.o_model;next.o_torso=n.o_torso;next.fHealth=n.get_health();
                older_=latest_.value_or(next);latest_=next;sequence_=frame->sequence;origin_=p.origin;token_=frame->token;
            }
            Key mixed;mixed.lerp(*older_,*latest_,ratio);
            out=Point{mixed.p_pos.x,mixed.p_pos.y,mixed.p_pos.z,mixed.o_model,mixed.o_torso.yaw,mixed.o_torso.pitch};
        });
        if(!ok||!out)clear();
        return out;
    }
};
}
