#pragma once
#include "oxrmp/endpoint.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "remote_native_owner_startup.hpp"
#include "native_guest_seed_gate.hpp"
#include <thread>
#include <array>
#include <chrono>

// A distinct authenticated-menu host owner. The old environment-gated
// observers remain separate. Only a genuine attached host endpoint can
// present a canonical live-after-save Link derived from a signed install
// request. All body placement uses the actual running stock world.
namespace oxrmp::resident {
class AuthenticatedPendingBodies final {
    using Clock=std::chrono::steady_clock;
    using Request=checkpoint_transfer::NativeRequest;
    using Source=remote_native_owner_startup::Source;
    using Lease=observer_control::Lease;
    using Link=observer_control::Link;
public:
    // Read-only actual local stock Body source. This is deliberately not a
    // transmitted feedback receipt, gameplay role, CActor, or native registry
    // admission. A future owner must independently arm/verify its same Link.
    struct LocalBody{
        Request request;Lease lease;personal::Binding member;
        observer_control::Scope scope;native_guest_seed::Seed seed;
        std::uint64_t sampled_ms{};
    };
private:
    struct Row {Request request;Lease lease;bool armed{};};
    observer_control::Book<Body> book_;
    std::array<std::optional<Row>,bootstrap::max_managed_guests> rows_{};
    observer_control::Scope scope_{};
    lifetime::Mark listener_,writer_;
    std::thread::id owner_thread_{};
    std::uint32_t frame_{};
    bool frame_live_{};
    static std::uint64_t now_ms()noexcept{return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        Clock::now().time_since_epoch()).count());}
    static bool matches(const observer_control::Scope& scope,const Link& link,const Request& request,const Source& source){
        return source.current(request)&&request.live()&&observer_control::matching(scope,link)&&
            link.socket.same(request.link_lifetime())&&source.writer().epoch==scope.session&&source.writer().level==scope.level&&
            remote_member_continuity::matched_offer(request.offer(),link.offer,source.package(),request.member());
    }
    bool frame_current(const Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer)const noexcept{
        try{
            if(!frame_live_||owner_thread_!=std::this_thread::get_id()||frame_!=Device.dwFrame||
               !listener_.same(listener)||!writer_.same(writer)||!endpoint.attached_checkpoint_transfer_listener(listener)||
               !g_pGameLevel||&Level()!=scope_.scene||Level().Server!=scope_.server||
               Device.Paused()||!g_pGamePersistent||g_pGamePersistent->IsMainMenuActive()||
               runtime::campaign_actions_blocked())return false;
            const auto authority=native::companion_authority();
            if(!authority.open()||&endpoint!=authority.endpoint||authority.session!=scope_.session||authority.world!=scope_.world||
               !g_ai_space||!g_ai_space->get_alife()||!g_actor||g_actor->getDestroy()||!g_actor->getReady()||
               !g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor||!Level().bReady||!Level().pLevel)return false;
            auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* local=Level().Server->GetServerClient();
            return story&&story==scope_.story&&story->ID==0&&story->ID==g_actor->ID()&&story->g_Alive()&&
                story->m_bALifeControl&&story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&local&&story->owner==local&&local->owner==story&&
                local->flags.bLocal&&local->flags.bConnected&&Level().Server->ID_to_client(local->ID)==local&&
                Level().Objects.net_Find(story->ID)==g_actor&&Level().Server->ID_to_entity(story->ID)==story&&
                sim.objects().object(story->ID,true)==story;
        }catch(...){return false;}
    }
    dynamic_walk::Reservations occupied(const observer_control::Links& links,const bootstrap::Token* except=nullptr){
        dynamic_walk::Reservations out;
        for(std::size_t n=0;n<links.size;++n){
            const auto& link=links.members[n];
            if(except&&link.offer.token==*except)continue;
            if(const auto lease=book_.lease(link.offer.token)){
                const auto local=book_.local_link(*lease);
                if(!local||!observer_control::same(*local,link)||
                   !book_.observe(*lease,[&](Body& b){return out.add(b.reserved_position());})){out.invalidate();break;}
            }
        }
        return out;
    }
    Row* row(const Lease& lease)noexcept{
        for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease))return &*row;
        return nullptr;
    }
public:
    void clear()noexcept{
        // No registered native client, entity, game actor or transport is
        // owned by this Book. Retiring the actual local body mark immediately
        // revokes the exact pending control arm; attached Endpoint owns its
        // own socket/source inverse independently.
        frame_live_=false;for(auto& row:rows_)row.reset();book_.clear();scope_={};listener_={};writer_={};frame_=0;owner_thread_={};
    }
    // Called only synchronously through the owner's real native host bridge
    // and after the authoritative checkpoint Bank has finished its sweep.
    bool prepare(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
                 const remote_native_owner_startup::Bank& bank,const checkpoint_transfer::Digest& installed_content,
                 CActor* actor,bool blocked,bool consent)noexcept{
        frame_live_=false;
        try{
            if(!consent||blocked||!listener.alive()||!writer.alive()||listener.same(writer)||
               !endpoint.attached_checkpoint_transfer_listener(listener)||!native::is_host()||!native::shared_campaign()||
               !party_rollback::menu_host_package_requested()||dropin_local::opt_in()||
               Device.Paused()||!g_pGamePersistent||g_pGamePersistent->IsMainMenuActive()||
               runtime::campaign_actions_blocked()||native::ordinary_host_pending()||
               !g_pGameLevel||!actor||actor!=g_actor||actor->getDestroy()||!actor->getReady()||!actor->g_Alive()||
               Level().CurrentControlEntity()!=actor||!Level().IsServer()||!IsGameTypeSingle()||!psNET_direct_connect||
               !Level().Server||!Level().bReady||!Level().pLevel||!g_ai_space||!g_ai_space->get_alife()){
                clear();return false;
            }
            const auto authority=native::companion_authority();
            auto& host=*Level().Server;auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* local=host.GetServerClient();
            auto* mesh=Level().ObjectSpace.GetStaticModel();
            const auto clients=host.GetClientsCount();
#if defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE)
            const bool exact_clients=clients>=1&&clients<=bootstrap::max_managed_guests+1&&host.oxrmp_visible_clients()==1;
#else
            const bool exact_clients=clients==1;
#endif
            if(!authority.open()||&endpoint!=authority.endpoint||!mesh||!static_walk::ready(*mesh)||
               !story||story->ID!=0||!local||!local->flags.bLocal||!local->flags.bConnected||
               !exact_clients||host.ID_to_client(local->ID)!=local||
               !story->owner||story->owner!=local||story->owner->owner!=story||!story->m_bALifeControl||
               !story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!story->g_Alive()||story->ID!=actor->ID()||
               Level().Objects.net_Find(story->ID)!=actor||host.ID_to_entity(story->ID)!=story||
               sim.objects().object(story->ID,true)!=story||!story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor")){
                clear();return false;
            }
            const observer_control::Scope scope{&host,&Level(),story,authority.session,authority.world,native::campaign_level()};
            if(!scope.active()){clear();return false;}
            if((scope_.active()&&!scope_.same(scope))||(listener_.alive()&&!listener_.same(listener))||
               (writer_.alive()&&!writer_.same(writer))||(owner_thread_!=std::thread::id{}&&owner_thread_!=std::this_thread::get_id()))clear();
            scope_=scope;listener_=listener;writer_=writer;owner_thread_=std::this_thread::get_id();
            const auto requests=endpoint.checkpoint_native_guest_requests();
            if(requests.size()>bootstrap::max_managed_guests){clear();return false;}
            // The real attached endpoint must independently construct the
            // canonical live_after_save offer from its actual host source.
            // Missing/unsupported source is not an invented empty snapshot.
            for(const auto& request:requests){
                const auto* source=bank.source(request);
                if(!source||!source->current(request)||request.content_digest()!=installed_content)continue;
                (void)endpoint.prepare_checkpoint_native_link(request,writer,true);
            }
            const auto links=endpoint.checkpoint_native_pending_links();
            if(links.world!=scope.world||links.size>bootstrap::max_managed_guests||links.size>links.members.size()){
                clear();return false;
            }
            observer_control::Links verified{};verified.world=scope.world;
            std::array<const Request*,bootstrap::max_managed_guests> selected{};
            for(std::size_t n=0;n<links.size;++n){
                const auto& link=links.members[n];
                const Request* match=nullptr;
                for(const auto& request:requests){
                    const auto* source=bank.source(request);
                    if(!source||!matches(scope,link,request,*source))continue;
                    if(match){clear();return false;}match=&request;
                }
                if(!match)continue;
                for(std::size_t i=0;i<verified.size;++i)if(verified.members[i].socket.same(link.socket)||
                    verified.members[i].offer.token.peer==link.offer.token.peer||
                    observer_action::same(selected[i]->member(),match->member())){clear();return false;}
                selected[verified.size]=match;verified.members[verified.size++]=link;
            }
            auto reserved=occupied(verified);
            const auto& bounds=Level().ObjectSpace.GetBoundingVolume();
            // The real stock private CSE Body constructor and local static
            // and dynamic collision checks (same primitive as legacy Book).
            // NO guest position, ID, appearance or health is accepted here.
            auto create=[&](const Link& link)->std::unique_ptr<Body>{
                const Request* request=nullptr;
                for(std::size_t i=0;i<verified.size;++i)if(observer_control::same(verified.members[i],link))request=selected[i];
                if(!request||!reserved.complete())return {};
                const auto fresh=remote_native_owner_startup::inspect(endpoint,listener,*request,installed_content,true);
                if(!fresh||!matches(scope,link,*request,*fresh)||!writer.alive())return {};
                const auto clear=[&](const Fvector& a,const Fvector& b){return dynamic_walk::host_allows(a,b)&&reserved.allows(a,b);};
                const auto spawn=dynamic_walk::nearby_spawn(*mesh,bounds,actor->Position(),[&](const Fvector& p){return clear(p,p);});
                if(!spawn)return {};
                auto b=Body::at_host(*spawn,story->m_tClassID);
                const auto facing=actor->XFORM().k;
                const auto angle=std::atan2(facing.x,facing.z)/static_walk::rad;
                if(!b||!std::isfinite(angle)||angle<-18001.f||angle>18001.f)return {};
                companion_input::Move initial{};initial.yaw=std::int16_t(std::clamp(std::lround(angle),-18000L,18000L));
                if(!b->drive(*mesh,bounds,initial,0.f,clear)||!reserved.add(*spawn))return {};
                return b;
            };
            (void)book_.sync(scope,verified,create,reserved.complete());
            for(auto& row:rows_)if(row){
                const auto lease=book_.lease(row->lease.offer().token);
                if(!lease||!lease->same_lifetime(row->lease))row.reset();
            }
            // Only Book mints this real control Lease from the actual
            // matching host-created Body and source-link weak lifetimes.
            for(std::size_t n=0;n<verified.size;++n){
                const auto& link=verified.members[n];const auto* request=selected[n];
                const auto lease=book_.lease(link.offer.token);
                if(!lease||!request||!lease->alive()||!lease->control_lifetime().same(request->link_lifetime()))continue;
                auto* old=row(*lease);
                if(!old){
                    for(auto& cell:rows_)if(!cell){
                        cell=Row{*request,*lease,endpoint.arm_checkpoint_native_pending_control(*request,*lease,writer,true)};old=&*cell;break;
                    }
                }
                if(!old||!old->armed||!remote_native_owner_startup::same_request(old->request,*request)||
                   !endpoint.checkpoint_native_pending_control_current(*request,*lease,writer))continue;
                const auto neighbors=occupied(verified,&link.offer.token);
                // Remain a stationary private owner until the native
                // controller and authenticated input/feedback lane exist.
                // Every exported local seed must still have real collision.
                book_.observe(*lease,[&](Body& b){
                    b.idle_walk();const auto p=b.walk_position();companion_input::Move idle{};
                    idle.yaw=b.walk_yaw();idle.pitch=b.walk_pitch();
                    if(!p||!neighbors.complete()||!dynamic_walk::host_allows(*p,*p)||!neighbors.allows(*p,*p)||
                       !b.drive(*mesh,bounds,idle,0.f,[&](const Fvector& a,const Fvector& c){
                           return dynamic_walk::host_allows(a,c)&&neighbors.allows(a,c);
                       })){b.disable_walk();old->armed=false;}
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
                    // Only the actual local stationary collision read can
                    // produce the signed pending feedback, never a fake ACK.
                    if(old->armed)if(const auto pose=b.walk_pose())
                        (void)endpoint.publish_checkpoint_native_pending_feedback(*request,*lease,writer,*pose,b.walk_pitch());
#endif
                    return old->armed;
                });
            }
            frame_=Device.dwFrame;frame_live_=true;return frame_current(endpoint,listener,writer);
        }catch(...){clear();return false;}
    }
    // Source read happens synchronously while same native bridge owner,
    // actual Book body and pending control arm remain current.
    template<class Visitor>bool visit(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
                                      const Request& expected,Visitor&& inspect){
        if(!frame_current(endpoint,listener,writer))return false;
        for(auto& row:rows_)if(row&&row->armed&&remote_native_owner_startup::same_request(row->request,expected)){
            const auto lease=book_.lease(row->lease.offer().token);
            if(!lease||!lease->same_lifetime(row->lease)||!endpoint.checkpoint_native_pending_control_current(expected,*lease,writer))return false;
            bool visited=false;
            book_.observe(*lease,[&](Body& b){
                const auto pose=b.walk_pose();
                if(!pose||!native_guest_seed::valid({*pose,b.walk_pitch()}))return false;
                inspect(LocalBody{expected,*lease,expected.member(),scope_,{*pose,b.walk_pitch()},now_ms()});visited=true;return true;
            });
            return visited&&frame_current(endpoint,listener,writer)&&endpoint.checkpoint_native_pending_control_current(expected,*lease,writer);
        }
        return false;
    }
};
}
#endif
