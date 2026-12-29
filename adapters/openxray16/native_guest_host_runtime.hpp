#pragma once
#include "remote_live_group_save.hpp"
#if defined(OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE)
#if !defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
#error "Native host owner requires the matched stock lifecycle fixture"
#endif
#include "native_guest_host_owner.hpp"
#include "native_guest_runtime_bridge.hpp"
#include "native_guest_registry.hpp"
#include "managed_zone_geometry.hpp"
#include "managed_zone_hooks.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "Level_Bullet_Manager.h"
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
#include "typed_stock_native.hpp"
#endif
#include "native_guest_game_host.hpp"
#include "pending_resident_actor.hpp"
#include "remote_native_registry_owner.hpp"
#include "game_type.h"
#include "xrNetServer/NET_Shared.h"
#include <array>
#include <cstddef>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

namespace oxrmp::native_guest_host_runtime {
// Explicitly local preparation only. One direct-single stock server/owner,
// no new stock client connection, CActor, ALife registration, scene spawn,
// gameplay Ready, stock packet ingress or render takeover. This is a matched
// full-engine *development fixture*, not shipped in the ordinary overlay.
class Runtime final {
    using Borrow=native::PreparedTransportBorrow;
    using Lease=observer_control::Lease;
    using Nomination=native_guest_seed::Nomination;
    using Registry=native_guest::Registry;
    native_guest_host_owner::Slot<Registry,Borrow> owner_;
    struct PeerFrame {native::PreparedParticipant participant;native_guest_host_owner::Freshness fresh;};
    std::vector<PeerFrame> peers_;
    observer_control::Scope scope_{};
    const IClient* host_{};
    std::array<std::optional<Lease>,bootstrap::max_managed_guests> attempted_{};
    struct Anchor {xrServer* server{};CSE_ALifeCreatureActor* story{};xrClientData* host{};};
    static bool enabled()noexcept {
        const auto* a=std::getenv("OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE");
        const auto* b=std::getenv("OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE");
        return a&&b&&std::strcmp(a,"1")==0&&std::strcmp(b,"1")==0;
    }
    // Resolve live engine references, then compare with the stored opaque
    // addresses. Never dereference a cached raw native pointer after teardown.
    static std::optional<Anchor> anchor(const observer_control::Scope& scope,const IClient* expected,bool alive){
        if(!scope.active()||!g_pGameLevel||&Level()!=scope.scene||!Level().Server||Level().Server!=scope.server||
           !g_ai_space||!g_ai_space->get_alife()||!g_ai_space->get_alife()->initialized())return {};
        auto& sim=g_ai_space->alife();auto* server=Level().Server;auto* story=sim.graph().actor();auto* local=server->GetServerClient();
        if(!story||story!=scope.story||!local||(expected&&local!=expected)||!local->flags.bLocal||!local->flags.bConnected||
           !story->owner||story->owner!=local||story->owner->owner!=story||
           !story->m_bALifeControl||!story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||!story->can_save()||
           story->ID!=0||server->ID_to_entity(story->ID)!=story||server->ID_to_client(local->ID)!=local||
           sim.objects().object(story->ID,true)!=story||!story->s_name.c_str()||std::strcmp(story->s_name.c_str(),"actor"))return {};
        if(alive&&(!enabled()||GEnv.isDedicatedServer||!g_pGamePersistent||!psNET_direct_connect||!OnServer()||!Level().bReady||!Level().pLevel||
           !Level().IsServer()||!IsGameTypeSingle()||!native::is_host()||!native::shared_campaign()||
           !g_actor||g_actor->getDestroy()||!g_actor->getReady()||!g_actor->g_Alive()||!story->g_Alive()||
           Level().CurrentControlEntity()!=g_actor||Level().Objects.net_Find(story->ID)!=g_actor||story->ID!=g_actor->ID()))return {};
        if(alive){
            auto* game=dynamic_cast<game_sv_Single*>(server->GetGameState());
            auto* local_game=dynamic_cast<game_cl_Single*>(Level().game);
            const auto count=server->GetClientsCount();
            if(!game||!local_game||!game->custom_sls_default()||&game->alife()!=&sim||
               game->Type()!=eGameIDSingle||local_game->Type()!=eGameIDSingle||
               count<1||count>bootstrap::max_managed_guests+1||server->oxrmp_visible_clients()!=1)return {};
        }
        return Anchor{server,story,story->owner};
    }
    bool attempted(const Lease& lease){
        for(auto& row:attempted_){if(row&&!row->alive())row.reset();if(row&&row->same_lifetime(lease))return true;}
        return false;
    }
    bool acquire_once(const Lease& lease){
        std::optional<Lease>* slot=nullptr;
        for(auto& row:attempted_){if(row&&!row->alive())row.reset();
            if(row&&row->same_lifetime(lease))return false;
            if(!row&&!slot)slot=&row;}
        if(!slot)return false;
        slot->emplace(lease);return true;
    }
    std::optional<Nomination> nomination(const Lease& lease)const{
        const auto sample=resident::pending_residents().prepared_seed(lease);
        if(!sample||!scope_.same(sample->scope)||!anchor(scope_,host_,true))return {};
        return sample;
    }
    std::optional<Nomination> context_observation(const Lease& lease)const{
        const auto sample=resident::pending_residents().observed_seed(lease);
        if(!sample||!scope_.same(sample->scope)||!anchor(scope_,host_,true))return {};
        return sample;
    }
    std::optional<native::PreparedPartyMember> managed_admission_party(const Lease& lease)const{
        const auto* b=owner_.borrow();if(!b||!anchor(scope_,host_,true))return {};
        const auto party=native::current_prepared_guest_party(b->ticket,owner_.mark(),lease);
        if(!party)return {};
        for(const auto& row:peers_)if(row.participant.lease.same_lifetime(lease)&&observer_action::same(row.participant.member,party->member))return party;
        return {};
    }
    bool exact_live(const Lease& lease,const personal::Binding& member)const{
        const auto* b=owner_.borrow();
        if(!b||!anchor(scope_,host_,true))return false;
        const auto live=resident::pending_residents().current_lease(lease.offer().token);
        if(!live||!live->same_lifetime(lease)||!resident::pending_residents().walk_position(lease))return false;
        const auto paired=native::current_prepared_guest_transport(b->ticket,owner_.mark(),lease);
        return paired&&observer_action::same(*paired,member);
    }
    bool current()const{
        for(const auto& p:peers_)if(exact_live(p.participant.lease,p.participant.member))return true;
        return false;
    }
    bool sync_party(){
        const auto* b=owner_.borrow();if(!b||!anchor(scope_,host_,true))return false;
        std::vector<Lease> candidates;
        auto add=[&](const Lease& l){
            for(const auto& old:candidates)if(old.same_lifetime(l))return;
            if(candidates.size()<bootstrap::max_guests)candidates.push_back(l);
        };
        // Refresh prior owners even on a transient unreported pending Body
        // step. Separately nominate new owners only from genuine fresh seeds.
        for(const auto& p:peers_){
            const auto& l=p.participant.lease;
            const auto live=resident::pending_residents().current_lease(l.offer().token);
            if(live&&live->same_lifetime(l))add(*live);
        }
        for(const auto& n:resident::pending_residents().preparation_candidates()){
            if(!scope_.same(n.scope))continue;
            bool retained=false;for(const auto& p:peers_)if(p.participant.lease.same_lifetime(n.lease))retained=true;
            if(retained||!attempted(n.lease))add(n.lease);
        }
        auto selected=native::sync_prepared_guest_transport(b->ticket,owner_.mark(),candidates);
        if(!selected)return false;
        std::vector<PeerFrame> next;next.reserve(selected->size());
        for(const auto& n:*selected){
            const PeerFrame* previous=nullptr;
            for(const auto& p:peers_)if(p.participant.lease.same_lifetime(n.lease)&&observer_action::same(p.participant.member,n.member)){
                previous=&p;break;
            }
            if(previous)next.push_back(*previous);
            else if(acquire_once(n.lease))next.push_back({n,{}});
        }
        peers_=std::move(next);return !peers_.empty();
    }
    static std::uint64_t now_ms()noexcept{
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    bool excluded(u16 id,const CSE_Abstract* entity)const{
        const auto a=anchor(scope_,host_,false);
        if(!a||!entity||entity==static_cast<CSE_Abstract*>(a->story)||id==u16(-1)||id==a->story->ID)return false;
        const auto* found=a->server->ID_to_entity(id);
        // Actual native ALife/Level absence, both pre-map and post-map.
        return (!found||found==entity)&&!g_ai_space->alife().objects().object(id,true)&&!Level().Objects.net_Find(id);
    }
    bool close_impl()noexcept{
        try{
            if(!owner_.owner_thread())return false;
            const bool intact=!owner_.needs_anchor()||bool(anchor(scope_,host_,false));
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
            for(const auto& p:peers_)typed_stock_quest::native::conversation_cancel_managed(p.participant.lease);
#endif
            if(!owner_.close(intact,[](const Borrow& b,const lifetime::Mark& mark){
                return native::release_prepared_guest_transport(b.ticket,mark);
            }))return false;
            scope_={};host_=nullptr;peers_.clear();return true;
        }catch(...){return false;}
    }
    static bool before_reset(void* p,const void* endpoint,std::uint64_t epoch){
        auto& self=*static_cast<Runtime*>(p);
        const auto* b=self.owner_.borrow();
        if(!b||b->endpoint!=endpoint||b->epoch!=epoch)return false;
        return self.close_impl();
    }
    bool drive(){
        auto* registry=owner_.registry();
        if(!owner_.borrow()||!registry||!registry->lifecycle_accepting()||!sync_party()||!current())return false;
        std::vector<Registry::FrameMember> frames;frames.reserve(peers_.size());
        for(auto& peer:peers_){
            const auto& l=peer.participant.lease;
            if(!exact_live(l,peer.participant.member))continue;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            // Actual managed body retains its native solver frame order.
            if(registry->has_managed_role(l)){frames.push_back({l,true});continue;}
#endif
            const auto sample=nomination(l);
            const auto now=now_ms();
            if(sample&&!peer.fresh.same_sample(sample->sampled_ms)&&peer.fresh.remember(sample->sampled_ms,now)){
                frames.push_back({l,true});continue;
            }
            // Existing per-member body may delay a stale/unreported step
            // only within its actual previous sample TTL, never republish.
            if(registry->has_prepared_native_state(l)&&peer.fresh.defer(now))frames.push_back({l,false});
        }
        return owner_.frame([&](Registry& r,const Borrow&){
            if(!r.frame_party(frames))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE) && defined(OXRMP_PREPARED_GUEST_GAME_CONTEXT)
            for(const auto& frame:frames)if(r.has_managed_role(frame.lease))
                (void)r.visit_managed_quest(frame.lease,[](Endpoint& endpoint,const Lease& lease,const guest_story::Book::Ticket& story,const guest_story::Book::Witness& witness){
                    (void)typed_stock_quest::native::conversation_update_managed(endpoint,lease,story,witness);
                });
#endif
            return true;
        });
    }
    void start(){
        if(!enabled()||!psNET_direct_connect||!native::is_host()||!native::shared_campaign())return;
        const auto candidates=resident::pending_residents().preparation_candidates();
        std::vector<Lease> leases;for(const auto& n:candidates)if(!attempted(n.lease)&&anchor(n.scope,nullptr,true))leases.push_back(n.lease);
        if(leases.empty())return;
        const auto mark=owner_.begin();if(!mark.alive())return;
        auto b=native::acquire_prepared_guest_transport(leases,mark,this,before_reset);
        if(!b){close();return;}
        if(!owner_.adopt(std::move(*b)))std::abort(); // live borrow must have an owner until explicit release
        const auto* borrowed=owner_.borrow();
        if(!borrowed||!borrowed->endpoint){close();return;}
        const auto sample=resident::pending_residents().prepared_seed(borrowed->lease);
        if(!sample){close();return;}
        scope_=sample->scope;const auto a=anchor(scope_,nullptr,true);
        if(!a||a->server->GetClientsCount()!=1){close();return;}
        host_=static_cast<IClient*>(a->host);
        if(!sync_party()||!current()){close();return;}
        auto registry=std::make_unique<Registry>(*borrowed->endpoint,*a->server,*a->story,*a->host,scope_,
            [this]{return current();},
            [this](u16 id,const CSE_Abstract* entity){return excluded(id,entity);},
            [this](const Lease& lease)->std::optional<Registry::Seed>{
                const auto n=nomination(lease);return n?std::optional<Registry::Seed>{{n->seed.body,n->seed.pitch}}:std::nullopt;
            },
            [this](const Lease& lease)->std::optional<native_guest_actor::GameClock>{
                const auto n=context_observation(lease);return n?native_guest_game_host::capture(*n):std::nullopt;
            });
        const native_guest_lifecycle::Scope gate_scope{a->server,static_cast<IPureServer*>(a->server),
            &Level(),static_cast<IClient*>(a->host),static_cast<CSE_Abstract*>(a->story),a->story->ID};
        if(!registry->attach_lifecycle(native_guest_lifecycle::fixture_engine_gate(),gate_scope)){
            registry.reset();close();return;
        }
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        const auto* participant=std::getenv("OXRMP_HOST_NATIVE_PARTICIPANT_FIXTURE");
        const auto* resources=std::getenv("OXRMP_HOST_NATIVE_PARTICIPANT_RESOURCES_FIXTURE");
        const bool with_resources=resources&&!std::strcmp(resources,"1");
        if((with_resources&&(!participant||std::strcmp(participant,"1")))||
            (participant&&!std::strcmp(participant,"1")&&!registry->enable_host_participant_fixture(with_resources))){
            registry.reset();close();return;
        }
#endif
        const auto* managed=std::getenv("OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE");
        if(managed&&!std::strcmp(managed,"1")){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
            Registry::ManagedHooks hooks{
                [this](const Lease& l){
                    const auto party=managed_admission_party(l);
                    return party&&resident::pending_residents().managed_available(l,party->roster,party->member);
                },
                [this](const Lease& l,const lifetime::Mark& role){
                    const auto party=managed_admission_party(l); // re-read after actual native preflight
                    return party&&resident::pending_residents().begin_managed(l,role,party->roster,party->member);
                },
                [](const Lease& l,const lifetime::Mark& role){return resident::pending_residents().retire_managed(l,role);},
                [](const Lease& l,const lifetime::Mark& role,const native_guest_seed::Solved& actual){return resident::pending_residents().managed_feedback(l,role,actual);}
            };
            const auto* motion=std::getenv("OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE");
            if(!registry->enable_managed_fixture(std::move(hooks),motion&&!std::strcmp(motion,"1"))){registry.reset();close();return;}
#else
            registry.reset();close();return; // do not silently substitute the pending kinematic path
#endif
        }
        // Native gate is active, but no candidate or native row yet. Transfer
        // the Registry before entering any callbacks that may stage/unwind.
        if(!owner_.install(registry))std::abort();
        if(!drive()){close();return;}
        Msg("OXRMP fixture: matched direct-single native guest owner prepared (not gameplay admission)");
    }
public:
    bool probe_managed_stock_projectile(bool* target_ready=nullptr){
        if(target_ready)*target_ready=false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        auto* registry=owner_.registry();return registry&&current()&&registry->probe_managed_stock_projectile(target_ready);
#else
        return false;
#endif
    }
    template<class Visitor>bool visit_managed_solved(Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
        auto* registry=owner_.registry();return registry&&current()&&registry->visit_managed_solved(std::forward<Visitor>(inspect));
#else
        (void)inspect;return false;
#endif
    }
    template<class Visitor>bool visit_managed_attention(Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        auto* registry=owner_.registry();return registry&&current()&&registry->visit_managed_attention(std::forward<Visitor>(inspect));
#else
        (void)inspect;return false;
#endif
    }
    // Complete read-only native party, not an action dispatch. Keep the
    // owner alive across callbacks and verify each Runtime transport owner
    // both before and after the Registry's exact all-row proof.
    template<class Visitor,class Continuation=std::nullptr_t>bool visit_managed_sensory_party(Visitor&& inspect,Continuation continuation=nullptr){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||peers_.empty()||peers_.size()>bootstrap::max_managed_guests)return false;
        std::vector<std::pair<Lease,personal::Binding>> expected;expected.reserve(peers_.size());
        for(const auto& peer:peers_){
            const auto& p=peer.participant;
            if(!exact_live(p.lease,p.member))return false;
            expected.emplace_back(p.lease,p.member);
        }
        const auto same_party=[&]{
            if(peers_.size()!=expected.size())return false;
            for(const auto& e:expected){
                unsigned matches=0;
                for(const auto& p:peers_)if(p.participant.lease.same_lifetime(e.first)&&observer_action::same(p.participant.member,e.second))++matches;
                if(matches!=1||!exact_live(e.first,e.second))return false;
            }
            return true;
        };
        return same_party()&&owner_.frame([&](Registry& registry,const Borrow&){
            std::size_t n=0;
            const bool complete=registry.visit_managed_sensory_party([&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
                const Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool admitted){
                for(const auto& e:expected)if(lease.same_lifetime(e.first)&&pose.member==e.second.player()){
                    ++n;inspect(actor,entity,lease,pose,solved,admitted);return;
                }
            },continuation);
            return complete&&n==expected.size()&&same_party();
        });
#else
        (void)inspect;(void)continuation;return false;
#endif
    }
    template<class Visitor>bool visit_single_managed_party(Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||peers_.size()!=1)return false;
        const auto lease=peers_.front().participant.lease;
        const auto member=peers_.front().participant.member;
        auto* registry=owner_.registry();
        return registry&&exact_live(lease,member)&&registry->visit_single_managed_party(lease,std::forward<Visitor>(inspect))&&
            peers_.size()==1&&peers_.front().participant.lease.same_lifetime(lease)&&exact_live(lease,member);
#else
        (void)inspect;return false;
#endif
    }
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    template<class Visitor>bool with_sleep_party(const std::vector<Lease>& expected,Visitor&& inspect){
        if(!owner_.owner_thread()||expected.empty()||expected.size()>bootstrap::max_managed_guests)return false;
        const auto same_party=[&]{
            if(peers_.size()!=expected.size())return false;
            for(const auto& lease:expected){
                unsigned found=0;
                for(const auto& row:peers_)if(row.participant.lease.same_lifetime(lease)&&exact_live(lease,row.participant.member))++found;
                if(found!=1)return false;
            }
            return true;
        };
        return same_party()&&owner_.frame([&](Registry& registry,const Borrow&){
            return registry.sleep_party_current(expected)&&inspect(registry,expected)&&registry.sleep_party_current(expected);
        })&&same_party();
    }
    bool cancel_sleep_plan(const Lease& lease,const managed_sleep::Scope& scope)noexcept{
        if(!scope.role.alive())return true;
        // Hold the original Registry's borrow, but intentionally do NOT
        // require exact_live, current ACK, sole-party or ground pose. None
        // of those authorizes a new operation; this inverse merely clears
        // a staged local plan of the still-matching old role.
        if(!owner_.owner_thread()||owner_.idle())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.sleep_cancel_prepared(lease,scope);});
    }
    template<class Verify>managed_scripted_emission::Result apply_scripted_emission(const managed_scripted_emission::Pulse& pulse,
        const Lease& lease,const native_guest_actor::Observation& pose,u64 step,bool sheltered,Verify&& source_current){
        namespace se=managed_scripted_emission;
        if(!owner_.owner_thread()||peers_.size()!=1||!peers_.front().participant.lease.same_lifetime(lease)||
           !exact_live(lease,peers_.front().participant.member))return se::Result::unavailable;
        auto result=se::Result::unavailable;
        const bool current=owner_.frame([&](Registry& registry,const Borrow&){
            result=registry.apply_scripted_emission(pulse,lease,pose,step,sheltered,source_current);return true;
        });
        return current?result:se::Result::unavailable;
    }
    template<class Targets,class Verify>managed_scripted_emission::Result apply_cop_party(const managed_scripted_emission::Pulse& event,
        const Targets& targets,Verify&& source_current){
        namespace se=managed_scripted_emission;
        if(!owner_.owner_thread()||targets.empty()||peers_.size()!=targets.size()||targets.size()>bootstrap::max_managed_guests)return se::Result::unavailable;
        for(const auto& target:targets){
            unsigned matches=0;
            for(const auto& p:peers_)if(p.participant.lease.same_lifetime(target.lease)&&p.participant.member.player()==target.pose.member&&
                exact_live(p.participant.lease,p.participant.member))++matches;
            if(matches!=1)return se::Result::unavailable;
        }
        auto result=se::Result::unavailable;
        const bool current=owner_.frame([&](Registry& registry,const Borrow&){
            result=registry.apply_cop_party(event,targets,source_current);return true;
        });
        return current?result:se::Result::unavailable;
    }
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool managed_flight_owner_current(const managed_projectile::GuestBirth& birth,const personal::Binding& member,const Lease& lease){
        if(!owner_.owner_thread()||!exact_live(lease,member))return false;
        // Hold the existing native owner frame against reentrant teardown,
        // but do not run a new Registry input/solve or require a current ACK.
        return owner_.frame([&](Registry& registry,const Borrow&){
            return registry.managed_flight_owner_current(birth,member,lease)&&exact_live(lease,member);
        });
    }
#endif
    bool managed_projectile_ready(const CActor& actor,const native_guest_actor::Observation& pose,u64 step){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.managed_projectile_ready(actor,pose,step);});
#else
        (void)actor;(void)pose;(void)step;return false;
#endif
    }
    bool record_managed_projectile(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
            const IGameObject& source,const IGameObject& weapon,u16 bone,u16 material,float power,float ap,const Fvector& dir){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.record_managed_projectile(actor,pose,step,serial,source,weapon,bone,material,power,ap,dir);});
#else
        (void)actor;(void)pose;(void)step;(void)serial;(void)source;(void)weapon;(void)bone;(void)material;(void)power;(void)ap;(void)dir;return false;
#endif
    }
    bool managed_melee_role(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64& role){
        role=0;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.managed_melee_role(actor,pose,step,role);});
#else
        (void)actor;(void)pose;(void)step;return false;
#endif
    }
    bool record_managed_melee(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
        const IGameObject& source,const managed_ai_attention_native::MeleeIntent& intent,u16 bone,u16 material,float power,float impulse,const Fvector& dir){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.record_managed_melee(actor,pose,step,serial,source,intent,bone,material,power,impulse,dir);});
#else
        (void)actor;(void)pose;(void)step;(void)serial;(void)source;(void)intent;(void)bone;(void)material;(void)power;(void)impulse;(void)dir;return false;
#endif
    }
    template<class Visitor>bool with_managed_zone_member(const Lease& expected,Visitor&& inspect){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!expected.alive())return false;
        std::optional<personal::Binding> member;
        for(const auto& p:peers_)if(p.participant.lease.same_lifetime(expected)){
            if(member||!exact_live(p.participant.lease,p.participant.member))return false;
            member=p.participant.member;
        }
        if(!member)return false;
        return owner_.frame([&](Registry& registry,const Borrow&){
            bool visited=false;
            const bool current=registry.visit_managed_zone_member(expected,[&](const CActor& actor,const CSE_ALifeCreatureActor& entity,
                const Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
                if(lease.same_lifetime(expected)&&pose.member==member->player()){
                    visited=true;inspect(registry,actor,entity,lease,pose,solved);
                }
            });
            return current&&visited&&exact_live(expected,*member);
        });
#else
        (void)expected;(void)inspect;return false;
#endif
    }
    // The existing exact-member readback protects the same actual body for
    // stock zone and melee receipts. Its callback is owner-thread-only;
    // it does not mint damage authority. Melee still independently checks
    // its original animation marker and Registry::melee_owner.
    template<class Visitor>bool with_managed_projectile_member(const Lease& expected,Visitor&& inspect){
        // Same exact native member borrow; only Registry's stock projectile
        // receiver can accept the actual typed native impact.
        return with_managed_zone_member(expected,std::forward<Visitor>(inspect));
    }
    template<class Visitor>bool with_managed_melee_member(const Lease& expected,Visitor&& inspect){
        return with_managed_zone_member(expected,std::forward<Visitor>(inspect));
    }
    bool managed_zone_ready(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,ALife::EHitType type){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.managed_zone_ready(actor,pose,step,type);});
#else
        (void)actor;(void)pose;(void)step;(void)type;return false;
#endif
    }
    bool record_managed_zone(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
            const managed_zone_native::StockSource& zone,ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool secondary,u8 count){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(!owner_.owner_thread()||!current())return false;
        return owner_.frame([&](Registry& registry,const Borrow&){return registry.record_managed_zone(actor,pose,step,serial,zone,type,bone,power,dir,secondary,count);});
#else
        (void)actor;(void)pose;(void)step;(void)serial;(void)zone;(void)type;(void)bone;(void)power;(void)dir;(void)secondary;(void)count;return false;
#endif
    }
    bool idle()const noexcept{return owner_.idle();}
    // The owner frame is not executing here. Check native life immediately
    // before stock save/travel, but never perform the inverse on this stack.
    bool checkpoint_clear()noexcept{
        if(!owner_.owner_thread())return false;
        if(owner_.idle()){
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
            return !g_pGameLevel||!Level().bReady||Level().BulletManager().OXRMP_ManagedFlightCheckpointClear();
#else
            return true;
#endif
        }
        // Reserve the existing borrow's owner frame so a reentrant stock
        // write or transport inverse cannot delete its Registry mid-sample.
        if(!owner_.frame([](Registry& registry,const Borrow&){return registry.checkpoint_clear();}))return false;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        // A stock zone pulse can precede this frame's managed body sampling.
        // Native terminal observation above must win before this raw-pulse veto.
        return managed_zone_native::checkpoint_clear()&&Level().BulletManager().OXRMP_ManagedFlightCheckpointClear();
#else
        return true;
#endif
    }
    bool retire_for_recovery()noexcept{return close_impl();}

    void close()noexcept{if(!close_impl())std::abort();} // fixture only, cannot continue behind an unretired native borrow
    void update()noexcept{
        try{
            if(!owner_.idle()){if(!drive())close();return;}
            start();
        }catch(...){close();}
    }
};
inline Runtime& runtime(){static Runtime slot;return slot;}
inline void close()noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
    if(!remote_pending::native_owner().close())std::abort();
#endif
    runtime().close();
}
inline void update()noexcept{runtime().update();}
inline bool remote_manual_load_required()noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    return remote_pending::native_owner().has_native_roles();
#else
    return false;
#endif
}
inline bool checkpoint_clear()noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
    if(!remote_pending::native_owner().checkpoint_clear())return false;
#endif
    return runtime().checkpoint_clear();
}
// Only the explicitly scoped local stock packet writer uses this read-only
// capture. The ordinary route/sleep/generic save preflight remains strict.
inline bool supplemental_remote_pending()noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)&&defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    return remote_pending::native_owner().supplemental_pending();
#else
    return false;
#endif
}
inline std::optional<remote_live_group_save::LateCapture> capture_remote_late(const remote_live_group_save::Source& source,std::uint32_t generation)noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)&&defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(!runtime().idle()||!runtime().checkpoint_clear()||!managed_zone_native::checkpoint_clear())return {};
    return remote_pending::native_owner().capture_late(source,generation);
#else
    (void)source;(void)generation;return {};
#endif
}
inline std::optional<remote_live_group_save::Images> capture_remote_checkpoint(const remote_live_group_save::Source& source)noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    if(!runtime().idle()||!runtime().checkpoint_clear()||!managed_zone_native::checkpoint_clear())return {};
    return remote_pending::native_owner().capture_checkpoint(source);
#else
    (void)source;return {};
#endif
}
inline std::optional<remote_live_group_save::Images> detached_remote_checkpoint(const remote_live_group_save::Source& source)noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    return native_guest::Registry::detached_remote_checkpoint(source);
#else
    (void)source;return {};
#endif
}
inline bool finish_remote_checkpoint(const remote_live_group_save::Capture& capture)noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
    return native_guest::Registry::finish_remote_checkpoint(capture);
#else
    (void)capture;return false;
#endif
}
inline bool retire_for_recovery()noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_FEEDBACK_PRESENT)
    if(!remote_pending::native_owner().close())return false;
#endif
    return runtime().retire_for_recovery();
}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
inline bool managed_flight_owner_current(const managed_projectile::GuestBirth& birth,const personal::Binding& member,const observer_control::Lease& lease)noexcept{
    try{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT)
        if(remote_pending::native_owner().has_native_roles())
            return remote_pending::native_owner().flight_owner_current(birth,member,lease);
#endif
        return runtime().managed_flight_owner_current(birth,member,lease);
    }catch(...){return false;}
}
#endif
inline bool managed_projectile_ready(const CActor& actor,const native_guest_actor::Observation& pose,u64 step)noexcept{
    try{return runtime().managed_projectile_ready(actor,pose,step);}catch(...){return false;}
}
inline bool record_managed_projectile(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
        const IGameObject& source,const IGameObject& weapon,u16 bone,u16 material,float power,float ap,const Fvector& dir)noexcept{
    try{return runtime().record_managed_projectile(actor,pose,step,serial,source,weapon,bone,material,power,ap,dir);}catch(...){return false;}
}
inline bool managed_melee_role(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64& role)noexcept{
    role=0;try{return runtime().managed_melee_role(actor,pose,step,role);}catch(...){role=0;return false;}
}
inline bool record_managed_melee(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
    const IGameObject& source,const managed_ai_attention_native::MeleeIntent& intent,u16 bone,u16 material,float power,float impulse,const Fvector& dir)noexcept{
    try{return runtime().record_managed_melee(actor,pose,step,serial,source,intent,bone,material,power,impulse,dir);}catch(...){return false;}
}
template<class Visitor>inline bool with_managed_zone_member(const observer_control::Lease& lease,Visitor&& inspect)noexcept{
    try{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
        if(remote_pending::native_owner().has_native_roles()){
            if(!runtime().idle())return false;
            return remote_pending::native_owner().with_zone_member(lease,std::forward<Visitor>(inspect));
        }
#endif
        return runtime().with_managed_zone_member(lease,std::forward<Visitor>(inspect));
    }catch(...){return false;}
}
template<class Visitor>inline bool with_managed_projectile_member(const observer_control::Lease& lease,Visitor&& inspect)noexcept{
    try{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(remote_pending::native_owner().has_native_roles())
            return remote_pending::native_owner().with_ai_member(lease,std::forward<Visitor>(inspect));
#endif
        return runtime().with_managed_projectile_member(lease,std::forward<Visitor>(inspect));
    }catch(...){return false;}
}
template<class Visitor>inline bool with_managed_melee_member(const observer_control::Lease& lease,Visitor&& inspect)noexcept{
    try{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
        if(remote_pending::native_owner().has_native_roles())
            return remote_pending::native_owner().with_ai_member(lease,std::forward<Visitor>(inspect));
#endif
        return runtime().with_managed_melee_member(lease,std::forward<Visitor>(inspect));
    }catch(...){return false;}
}
inline bool managed_zone_ready(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,ALife::EHitType type)noexcept{
    try{return runtime().managed_zone_ready(actor,pose,step,type);}catch(...){return false;}
}
inline bool record_managed_zone(const CActor& actor,const native_guest_actor::Observation& pose,u64 step,u64 serial,
        const managed_zone_native::StockSource& zone,ALife::EHitType type,u16 bone,float power,const Fvector& dir,bool secondary,u8 count)noexcept{
    try{return runtime().record_managed_zone(actor,pose,step,serial,zone,type,bone,power,dir,secondary,count);}catch(...){return false;}
}
inline bool probe_managed_stock_projectile(bool* target_ready=nullptr)noexcept{
    if(target_ready)*target_ready=false;
    try{return runtime().probe_managed_stock_projectile(target_ready);}catch(...){return false;}
}
template<class Visitor>bool visit_managed_solved(Visitor&& inspect){return runtime().visit_managed_solved(std::forward<Visitor>(inspect));}
template<class Visitor>bool visit_managed_attention(Visitor&& inspect){return runtime().visit_managed_attention(std::forward<Visitor>(inspect));}
template<class Visitor>bool visit_managed_sensory_party(Visitor&& inspect){return runtime().visit_managed_sensory_party(std::forward<Visitor>(inspect));}
// AI/physics only: read-only actual attached native cohort. No change to
// the legacy condition/quest visitor or its explicit all-party fences.
inline bool remote_ai_owner()noexcept{
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    return remote_pending::native_owner().has_native_roles();
#else
    return false;
#endif
}
template<class Visitor>bool visit_managed_sensory_party_ai(Visitor&& inspect){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(remote_ai_owner())return remote_pending::native_owner().visit_ai_sensory(std::forward<Visitor>(inspect));
#endif
    return runtime().visit_managed_sensory_party(std::forward<Visitor>(inspect));
}
// Read-only stock A-Life positive streaming distance, never an AI target
// selector. Only this narrow remote provider can permit partial presence.
template<class Visitor>bool visit_remote_alife_presence(Visitor&& inspect){
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    if(remote_ai_owner())return remote_pending::native_owner().visit_alife_presence(std::forward<Visitor>(inspect));
#endif
    return false;
}

template<class Visitor>bool visit_single_managed_party(Visitor&& inspect){return runtime().visit_single_managed_party(std::forward<Visitor>(inspect));}
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
template<class Verify>inline managed_scripted_emission::Result apply_scripted_emission(const managed_scripted_emission::Pulse& pulse,
    const observer_control::Lease& lease,const native_guest_actor::Observation& pose,u64 step,bool sheltered,Verify&& source_current){
    return runtime().apply_scripted_emission(pulse,lease,pose,step,sheltered,std::forward<Verify>(source_current));
}
template<class Visitor>inline bool visit_managed_cop_final_party(const managed_scripted_emission::Pulse& event,Visitor&& inspect){
    return runtime().visit_managed_sensory_party(std::forward<Visitor>(inspect),&event);
}
template<class Targets,class Verify>inline managed_scripted_emission::Result apply_cop_party(const managed_scripted_emission::Pulse& event,
    const Targets& targets,Verify&& source_current){
    return runtime().apply_cop_party(event,targets,std::forward<Verify>(source_current));
}
#endif
}
#else
namespace oxrmp::native_guest_host_runtime {
inline void close()noexcept{}
inline void update()noexcept{}
inline bool checkpoint_clear()noexcept{return true;}
inline bool remote_manual_load_required()noexcept{return false;}
inline bool retire_for_recovery()noexcept{return true;}
inline bool supplemental_remote_pending()noexcept{return false;}
inline std::optional<remote_live_group_save::LateCapture> capture_remote_late(const remote_live_group_save::Source&,std::uint32_t)noexcept{return {};}
inline std::optional<remote_live_group_save::Images> capture_remote_checkpoint(const remote_live_group_save::Source&)noexcept{return {};}
inline std::optional<remote_live_group_save::Images> detached_remote_checkpoint(const remote_live_group_save::Source&)noexcept{return {};}
inline bool finish_remote_checkpoint(const remote_live_group_save::Capture&)noexcept{return false;}

template<class Visitor>bool visit_managed_solved(Visitor&&){return false;}
template<class Visitor>bool visit_managed_attention(Visitor&&){return false;}
template<class Visitor>bool visit_managed_sensory_party(Visitor&&){return false;}
inline bool remote_ai_owner()noexcept{return false;}
template<class Visitor>bool visit_managed_sensory_party_ai(Visitor&&){return false;}
template<class Visitor>bool visit_remote_alife_presence(Visitor&&){return false;}
template<class Visitor>bool visit_single_managed_party(Visitor&&){return false;}
}
#endif
