#pragma once
#include "resident_section.hpp"
#include "resident_book.hpp"
#include "companion_native.hpp"
#include "object_factory.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace oxrmp::resident {
// Never convertible to a stock actor by consumers. Does not go through a
// stock actor factory, CActor::net_Spawn, shared ID allocation or scene events.
class Body final : private CSE_ALifeCreatureActor {
    explicit Body(const Fvector& spawn):CSE_ALifeCreatureActor(stock_actor_section()){
        m_bDirectControl=false;m_bALifeControl=false;m_flags.set(flCanSave,false);
        m_dwMoney=0;s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
        o_Position=spawn;
    }
    bool can_save() const override {return false;}
    void spawn_supplies() override {}
public:
    ~Body() override=default;
    Body(const Body&)=delete;Body& operator=(const Body&)=delete;
    bool detached()const{
        return !owner&&!net_Ready&&!m_alife_simulator&&!m_bALifeControl&&!m_bDirectControl&&!can_save()&&!m_flags.is(flCanSave)&&
            !s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
            ID==u16(-1)&&ID_Parent==u16(-1)&&ID_Phantom==u16(-1)&&children.empty()&&!RespawnTime&&
            m_story_id==INVALID_STORY_ID&&m_spawn_story_id==INVALID_SPAWN_STORY_ID&&m_tSpawnID==ALife::_SPAWN_ID(-1);
    }
    static std::unique_ptr<Body> at_host(const Fvector& p,CLASS_ID expected){
        if(!g_object_factory||!pSettings||!pSettings->section_exist("actor")||
           !pSettings->line_exist("actor","class")||!pSettings->line_exist("actor","ef_creature_type")||!pSettings->line_exist("actor","max_item_mass")||
           pSettings->r_clsid("actor","class")!=expected||!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return {};
        auto b=std::unique_ptr<Body>(new Body(p));return b->detached()?std::move(b):nullptr;
    }
    const Fvector& position()const{return o_Position;}
    // Presentation only. No caller receives the stock CSE, and gameplay checks
    // must not use a peer's self-reported position, health or equipment as proof.
    bool present(native::RemoteView& v){
        if(!detached()||!v.health||v.health>1000||!std::isfinite(v.body_yaw)||
           !std::isfinite(v.pose_age_s)||v.pose_age_s<0.||v.pose_age_s>2.)return false;
        for(float x:v.position)if(!std::isfinite(x)||std::abs(x)>100000.f)return false;
        o_Position.set(v.position[0],v.position[1],v.position[2]);o_model=v.body_yaw;
        v.position={o_Position.x,o_Position.y,o_Position.z};v.body_yaw=o_model;
        return true;
    }
};
inline bool enabled()noexcept{static const bool flag=[](){const auto* e=std::getenv("OXRMP_HOST_RESIDENTS");return e&&std::strcmp(e,"1")==0;}();return flag;}
class Live final {
    Book<Body> book_;std::size_t count_{};bool failed_{},engaged_{};
    void changed(std::size_t n,native::Logger note){if(n==count_)return;count_=n;if(note){char msg[96];std::snprintf(msg,sizeof msg,"OXRMP: host private native companion residents=%u (no stock scene spawn)",unsigned(n));note(msg);}}
public:
    void clear(){book_.clear();count_=0;failed_=engaged_=false;}
    void presentation(std::vector<native::RemoteView>& views){
        if(!engaged_)return; // preserve legacy render path when opt-out/unsupported
        views.erase(std::remove_if(views.begin(),views.end(),[this](native::RemoteView& v){
            return !book_.observe(v.id,[&](Body& body){return body.present(v);});
        }),views.end());
    }
    void update(CActor* actor,bool blocked,native::Logger note){
        if(!enabled())return;
        auto reject=[&](){book_.clear();engaged_=false;changed(0,note);};
        if(failed_||blocked||!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!actor||actor!=g_actor||actor->getDestroy()||
           !actor->getReady()||!actor->g_Alive()||Level().CurrentControlEntity()!=actor||!Level().Server||!g_ai_space||!g_ai_space->get_alife()){reject();return;}
        auto& host=*Level().Server;auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* local=host.GetServerClient();
        if(!story||!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||!story->owner||story->owner->owner!=story||
           story->owner!=local||!story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!story->g_Alive()||story->ID!=actor->ID()||
           Level().Objects.net_Find(story->ID)!=actor||host.ID_to_entity(story->ID)!=story||sim.objects().object(story->ID,true)!=story||
           !story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor")){reject();return;}
        const auto a=native::companion_authority();const auto links=native::resident_links();
        try{
            const Domain d{&host,&Level(),story,a.session,a.world};
            const auto n=book_.sync(d,links,[&](){return Body::at_host(actor->Position(),story->m_tClassID);});
            engaged_=d.active()&&d.world==links.world&&n==links.size;changed(n,note);
            if(d.active()&&d.world==links.world&&n!=links.size){
                reject();failed_=true;if(note)note("OXRMP: stock actor template unavailable; retaining legacy player visuals");
            }
        }
        catch(...){reject();failed_=true;if(note)note("OXRMP: private companion residents stopped for this level; campaign untouched");}
    }
};
inline Live& live(){static Live s;return s;}
}
