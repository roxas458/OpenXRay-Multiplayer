#pragma once
#include "runtime_api.hpp"
#include "oxrmp/endpoint.hpp"
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "remote_native_owner_startup.hpp"
#include "join_trace.hpp"
#include "bounded_format.hpp"
#include "guest_placement.hpp"
#include "xrMaterialSystem/GameMtlLib.h"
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
    struct ActiveBody {
        Lease lease;personal::Binding member;observer_control::Scope scope;lifetime::Mark role;
        std::optional<native_guest_seed::Solved> solved;std::uint64_t sampled_ms{};
    };
private:
    struct Row {
        Request request;Lease lease;bool armed{};
        lifetime::Mark role;bool withdrawn{};
        std::optional<native_guest_seed::Solved> solved;std::uint64_t sampled_ms{};
        bool obstructed{}; // the latest spot check failed: offer no seed from it
    };
    observer_control::Book<Body> book_;
    std::array<std::optional<Row>,bootstrap::max_managed_guests> rows_{};
    observer_control::Scope scope_{};
    lifetime::Mark listener_,writer_;
    std::thread::id owner_thread_{};
    std::uint32_t frame_{};
    bool frame_live_{};
    std::uint64_t retry_ms_{};
    // Static triangles a character collides with.
    static bool solid_material(std::uint32_t id){
        return id>=GMLib.CountMaterial()||!GMLib.GetMaterialByIdx(std::uint16_t(id))->Flags.is(SGameMtl::flPassable);
    }
    static std::uint64_t now_ms()noexcept{return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        Clock::now().time_since_epoch()).count());}
    static bool matches(const observer_control::Scope& scope,const Link& link,const Request& request,const Source& source){
        return source.current(request)&&request.live()&&observer_control::matching(scope,link)&&
            link.socket.same(request.link_lifetime())&&source.writer().epoch==scope.session&&source.writer().level==scope.level&&
            remote_member_continuity::matched_offer(request.offer(),link.offer,source.package(),request.member());
    }
    bool frame_current(const Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,bool stock_condition=false)const noexcept{
        try{
            if(!frame_live_||owner_thread_!=std::this_thread::get_id()||(frame_!=Device.dwFrame&&(!stock_condition||!frame_||frame_==UINT32_MAX||frame_+1u!=Device.dwFrame))||
               !listener_.same(listener)||!writer_.same(writer)||!endpoint.attached_checkpoint_transfer_listener(listener)||
               !g_pGameLevel||&Level()!=scope_.scene||Level().Server!=scope_.server||
               Device.Paused()||!g_pGamePersistent||(g_pGamePersistent->IsMainMenuActive()&&!runtime::shared_host_menu_running())||
               runtime::campaign_actions_blocked())return false;
            const auto authority=native::companion_authority();
            if(!authority.open()||&endpoint!=authority.endpoint||authority.session!=scope_.session||authority.world!=scope_.world||
               !g_ai_space||!g_ai_space->get_alife()||!g_actor||g_actor->getDestroy()||!g_actor->getReady()||
               !g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor||!Level().bReady||!Level().pLevel)return false;
            auto& sim=g_ai_space->alife();auto* story=sim.graph().actor();auto* local=Level().Server->GetServerClient();
            return story&&story==scope_.story&&story->ID==0&&story->ID==g_actor->ID()&&story->g_Alive()&&
                story->m_bALifeControl&&story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&local&&story->owner==local&&story->owner->owner==story&&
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
                if(!local||!observer_control::same(*local,link)){out.invalidate();break;}
                if(auto* held=row(*lease);held&&held->role.alive()){
                    // Never reserve an obsolete pending CDB position after
                    // the actual native solver took this same Book lease.
                    const auto now=now_ms();
                    if(held->withdrawn||!held->solved||!held->solved->step||
                       !held->sampled_ms||now<held->sampled_ms||now-held->sampled_ms>=150){
                        out.invalidate();break;
                    }
                    const auto& p=held->solved->seed.body.position;
                    if(!out.add(Fvector().set(p[0]*.01f,p[1]*.01f,p[2]*.01f))){out.invalidate();break;}
                    continue;
                }
                if(!book_.observe(*lease,[&](Body& b){return out.add(b.reserved_position());})){out.invalidate();break;}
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
        frame_live_=false;for(auto& row:rows_)if(row){
            // Preserve only the exact old role inverse tombstone until its
            // actual Registry has detached its solver/actor. A still-alive
            // role cannot fall back to the pending Book or another source.
            if(row->role.alive()){row->withdrawn=true;row->armed=false;row->solved.reset();}
            else row.reset();
        }
        book_.clear();scope_={};listener_={};writer_={};frame_=0;owner_thread_={};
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
               Device.Paused()||!g_pGamePersistent||(g_pGamePersistent->IsMainMenuActive()&&!runtime::shared_host_menu_running())||
               runtime::campaign_actions_blocked()||native::ordinary_host_pending()||
               !g_pGameLevel||!actor||actor!=g_actor||actor->getDestroy()||!actor->getReady()||!actor->g_Alive()||
               Level().CurrentControlEntity()!=actor||!Level().IsServer()||!IsGameTypeSingle()||!psNET_direct_connect||
               !Level().Server||!Level().bReady||!Level().pLevel||!g_ai_space||!g_ai_space->get_alife()){
                join_trace::note(blocked?"host: campaign actions are blocked":Device.Paused()?"host: game is paused":
                    native::ordinary_host_pending()?"host: an ordinary connection is still pending":"host: owner frame is not ready");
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
                join_trace::note(!exact_clients?"host: unexpected number of native clients":
                    !mesh||!static_walk::ready(*mesh)?"host: level collision mesh is not ready":"host: host character state is not eligible");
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
                if(!endpoint.prepare_checkpoint_native_link(request,writer,true))
                    join_trace::note("host: cannot publish the live world snapshot to the guest");
            }
            const auto links=endpoint.checkpoint_native_pending_links();
            if(links.world!=scope.world||links.size>bootstrap::max_managed_guests||links.size>links.members.size()){
                clear();return false;
            }
            if(!links.size&&!requests.empty())join_trace::note("host: waiting for the guest to acknowledge the world snapshot");
            observer_control::Links verified{};verified.world=scope.world;
            std::array<const Request*,bootstrap::max_managed_guests> selected{};
            for(std::size_t n=0;n<links.size;++n){
                const auto& link=links.members[n];
                // NativeRequest is one-shot. Once the actual solver owns
                // this Book Lease, retain it by persistent authenticated
                // native member/link/role, without reopening that request.
                Row* held=nullptr;
                for(auto& row:rows_)if(row&&row->role.alive()&&!row->withdrawn&&row->lease.alive()&&
                    row->lease.control_lifetime().same(link.socket)&&bootstrap::same(row->lease.offer(),link.offer)){
                    const auto member=endpoint.checkpoint_native_member_binding(row->lease,writer);
                    if(!member||!observer_action::same(*member,row->request.member())||held){clear();return false;}
                    held=&*row;
                }
                if(held){
                    if(!observer_control::matching(scope,link)){clear();return false;}
                    for(std::size_t i=0;i<verified.size;++i)if(verified.members[i].socket.same(link.socket)||
                        verified.members[i].offer.token.peer==link.offer.token.peer){clear();return false;}
                    verified.members[verified.size++]=link;continue;
                }
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
                // A real already-bound dormant descriptor can retain its
                // exact Book body during the signed setup hold, despite
                // intentionally expired stationary ACK/NativeRequest. No
                // new Body/lease can be created from this proof.
                Row* setup=nullptr;
                for(auto& row:rows_)if(row&&row->armed&&!row->withdrawn&&!row->role.alive()&&row->lease.alive()&&
                    row->lease.control_lifetime().same(link.socket)&&bootstrap::same(row->lease.offer(),link.offer)&&
                    endpoint.checkpoint_native_context_hold_current(row->lease,writer)){
                    if(setup){clear();return false;}setup=&*row;
                }
                if(setup){
                    if(!observer_control::matching(scope,link)){clear();return false;}
                    for(std::size_t i=0;i<verified.size;++i)if(verified.members[i].socket.same(link.socket)||
                        verified.members[i].offer.token.peer==link.offer.token.peer){clear();return false;}
                    verified.members[verified.size++]=link;continue;
                }
#endif
                const Request* match=nullptr;
                for(const auto& request:requests){
                    const auto* source=bank.source(request);
                    if(!source||!matches(scope,link,request,*source))continue;
                    if(match){clear();return false;}match=&request;
                }
                if(!match){join_trace::note("host: guest link does not match its request");continue;}
                for(std::size_t i=0;i<verified.size;++i)if(verified.members[i].socket.same(link.socket)||
                    verified.members[i].offer.token.peer==link.offer.token.peer||
                    (selected[i]&&observer_action::same(selected[i]->member(),match->member()))){clear();return false;}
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
                if(!request||!reserved.complete()){join_trace::note("host: nearby guest positions are incomplete");return {};}
                const auto fresh=remote_native_owner_startup::inspect(endpoint,listener,*request,installed_content,true);
                if(!fresh||!matches(scope,link,*request,*fresh)||!writer.alive()){join_trace::note("host: second file check of the guest failed");return {};}
                const auto clear=[&](const Fvector& a,const Fvector& b){return dynamic_walk::host_allows(a,b)&&reserved.allows(a,b);};
                const auto stands=[&](const Fvector& p){return placement::standable(*mesh,bounds,p,solid_material)&&clear(p,p);};
                // Flat ground first, then any ground a character can stand on.
                auto spawn=dynamic_walk::nearby_spawn(*mesh,bounds,actor->Position(),stands);
                placement::Refused why;
                if(!spawn)spawn=placement::nearby(*mesh,bounds,actor->Position(),solid_material,
                    [&](const Fvector& p){return clear(p,p);},why);
                if(!spawn){
                    static char text[128];
                    bounded_format(text,"host: no free spot for the guest (ground %u, room %u, wall %u, taken %u); retrying",
                        why.ground,why.room,why.wall,why.taken);
                    join_trace::note(text);return {};
                }
                auto b=Body::at_host(*spawn,story->m_tClassID);
                const auto facing=actor->XFORM().k;
                const auto angle=std::atan2(facing.x,facing.z)/static_walk::rad;
                if(!b||!std::isfinite(angle)||angle<-18001.f||angle>18001.f)return {};
                companion_input::Move initial{};initial.yaw=std::int16_t(std::clamp(std::lround(angle),-18000L,18000L));
                if(!b->stand(initial.yaw,0,stands)||!reserved.add(*spawn)){join_trace::note("host: guest body cannot stand at the chosen spot");return {};}
                return b;
            };
            // A spot that was not free a moment ago can be free now.
            if(const auto now=now_ms();now>=retry_ms_){book_.release_refused();retry_ms_=now+1000;}
            (void)book_.sync(scope,verified,create,reserved.complete());
            for(auto& row:rows_)if(row){
                const auto lease=book_.lease(row->lease.offer().token);
                if(!lease||!lease->same_lifetime(row->lease)){
                    if(row->role.alive()){row->withdrawn=true;row->armed=false;row->solved.reset();}
                    else row.reset();
                }
            }
            // Only Book mints this real control Lease from the actual
            // matching host-created Body and source-link weak lifetimes.
            for(std::size_t n=0;n<verified.size;++n){
                const auto& link=verified.members[n];const auto* request=selected[n];
                const auto lease=book_.lease(link.offer.token);
                if(!lease||!lease->alive()){join_trace::note("host: the guest body was not created");continue;}
                if(auto* held=row(*lease);held&&(held->role.alive()||held->withdrawn))continue; // actual solver owns the lease
                auto* old=row(*lease);
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
                // The signed context recheck does not refresh the old
                // stationary ACK. Only the already armed, retained native
                // body may issue a new real collision sample while the
                // exact context reservation is awaiting that receipt.
                // Never provide this request to selected[] or create().
                if(!request&&old&&old->armed&&!old->withdrawn&&!old->role.alive()&&
                   endpoint.checkpoint_native_context_feedback_due(*lease,writer))request=&old->request;
#endif
                if(!request||!lease->control_lifetime().same(request->link_lifetime()))continue;
                if(!old){
                    for(auto& cell:rows_)if(!cell){
                        cell=Row{*request,*lease,endpoint.arm_checkpoint_native_pending_control(*request,*lease,writer,true)};old=&*cell;break;
                    }
                }
                if(!old||!old->armed||!remote_native_owner_startup::same_request(old->request,*request)||
                   !endpoint.checkpoint_native_pending_control_current(*request,*lease,writer)){
                    join_trace::note("host: the guest body could not be linked to the connection");continue;}
                const auto neighbors=occupied(verified,&link.offer.token);
                // Remain a stationary private owner until the native
                // controller and authenticated input/feedback lane exist.
                // Every exported local seed must still have real collision.
                book_.observe(*lease,[&](Body& b){
                    b.idle_walk();old->obstructed=false;
                    const char* blocked="host: the guest's spot is not usable this frame; waiting";
                    if(!neighbors.complete()||!b.stand(b.walk_yaw(),b.walk_pitch(),[&](const Fvector& p){
                           if(!placement::standable(*mesh,bounds,p,solid_material)){
                               blocked="host: the guest's spot fails the ground check; waiting";return false;}
                           if(!dynamic_walk::host_allows(p,p)){
                               blocked="host: a character or object is on the guest's spot; waiting";return false;}
                           if(!neighbors.allows(p,p)){
                               blocked="host: another guest is on the guest's spot; waiting";return false;}
                           return true;
                       })){
                        // Someone may only be passing through. Send nothing
                        // and offer no seed now, and look again.
                        old->obstructed=true;join_trace::note(blocked);return false;
                    }
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
                    // Only the actual local stationary collision read can
                    // produce the signed pending feedback, never a fake ACK.
                    if(old->armed)if(const auto pose=b.walk_pose())
                        if(!endpoint.publish_checkpoint_native_pending_feedback(*request,*lease,writer,*pose,b.walk_pitch()))
                            join_trace::note("host: guest position was not sent");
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
        for(auto& row:rows_)if(row&&row->armed&&!row->obstructed&&!row->role.alive()&&!row->withdrawn&&remote_native_owner_startup::same_request(row->request,expected)){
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
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
    template<class Visitor>bool visit_held(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
                                        const Lease& expected,Visitor&& inspect){
        if(!frame_current(endpoint,listener,writer)||!endpoint.checkpoint_native_context_hold_current(expected,writer))return false;
        auto* current=row(expected);const auto lease=book_.lease(expected.offer().token);
        const auto member=endpoint.checkpoint_native_member_binding(expected,writer);
        if(!current||!current->armed||current->role.alive()||current->withdrawn||!lease||!lease->same_lifetime(expected)||
           !member||!observer_action::same(*member,current->request.member()))return false;
        bool visited=false;
        book_.observe(*lease,[&](Body& b){
            const auto pose=b.walk_pose();if(!pose||!native_guest_seed::valid({*pose,b.walk_pitch()}))return false;
            inspect(LocalBody{current->request,*lease,*member,scope_,{*pose,b.walk_pitch()},now_ms()});
            visited=true;return true;
        });
        return visited&&frame_current(endpoint,listener,writer)&&endpoint.checkpoint_native_context_hold_current(expected,writer);
    }
#endif
    // Called only by the actual native Registry just before transferring
    // this existing pending Body's input ownership to real stock physics.
    bool hold(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
        const Request& expected,const Lease& lease,const lifetime::Mark& role)noexcept{
        try{
            if(!frame_current(endpoint,listener,writer)||!role.alive()||role.same(lease.body_lifetime())||
               role.same(lease.control_lifetime())||role.same(listener)||role.same(writer))return false;
            auto* exact=row(lease);const auto actual=book_.lease(lease.offer().token);
            const auto member=endpoint.checkpoint_native_member_binding(lease,writer);
            if(!exact||!actual||!actual->same_lifetime(lease)||!exact->armed||exact->withdrawn||exact->role.alive()||
               !remote_native_owner_startup::same_request(exact->request,expected)||!member||
               !observer_action::same(*member,expected.member())||
               !endpoint.checkpoint_native_pending_control_current(expected,lease,writer))return false;
            exact->role=role;exact->solved.reset();exact->sampled_ms=0;
            return true;
        }catch(...){return false;}
    }
    bool retire(const Lease& lease,const lifetime::Mark& role)noexcept{
        for(auto& row:rows_)if(row&&row->lease.same_retirement_lifetime(lease)&&row->role.same_retirement_origin(role)){
            row->role={};row->withdrawn=true;row->armed=false;row->solved.reset();return true;
        }
        return false;
    }
private:
    std::vector<ActiveBody> active_rows(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,bool stock_condition)const{
        std::vector<ActiveBody> out;
        if(!frame_current(endpoint,listener,writer,stock_condition))return out;
        for(const auto& row:rows_)if(row&&row->role.alive()&&!row->withdrawn){
            const auto lease=book_.lease(row->lease.offer().token);
            if(!lease||!lease->same_lifetime(row->lease))continue;
            const auto member=endpoint.checkpoint_native_member_binding(*lease,writer);
            if(!member||!observer_action::same(*member,row->request.member()))continue;
            out.push_back({*lease,*member,scope_,row->role,row->solved,row->sampled_ms});
        }
        return out;
    }
public:
    std::vector<ActiveBody> active(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer)const{
        return active_rows(endpoint,listener,writer,false);
    }
    // CGamePersistent invokes the stock actor scheduler before CLevel's
    // regular owner update. Read the immediately preceding Book only for
    // a synchronous stock condition event. Registry still proves the
    // unchanged actual native physics step, role and complete private bag.
    std::vector<ActiveBody> active_for_stock_condition(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer)const{
        auto rows=active_rows(endpoint,listener,writer,true);const auto now=now_ms();
        for(const auto& row:rows)if(!row.solved||!row.sampled_ms||now<row.sampled_ms||
           now-row.sampled_ms>=bootstrap::observed_grace_ms)return {};
        return rows;
    }
    bool record_active(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
        const Lease& lease,const lifetime::Mark& role,const native_guest_seed::Solved& solved)noexcept{
        try{
            if(!frame_current(endpoint,listener,writer)||!native_guest_seed::valid(solved.seed)||!solved.step||!solved.rig)return false;
            auto* actual=row(lease);
            const auto member=endpoint.checkpoint_native_member_binding(lease,writer);
            if(!actual||actual->withdrawn||!actual->role.same(role)||!member||
               !observer_action::same(*member,actual->request.member())||
               (actual->solved&&solved.step<=actual->solved->step))return false;
            actual->solved=solved;actual->sampled_ms=now_ms();return true;
        }catch(...){return false;}
    }
};
}
#endif
