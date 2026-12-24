#pragma once
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "pending_resident_render.hpp"

namespace oxrmp::resident {
inline bool observer_walk_enabled()noexcept{
    static const bool flag=[](){const auto* e=std::getenv("OXRMP_HOST_OBSERVER_WALK");return e&&std::strcmp(e,"1")==0;}();
    return flag;
}
// A private body for an explicitly selected pending observer. This is NOT a
// native network client and has no ordinary player ID, scene, A-Life entry,
// inventory, quest side effects, movement physics character or Ready path.
class PendingResidents final{
    using Clock=std::chrono::steady_clock;
    observer_control::Book<Body> book_;PendingRender render_;
    Clock::time_point last_step_{};
    std::size_t count_{};
    dynamic_walk::Reservations reservations(const observer_control::Links& links,const bootstrap::Token* except=nullptr){
        dynamic_walk::Reservations out;
        for(std::size_t i=0;i<links.size;++i){
            const auto& token=links.members[i].offer.token;if(except&&token==*except)continue;
            if(const auto lease=book_.lease(token))book_.observe(*lease,[&](Body& b){out.add(b.reserved_position());return true;});
        }
        return out;
    }
    void report(std::size_t n,native::Logger note){
        if(n==count_)return;
        count_=n;
        if(note){char msg[112];std::snprintf(msg,sizeof msg,"OXRMP: pending observer private native bodies=%u (no gameplay admission)",unsigned(n));note(msg);}
    }
    void reject(native::Logger note){render_.clear();book_.clear();last_step_={};report(0,note);}
    void present(CActor& actor,const observer_control::Links& links){
        try{
            std::vector<observer_control::Presentation> rows;
            for(std::size_t i=0;i<links.size;++i){
                const auto lease=book_.lease(links.members[i].offer.token);
                if(!lease||!native::observer_control_active(*lease))continue;
                book_.observe(*lease,[&](Body& b){
                    if(const auto p=b.walk_pose())rows.push_back({*lease,*p,b.walk_moving(),b.walk_direction()});
                    return true;
                });
            }
            render_.update(actor,rows);
        }catch(...){render_.clear();}
    }
public:
    void clear(){reject(nullptr);}
    void update(CActor* actor,bool blocked,bool frozen,native::Logger note){
        if(!observer_walk_enabled())return;
        if(blocked||!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!actor||actor!=g_actor||
           actor->getDestroy()||!actor->getReady()||!actor->g_Alive()||Level().CurrentControlEntity()!=actor||
           !Level().Server||!Level().bReady||!Level().pLevel||!g_ai_space||!g_ai_space->get_alife()){
            reject(note);return;
        }
        auto& host=*Level().Server;auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* local=host.GetServerClient();
        if(!story||!local||!local->flags.bLocal||!local->flags.bConnected||host.ID_to_client(local->ID)!=local||!story->owner||story->owner->owner!=story||
           story->owner!=local||!story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!story->g_Alive()||story->ID!=actor->ID()||
           Level().Objects.net_Find(story->ID)!=actor||host.ID_to_entity(story->ID)!=story||sim.objects().object(story->ID,true)!=story||
           !story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor")){reject(note);return;}
        const auto auth=native::companion_authority();auto* mesh=Level().ObjectSpace.GetStaticModel();
        if(!auth.open()||!mesh||!static_walk::ready(*mesh)){reject(note);return;}
        try{
            const observer_control::Scope scope{&host,&Level(),story,auth.session,auth.world,native::campaign_level()};
            const auto links=native::observer_control_links();
            if(links.size>links.members.size()){reject(note);return;}
            const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
            // The very first feedback is only possible after actual native
            // collision validation near the host. No pose from a
            // guest, Save claim, NPC stream or static map renderer can seed it.
            auto occupied=reservations(links);
            auto create=[&](const observer_control::Link&){
                const auto clear=[&](const Fvector& a,const Fvector& b){return dynamic_walk::host_allows(a,b)&&occupied.allows(a,b);};
                const auto spawn=dynamic_walk::nearby_spawn(*mesh,bounds,actor->Position(),[&](const Fvector& p){return clear(p,p);});
                if(!spawn)return std::unique_ptr<Body>{};
                auto b=Body::at_host(*spawn,story->m_tClassID);
                const auto facing=actor->XFORM().k;
                const auto angle=std::atan2(facing.x,facing.z)/static_walk::rad;
                if(!b||!std::isfinite(angle)||angle<-18001.f||angle>18001.f)return std::unique_ptr<Body>{};
                companion_input::Move initial{};initial.yaw=std::int16_t(std::clamp(std::lround(angle),-18000L,18000L));
                if(!b->drive(*mesh,bounds,initial,0.f,clear))return std::unique_ptr<Body>{};
                occupied.add(*spawn);return b;
            };
            // Do not permanently reject a new offer merely because the host is
            // temporarily paused. Existing bodies cannot step while paused.
            const auto n=book_.sync(scope,links,create,!frozen);report(n,note);
            if(frozen){render_.clear();last_step_=Clock::now();return;}
            if(!n){render_.clear();last_step_={};return;}
            const auto now=Clock::now();
            if(last_step_==Clock::time_point{})last_step_=now-std::chrono::milliseconds(50);
            const auto elapsed=now-last_step_;if(elapsed<std::chrono::milliseconds(50)){present(*actor,links);return;}
            last_step_=now;
            const auto dt=std::min(static_walk::max_dt,std::chrono::duration<float>(elapsed).count());
            for(std::size_t i=0;i<links.size;++i){
                const auto lease=book_.lease(links.members[i].offer.token);if(!lease)continue;
                book_.observe(*lease,[&](Body& b){
                    b.idle_walk();
                    const auto cmd=native::observer_control(*lease);
                    if(!native::observer_control_active(*lease))return true;
                    const auto neighbors=reservations(links,&links.members[i].offer.token);
                    const auto clear=[&](const Fvector& a,const Fvector& c){return dynamic_walk::host_allows(a,c)&&neighbors.allows(a,c);};
                    if(cmd&&!b.drive(*mesh,bounds,*cmd,dt,clear)){
                        b.disable_walk();native::observer_stop_control(*lease);
                        if(note)note("OXRMP: pending observer body refused its local static collision step");
                        return false;
                    }
                    if(const auto pose=b.walk_pose())native::observer_feedback(*lease,*pose,b.walk_pitch());
                    return true;
                });
            }
            present(*actor,links);
        }catch(...){reject(note);if(note)note("OXRMP: pending observer bodies withdrawn; stock campaign not changed");}
    }
};
inline PendingResidents& pending_residents(){static PendingResidents instance;return instance;}
}
