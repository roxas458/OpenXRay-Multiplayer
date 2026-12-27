#pragma once
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
#include "native_guest_host_owner.hpp"
#include "native_guest_runtime_bridge.hpp"
#include "native_guest_registry.hpp"
#include "pending_resident_actor.hpp"
#include "native_guest_game_host.hpp"

// Actual stock Registry construction for a separate authenticated pending
// owner. A signed pending feedback receipt from the real Book-issued body
// is mandatory. Until that network API exists, this owner cannot activate.
// The retained Endpoint reference is protected by the same exclusive native
// borrow Fence as the stock fixture, with a different authenticated origin.
namespace oxrmp::native_guest_host_runtime::remote_pending {
class Owner final {
    using Borrow=native::PreparedTransportBorrow;
    using Registry=native_guest::Registry;
    using Lease=observer_control::Lease;
    using Body=resident::AuthenticatedPendingBodies::LocalBody;
    native_guest_host_owner::Slot<Registry,Borrow> owner_;
    observer_control::Scope scope_{};
    lifetime::Mark listener_,writer_;
    const IClient* host_{};
    std::vector<Body> bodies_;
    std::uint32_t frame_{};
    struct Anchor {xrServer* server{};CSE_ALifeCreatureActor* story{};xrClientData* host{};};
    std::optional<Anchor> anchor()const{
        if(!scope_.active()||!g_pGameLevel||&Level()!=scope_.scene||Level().Server!=scope_.server||
           !g_ai_space||!g_ai_space->get_alife()||!g_ai_space->get_alife()->initialized())return {};
        auto& sim=g_ai_space->alife();auto* server=Level().Server;auto* story=sim.graph().actor();auto* local=server->GetServerClient();
        if(!story||story!=scope_.story||story->ID!=0||!local||(host_&&local!=host_)||
           !local->flags.bLocal||!local->flags.bConnected||story->owner!=local||local->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||
           server->ID_to_entity(story->ID)!=story||server->ID_to_client(local->ID)!=local||
           sim.objects().object(story->ID,true)!=story||!story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor"))return {};
        return Anchor{server,story,local};
    }
    std::optional<Body> current_body(const Lease& lease)const{
        const auto* borrow=owner_.borrow();if(!borrow||!borrow->endpoint||frame_!=Device.dwFrame||!listener_.alive()||!writer_.alive()||
           !anchor()||Device.Paused()||!native::is_host()||!native::shared_campaign())return {};
        const auto member=native::current_prepared_guest_transport(borrow->ticket,owner_.mark(),lease);
        if(!member)return {};
        std::optional<Body> out;
        for(const auto& old:bodies_)if(old.lease.same_lifetime(lease)&&observer_action::same(old.member,*member)){
            const bool actual=resident::pending_residents().visit_authenticated_body(*borrow->endpoint,listener_,writer_,old.request,[&](const Body& body){
                if(body.lease.same_lifetime(lease)&&scope_.same(body.scope)&&observer_action::same(body.member,*member)&&
                   borrow->endpoint->checkpoint_native_pending_feedback_current(body.request,body.lease,writer_,body.seed.body,body.seed.pitch))out=body;
            });
            return actual?out:std::nullopt;
        }
        return {};
    }
    bool current()const{for(const auto& row:bodies_)if(current_body(row.lease))return true;return false;}
    bool excluded(u16 id,const CSE_Abstract* entity)const{
        const auto actual=anchor();
        if(!actual||!entity||entity==static_cast<CSE_Abstract*>(actual->story)||id==UINT16_MAX||id==actual->story->ID)return false;
        const auto* found=actual->server->ID_to_entity(id);
        return (!found||found==entity)&&!g_ai_space->alife().objects().object(id,true)&&!Level().Objects.net_Find(id);
    }
    static bool before_reset(void* context,const void* endpoint,std::uint64_t epoch){
        auto& self=*static_cast<Owner*>(context);const auto* borrowed=self.owner_.borrow();
        return borrowed&&borrowed->endpoint==endpoint&&borrowed->epoch==epoch&&self.close();
    }
public:
    bool close()noexcept{
        try{
            if(!owner_.owner_thread())return false;
            if(!owner_.close(!owner_.needs_anchor()||bool(anchor()),[](const Borrow& b,const lifetime::Mark& mark){
                return native::release_prepared_guest_transport(b.ticket,mark);
            }))return false;
            scope_={};listener_={};writer_={};host_=nullptr;bodies_.clear();frame_=0;return true;
        }catch(...){return false;}
    }
    bool checkpoint_clear()noexcept{
        return owner_.idle()||owner_.frame([](Registry& registry,const Borrow&){return registry.checkpoint_clear();});
    }
    bool update(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
                const remote_native_owner_startup::Bank& bank,const checkpoint_transfer::Digest& content){
        try{
            if(!owner_.owner_thread()||!listener.alive()||!writer.alive()||!endpoint.attached_checkpoint_transfer_listener(listener))
                return close();
            std::vector<Body> actual;
            for(const auto& request:endpoint.checkpoint_native_guest_requests()){
                const auto* source=bank.source(request);
                if(!source||!source->current(request)||request.content_digest()!=content)continue;
                (void)resident::pending_residents().visit_authenticated_body(endpoint,listener,writer,request,[&](const Body& body){
                    if(endpoint.checkpoint_native_pending_feedback_current(request,body.lease,writer,body.seed.body,body.seed.pitch))
                        actual.push_back(body);
                });
            }
            if(actual.empty()||actual.size()>bootstrap::max_managed_guests)return close();
            for(const auto& body:actual)if(!actual.front().scope.same(body.scope))return close();
            if(!owner_.idle()&&(!scope_.same(actual.front().scope)||!listener_.same(listener)||!writer_.same(writer)))return close();
            if(owner_.idle()){
                scope_=actual.front().scope;
                const auto a=anchor();if(!a||a->server->GetClientsCount()!=1||!psNET_direct_connect||!OnServer()||
                    !Level().IsServer()||!Level().bReady||!Level().pLevel||!g_actor||g_actor->getDestroy()||
                    !g_actor->getReady()||!g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor)return close();
                auto* game=dynamic_cast<game_sv_Single*>(a->server->GetGameState());
                auto* local_game=dynamic_cast<game_cl_Single*>(Level().game);
                if(!game||!local_game||!game->custom_sls_default()||&game->alife()!=&g_ai_space->alife()||
                    game->Type()!=eGameIDSingle||local_game->Type()!=eGameIDSingle)return close();
                host_=a->host;listener_=listener;writer_=writer;
                const auto mark=owner_.begin();if(!mark.alive())return close();
                auto borrow=native::acquire_remote_prepared_guest_transport(actual.front().request,actual.front().lease,writer,mark,this,before_reset);
                if(!borrow)return close();
                if(!owner_.adopt(std::move(*borrow)))std::abort();
                const auto* held=owner_.borrow();
                if(!held||held->endpoint!=&endpoint||!held->lease.same_lifetime(actual.front().lease)||
                   !observer_action::same(held->member,actual.front().member))return close();
                auto registry=std::make_unique<Registry>(endpoint,*a->server,*a->story,*a->host,scope_,
                    [this]{return current();},
                    [this](u16 id,const CSE_Abstract* entity){return excluded(id,entity);},
                    [this](const Lease& lease)->std::optional<Registry::Seed>{
                        const auto body=current_body(lease);return body?std::optional<Registry::Seed>{{body->seed.body,body->seed.pitch}}:std::nullopt;
                    },
                    [this](const Lease& lease)->std::optional<native_guest_actor::GameClock>{
                        const auto body=current_body(lease);const auto* borrow=owner_.borrow();
                        if(!body||!borrow||!borrow->endpoint)return {};
                        // current_body already required the actual signed
                        // receipt for this same local collision/Book sample.
                        return native_guest_game_host::capture_authenticated(
                            {body->lease,body->scope,body->seed,body->sampled_ms},*borrow->endpoint,body->request,writer_);
                    });
                const native_guest_lifecycle::Scope gate_scope{a->server,static_cast<IPureServer*>(a->server),
                    &Level(),static_cast<IClient*>(a->host),static_cast<CSE_Abstract*>(a->story),a->story->ID};
                if(!registry->attach_lifecycle(native_guest_lifecycle::fixture_engine_gate(),gate_scope)||
                   !registry->enable_authenticated_pending(listener,writer)){
                    registry.reset();return close();
                }
                if(!owner_.install(registry))std::abort();
            }
            const auto* borrow=owner_.borrow();if(!borrow||borrow->endpoint!=&endpoint)return close();
            std::vector<Lease> leases;for(const auto& body:actual)leases.push_back(body.lease);
            const auto members=native::sync_prepared_guest_transport(borrow->ticket,owner_.mark(),leases);
            if(!members||members->empty())return close();
            std::vector<Registry::AuthenticatedFrameMember> desired;
            bodies_.clear();
            for(const auto& member:*members)for(const auto& body:actual)if(member.lease.same_lifetime(body.lease)&&observer_action::same(member.member,body.member)){
                bodies_.push_back(body);desired.push_back({body.request,body.lease});
            }
            frame_=Device.dwFrame;
            if(desired.empty()||!current())return close();
            // The real stock xrClientData/CSE row is created and excluded
            // under the independently verified common writer and body proof.
            // No legacy actor publication, managed ruck or native role ACK.
            if(!owner_.frame([&](Registry& registry,const Borrow&){return registry.frame_authenticated_pending(desired,content);}))return close();
            return true;
        }catch(...){return close();}
    }
};
inline Owner& native_owner(){static Owner value;return value;}
}
#endif
