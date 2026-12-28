#pragma once
#include "environment_view.hpp"
#include "shelter_native.hpp"
#include "Actor.h"
#include "runtime_api.hpp"
#include "environment_transport.hpp"
#include "cop_surge_presentation.hpp"
#include "private_route_hooks.hpp"
#include "environment_assets.hpp"
#include "native_zone_observation.hpp"
#include "ground_loot_transport.hpp"
#include "bridge.hpp"
#include "dialogue_hud.hpp"
#include "Level.h"
#include "xrEngine/IGame_Persistent.h"
namespace oxrmp::environment_native {
struct Session{std::uint64_t epoch=0,level=0,last=0,probed=0;std::uint32_t revision=0;std::optional<EnvironmentState> accepted;std::string announced;ShelterPhase shelter=ShelterPhase::none;};
inline Session& session(){static Session s;return s;}
inline void clear(){session()={};environment_view::clear();}
inline void update(){
    auto& cache=session();const auto epoch=native::connection_epoch(),level=native::campaign_level();
    if(!native::session_ready()||!level||!g_pGamePersistent){clear();return;}
    if(cache.epoch!=epoch||cache.level!=level){clear();cache.epoch=epoch;cache.level=level;}
    const bool party=native::shared_campaign()&&!runtime::campaign_actions_blocked();
    if(!native::is_host()){
        const auto s=native::environment();
        // The network lease can expire while the main thread is busy loading. Do not
        // prolong yesterday's host weather or shelter until a second render lease ends.
        if(!s){environment_view::clear();cache.announced.clear();cache.shelter=ShelterPhase::none;return;}
        if(!party)environment_view::hide_shelter();
        if(!environment_view::update(epoch,level,*s,party))return;
        const auto task=party?s->shelter.phase:ShelterPhase::none;
        if(task!=cache.shelter){
            if(task==ShelterPhase::target){
                const bool ru=dialogue_hud::russian();
                std::string notice=journal_view::tr(ru,"Host shelter objective: amber roof on map",u8"Укрытие по заданию хоста: жёлтый домик на карте");
                if(const auto* viewer=Level().CurrentEntity();viewer && viewer==g_actor){
                    const auto& p=viewer->Position();
                    if(auto meters=shelter_distance(s->shelter,p.x,p.y,p.z))
                        notice+=" ("+std::to_string(*meters)+journal_view::tr(ru," m)",u8" м)");
                }
                dialogue_hud::push(std::move(notice));
            }
            else if(task==ShelterPhase::unlocated)
                dialogue_hud::push(journal_view::tr(dialogue_hud::russian(),"Host shelter objective active. Target not located.",u8"У хоста задание найти укрытие. Цель не отмечена."));
            cache.shelter=task;
        }
        const auto effect=s->remaining_ms?s->effect:std::string{};
        if(effect!=cache.announced){
            const bool ru=dialogue_hud::russian();
            if(effect.empty())dialogue_hud::push(ru?"\xd0\x9f\xd0\xbe\xd0\xb3\xd0\xbe\xd0\xb4\xd0\xbd\xd1\x8b\xd0\xb9\x20\xd1\x8d\xd1\x84\xd1\x84\xd0\xb5\xd0\xba\xd1\x82\x20\xd1\x85\xd0\xbe\xd1\x81\xd1\x82\xd0\xb0\x20\xd0\xb7\xd0\xb0\xd0\xba\xd0\xbe\xd0\xbd\xd1\x87\xd0\xb8\xd0\xbb\xd1\x81\xd1\x8f\x2e":"Host weather effect ended.");
            else{
                std::string label=ru?"\xd0\x9f\xd0\xbe\xd0\xb3\xd0\xbe\xd0\xb4\xd0\xbd\xd1\x8b\xd0\xb9\x20\xd1\x8d\xd1\x84\xd1\x84\xd0\xb5\xd0\xba\xd1\x82\x20\xd1\x85\xd0\xbe\xd1\x81\xd1\x82\xd0\xb0\x3a\x20":"Host weather effect: ";
                label+=effect;
                if(s->factor_milli){ // estimate in real seconds at the current host weather rate
                    const auto seconds=(std::uint64_t(s->remaining_ms)+s->factor_milli-1)/s->factor_milli;
                    label+=(ru?"\x20\x2f\x20\x7e":" / ~")+std::to_string(seconds)+(ru?"\x20\xd1\x81\xd0\xb5\xd0\xba\x2e\x20\xd0\xb4\xd0\xbe\x20\xd0\xba\xd0\xbe\xd0\xbd\xd1\x86\xd0\xb0":" sec left");
                }
                dialogue_hud::push(std::move(label));
            }
            cache.announced=effect;
        }
        return;
    }
    const auto now=environment_view::now_ms();
    // Endpoint permits a 200ms floor; preserve the ordinary 400ms cadence,
    // but do not delay real WFX starts/ends, keyframes, paused rates or a
    // new host shelter task until the next regular sample. Bounded probing
    // avoids a per-frame descriptor/task scan while waiting for that edge.
    if(cache.revision==UINT32_MAX||(cache.last&&now-cache.last<200)||(cache.probed&&now-cache.probed<100))return;
    cache.probed=now;
    auto& e=g_pGamePersistent->Environment();
    if(!e.CurrentWeather||!e.Current[0]||!e.Current[1]||e.CurrentCycleName.empty()||e.CurrentWeatherName.empty())return;
    const auto sky=environment_assets::day_ms(e.GetGameTime()), a=environment_assets::day_ms(e.Current[0]->exec_time),
        b=environment_assets::day_ms(e.Current[1]->exec_time),speed=environment_assets::factor(e.fTimeFactor),
        clock_speed=environment_assets::factor(Level().GetGameTimeFactor());
    if(!sky||!a||!b||!speed||!clock_speed)return;
    EnvironmentState s;s.level=level;s.revision=cache.revision+1;s.cycle=e.CurrentCycleName.c_str();
    s.sky_ms=*sky;s.clock_ms=Level().GetGameDayTimeMS();
    s.factor_milli=Device.Paused()?0:*speed;s.clock_factor_milli=Device.Paused()?0:*clock_speed;
    s.frame_key={environment_assets::key(e.Current[0]),environment_assets::key(e.Current[1])};
    s.frame_ms={*a,*b};s.soc_style=e.CurrentEnv.soc_style;
    if(e.bWFX){
        if(!std::isfinite(e.wfx_time)||e.wfx_time< -86400.f||e.wfx_time>86400.f)return;
        s.effect=e.CurrentWeatherName.c_str();s.remaining_ms=static_cast<std::uint32_t>(std::llround(double((std::max)(0.f,e.wfx_time))*1000.));
    }
    if(party)s.shelter=read_shelter();
    if(cache.accepted&&now-cache.last<400&&!environment_phase_edge(*cache.accepted,s)&&
       !environment_clock_jump(*cache.accepted,s,now-cache.last))return;
    const managed_scripted_emission::World source{epoch,level,native::ground_generation(),
        private_route_native::scene_serial(g_pGameLevel),managed_scripted_emission::native_load_serial()};
    const auto extras=party?cop_surge_presentation::current(source,s.effect=="fx_surge_day_3"):remote_live_weather::HostExtras{};
    if(valid_environment(s)&&native::observe_environment(s,extras)){
        cache.last=now;cache.accepted=s;++cache.revision;
        // Optional observation failure cannot break the actual host's game.
        try{if(party&&native::capture_native_atmosphere())if(const auto world=native::ground_generation()){
            std::optional<native_atmosphere::Zones> zones;
            native_atmosphere::IdleParticles particles;native_atmosphere::BurstParticles bursts;
            try{zones=observe_host_zones(&particles,&bursts);}catch(...){} // unknown census, not an empty source
            std::optional<native_atmosphere::IdleParticles> idle;
            if(zones&&native_atmosphere::valid_idle(particles,native_atmosphere::source_limit))idle=std::move(particles);
            std::optional<native_atmosphere::BurstParticles> actual_bursts;
            if(zones&&!Device.Paused()&&native_atmosphere::valid_bursts(bursts,native_atmosphere::burst_source_limit))actual_bursts=std::move(bursts);
            native::publish_native_atmosphere(world,{s,std::move(zones),std::move(idle),std::move(actual_bursts)});
        }}catch(...){}
    }
}
}
