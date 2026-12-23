// Included exactly once from the original CGameObject TU, owner thread.
#include "remote_scene_request.hpp"
#include "remote_scene_hooks.hpp"
#include "remote_scene_book.hpp"
#include "detached_stalker.hpp"
#include "oxrmp/endpoint.hpp"
#include "xrEngine/IGame_Persistent.h"
#include "xrEngine/xr_object_list.h"
#include "Level.h"
#include "Actor.h"
#include "ai_space.h"
#include "game_type.h"
#include "ai/stalker/ai_stalker.h"
namespace oxrmp::remote_scene {
namespace detail {
inline Book& active_book(){static Book b;return b;}
inline bool guest_level(){
    return !GEnv.isDedicatedServer&&g_pGamePersistent&&g_pGameLevel&&Level().bReady&&IsGameTypeSingle()&&
         !Level().Server&&!psNET_direct_connect&&!Level().IsDemoPlay()&&g_ai_space&&!g_ai_space->get_alife();
}
inline bool frame(const Endpoint& peer,const bootstrap::Token& ticket,const registry_origin::Bound& k){
    const auto o=peer.dropin_offer(); const auto f=peer.entity_view();
    if(peer.is_ready()||peer.id()||!peer.dropin_snapshot_complete()||!o||!f||!k.scope.valid()||!registry_origin::valid(k.origin)||
       k.origin.kind!=AgentKind::stalker||k.origin.class_id!=CLSID_AI_STALKER||!entity_probe::valid(f->row)||
       !f->sequence||!(ticket==o->token)||!(ticket==f->token)||ticket.epoch!=k.scope.base.epoch||
       !bootstrap::valid_base(o->target,k.scope.base)||!(o->base==k.scope.base)||o->campaign!=k.scope.campaign)return false;
    const auto at=o->target.manifest.rfind(':');
    if(at==std::string::npos||o->target.manifest!=party_profile::manifest(k.scope.world,std::string_view(o->target.manifest).substr(at+1)))return false;
    const auto& a=k.origin;const auto& b=f->row;
    return a.server==b.entity&&a.ordinal==b.ordinal&&a.spawn==b.spawn&&a.class_id==b.class_id&&a.section==b.section;
}
inline bool current_level(const Scope& s){
    if(!guest_level()||&Level()!=s.level||&Level().Objects!=s.list)return false;
    const auto name=Level().name();
    if(!name.c_str()||campaign_level_id(std::string("openxray16:")+name.c_str())!=s.origin.scope.base.level)return false;
    const auto* graph=g_ai_space->get_game_graph();
    if(!graph)return false;
    const auto& g=graph->header().guid();
    return g.g[0]==s.origin.scope.world.graph[0]&&g.g[1]==s.origin.scope.world.graph[1];
}
inline bool genuine(const Scope& s,IGameObject* target){
    if(!target||target->ID()!=s.local||target==g_actor||target==Level().CurrentControlEntity()||
       target==Level().CurrentEntity()||target->H_Parent()||target->getDestroy()||
       !target->getReady()||target->Local()||!target->Remote()||target->story_id()!=UINT32_MAX||
       target->GetClassId()!=CLSID_AI_STALKER||!target->cNameSect().c_str()||s.origin.origin.section!=target->cNameSect().c_str())return false;
    auto* stalker=dynamic_cast<CAI_Stalker*>(target);return stalker&&target->cast_stalker()==stalker;
}
}
bool expect(const Endpoint& peer,const bootstrap::Token& ticket,const detached_stalker::Permit& p,const detached_stalker::Detached& model) noexcept {
    try{
        const auto* src=model.inspect(p.origin,p.revision);
        if(!src||src->ID!=UINT16_MAX||src->owner||src->m_bALifeControl||src->m_bDirectControl||src->m_bOnline||
           !src->s_name.c_str()||p.origin.origin.section!=src->s_name.c_str()||src->m_tClassID!=CLSID_AI_STALKER||
           p.revision!=p.origin.scope.base.generation||!(p.installed_world==p.origin.scope.world)||
           !detail::frame(peer,ticket,p.origin)||!detail::guest_level())return false;
        detail::Scope s{ticket,p.origin,&peer,&Level(),&Level().Objects,p.origin.origin.server,p.story_actor,p.guest_actor,peer.dropin_link_lifetime()};
        if(!s.valid()||!detail::current_level(s))return false;
        return detail::active_book().expect(s,static_cast<const CSE_Abstract*>(src),Level().Objects.net_Find(s.local),model.lifetime());
    }catch(...){return false;}
}
void created(CObjectList& l,const CSE_Abstract* e,IGameObject* o) noexcept {
    auto& b=detail::active_book();const auto* s=b.active();if(!s||s->list!=&l)return;
    try{
        if(!detail::current_level(*s)){b.fence();return;}
        if(!e||e->ID!=s->local)return;
        // An unrelated spawn into our reserved slot must not be adopted even if
        // all public fields match. Book checks the exact prepared CSE lifetime.
        const auto* se=dynamic_cast<const CSE_ALifeHumanStalker*>(e);
        if(!se||se->m_tClassID!=CLSID_AI_STALKER||!se->s_name.c_str()||s->origin.origin.section!=se->s_name.c_str()||
           se->owner||se->m_tSpawnID!=s->origin.origin.spawn||se->m_story_id!=UINT32_MAX||se->m_spawn_story_id!=UINT32_MAX||
           se->m_bALifeControl||se->m_bDirectControl||!se->children.empty()){b.fence();return;}
        if(e->ID_Parent!=UINT16_MAX||e->ID_Phantom!=UINT16_MAX||
           e->s_flags.is(M_SPAWN_OBJECT_LOCAL)||e->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||
           e->s_flags.is(M_SPAWN_OBJECT_PHANTOM)){b.fence();return;}
        b.created(&l,e,o,l.net_Find(s->local));
    }catch(...){b.fence();}
}
void before(CObjectList& l,const CSE_Abstract* e,IGameObject* o) noexcept{
    auto& b=detail::active_book();if(b.engaged()&&o)b.before(&l,o->ID(),e,o,l.net_Find(o->ID()));
}
void after(CObjectList& l,IGameObject* o) noexcept{
    auto& b=detail::active_book();if(b.engaged()&&o)b.after(&l,o->ID(),o,l.net_Find(o->ID()));
}
void completed(CObjectList& l,const CSE_Abstract* e,IGameObject* o) noexcept{
    auto& b=detail::active_book();const auto* s=b.active();if(!s||s->list!=&l||!e||e->ID!=s->local)return;
    try{
        auto* found=l.net_Find(s->local);
        b.completed(&l,e,o,found,detail::current_level(*s)&&o&&found==o&&detail::genuine(*s,found));
    }catch(...){b.fence();}
}
void unregistering(CObjectList& l,IGameObject* o) noexcept{
    auto& b=detail::active_book();if(b.engaged()&&o)b.unregistering(&l,o->ID(),o);
}
void cancel_source(const CSE_Abstract* e) noexcept {detail::active_book().cancel_source(e);}
void level_gone(const CLevel* l) noexcept {detail::active_book().level_gone(l);}
bool matches(const Evidence& proof,const Endpoint& peer,const bootstrap::Token& ticket,const registry_origin::Bound& k,const IGameObject& target) noexcept {
    auto& b=detail::active_book();const auto* s=b.active();
    if(!s||s->peer!=&peer||!(s->ticket==ticket)||!registry_origin::same_origin(s->origin,k))return false;
    try{
        if(!s->link.same(peer.dropin_link_lifetime())||!detail::frame(peer,ticket,k)||!detail::current_level(*s)){b.fence();return false;}
        auto* found=Level().Objects.net_Find(s->local);
        if(found!=&target)return false;
        return b.matches(proof,*s,&target,found,detail::genuine(*s,found));
    }catch(...){b.fence();return false;}
}
std::optional<Evidence> evidence(const Endpoint& peer,const bootstrap::Token& ticket,const registry_origin::Bound& k) noexcept {
    auto& b=detail::active_book();
    const auto* s=b.active();
    if(!s||s->peer!=&peer||!(s->ticket==ticket)||!registry_origin::same_origin(s->origin,k))return {};
    try{
        if(!detail::current_level(*s)){b.fence();return {};}
        auto e=b.evidence();const auto* target=Level().Objects.net_Find(s->local);
        if(!e||!target||!matches(*e,peer,ticket,k,*target))return {};
        return e;
    }catch(...){b.fence();return {};}
}

}
