#pragma once
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
#include "native_guest_host_owner.hpp"
#include "native_guest_runtime_bridge.hpp"
#include "native_guest_registry.hpp"
#include "join_trace.hpp"
#include "bounded_format.hpp"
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
    using Active=resident::AuthenticatedPendingBodies::ActiveBody;
    native_guest_host_owner::Slot<Registry,Borrow> owner_;
    observer_control::Scope scope_{};
    lifetime::Mark listener_,writer_;
    const IClient* host_{};
    std::vector<Body> bodies_;
    std::vector<Active> active_;
    std::uint32_t frame_{};
    checkpoint_transfer::Digest installed_content_{};
    bool condition_borrow_{};
    struct Anchor {xrServer* server{};CSE_ALifeCreatureActor* story{};xrClientData* host{};};
    std::optional<Anchor> anchor()const{
        if(!scope_.active()||!g_pGameLevel||&Level()!=scope_.scene||Level().Server!=scope_.server||
           !g_ai_space||!g_ai_space->get_alife()||!g_ai_space->get_alife()->initialized())return {};
        auto& sim=g_ai_space->alife();auto* server=Level().Server;auto* story=sim.graph().actor();auto* local=server->GetServerClient();
        if(!story||story!=scope_.story||story->ID!=0||!local||(host_&&local!=host_)||
           !local->flags.bLocal||!local->flags.bConnected||story->owner!=local||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||
           server->ID_to_entity(story->ID)!=story||server->ID_to_client(local->ID)!=local||
           sim.objects().object(story->ID,true)!=story||!story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor"))return {};
        return Anchor{server,story,story->owner};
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
            if(actual&&out)return out;
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
            // Already owned real descriptor only: continue actual local
            // Game/actor readback while old stationary ACK is suppressed.
            if(borrow->endpoint->checkpoint_native_context_hold_current(lease,writer_)&&
               resident::pending_residents().visit_authenticated_held_body(*borrow->endpoint,listener_,writer_,lease,[&](const Body& body){
                   if(body.lease.same_lifetime(lease)&&scope_.same(body.scope)&&observer_action::same(body.member,*member))out=body;
               }))return out;
#endif
            return {};
        }
        return {};
    }
    std::optional<Active> current_active(const Lease& lease)const{
        const auto* borrow=owner_.borrow();if(!borrow||!borrow->endpoint||frame_!=Device.dwFrame||
           !listener_.alive()||!writer_.alive()||!anchor()||Device.Paused())return {};
        const auto member=native::current_prepared_guest_transport(borrow->ticket,owner_.mark(),lease);
        if(!member)return {};
        for(const auto& body:resident::pending_residents().authenticated_active_bodies(*borrow->endpoint,listener_,writer_))
            if(body.lease.same_lifetime(lease)&&body.role.alive()&&scope_.same(body.scope)&&observer_action::same(body.member,*member))return body;
        return {};
    }
    bool condition_cohort_current()const{
        const auto* borrow=owner_.borrow();
        if(!condition_borrow_||!borrow||!borrow->endpoint||!anchor()||!listener_.alive()||!writer_.alive()||
           Device.Paused()||!bodies_.empty()||active_.empty()||
           (frame_!=Device.dwFrame&&(!frame_||frame_==UINT32_MAX||frame_+1u!=Device.dwFrame)))return false;
        const auto rows=resident::pending_residents().authenticated_condition_bodies(*borrow->endpoint,listener_,writer_);
        if(rows.size()!=active_.size())return false;
        for(const auto& held:active_){
            const auto member=native::current_prepared_guest_transport(borrow->ticket,owner_.mark(),held.lease);
            if(!member||!observer_action::same(*member,held.member))return false;
            const auto found=std::count_if(rows.begin(),rows.end(),[&](const Active& row){
                return row.lease.same_lifetime(held.lease)&&row.role.same(held.role)&&scope_.same(row.scope)&&
                    observer_action::same(row.member,held.member)&&row.solved.has_value();
            });
            if(found!=1)return false;
        }
        return true;
    }
    bool current()const{
        if(condition_borrow_)return condition_cohort_current();
        for(const auto& row:bodies_)if(current_body(row.lease)||current_active(row.lease))return true;
        for(const auto& row:active_)if(current_active(row.lease))return true;
        return false;
    }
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
            scope_={};listener_={};writer_={};host_=nullptr;bodies_.clear();active_.clear();frame_=0;installed_content_={};return true;
        }catch(...){return false;}
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT) && defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    bool supplemental_pending()noexcept{
        auto* registry=owner_.registry();return registry&&registry->supplemental_pending();
    }
    std::optional<remote_live_group_save::LateCapture> capture_late(const remote_live_group_save::Source& source,std::uint32_t generation)noexcept{
        std::optional<remote_live_group_save::LateCapture> out;
        if(!owner_.owner_thread()||owner_.idle()||frame_!=Device.dwFrame)return {};
        (void)owner_.frame([&](Registry& registry,const Borrow&){out=registry.capture_remote_late(source,installed_content_,generation);return true;});
        return out;
    }
#endif
    bool has_native_roles()const noexcept{return !owner_.idle();} // pending/retiring owner also blocks unvoted manual load
    bool checkpoint_clear()noexcept{
        return owner_.idle()||owner_.frame([](Registry& registry,const Borrow&){return registry.checkpoint_clear();});
    }
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    // Fault-only presence is distinct from the strict condition transaction.
    // The genuine stock final may arrive while a current active role is
    // awaiting its next solved sample. An admitted receipt is not a hit.
    bool emission_role_witness(const managed_scripted_emission::World& world)const noexcept{
        try{
            const auto* borrow=owner_.borrow();
            if(!owner_.owner_thread()||!borrow||!borrow->endpoint||!anchor()||!listener_.alive()||!writer_.alive()||
               scope_.session!=world.epoch||scope_.level!=world.level||scope_.world!=world.generation)return false;
            if(!borrow->endpoint->attached_checkpoint_transfer_listener(listener_))return false;
            for(const auto& receipt:borrow->endpoint->checkpoint_native_host_receipts())
                if(receipt.live()&&receipt.side()==checkpoint_transfer::NativeSide::host){
                    for(const auto& row:active_)if(row.role.same(receipt.owner_lifetime())&&
                        row.lease.control_lifetime().same(receipt.link_lifetime())&&observer_action::same(row.member,receipt.member()))return true;
                    // Receipt may have activated after the previous pending
                    // owner frame unwound. Exact request/offer/bytes still
                    // witness that actual admitted role for fault-only hold.
                    for(const auto& row:bodies_)if(row.lease.control_lifetime().same(receipt.link_lifetime())&&
                        observer_action::same(row.member,receipt.member())&&row.request.request_serial()==receipt.request_serial()&&
                        bootstrap::same(row.request.offer(),receipt.offer())&&row.request.digest()==receipt.digest()&&
                        row.request.content_digest()==receipt.content_digest())return true;
                }
            return false;
        }catch(...){return false;}
    }
    template<class Targets,class Inspect,class Prepare,class Verify>
    managed_scripted_emission::Result apply_cop_party(const managed_scripted_emission::Pulse& event,Targets& targets,
            Inspect&& inspect,Prepare&& prepare,Verify&& source_current)noexcept{
        namespace se=managed_scripted_emission;
        if(!owner_.owner_thread()||owner_.idle()||condition_borrow_)return se::Result::unavailable;
        struct End{bool& flag;~End(){flag=false;}} end{condition_borrow_};condition_borrow_=true;
        if(!condition_cohort_current())return se::Result::unavailable;
        auto result=se::Result::unavailable;
        return owner_.frame([&](Registry& registry,const Borrow&){
            result=registry.apply_remote_cop_party(event,targets,inspect,prepare,source_current);return true;
        })?result:se::Result::unavailable;
    }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
    // The original UI, scheduler and stock clock hooks may run before the
    // normal Level owner tick. Borrow the exact current/previous Book only
    // inside this specific sleep transaction, never as visual authority.
    template<class Call>bool sleep_condition_frame(Call&& cb)noexcept{
        if(!owner_.owner_thread()||owner_.idle()||condition_borrow_)return false;
        struct End{bool& flag;~End(){flag=false;}} end{condition_borrow_};condition_borrow_=true;
        if(!condition_cohort_current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return cb(registry);})&&condition_cohort_current();
    }
    template<class Visitor>bool visit_sleep_party(Visitor&& inspect)noexcept{
        return sleep_condition_frame([&](Registry& r){return r.visit_remote_sleep_party(inspect);});
    }
    template<class Callback>bool with_sleep_party(const std::vector<Lease>& expected,Callback&& cb)noexcept{
        return sleep_condition_frame([&](Registry& r){return r.with_remote_sleep_party(expected,cb);});
    }
    std::optional<native_party_sleep::Vote> sleep_vote(const Lease& lease,std::uint64_t ticket)const noexcept{
        const auto* borrow=owner_.borrow();return borrow&&borrow->endpoint?borrow->endpoint->checkpoint_native_sleep_vote(lease,ticket):std::nullopt;
    }
    bool cancel_sleep_plan(const Lease& lease,const managed_sleep::Scope& exact)noexcept{
        if(!exact.role.alive())return true; // retired exact private role destroyed its own plan
        if(!owner_.owner_thread()||owner_.idle())return false;
        return owner_.frame([&](Registry& r,const Borrow&){return r.sleep_cancel_prepared(lease,exact);});
    }
    bool cancel_sleep_vote(const Lease& lease,std::uint64_t ticket)noexcept{
        const auto* borrow=owner_.borrow();
        if(!borrow||!borrow->endpoint)return !lease.alive();
        const auto vote=borrow->endpoint->checkpoint_native_sleep_vote(lease,ticket);
        if(!vote)return !lease.alive();
        if(native_party_sleep::terminal(*vote))return true;
        return borrow->endpoint->cancel_checkpoint_native_sleep(ticket);
    }
#endif
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    template<class Call>bool zone_condition_frame(Call&& cb)noexcept{
        if(!owner_.owner_thread()||owner_.idle()||condition_borrow_)return false;
        struct End{bool& flag;~End(){flag=false;}} end{condition_borrow_};condition_borrow_=true;
        if(!condition_cohort_current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return cb(registry);})&&condition_cohort_current();
    }
    template<class Visitor>bool visit_zone_party(Visitor&& inspect)noexcept{
        return zone_condition_frame([&](Registry& r){return r.visit_remote_zone_party(inspect);});
    }
    template<class Visitor>bool with_zone_member(const Lease& lease,Visitor&& inspect)noexcept{
        return zone_condition_frame([&](Registry& r){return r.with_remote_zone_member(lease,inspect);});
    }
#endif
    template<class Visitor>bool visit_visuals(Visitor&& inspect)noexcept{
        if(!owner_.owner_thread()||owner_.idle()||frame_!=Device.dwFrame||!anchor()||
           !listener_.alive()||!writer_.alive()||Device.Paused())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.visit_remote_visuals(
            [&](const CActor& actor,const Lease& lease,const personal::Binding& member,const lifetime::Mark& role,
                const native_guest_role::Frame& acknowledged,const native_guest_actor::Observation& pose,
                const native_solved_body::NativeSample& initial,const guest_motion::SolvedBody& solved,Direction direction,bool gear_admitted,
                const std::optional<native_pm_presentation::Sample>& paid,const party_gadget::Mount& detector){
                // The authenticated Book already stored the calculated real
                // native solve rig, with its exact held identity. Borrow a
                // value-only copy from this same active member and step. No
                // second animation advance, generic CActor render, or fallback.
                std::optional<managed_avatar::Frame> rig;
                const auto active=current_active(lease);
                const auto now=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count());
                if(active&&active->role.same(role)&&observer_action::same(active->member,member)&&active->solved&&
                   active->sampled_ms&&now>=active->sampled_ms&&now-active->sampled_ms<bootstrap::observed_grace_ms&&
                   active->solved->step==solved.step&&active->solved->seed.body==pose.body&&active->solved->seed.pitch==pose.pitch&&
                   active->solved->rig&&active->solved->rig->step==solved.step&&active->solved->rig->bones.id==pose.id&&
                   managed_avatar::valid(*active->solved->rig,pose.body))rig=active->solved->rig;
                inspect(actor,lease,member,role,acknowledged,pose,initial,solved,direction,gear_admitted,paid,detector,rig);
            },true);});
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    template<class Visitor>bool visit_alife_presence(Visitor&& inspect)noexcept{
        try{
            if(!owner_.owner_thread()||owner_.idle()||frame_!=Device.dwFrame||!anchor()||
               !listener_.alive()||!writer_.alive()||Device.Paused())return false;
            const bool complete=owner_.frame([&](Registry& registry,const Borrow&){
                return registry.visit_remote_alife_presence([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
                    const Lease& lease,const personal::Binding& member,const lifetime::Mark& role,
                    const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
                    const auto active=current_active(lease);
                    const auto now=std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now().time_since_epoch()).count());
                    if(!active||!active->role.same(role)||!observer_action::same(active->member,member)||!active->solved||
                       !active->sampled_ms||now<active->sampled_ms||now-active->sampled_ms>=bootstrap::observed_grace_ms||
                       active->solved->step!=solved.step||!(active->solved->seed.body==pose.body)||active->solved->seed.pitch!=pose.pitch){
                        return; // unavailable member never contributes a coordinate
                    }
                    inspect(actor,entity,lease,pose,solved);
                });
            });
            return complete&&frame_==Device.dwFrame&&anchor()&&listener_.alive()&&writer_.alive()&&!Device.Paused();
        }catch(...){return false;}
    }
    template<class Visitor>bool visit_ai_sensory(Visitor&& inspect)noexcept{
        try{
            if(!owner_.owner_thread()||owner_.idle()||frame_!=Device.dwFrame||!anchor()||
               !listener_.alive()||!writer_.alive()||Device.Paused())return false;
            return owner_.frame([&](Registry& registry,const Borrow&){return registry.visit_remote_sensory_party(std::forward<Visitor>(inspect));});
        }catch(...){return false;}
    }
    template<class Visitor>bool with_ai_member(const Lease& expected,Visitor&& inspect)noexcept{
        try{
            if(!owner_.owner_thread()||owner_.idle()||frame_!=Device.dwFrame||!anchor()||
               !listener_.alive()||!writer_.alive()||Device.Paused()||!current_active(expected))return false;
            return owner_.frame([&](Registry& registry,const Borrow&){
                return registry.visit_remote_ai_member(expected,[&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
                    const Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
                        if(lease.same_lifetime(expected))inspect(registry,actor,entity,lease,pose,solved);
                    })&&bool(current_active(expected));
            });
        }catch(...){return false;}
    }
#endif
    bool flight_owner_current(const managed_projectile::GuestBirth& birth,const personal::Binding& member,const Lease& lease)noexcept{
        try{
            const auto active=current_active(lease);
            if(!owner_.owner_thread()||!active||!observer_action::same(active->member,member)||!active->role.same(birth.role))return false;
            return owner_.frame([&](Registry& registry,const Borrow&){
                return registry.managed_flight_owner_current(birth,member,lease)&&bool(current_active(lease));
            });
        }catch(...){return false;}
    }
    std::vector<host_transfer_ui::Target> stock_menu_targets(CInventoryItem& item){
        auto* registry=owner_.registry();return registry?registry->stock_menu_transfer_targets(item):std::vector<host_transfer_ui::Target>{};
    }
    bool stage_stock_menu_transfer(CInventoryItem& item,const host_transfer_ui::Target& target,std::uint64_t cookie,bool ru){
        auto* registry=owner_.registry();return registry&&registry->stage_stock_menu_transfer(item,target,cookie,ru);
    }
    std::optional<remote_live_group_save::Images> capture_checkpoint(const remote_live_group_save::Source& source)noexcept{
        if(!owner_.owner_thread())return {};
        auto images=Registry::detached_remote_checkpoint(source);if(!images)return {};
        if(!owner_.idle()&&!owner_.frame([&](Registry& registry,const Borrow&){return registry.capture_remote_checkpoint(source,*images);}))return {};
        return images;
    }
#endif
    bool refuse(unsigned line=__builtin_LINE())noexcept{
        join_trace::note("host: guest character registry refused",line);return close();
    }
    bool update(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
                const remote_native_owner_startup::Bank& bank,const checkpoint_transfer::Digest& content){
        try{
            if(!owner_.owner_thread()||!listener.alive()||!writer.alive()||!endpoint.attached_checkpoint_transfer_listener(listener))
                return refuse();
            std::vector<Body> actual;
            for(const auto& request:endpoint.checkpoint_native_guest_requests()){
                const auto* source=bank.source(request);
                if(!source||!source->current(request)||request.content_digest()!=content)continue;
                bool read=false;
                (void)resident::pending_residents().visit_authenticated_body(endpoint,listener,writer,request,[&](const Body& body){
                    read=true;
                    if(endpoint.checkpoint_native_pending_feedback_current(request,body.lease,writer,body.seed.body,body.seed.pitch)){
                        actual.push_back(body);return;
                    }
                    const auto ack=endpoint.checkpoint_native_pending_ack_status(body.lease);
                    static char text[160];
                    bounded_format(text,"host: waiting for the guest to confirm its character position (sent %u, answered %u, accepted %u, delay %u ms)",
                        ack.sent,ack.answered,ack.accepted,ack.answer_ms);
                    join_trace::note(text);
                });
                if(!read)join_trace::note("host: the waiting guest character is not readable this frame");
            }
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
            if(!owner_.idle())for(const auto& old:bodies_){
                if(!endpoint.checkpoint_native_context_hold_current(old.lease,writer)||
                   std::any_of(actual.begin(),actual.end(),[&](const Body& body){return body.lease.same_lifetime(old.lease);}))continue;
                (void)resident::pending_residents().visit_authenticated_held_body(endpoint,listener,writer,old.lease,[&](const Body& body){
                    if(body.lease.same_lifetime(old.lease)&&observer_action::same(body.member,old.member))actual.push_back(body);
                });
            }
#endif
            auto active=resident::pending_residents().authenticated_active_bodies(endpoint,listener,writer);
            if(actual.empty()&&active.empty())return close(); // nobody has joined yet: nothing to log
            if(actual.size()+active.size()>bootstrap::max_managed_guests)return refuse();
            const auto& observed_scope=actual.empty()?active.front().scope:actual.front().scope;
            for(const auto& body:actual)if(!observed_scope.same(body.scope))return refuse();
            for(const auto& body:active)if(!observed_scope.same(body.scope))return refuse();
            if(!owner_.idle()&&(!scope_.same(observed_scope)||!listener_.same(listener)||!writer_.same(writer)))return refuse();
            if(owner_.idle()){
                if(actual.empty()||!active.empty())return refuse(); // active owner is never rebuilt from an old lease
                scope_=observed_scope;
                const auto a=anchor();if(!a||a->server->GetClientsCount()!=1||!psNET_direct_connect||!OnServer()||
                    !Level().IsServer()||!Level().bReady||!Level().pLevel||!g_actor||g_actor->getDestroy()||
                    !g_actor->getReady()||!g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor)return refuse();
                auto* game=dynamic_cast<game_sv_Single*>(a->server->GetGameState());
                auto* local_game=dynamic_cast<game_cl_Single*>(Level().game);
                if(!game||!local_game||!game->custom_sls_default()||&game->alife()!=&g_ai_space->alife()||
                    game->Type()!=eGameIDSingle||local_game->Type()!=eGameIDSingle)return refuse();
                host_=a->host;listener_=listener;writer_=writer;
                const auto mark=owner_.begin();if(!mark.alive())return refuse();
                auto borrow=native::acquire_remote_prepared_guest_transport(actual.front().request,actual.front().lease,writer,mark,this,before_reset);
                if(!borrow)return refuse();
                if(!owner_.adopt(std::move(*borrow)))std::abort();
                const auto* held=owner_.borrow();
                if(!held||held->endpoint!=&endpoint||!held->lease.same_lifetime(actual.front().lease)||
                   !observer_action::same(held->member,actual.front().member))return refuse();
                auto registry=std::make_unique<Registry>(endpoint,*a->server,*a->story,*a->host,scope_,
                    [this]{return current();},
                    [this](u16 id,const CSE_Abstract* entity){return excluded(id,entity);},
                    [this](const Lease& lease)->std::optional<Registry::Seed>{
                        const auto body=current_body(lease);return body?std::optional<Registry::Seed>{{body->seed.body,body->seed.pitch}}:std::nullopt;
                    },
                    [this](const Lease& lease)->std::optional<native_guest_actor::GameClock>{
                        const auto* borrow=owner_.borrow();if(!borrow||!borrow->endpoint)return {};
                        if(const auto active=current_active(lease);active&&active->solved){
                            return native_guest_game_host::capture_authenticated_active(
                                {active->lease,active->scope,active->solved->seed,active->sampled_ms},
                                *borrow->endpoint,active->member,writer_,active->role);
                        }
                        const auto body=current_body(lease);if(!body)return {};
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
                        if(borrow->endpoint->checkpoint_native_context_hold_current(lease,writer_)){
                            return native_guest_game_host::capture_authenticated_held(
                                {body->lease,body->scope,body->seed,body->sampled_ms},*borrow->endpoint,body->member,writer_);
                        }
#endif
                        // current_body already required the actual signed
                        // receipt for this same local collision/Book sample.
                        return native_guest_game_host::capture_authenticated(
                            {body->lease,body->scope,body->seed,body->sampled_ms},*borrow->endpoint,body->request,writer_);
                    });
                const native_guest_lifecycle::Scope gate_scope{a->server,static_cast<IPureServer*>(a->server),
                    &Level(),static_cast<IClient*>(a->host),static_cast<CSE_Abstract*>(a->story),a->story->ID};
                if(!registry->attach_lifecycle(native_guest_lifecycle::fixture_engine_gate(),gate_scope)||
                   !registry->enable_authenticated_pending(listener,writer)){
                    registry.reset();return refuse();
                }
                if(!owner_.install(registry))std::abort();
            }
            const auto* borrow=owner_.borrow();if(!borrow||borrow->endpoint!=&endpoint)return refuse();
            std::vector<Lease> leases;for(const auto& body:actual)leases.push_back(body.lease);
            for(const auto& body:active)leases.push_back(body.lease);
            const auto members=native::sync_prepared_guest_transport(borrow->ticket,owner_.mark(),leases);
            if(!members||members->empty())return refuse();
            std::vector<Registry::AuthenticatedFrameMember> desired;
            bodies_.clear();active_.clear();
            for(const auto& member:*members){
                for(const auto& body:actual)if(member.lease.same_lifetime(body.lease)&&observer_action::same(member.member,body.member)){
                    bodies_.push_back(body);desired.push_back({body.request,body.lease});
                }
                for(const auto& body:active)if(member.lease.same_lifetime(body.lease)&&observer_action::same(member.member,body.member))
                    active_.push_back(body); // no expired NativeRequest is used here
            }
            frame_=Device.dwFrame;
            installed_content_=content;
            if((desired.empty()&&active_.empty())||!current())return refuse();
            // The real stock xrClientData/CSE row is created and excluded
            // under the independently verified common writer and body proof.
            // No legacy actor publication, managed ruck or native role ACK.
            if(!owner_.frame([&](Registry& registry,const Borrow&){
                // The native stock owner frame must unwind before the
                // strict durable receipt verifier accepts a real role.
                return registry.frame_authenticated_pending(desired,content)&&registry.finish_authenticated_frame();
            }))return refuse();
            return true;
        }catch(...){return refuse();}
    }
};
inline Owner& native_owner(){static Owner value;return value;}
}
#endif
