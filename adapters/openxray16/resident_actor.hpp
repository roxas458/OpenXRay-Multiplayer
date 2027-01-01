#pragma once
#include "bounded_format.hpp"
#include "resident_section.hpp"
#include "resident_book.hpp"
#include "resident_static_walk.hpp"
#include "resident_dynamic_walk.hpp"
#include "companion_native.hpp"
#include "object_factory.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace oxrmp::resident {
// Never convertible to a stock actor by consumers. Does not go through a
// stock actor factory, CActor::net_Spawn, shared ID allocation or scene events.
class Body final : private CSE_ALifeCreatureActor {
    const Fvector anchor_;
    bool walking_{},walk_moving_{},walk_fault_{};
    std::int16_t walk_yaw_{},walk_pitch_{};
    Direction walk_direction_=Direction::forward;
    explicit Body(const Fvector& spawn):CSE_ALifeCreatureActor(stock_actor_section()),anchor_(spawn){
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
    std::optional<Fvector> walk_position()const{
        return walking_&&!walk_fault_&&detached()&&g_Alive()?std::optional<Fvector>(o_Position):std::nullopt;
    }
    std::int16_t walk_yaw()const{return walk_yaw_;}
    std::int16_t walk_pitch()const{return walk_pitch_;}
    bool walk_moving()const{return walk_moving_;}
    Direction walk_direction()const{return walk_direction_;}
    Fvector reserved_position()const{return walking_?o_Position:anchor_;}
    std::uint16_t walk_health()const{return static_cast<std::uint16_t>(std::lround(std::clamp(get_health(),0.f,1.f)*1000.f));}
    template<class Clear>bool drive(const CDB::MODEL& mesh,const Fbox& bounds,const companion_input::Move& m,float dt,Clear clear){
        if(walk_fault_||!detached()||!g_Alive()||!companion_input::valid(m)||!std::isfinite(dt)||dt<0||dt>static_walk::max_dt)return false;
        auto at=walking_?o_Position:anchor_;
        if(!walking_&&(!static_walk::initialize(mesh,bounds,at)||!clear(at,at)))return false;
        auto step=static_walk::advance(mesh,bounds,at,m,dt);if(!step)return false;
        if(step->moved&&!clear(at,step->foot))*step={at,false};
        o_Position=step->foot;o_model=m.yaw*static_walk::rad;walk_yaw_=m.yaw;walk_pitch_=m.pitch;
        walk_direction_=std::abs(int(m.side))>std::abs(int(m.forward))?(m.side<0?Direction::left:Direction::right):
            (m.forward<0?Direction::backward:Direction::forward);
        walk_moving_=step->moved;walking_=true;return true;
    }
    bool drive(const CDB::MODEL& mesh,const Fbox& bounds,const companion_input::Move& m,float dt){
        return drive(mesh,bounds,m,dt,[](const Fvector&,const Fvector&){return true;});
    }
    // Stationary placeholder for a waiting guest: the caller checks the spot
    // with its own rules, which are less strict than walking needs.
    template<class Stands>bool stand(std::int16_t yaw,std::int16_t pitch,Stands stands){
        if(walk_fault_||!detached()||!g_Alive())return false;
        const Fvector at=walking_?o_Position:anchor_;
        if(!stands(at))return false;
        o_Position=at;o_model=yaw*static_walk::rad;walk_yaw_=yaw;walk_pitch_=pitch;
        walk_moving_=false;walking_=true;return true;
    }
    void idle_walk(){walk_moving_=false;}
    void disable_walk(){walk_fault_=true;walk_moving_=false;}
    std::optional<companion_input::BodyPose> walk_pose()const{
        const auto p=walk_position();if(!p)return {};
        return companion_input::BodyPose{{std::int32_t(std::lround(p->x*100)),
            std::int32_t(std::lround(p->y*100)),std::int32_t(std::lround(p->z*100))},walk_yaw_,walk_health()};
    }
    // For the walking body, local CDB state replaces peer-reported transform.
    // Other peer-reported equipment/interaction is still presentation only.
    bool present(native::RemoteView& v){
        if(walk_fault_)return false;
        if(walking_){
            if(!walk_position())return false;
            v.position={o_Position.x,o_Position.y,o_Position.z};v.body_yaw=o_model;v.health=walk_health();
            const auto pitch=walk_pitch_*static_walk::rad;
            v.look={std::sin(o_model)*std::cos(pitch),std::sin(pitch),std::cos(o_model)*std::cos(pitch)};
            v.moving=walk_moving_;v.motion=walk_moving_?Motion::walk:Motion::idle;v.direction=walk_direction_;
            v.action={};v.pose_age_s=0;return true;
        }
        if(!detached()||!v.health||v.health>1000||!std::isfinite(v.body_yaw)||
           !std::isfinite(v.pose_age_s)||v.pose_age_s<0.||v.pose_age_s>2.)return false;
        for(float x:v.position)if(!std::isfinite(x)||std::abs(x)>100000.f)return false;
        o_Position.set(v.position[0],v.position[1],v.position[2]);o_model=v.body_yaw;
        v.position={o_Position.x,o_Position.y,o_Position.z};v.body_yaw=o_model;
        return true;
    }
};
inline bool enabled()noexcept{static const bool flag=[](){const auto* e=std::getenv("OXRMP_HOST_RESIDENTS");return e&&std::strcmp(e,"1")==0;}();return flag;}
inline bool walk_enabled()noexcept{static const bool flag=[](){const auto* e=std::getenv("OXRMP_HOST_RESIDENT_WALK");return e&&std::strcmp(e,"1")==0;}();return flag;}
class Live final {
    using Clock=std::chrono::steady_clock;
    Book<Body> book_;std::size_t count_{};bool failed_{},engaged_{},walk_frozen_{true};
    Clock::time_point last_walk_{};
    dynamic_walk::Reservations reservations(const Links& links,std::uint64_t except=0)const{
        dynamic_walk::Reservations out;
        for(std::size_t i=0;i<links.size;++i)if(links.members[i].id!=except)
            book_.with(links.members[i].id,[&](const Body& b){out.add(b.reserved_position());return true;});
        return out;
    }
    // Fixed-rate owner-thread service; do not catch up missed host frames.
    // No raw stock packets, input event injection, CActor movement update or
    // mutable physics/gameplay pointers are involved.
    void drive(const Links& links,bool frozen,native::Logger note){
        const auto now=Clock::now();
        walk_frozen_=frozen||!walk_enabled()||!engaged_;
        if(walk_frozen_){
            last_walk_=now;
            for(std::size_t i=0;i<links.size;++i)book_.observe(links.members[i].id,[](Body& b){b.idle_walk();return true;});
            return;
        }
        if(last_walk_==Clock::time_point{}){last_walk_=now;return;}
        const auto elapsed=now-last_walk_;if(elapsed<std::chrono::milliseconds(50))return;
        last_walk_=now;
        const auto dt=std::min(static_walk::max_dt,std::chrono::duration<float>(elapsed).count());
        auto* mesh=Level().ObjectSpace.GetStaticModel();
        for(std::size_t i=0;i<links.size;++i){
            const auto id=links.members[i].id;const auto lease=book_.control_lease(id);if(!lease)continue;
            book_.observe(id,[&](Body& b){
                b.idle_walk();
                const auto move=native::resident_control(*lease);
                if(!native::resident_control_active(*lease))return true;
                if(move){
                    const auto occupied=reservations(links,id);
                    const auto clear=[&](const Fvector& from,const Fvector& to){return dynamic_walk::host_allows(from,to)&&occupied.allows(from,to);};
                    if(!Level().bReady||!Level().pLevel||!mesh||!b.drive(*mesh,Level().ObjectSpace.GetBoundingVolume(),*move,dt,clear)){
                        b.disable_walk();native::resident_stop_control(*lease);
                        if(note)note("OXRMP: private companion walk disabled (local static geometry unavailable)");
                        return false;
                    }
                }
                // A zero-motion or wall-blocked body sends its exact local pose.
                // No authoritative feedback is sent until the actual CSE has
                // passed a CDB step, including the initial host spawn check.
                if(const auto pose=b.walk_pose())native::resident_feedback(*lease,*pose);
                return true;
            });
        }
    }
    void changed(std::size_t n,native::Logger note){if(n==count_)return;count_=n;if(note){char msg[96];bounded_format(msg,"OXRMP: host private native companion residents=%u (no stock scene spawn)",unsigned(n));note(msg);}}
public:
    void clear(){book_.clear();count_=0;failed_=engaged_=false;walk_frozen_=true;last_walk_={};}
    // Static pose only; this deliberately does not prove a stock actor, NPC
    // interaction range, dynamic collision, inventory or a Lua action context.
    std::optional<companion_input::BodyPose> walk_pose(const ControlLease& lease)const{
        if(!engaged_||walk_frozen_||!native::resident_control_active(lease))return {};
        const auto now=book_.control_lease(lease.peer());if(!now||!now->same_lifetime(lease))return {};
        const auto scope=native::companion_authority();
        if(scope.session!=lease.session()||scope.world!=lease.world())return {};
        std::optional<companion_input::BodyPose> p;book_.with(lease.peer(),[&](const Body& b){p=b.walk_pose();return bool(p);});
        return p;
    }
    void presentation(std::vector<native::RemoteView>& views){
        if(!engaged_)return; // preserve legacy render path when opt-out/unsupported
        views.erase(std::remove_if(views.begin(),views.end(),[this](native::RemoteView& v){
            return !book_.observe(v.id,[&](Body& body){return body.present(v);});
        }),views.end());
    }
    void update(CActor* actor,bool blocked,bool frozen,native::Logger note){
        if(!enabled())return;
        auto reject=[&](){book_.clear();engaged_=false;walk_frozen_=true;last_walk_={};changed(0,note);};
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
            if(links.size>links.members.size()){reject();return;}
            auto occupied=reservations(links);
            const auto n=book_.sync(d,links,[&](){
                if(!walk_enabled())return Body::at_host(actor->Position(),story->m_tClassID);
                auto* mesh=Level().ObjectSpace.GetStaticModel();
                if(!mesh||!Level().bReady||!Level().pLevel)return std::unique_ptr<Body>{};
                auto spawn=dynamic_walk::nearby_spawn(*mesh,Level().ObjectSpace.GetBoundingVolume(),actor->Position(),[&](const Fvector& p){
                    return dynamic_walk::host_allows(p,p)&&occupied.allows(p,p);
                });
                if(!spawn)return std::unique_ptr<Body>{};
                occupied.add(*spawn);return Body::at_host(*spawn,story->m_tClassID);
            });
            engaged_=d.active()&&d.world==links.world&&n==links.size;changed(n,note);
            if(d.active()&&d.world==links.world&&n!=links.size){
                reject();failed_=true;if(note)note("OXRMP: stock actor template unavailable; retaining legacy player visuals");return;
            }
            if(walk_enabled()&&engaged_)drive(links,frozen,note);
        }
        catch(...){reject();failed_=true;if(note)note("OXRMP: private companion residents stopped for this level; campaign untouched");}
    }
};
inline Live& live(){static Live s;return s;}
}
