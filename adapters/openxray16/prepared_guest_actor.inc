// Compiled in Actor.cpp with private constructor access; no stock factory,
// ObjectList, server, ALife, generic spawn/import, or actor installation.
#include "prepared_guest_actor.hpp"
#include "xrEngine/defines.h"
#include "xrPhysics/IPHWorld.h"
#include <cstdlib>
#include <cmath>
#include <string_view>
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "prepared_guest_view_native.hpp"
#endif
extern ENGINE_API bool g_bRendering;
namespace oxrmp::guest_actor {
namespace {
bool isolated() noexcept {
    if(!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||GEnv.isDedicatedServer||!g_pGamePersistent||!pSettings||g_actor||g_bRendering||
       (g_ai_space&&g_ai_space->get_alife())||physics_world())return false;
    if(!g_pGameLevel)return true; // resource-only native test, not scene verification
    const auto* l=dynamic_cast<const CLevel*>(g_pGameLevel);
    return l&&!l->bReady&&!l->Server&&!l->game&&!l->CurrentControlEntity()&&!l->CurrentEntity()&&
           !l->CurrentViewEntity()&&l->Objects.o_count()==0;
}
const char* value(const char* section,const char* key){
    return pSettings->line_exist(section,key)?pSettings->r_string(section,key):nullptr;
}
const char* whitespace(const char* p){
    while(*p==' '||*p=='\t'||*p=='\r'||*p=='\n')++p;
    return p;
}
bool numbers(const char* p,unsigned count,float* first=nullptr){
    if(!p||!count)return false;
    for(unsigned i=0;i<count;++i){
        char* end=nullptr;const float n=std::strtof(p,&end);
        if(end==p||!std::isfinite(n))return false;
        if(!i&&first)*first=n;
        p=whitespace(end);
        if(i+1<count){if(*p!=',')return false;p=whitespace(p+1);}
    }
    return !*p;
}
bool count(const char* p,unsigned min,unsigned max){
    if(!p)return false;
    p=whitespace(p);
    if(*p=='+')++p;
    if(*p<'0'||*p>'9')return false;
    unsigned n=0;
    while(*p>='0'&&*p<='9'){
        n=n*10u+unsigned(*p++-'0');
        if(n>max)return false;
    }
    return n>=min&&!*whitespace(p);
}
bool boolean(const char* p){
    if(!p)return false;
    for(auto* expected:{"on","off","yes","no","true","false","1","0"})
        if(!xr_stricmp(p,expected))return true;
    return false;
}
bool group(const char* p){
    // Empty groups are valid in stock _GetItemCount. Each nonempty token
    // must fit inventory_quickswitch's original string256 _GetItem buffer.
    if(!p)return true;
    std::string_view rest(p);
    if(rest.size()>16384)return false;
    for(;;){
        const auto comma=rest.find(',');
        if(rest.substr(0,comma).size()>255)return false;
        if(comma==std::string_view::npos)return true;
        rest.remove_prefix(comma+1);
    }
}
bool config() {
    // All settings read by the detached stock constructor. Reject malformed
    // local values before pinned sscanf/atoi/VERIFY, never read peer strings.
    constexpr auto* camera="actor_firsteye_cam";
    if(!numbers(value(camera,"rot_speed"),3)||!numbers(value(camera,"lim_yaw"),2)||
       !numbers(value(camera,"lim_pitch"),2))return false;
    float weight=0;
    if(!numbers(value("inventory","max_weight"),1,&weight)||weight<=0.f)return false;
    for(auto* key:{"slots_count","slots"})
        if(pSettings->line_exist("inventory",key)&&!count(value("inventory",key),1,64))return false;
    if(pSettings->line_exist("inventory","max_belt")&&!count(value("inventory","max_belt"),0,64))return false;
    for(unsigned i=1;i<=65;++i){
        const auto persisted="slot_persistent_"+std::to_string(i);
        if(!pSettings->line_exist("inventory",persisted.c_str()))break;
        if(i>64||!boolean(value("inventory",persisted.c_str())))return false;
        const auto active="slot_active_"+std::to_string(i);
        if(pSettings->line_exist("inventory",active.c_str())&&!boolean(value("inventory",active.c_str())))return false;
    }
    for(auto* key:{"pistols","shotgun","assault","sniper_rifles","heavy_weapons"})
        if(!pSettings->line_exist("deathmatch_team0",key)||!group(value("deathmatch_team0",key)))return false;
    return true;
}
}
Prepared::Prepared():persistent_(g_pGamePersistent),level_(g_pGameLevel),settings_(pSettings){}
Prepared::~Prepared(){clear();}
std::unique_ptr<Prepared> Prepared::allocate(){
    if(!isolated()||!config())return {};
    auto result=std::unique_ptr<Prepared>(new Prepared);
    // Private constructor excludes the DEBUG renderer callback, actor-memory
    // vision_client scheduler and global PSP flag, but constructs the genuine
    // stock actor bases, inventory and native first-eye camera.
    result->actor_=new CActor(true);
    auto& a=*result->actor_;
    a.CLS_ID=CLSID_OBJECT_ACTOR;
    a.setID(UINT16_MAX); // no native host owner identity until typed admission
    // Qualified call: initializes CActorCondition through virtual factory,
    // but does not allocate/activate CActor physics support or world objects.
    if(a.CEntity::_construct()!=static_cast<IFactoryObject*>(&a))return {};
    result->condition_=&a.conditions();result->camera_=a.cam_FirstEye();
    if(!result->unregistered())return {};
    return result;
}
bool Prepared::unregistered()const noexcept{
    if(thread_!=std::this_thread::get_id()||!actor_||!birth_.mark().alive())return false;
    if(!isolated()||persistent_!=g_pGamePersistent||level_!=g_pGameLevel||settings_!=pSettings){birth_.retire();return false;}
    auto& a=*actor_;
    auto* cam=a.cam_FirstEye();
    const bool intact=a.cast_actor()==&a&&a.GetClassId()==CLSID_OBJECT_ACTOR&&a.ID()==UINT16_MAX&&a.story_id()==UINT32_MAX&&
           !a.getReady()&&!a.is_spawned()&&!a.Local()&&!a.processing_enabled()&&!a.getDestroy()&&!a.getEnabled()&&
           !a.getVisible()&&!a.H_Parent()&&!a.Visual()&&!a.physics_shell()&&
#if defined(OXRMP_PREPARED_GUEST_PHYSICS)
           (physics_?physics_intact():(!a.character_physics_support()&&!a.m_phSoundPlayer))&&
#else
           !physics_&&!a.character_physics_support()&&!a.m_phSoundPlayer&&
#endif
           !a.spatial.node_ptr&&a.spatial.space==&persistent_->SpatialSpace&&
           !a.m_memory&&condition_==&a.conditions()&&cam&&camera_==cam&&a.cam_Active()==cam&&cam->GetOwner()==static_cast<IGameObject*>(&a)&&
           a.inventory().m_all.empty()&&a.GetfHealth()==1.f
#ifndef MASTER_GOLD
           &&!Engine.Sheduler.Registered(&a)
#endif
           ;
    if(!intact)birth_.retire();
    return intact;
}
std::optional<Prepared::Witness> Prepared::witness()const noexcept{
    if(!unregistered())return {};
    return birth_.mark();
}
bool Prepared::matches(const Witness& proof)const noexcept{
    return unregistered()&&birth_.mark().same(proof);
}
void Prepared::clear()noexcept{
    // This candidate never reached net_Spawn: ONLY C++ destruction is legal.
    // Stock net_Destroy asserts and touches Level/game/scheduler, so never call.
    invalidate();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    if(!close_view()||!close_registration())std::abort();
#endif
#if defined(OXRMP_PREPARED_GUEST_BODY)
    if(body_&&!close_body())std::abort();
    physics_seed_.reset();
#endif
    delete actor_;
    actor_=nullptr;condition_=nullptr;camera_=nullptr;game_={};physics_=false;
}
}

#if defined(OXRMP_PREPARED_GUEST_PHYSICS)
#include "prepared_guest_physics.inc"
#if defined(OXRMP_PREPARED_GUEST_BODY)
#include "prepared_guest_body_owner.inc"
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "persistent_guest_actor_native.inc"
#endif
#endif
#else
namespace oxrmp::guest_actor {
bool Prepared::prepare_physics(const guest_game::Prepared&,const guest_game::Seed&){return false;}
bool Prepared::physics_prepared()const noexcept{return false;}
}
#endif
