#pragma once
#include "cop_ambient_sfx.hpp"
#include "xrEngine/Environment.h"
#include "xrEngine/Engine.h"
#include "xrSound/Sound.h"
#include "ai_sounds.h"
#include "Level.h"
#include <cmath>
#include <optional>

namespace oxrmp::cop_ambient {
class Display final {
    // Match stock GamePersistent::WeathersUpdate's channel-index schedule,
    // but no stock persistent actor, particle gameplay, shared sound handle,
    // local weather timer or sound-AI owner is borrowed across a frame.
    static constexpr std::size_t channel_limit=32,sound_limit=64;
    static constexpr u32 day_ms=24u*60u*60u*1000u;
    struct Channel {
        ref_sound playback;
        std::uint64_t due{};
        bool scheduled{};
    };
    std::array<Channel,channel_limit> channels_;
    ISoundScene* scene_{};
    std::optional<u32> previous_;
    void release(Channel& row)noexcept{
        if(row.playback._handle()&&scene_&&DefaultSoundScene==scene_)row.playback.stop();
        row.playback.destroy();row.scheduled=false;row.due=0;
    }
    static bool valid_channel(CEnvAmbient::SSndChannel& c)noexcept{
        const auto& d=c.m_sound_dist;const auto& t=c.m_sound_period;
        return std::isfinite(d.x)&&std::isfinite(d.y)&&d.x>=0.f&&d.x<=d.y&&d.y<=1000.f&&
            t.x>=0&&t.x<=t.y&&t.y<=int(day_ms)&&t.z>=0&&t.z<=t.w&&t.w<=int(day_ms)&&
            !c.sounds().empty()&&c.sounds().size()<=sound_limit;
    }
    // Only installed non-musical original effects, from the actual mounted
    // stock source handle. Refuse level substitutions and absent resources.
    static bool stock_sound(const ref_sound& source){
        if(!source._handle()||source._sound_type()!=st_Effect)return false;
        const auto* name=source._handle()->file_name();
        if(!name||!cop_ambient_sfx::stock_effect(name))return false;
        string_path local{},path{};
        if(!FS.path_exist("$game_sounds$")||!FS.path_exist("$level$")||FS.exist(local,"$level$",name,".ogg")||
           !FS.exist(path,"$game_sounds$",name,".ogg"))return false;
        const auto length=source.get_length_sec();
        return std::isfinite(length)&&length>0.f&&length<=300.f;
    }
public:
    Display()=default;
    Display(const Display&)=delete;Display& operator=(const Display&)=delete;
    ~Display(){clear();}
    void clear()noexcept{
        for(auto& row:channels_)release(row);
        previous_.reset();scene_=nullptr;
    }
    void observe(CEnvironment& environment,const Fvector& eye)noexcept{
        try{
            if(!g_pGameLevel||Device.Paused()||!_valid(eye)||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
               !GEnv.Sound||!Engine.Sound.IsSoundEnabled()||!Level().Sound||DefaultSoundScene!=Level().Sound){clear();return;}
            const auto time=Device.dwTimeGlobal;
            if(scene_!=DefaultSoundScene||(previous_&&time<*previous_))clear();
            scene_=DefaultSoundScene;previous_=time;
            // CurrentEnv is the mixed result of the two just-verified
            // host-selected descriptor shadows. Stock lerp chooses the
            // ambient probabilistically, so retain deadlines by index
            // across a descriptor change (not a per-frame random restart).
            auto* ambient=environment.CurrentEnv.env_ambient;
            if(!ambient)return; // stock keeps the current voice and index deadlines when no channel is selected
            if(std::count(environment.Ambients.begin(),environment.Ambients.end(),ambient)!=1){clear();return;}
            const auto& channels=ambient->get_snd_channels();
            if(channels.size()>channel_limit){clear();return;}
            for(std::size_t n=0;n<channels_.size();++n){
                auto& row=channels_[n];
                if(n>=channels.size())continue; // existing sound ends naturally; preserve its stock index timer
                auto* channel=channels[n];
                if(!channel||!valid_channel(*channel)){release(row);continue;}
                if(!row.scheduled){
                    row.scheduled=true;row.due=std::uint64_t(time)+channel->get_rnd_sound_first_time();continue;
                }
                if(time<=row.due)continue;
                auto& stock=channel->get_rnd_sound();
                if(!stock_sound(stock)){
                    release(row);row.scheduled=true;row.due=std::uint64_t(time)+1000u;continue;
                }
                const float angle=::Random.randF(PI_MUL_2);
                Fvector position;position.set(_cos(angle),0.f,_sin(angle));
                position.normalize().mul(channel->get_rnd_sound_dist()).add(eye);position.y+=10.f;
                if(!_valid(position)){release(row);continue;}
                // Borrow the installed source into an independent sound
                // object; never play/stop the env descriptor's own handle.
                release(row);
                row.playback.clone(stock,st_Effect,SOUND_TYPE_NO_SOUND);
                if(!row.playback._handle()){row.scheduled=true;row.due=std::uint64_t(time)+1000u;continue;}
                row.playback.play_at_pos(nullptr,position);
                const auto length=iFloor(stock.get_length_sec()*1000.f);
                row.scheduled=true;row.due=std::uint64_t(time)+(std::max)(1,length)+channel->get_rnd_sound_time();
            }
        }catch(...){clear();}
    }
    // Scope covers all early returns and every lost/invalid host projection.
    struct FrameScope{
        Display& owner;bool observed=false;
        explicit FrameScope(Display& o):owner(o){}
        ~FrameScope(){if(!observed)owner.clear();}
    };
};
}
