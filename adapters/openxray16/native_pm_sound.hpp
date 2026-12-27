#pragma once
#include "oxrmp/native_pm_presentation.hpp"
#include "oxrmp/appearance.hpp"
#include "prepared_guest_body_config.hpp"
#include "xrEngine/Engine.h"
#include "xrSound/Sound.h"
#include "ai_sounds.h"
#include "Level.h"
#include <string>
#include <string_view>

namespace oxrmp::native_pm_presentation {
// Actual original locally installed PM [snd_shoot]/[snd_reload] resource.
// Plain retail entries only, never peer paths or generated audio. Sound
// type is presentation-only: no client-side AI hearing or gameplay event.
class Sound final {
    ref_sound sound_;
    ISoundScene* scene_{};
    std::uint64_t heard_{};
    struct Recipe {std::string path;float volume=1.f,delay=0.f;};
    static std::string_view trim(std::string_view s){
        while(!s.empty()&&(s.front()==' '||s.front()=='\t'))s.remove_prefix(1);
        while(!s.empty()&&(s.back()==' '||s.back()=='\t'))s.remove_suffix(1);
        return s;
    }
    static std::optional<Recipe> recipe(const Cue& c){
        const auto* section=stock_section(c);
        if(!valid(c)||!c.serial||!section||!pSettings||!pSettings->section_exist(section)||
           !pSettings->line_exist(section,"visual")||!FS.path_exist("$game_sounds$"))return {};
        const auto* model=pSettings->r_string(section,"visual");
        if(!model||model_id(normalize_model(model))!=c.held_model)return {};
        const char* key=c.kind==Kind::fire?"snd_shoot":c.empty_reload&&pSettings->line_exist(section,"snd_reload_empty")?"snd_reload_empty":"snd_reload";
        if(!pSettings->line_exist(section,key))return {};
        const auto* raw=pSettings->r_string(section,key);
        if(!raw||!*raw||xr_strlen(raw)>220)return {};
        std::string_view text(raw);
        Recipe out;
        const auto comma=text.find(',');const auto path=trim(text.substr(0,comma));
        if(path.empty()||path.front()=='/'||path.front()=='\\'||path.size()>160||path.find("..")!=std::string_view::npos||
           !std::all_of(path.begin(),path.end(),[](char x){return (x>='a'&&x<='z')||(x>='A'&&x<='Z')||
             (x>='0'&&x<='9')||x=='_'||x=='-'||x=='\\'||x=='/';}))return {};
        out.path=std::string(path);
        if(pSettings->section_exist(out.path.c_str()))return {}; // modified layered configs not inferred
        if(comma!=std::string_view::npos){
            text.remove_prefix(comma+1);const auto next=text.find(',');
            auto volume=guest_actor::body_config::detail::scalar(trim(text.substr(0,next)));
            if(!volume||*volume<0.f||*volume>4.f)return {};out.volume=*volume;
            if(next!=std::string_view::npos){
                text.remove_prefix(next+1);auto delay=guest_actor::body_config::detail::scalar(trim(text));
                if(!delay||*delay<0.f||*delay>2.f)return {};out.delay=*delay;
            }
        }
        string_path file;if(!FS.exist(file,"$game_sounds$",out.path.c_str(),".ogg"))return {};
        return out;
    }
    void stop()noexcept{
        if(sound_._handle()&&scene_&&DefaultSoundScene==scene_)sound_.stop();
        sound_.destroy();scene_=nullptr;
    }
public:
    Sound()=default;Sound(const Sound&)=delete;Sound& operator=(const Sound&)=delete;
    ~Sound(){stop();}
    void clear()noexcept{stop();heard_=0;}
    void silence()noexcept{stop();} // keep serial highwater through a hidden/withdrawn frame
    void play(const Cue& c,const Fvector& position,bool own=false)noexcept{
        try{
            if(!valid(c)||!c.serial||c.serial<=heard_)return;
            heard_=c.serial; // never replay unavailable or late assets
            if(c.age_ms>=sound_ms||!g_pGameLevel||Device.Paused()||!_valid(position)||!GEnv.Sound||
               !Engine.Sound.IsSoundEnabled()||!Level().Sound||DefaultSoundScene!=Level().Sound||
               FS.m_Flags.test(CLocatorAPI::flNeedRescan))return;
            const auto stock=recipe(c);if(!stock)return;
            stop();if(!sound_.create(stock->path.c_str(),st_Effect,SOUND_TYPE_NO_SOUND))return;
            scene_=DefaultSoundScene;
            sound_.play_at_pos(nullptr,own?Fvector().set(0,0,0):position,own?sm_2D:0,stock->delay);
            sound_.set_volume(stock->volume);
        }catch(...){stop();}
    }
};
}
