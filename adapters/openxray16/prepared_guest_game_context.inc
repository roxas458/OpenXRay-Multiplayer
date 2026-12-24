// Compiled only by the explicit full matched source patch, in game_cl_single.cpp.
// No host/guest networking, stock factory, Level::game or gameplay callback.
#include "prepared_guest_game_context.hpp"
#include "Level.h"
#include "Actor.h"
#include "xrEngine/defines.h"
#include "xrPhysics/IPHWorld.h"
#include <cstdlib>
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
#include "prepared_guest_actor.hpp"
#endif
extern ENGINE_API bool g_bRendering;
namespace oxrmp::guest_game {
static_assert(GAME_PHASE_INPROGRESS==running_campaign_phase,"Audit pinned CoP phase");
namespace {
bool isolated()noexcept {
    if(!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode||GEnv.isDedicatedServer||!g_pGamePersistent||!pSettings||
       g_actor||g_bRendering||(g_ai_space&&g_ai_space->get_alife())||physics_world())return false;
    if(!g_pGameLevel)return true; // constructor fixture alone, not loaded-scene evidence
    const auto* l=dynamic_cast<const CLevel*>(g_pGameLevel);
    return l&&!l->bReady&&!l->Server&&!l->game&&!l->CurrentControlEntity()&&!l->CurrentEntity()&&!l->CurrentViewEntity()&&l->Objects.o_count()==0;
}
[[noreturn]] void forbidden()noexcept{std::abort();}
}
class Prepared::Dormant final:public game_cl_Single {
    ClockSample clock_;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    bool attached_{};
    u32 phase_started_{};
#endif
public:
    explicit Dormant(const Seed& s):game_cl_Single(s),clock_(s.clock){}
    // A real local phase-start tick must be projected only during actual
    // admission. Do not copy host boot time or return elapsed as StartTime.
    u32 StartTime()const override{
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
        if(attached_)return phase_started_;
#endif
        forbidden();
    }
    const ClockSample& captured_clock()const noexcept{return clock_;}
    ALife::_TIME_ID GetStartGameTime()override{return clock_.campaign_start_ms;}
    ALife::_TIME_ID GetGameTime()override{return clock_.game_ms;}
    float GetGameTimeFactor()override{return clock_.game_factor;}
    ALife::_TIME_ID GetEnvironmentGameTime()override{return clock_.environment_ms;}
    float GetEnvironmentGameTimeFactor()override{return clock_.environment_factor;}
    // A real later remote client must consume typed host samples, not run the
    // inherited local clock, stock ALife fallback or native Game messages.
    void SetGameTimeFactor(float)override{forbidden();}
    void SetGameTimeFactor(ALife::_TIME_ID,float)override{forbidden();}
    void SetEnvironmentGameTimeFactor(float)override{forbidden();}
    void SetEnvironmentGameTimeFactor(ALife::_TIME_ID,float)override{forbidden();}
    void net_import_state(NET_Packet&)override{forbidden();}
    void net_import_update(NET_Packet&)override{forbidden();}
    void net_import_GameTime(NET_Packet&)override{forbidden();}
    void net_signal(NET_Packet&)override{forbidden();}
    void OnConnected()override{forbidden();}
    void OnSwitchPhase(u32,u32)override{forbidden();}
    void TranslateGameMessage(u32,NET_Packet&)override{forbidden();}
    void OnSpawn(IGameObject*)override{forbidden();}
    void OnDestroy(IGameObject*)override{forbidden();}
    CUIGameCustom* createGameUI()override{return nullptr;}
    void SetGameUI(CUIGameCustom* ui)override{if(ui)forbidden();}
    bool OnKeyboardPress(int)override{return true;}
    bool OnKeyboardRelease(int)override{return true;}
    bool shedule_Needed()override{return false;}
    void shedule_Update(u32)override{forbidden();}
    void SendPickUpEvent(u16,u16)override{forbidden();}
    bool common() noexcept {
        return shedule.oxrmp_prepared_game&&local_player&&!m_game_ui_custom&&!m_WeaponUsageStatistic&&players.empty()&&
            Type()==eGameIDSingle&&Phase()==GAME_PHASE_INPROGRESS&&!local_player->testFlag(GAME_PLAYER_FLAG_READY)&&
            !local_player->testFlag(GAME_PLAYER_FLAG_LOCAL)&&local_player->IsSkip()&&local_player->m_account.profile_id()==0&&
            !local_player->m_account.is_online()&&local_player->pItemList.empty()&&local_player->money_for_round==0
#ifndef MASTER_GOLD
            && !Engine.Sheduler.Registered(this)
#endif
            ;
    }
    bool intact() noexcept {
        return common()&&local_player->GameID==UINT16_MAX&&local_svdpnid.value()==0
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
            &&!attached_
#endif
            ;
    }
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    bool bind_frontend(const Seed& seed,const ClockSample& clock,u32 now){
        if(!intact()||!valid(seed)||!seed.actor||clock.paused||clock.difficulty!=seed.clock.difficulty||
           !native_guest_actor::follows(seed.clock,clock))return false;
        local_player->GameID=seed.actor;local_svdpnid.set(seed.client);
        clock_=clock;phase_started_=now-clock.phase_elapsed_ms;attached_=true;
        return current_frontend(seed);
    }
    bool current_frontend(const Seed& seed)noexcept{
        return attached_&&common()&&local_player->GameID==seed.actor&&local_svdpnid.value()==seed.client&&
            clock_.difficulty==seed.clock.difficulty&&!clock_.paused&&native_guest_actor::follows(seed.clock,clock_);
    }
    bool refresh_frontend(const Seed& seed,const ClockSample& clock,u32 now){
        if(!current_frontend(seed)||clock.paused||clock.difficulty!=seed.clock.difficulty||!native_guest_actor::follows(clock_,clock))return false;
        clock_=clock;phase_started_=now-clock.phase_elapsed_ms;return current_frontend(seed);
    }
    bool unbind_frontend(const Seed& seed)noexcept{
        if(!attached_||!common()||local_player->GameID!=seed.actor||local_svdpnid.value()!=seed.client)return false;
        local_player->GameID=UINT16_MAX;local_svdpnid.set(0);attached_=false;phase_started_=0;
        return intact();
    }
#endif
};
Prepared::Prepared(const Seed& s):game_(new Dormant(s)),persistent_(g_pGamePersistent),level_(g_pGameLevel),settings_(pSettings),seed_(s){}
Prepared::~Prepared(){clear();}
std::unique_ptr<Prepared> Prepared::allocate(const Seed& seed){
    if(!valid(seed)||!isolated())return {};
    auto out=std::unique_ptr<Prepared>(new Prepared(seed));
    if(!out->observe())return {};
    return out;
}
std::optional<Prepared::Observation> Prepared::observe()const noexcept{
    if(thread_!=std::this_thread::get_id()||fenced_||!game_)return {};
    if(!isolated()||persistent_!=g_pGamePersistent||level_!=g_pGameLevel||settings_!=pSettings||!game_->intact()){
        retire();return {};
    }
    auto& native=*game_;
    IGameState& game=native;
    Observation result{native.local_player->GameID,native.local_svdpnid.value(),
        {game.GetStartGameTime(),game.GetGameTime(),game.GetEnvironmentGameTime(),game.GetGameTimeFactor(),game.GetEnvironmentGameTimeFactor(),
            native.captured_clock().phase_elapsed_ms,game.Round(),game.Phase(),static_cast<std::uint8_t>(game.Type()),
            native.captured_clock().difficulty,native.captured_clock().paused}};
    if(result.local_actor!=UINT16_MAX||result.local_client||!(result.clock==seed_.clock)){retire();return {};}
    return result;
}
bool Prepared::matches(const Seed& seed)const noexcept {
    if(thread_!=std::this_thread::get_id())return false;
    if(!(seed==seed_)){retire();return false;}
    return observe().has_value();
}
std::optional<lifetime::Mark> Prepared::witness(const Seed& seed)const noexcept {
    if(!matches(seed))return {};
    return life_.mark();
}
void Prepared::clear()noexcept{
    retire();
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    if(attached_level_&&!detach_frontend())std::abort();
#endif
    game_.reset();
}
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
bool Prepared::attach_frontend(CLevel& level,guest_actor::Prepared& actor,const Seed& seed,const ClockSample& clock){
    if(attached_level_||!game_||fenced_||thread_!=std::this_thread::get_id()||!(seed==seed_)||!life_.mark().alive()||
       persistent_!=g_pGamePersistent||settings_!=pSettings||level_!=&level||g_pGameLevel!=&level||
       !level.OXRMP_PreparedGuestFrontend()||!level.pLevel||level.Server||level.game||level.bReady||g_bRendering||g_actor||
       (g_ai_space&&g_ai_space->get_alife())||level.CurrentEntity()||level.CurrentControlEntity()||level.CurrentViewEntity()||
       actor.level_!=&level||!actor.body_||actor.registered_id_!=seed.actor||actor.attached_game_||!actor.game_.same(life_.mark())||!actor.registered())return false;
    if(!game_->bind_frontend(seed,clock,level.timeServer()))return false;
    attached_level_=&level;level.game=game_.get();actor.attached_game_=game_.get();
    if(attached_current(seed)&&actor.registered())return true;
    actor.attached_game_=nullptr;if(!detach_frontend())std::abort();return false;
}
bool Prepared::attached_current(const Seed& seed)const noexcept{
    return attached_level_&&game_&&!fenced_&&thread_==std::this_thread::get_id()&&(seed==seed_)&&life_.mark().alive()&&
        persistent_==g_pGamePersistent&&settings_==pSettings&&level_==attached_level_&&g_pGameLevel==attached_level_&&
        attached_level_->OXRMP_PreparedGuestFrontend()&&attached_level_->pLevel&&attached_level_->game==game_.get()&&
        !attached_level_->Server&&!attached_level_->bReady&&!g_actor&&!g_bRendering&&!(g_ai_space&&g_ai_space->get_alife())&&
        !attached_level_->CurrentEntity()&&!attached_level_->CurrentControlEntity()&&!attached_level_->CurrentViewEntity()&&game_->current_frontend(seed);
}
bool Prepared::refresh_frontend(const Seed& seed,const ClockSample& clock){
    return attached_current(seed)&&game_->refresh_frontend(seed,clock,attached_level_->timeServer());
}
bool Prepared::detach_frontend()noexcept{
    // Release only the exact real attached Game, even after its weak owner
    // mark expired. The protected native actor/body has been removed first.
    if(!attached_level_)return true;
    if(!game_||thread_!=std::this_thread::get_id()||g_pGamePersistent!=persistent_||g_pGameLevel!=attached_level_||
       attached_level_->game!=game_.get()||!attached_level_->Objects.OXRMP_EmptyRegistration()||
       attached_level_->CurrentControlEntity()||attached_level_->CurrentEntity()||attached_level_->CurrentViewEntity()||g_actor)return false;
    if(!game_->unbind_frontend(seed_))return false;
    attached_level_->game=nullptr;attached_level_=nullptr;return true;
}
#endif
}
