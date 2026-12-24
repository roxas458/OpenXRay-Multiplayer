// Included once in optional matched actor_communication.cpp. Never called by
// Prepared/observer admission; no stock story mutation or actor replacement.
#include "guest_story_native.hpp"
#include "campaign_world.hpp"
#include "alife_graph_registry.h"
#include "alife_object_registry.h"
namespace oxrmp::guest_story::native {
namespace {
Book& book(){static Book value;return value;}
bool registered(const Scope& s){
    if(!live(s)||!g_pGameLevel||s.scene!=&Level()||!Level().name().c_str()||
       s.profile.adapter!=std::string("openxray16:")+Level().name().c_str()||!Level().bReady||!Level().game)return false;
    auto* actor=smart_cast<CActor*>(Level().Objects.net_Find(s.native_actor));
    if(!actor||!actor->getReady()||actor->getDestroy()||!actor->g_Alive()||s.actor!=actor||s.object!=static_cast<CGameObject*>(actor)||
       actor->ID()!=s.native_actor)return false;
    auto* owner=smart_cast<CInventoryOwner*>(actor);
    if(!owner||s.info_owner!=owner||s.inventory!=&owner->inventory()||owner->inventory().GetOwner()!=owner)return false;
    if(s.role==Role::local_frontend){
        // Client's actual Game ID / local player, current control and view,
        // registered independent actor and inventory, never actor0 or ALife.
        auto& game=*Level().game;
        if(Level().Server||!g_ai_space||ai().get_alife()||g_actor!=actor||Level().CurrentControlEntity()!=actor||
           Level().CurrentViewEntity()!=actor||!game.local_player||game.local_player!=s.native_owner||
           game.local_svdpnid.value()!=s.native_client||game.local_player->GameID!=s.native_actor)return false;
        const auto player=game.players.find(game.local_svdpnid);
        return player!=game.players.end()&&player->second==game.local_player;
    }
    if(s.role!=Role::host_participant||!Level().Server||!g_ai_space||!g_actor||g_actor==actor||g_actor->ID()!=0||
       Level().CurrentControlEntity()!=g_actor||Level().Objects.net_Find(0)!=g_actor||g_actor->getDestroy()||!g_actor->getReady())return false;
    auto* sim=ai().get_alife();if(!sim||!(campaign_world::capture()==s.world))return false;
    auto& server=*Level().Server;auto* story=sim->graph().actor();auto* companion=dynamic_cast<CSE_ALifeCreatureActor*>(server.ID_to_entity(s.native_actor));
    if(!story||story->ID!=0||server.ID_to_entity(0)!=story||sim->objects().object(0,true)!=story||!story->owner||story->owner->owner!=story||
       server.ID_to_client(story->owner->ID)!=story->owner||!companion||typeid(*companion)!=typeid(CSE_ALifeCreatureActor)||
       companion==story||companion->ID!=s.native_actor||sim->objects().object(s.native_actor,true)||companion->m_bALifeControl||
       !companion->owner||companion->owner==story->owner||companion->owner!=s.native_owner||companion->owner->owner!=companion||
       companion->owner->ID.value()!=s.native_client||!companion->owner->flags.bConnected||
       server.ID_to_client(companion->owner->ID)!=companion->owner)return false;
    return true;
}
bool detached(const Scope& s){
    // Native lifetime owner must retire actor_fence AND clear stock registry,
    // view/control. A reused ID/address or uncleared global actor never thaws.
    if(s.actor_life.alive()||g_actor==s.actor)return false;
    if(!g_pGameLevel||s.scene!=&Level())return !s.scene_life.alive();
    if(smart_cast<CGameObject*>(Level().Objects.net_Find(s.native_actor))==s.object)return false;
    return smart_cast<CActor*>(Level().CurrentControlEntity())!=s.actor&&smart_cast<CActor*>(Level().CurrentViewEntity())!=s.actor;
}
}
std::optional<Book::Ticket> claim(Scope s,const Book::Witness& admission_current)noexcept{
    try{return book().install(std::move(s),[&](const Scope& exact){return registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return {};}
}
std::optional<Scope> verified_scope(const Book::Ticket& ticket,const Book::Witness& admission_current)noexcept{
    try{return book().verified(ticket,[&](const Scope& exact){return registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return {};}
}
bool enter(const Book::Ticket& ticket,const Book::Witness& admission_current)noexcept{
    try{return book().enter(ticket,[&](const Scope& exact){return registered(exact)&&admission_current&&admission_current(exact)&&registered(exact);});}catch(...){return false;}
}
void leave(const Book::Ticket& ticket)noexcept{book().leave(ticket);}
bool release(const Book::Ticket& ticket)noexcept{try{return book().release(ticket,&detached);}catch(...){return false;}}
bool active()noexcept{return book().active();}
bool blocked_object(const CGameObject* object)noexcept{return book().blocked_object(object);}
bool blocked_owner(const CInventoryOwner* owner)noexcept{return book().blocked_owner(owner);}
}
