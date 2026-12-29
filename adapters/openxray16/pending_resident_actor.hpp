#pragma once
#include "bounded_format.hpp"
#include "resident_actor.hpp"
#include "pending_resident_book.hpp"
#include "pending_resident_render.hpp"
#include "pending_observer_npc.hpp"
#include "ordinary_load.hpp"
#include "pending_observer_quest_api.hpp"
#include "pending_inventory_hooks.hpp"
#include "remote_native_pending_body.hpp"
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
#include "native_guest_seed_gate.hpp"
#endif
#include <thread>

namespace oxrmp::native_guest_host_runtime {class Runtime;}
namespace oxrmp::resident {
inline bool observer_walk_enabled()noexcept{
    static const bool flag=[](){const auto* e=std::getenv("OXRMP_HOST_OBSERVER_WALK");return e&&std::strcmp(e,"1")==0;}();
    return flag;
}
// A private body for an explicitly selected pending observer. This is NOT a
// native network client and has no ordinary player ID, scene, A-Life entry,
// inventory, quest side effects, movement physics character or Ready path.
class PendingResidents final{
    friend class ::oxrmp::native_guest_host_runtime::Runtime;
    using Clock=std::chrono::steady_clock;
    observer_control::Book<Body> book_;PendingRender render_;
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
    AuthenticatedPendingBodies authenticated_pending_;
    // The local opt-in Book is deliberately empty for the authenticated
    // menu owner. Keep its remote render-only meshes separate as well.
    PendingRender authenticated_render_;
    struct AuthenticatedLabel {observer_control::Lease lease;lifetime::Mark role;std::uint64_t step;std::string nickname;};
    std::vector<AuthenticatedLabel> authenticated_labels_;
    u32 authenticated_visual_frame_=u32(-1);
#endif
    Clock::time_point last_step_{};
    std::size_t count_{};
    observer_control::Scope active_scope_{};
    std::thread::id owner_thread_{};
    std::uint32_t active_frame_{};
    bool frame_live_{};
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
    native_guest_seed::Seeds preparation_;
    native_guest_seed::Handoff managed_;
    static Fvector foot(const native_guest_seed::Seed& s){return Fvector().set(s.body.position[0]*.01f,s.body.position[1]*.01f,s.body.position[2]*.01f);}
    std::optional<observer_control::Presentation> managed_presentation(const observer_control::Lease& lease)const{
        const auto v=managed_.solved(active_scope_,lease,preparation_time(Clock::now()));
        return v&&v->solved.rig&&v->role.alive()?std::optional<observer_control::Presentation>({lease,v->solved.seed.body,v->solved.moving,v->solved.direction,v->solved.rig,v->role}):std::nullopt;
    }
    bool managed_available(const observer_control::Lease& lease,const managed_guest_party::Roster& roster,const personal::Binding& member){
        return current(lease)&&managed_.configure_party(active_scope_,roster)&&managed_.available(lease,&member);
    }
    bool begin_managed(const observer_control::Lease& lease,const lifetime::Mark& role,const managed_guest_party::Roster& roster,const personal::Binding& member){
        if(!managed_available(lease,roster,member))return false;
        const auto now=preparation_time(Clock::now());const auto sample=preparation_.current_sample(active_scope_,lease,now);
        return sample&&managed_.begin(active_scope_,lease,role,*sample,now,&member);
    }
    bool managed_feedback(const observer_control::Lease& lease,const lifetime::Mark& role,const native_guest_seed::Solved& actual){
        if(!current(lease)||!managed_.live(active_scope_,lease,role))return false;
        const auto now=preparation_time(Clock::now());
        if(!managed_.record(active_scope_,lease,role,actual,now))return false;
        // Actual rig arrives after the earlier pending-body render pass.
        // Refresh the existing render-only slot on this same owner frame.
        // No native actor pointer escapes this handoff.
        if(g_actor&&!g_bRendering)present(*g_actor,native::observer_control_links());
        // Actual native owner-frame solver sample, never the pending CDB
        // body/desired movement. Transport feedback is intentionally paced;
        // retain the last actually reported seed, never refresh it from a
        // rate-rejected or unreported step.
        if(native::observer_feedback(lease,actual.seed.body,actual.seed.pitch))
            return current(lease)&&managed_.live(active_scope_,lease,role)&&preparation_.record(active_scope_,lease,actual.seed,now);
        // The native solver did produce this exact local body. The outbound
        // queue may withhold a feedback send, without expiring local evidence
        // or renewing transmitted seed and transport grant/ACK deadlines.
        return current(lease)&&managed_.live(active_scope_,lease,role)&&bool(managed_.observed_seed(active_scope_,lease,now));
    }
    bool retire_managed(const observer_control::Lease& lease,const lifetime::Mark& role){
        // Book rejection may precede Registry teardown; its expired
        // lease must still complete the exact native role inverse.
        if(!managed_.retire(lease,role))return false;
        preparation_.forget(lease);native::observer_stop_control(lease);return true;
    }
    static std::uint64_t preparation_time(Clock::time_point t)noexcept{
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(t.time_since_epoch()).count());
    }
#endif

    bool current_frame()const{
        if(!frame_live_||owner_thread_!=std::this_thread::get_id()||active_frame_!=Device.dwFrame||
           !active_scope_.active()||Device.Paused()||runtime::campaign_actions_blocked()||native::ordinary_host_pending()||!native::is_host()||
           !native::shared_campaign()||!g_pGamePersistent||g_pGamePersistent->IsMainMenuActive()||!g_pGameLevel||&Level()!=active_scope_.scene||Level().Server!=active_scope_.server||
           !Level().bReady||!Level().pLevel||!g_actor||g_actor->getDestroy()||!g_actor->getReady()||
           !g_actor->g_Alive()||Level().CurrentControlEntity()!=g_actor||!g_ai_space||!g_ai_space->get_alife())return false;
        const auto authority=native::companion_authority();
        auto& sim=ai().alife();auto* story=sim.graph().actor();auto* local=Level().Server->GetServerClient();
        return authority.open()&&authority.session==active_scope_.session&&authority.world==active_scope_.world&&
            native::campaign_level()==active_scope_.level&&story&&story==active_scope_.story&&story->g_Alive()&&
            local&&local->flags.bLocal&&local->flags.bConnected&&Level().Server->ID_to_client(local->ID)==local&&
            story->owner&&story->owner==local&&story->owner->owner==story&&story->m_bALifeControl&&story->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&
            story->ID==g_actor->ID()&&Level().Objects.net_Find(story->ID)==g_actor&&Level().Server->ID_to_entity(story->ID)==story&&
            sim.objects().object(story->ID,true)==story;
    }
    bool current(const observer_control::Lease& lease)const{
        if(!current_frame()||!lease.alive()||lease.session()!=active_scope_.session||lease.world()!=active_scope_.world||
           lease.offer().base.level!=active_scope_.level||!native::observer_control_active(lease))return false;
        const auto actual=book_.lease(lease.offer().token);
        return actual&&actual->same_lifetime(lease);
    }
    observer_action::Outcome dispatch_action(const observer_control::Lease& lease,const personal::Binding& binding,observer_action::Kind kind){
        using observer_action::Kind;using observer_action::Result;
        // Transport has already consumed an exact current one-time verb. Its
        // locally paired member binding is independently re-read before any
        // native custody/consent action; a missing target is a final result.
        if(!current(lease)||!walk_position(lease))return Result::denied;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(managed_.held(lease))return Result::denied; // scoped managed actions have their own authority
#endif
        const auto paired=native::observer_action_binding(lease);
        if(!paired||!observer_action::same(*paired,binding))return Result::denied;
        if(kind==Kind::use_nearby){
            const auto contact=nearest_npc(lease);
            return contact?runtime::pending_observer_talk_request(lease,binding,*contact):Result::no_target;
        }
        if(kind==Kind::inspect||kind==Kind::drop_medkit||kind==Kind::pickup_medkit)
            return pending_inventory::handle(lease,binding,kind);
        return Result::denied;
    }
    dynamic_walk::Reservations reservations(const observer_control::Scope& scope,const observer_control::Links& links,const bootstrap::Token* except=nullptr){
        dynamic_walk::Reservations out;
        for(std::size_t i=0;i<links.size;++i){
            const auto& token=links.members[i].offer.token;if(except&&token==*except)continue;
            if(const auto lease=book_.lease(token)){
                const auto link=book_.local_link(*lease);
                if(!link||!observer_control::same(*link,links.members[i])){out.invalidate();break;}
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                if(managed_.held(*lease)){
                    // A transport-paced seed may lag the actual native
                    // solver. Reserve the latest exact solved owner sample,
                    // not the old pending body or last network feedback.
                    const auto actual=managed_.solved(scope,*lease,preparation_time(Clock::now()));
                    if(!actual||!actual->role.alive()||!actual->solved.step||!out.add(foot(actual->solved.seed))){
                        out.invalidate();break;
                    }
                    continue;
                }
#endif
                if(!book_.observe(*lease,[&](Body& b){return out.add(b.reserved_position());})){out.invalidate();break;}
            }
        }
        return out;
    }
    void report(std::size_t n,native::Logger note){
        if(n==count_)return;
        count_=n;
        if(note){char msg[112];bounded_format(msg,"OXRMP: pending observer private native bodies=%u (no gameplay admission)",unsigned(n));note(msg);}
    }
    void reject(native::Logger note){
        frame_live_=false;active_scope_={};
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        preparation_.clear();
        // Runtime::update runs later on this owner frame. Seal the native
        // transport before destroying the pending Book, even if an earlier
        // Book sync already expired the exact old body. Keep its ownership
        // tombstone until Registry performs its real role inverse.
        managed_.withdraw([](const observer_control::Lease& lease){native::observer_stop_control(lease);});
#endif
        render_.clear();book_.clear();
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        (void)managed_.clear(); // intentionally deferred while native role/control/body survives
#endif
        last_step_={};report(0,note);
    }
    void present(CActor& actor,const observer_control::Links& links){
        try{
            std::vector<observer_control::Presentation> rows;
            for(std::size_t i=0;i<links.size;++i){
                const auto lease=book_.lease(links.members[i].offer.token);
                if(!lease||!native::observer_control_active(*lease))continue;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                if(managed_.held(*lease)){if(auto row=managed_presentation(*lease))rows.push_back(*row);continue;}
#endif
                book_.observe(*lease,[&](Body& b){
                    if(const auto p=b.walk_pose())rows.push_back({*lease,*p,b.walk_moving(),b.walk_direction()});
                    return true;
                });
            }
            render_.update(actor,rows);
        }catch(...){render_.clear();}
    }
public:
    void clear_authenticated_pending()noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        withdraw_authenticated_visuals();authenticated_pending_.clear();
#endif
    }
    void clear(){clear_authenticated_pending();reject(nullptr);}
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
    bool prepare_authenticated(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
            const remote_native_owner_startup::Bank& bank,const checkpoint_transfer::Digest& content,CActor* actor,bool blocked,bool consent)noexcept{
        // Never mix local fixture bodies with a separate authenticated owner.
        if(observer_walk_enabled()||count_||frame_live_){clear_authenticated_pending();return false;}
        return authenticated_pending_.prepare(endpoint,listener,writer,bank,content,actor,blocked,consent);
    }
    template<class Visitor>bool visit_authenticated_body(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
        const checkpoint_transfer::NativeRequest& request,Visitor&& inspect){
        return authenticated_pending_.visit(endpoint,listener,writer,request,std::forward<Visitor>(inspect));
    }
#if defined(OXRMP_CHECKPOINT_NATIVE_CONTEXT_HOLD_PRESENT)
    template<class Visitor>bool visit_authenticated_held_body(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
            const observer_control::Lease& lease,Visitor&& inspect){
        return authenticated_pending_.visit_held(endpoint,listener,writer,lease,std::forward<Visitor>(inspect));
    }
#endif
    bool hold_authenticated_body(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
        const checkpoint_transfer::NativeRequest& request,const observer_control::Lease& lease,const lifetime::Mark& role)noexcept{
        return authenticated_pending_.hold(endpoint,listener,writer,request,lease,role);
    }
    bool retire_authenticated_body(const observer_control::Lease& lease,const lifetime::Mark& role)noexcept{
        return authenticated_pending_.retire(lease,role);
    }
    auto authenticated_active_bodies(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer)const{
        return authenticated_pending_.active(endpoint,listener,writer);
    }
    auto authenticated_condition_bodies(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer)const{
        return authenticated_pending_.active_for_stock_condition(endpoint,listener,writer);
    }
    bool record_authenticated_body(Endpoint& endpoint,const lifetime::Mark& listener,const lifetime::Mark& writer,
        const observer_control::Lease& lease,const lifetime::Mark& role,const native_guest_seed::Solved& solved)noexcept{
        return authenticated_pending_.record_active(endpoint,listener,writer,lease,role,solved);
    }
#endif
    void withdraw_authenticated_visuals()noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        authenticated_visual_frame_=u32(-1);authenticated_labels_.clear();authenticated_render_.clear();
#endif
    }
    void publish_authenticated_visuals(const CActor& actor,const std::vector<observer_control::Presentation>& rows,
            const std::vector<native_combat::ManagedSample>& gear)noexcept{
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        try{
            authenticated_visual_frame_=u32(-1);authenticated_labels_.clear();
            if(observer_walk_enabled()||count_||frame_live_||!g_pGameLevel||&actor!=g_actor||Device.Paused()||
               !actor.getReady()||actor.getDestroy()||!actor.g_Alive()||rows.size()>bootstrap::max_managed_guests){withdraw_authenticated_visuals();return;}
            // Value-only complete draft from the unwound authenticated
            // Registry visitor. No duplicate lease, role or native body ID.
            for(std::size_t n=0;n<rows.size();++n){const auto& row=rows[n];
                if(!row.frame_local||!row.actual||!observer_control::valid_presentation(row)){withdraw_authenticated_visuals();return;}
                for(std::size_t i=0;i<n;++i)if(rows[i].lease.same_lifetime(row.lease)||rows[i].role.same(row.role)||
                    rows[i].actual->bones.id==row.actual->bones.id){withdraw_authenticated_visuals();return;}
                authenticated_labels_.push_back({row.lease,row.role,row.actual->step,row.nickname});
            }
            // Only a matching held item readback on this same solved frame.
            // Invalid or withdrawn gear cannot leave an older weapon visible.
            std::vector<native_combat::ManagedSample> verified;
            for(const auto& item:gear)for(const auto& row:rows)if(item.lease.same_lifetime(row.lease)&&row.role.alive()&&
                row.actual->step==item.step&&row.actual->bones.id==item.actor.id&&row.actual->bones.model==item.model&&
                row.pose==item.actor.body&&managed_avatar::matches_held(*row.actual,item.native_item,item.held,item.stock.held_model,item.addons)){
                verified.push_back(item);break;
            }
            authenticated_render_.update(actor,rows);authenticated_render_.apply_combat(verified);
            authenticated_visual_frame_=Device.dwFrame;
        }catch(...){withdraw_authenticated_visuals();}
#else
        (void)actor;(void)rows;(void)gear;
#endif
    }
    template<class Visitor>void visit_authenticated_labels(Visitor&& visit){
#if defined(_WIN32) && defined(OXRMP_PERSISTENT_GUEST_FRONTEND) && defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        if(authenticated_visual_frame_!=Device.dwFrame||Device.Paused())return;
        authenticated_render_.visit_label_meshes([&](PendingMesh& mesh,const observer_control::Lease& lease){
            for(const auto& row:authenticated_labels_)if(row.lease.same_lifetime(lease)&&row.role.alive()){
                const auto bounds=mesh.managed_label_bounds(lease,row.role,row.step);
                if(bounds)visit(lease,row.role,row.step,*bounds,row.nickname);
            }
        });
#else
        (void)visit;
#endif
    }
    void apply_native_combat(const std::vector<native_combat::ManagedSample>& actual){
        std::vector<native_combat::ManagedSample> verified;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(!actual.empty()&&current_frame())for(const auto& row:actual)if(current(row.lease)&&managed_.held(row.lease)){
            const auto body=managed_.solved(active_scope_,row.lease,preparation_time(Clock::now()));
            if(body&&body->solved.step==row.step&&body->solved.seed.body==row.actor.body&&body->solved.seed.pitch==row.actor.pitch&&
               body->solved.rig&&managed_avatar::matches_held(*body->solved.rig,row.native_item,row.held,row.stock.held_model,row.addons))verified.push_back(row);
        }
#else
        (void)actual;
#endif
        render_.apply_combat(verified); // exact existing live mesh; missing source clears held visual
    }
    std::optional<observer_control::Lease> current_lease(const bootstrap::Token& token)const{
        if(!current_frame())return {};
        const auto lease=book_.lease(token);
        return lease&&current(*lease)?lease:std::nullopt;
    }
    std::optional<Fvector> walk_position(const observer_control::Lease& lease){
        if(!current(lease))return {};
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(managed_.held(lease)){
            if(!managed_.live(active_scope_,lease))return {};
            const auto v=managed_.observed_seed(active_scope_,lease,preparation_time(Clock::now()));
            return v?std::optional<Fvector>(foot(v->seed)):std::nullopt;
        }
#endif
        std::optional<Fvector> p;book_.observe(lease,[&](Body& b){p=b.walk_position();return bool(p);});
        return p;
    }
    // A private custody enrollment can bind to the exact pending offer mark.
    // The local peer ordinal is not a gameplay player ID or stock entity.
    std::optional<resident::Link> custody_link(const observer_control::Lease& lease)const{
        if(!current(lease))return {};
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(managed_.held(lease))return {};
#endif
        const auto l=book_.local_link(lease);
        return l?std::optional<resident::Link>({l->offer.token.peer,l->socket}):std::nullopt;
    }
    // Host-custody positions ONLY. Never expose this as a client target
    // setter or accept an item transform from the incoming action.
    bool reach(const observer_control::Lease& lease,const Fvector& trusted_position){
        if(!current(lease))return false;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(managed_.held(lease))return false;
#endif
        return book_.observe(lease,[&](Body& b){
            const auto eye=reach_geometry::from_body(b);
            return eye&&reach_geometry::native_visible(*eye,trusted_position,trusted_position);
        });
    }
    std::optional<NpcContact> nearest_npc(const observer_control::Lease& lease){
        if(!current(lease))return {};
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(managed_.held(lease))return {};
#endif
        std::optional<NpcContact> contact;
        book_.observe(lease,[&](Body& b){
            const auto eye=reach_geometry::from_body(b);
            if(eye)contact=reach_geometry::nearest_npc(*eye,lease);
            return bool(contact);
        });
        return contact;
    }
    template<class Visitor>void visit_managed_labels(Visitor&& visit){
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        if(!current_frame())return;
        render_.visit_label_meshes([&](PendingMesh& mesh,const observer_control::Lease& lease){
            if(!current(lease)||!managed_.held(lease))return;
            const auto body=managed_.solved(active_scope_,lease,preparation_time(Clock::now()));
            if(!body||!body->role.alive()||!body->solved.rig||!body->solved.seed.body.health)return;
            const auto bounds=mesh.managed_label_bounds(lease,body->role,body->solved.step);
            if(bounds)visit(lease,body->role,body->solved.step,*bounds);
        });
#else
        (void)visit;
#endif
    }
    std::vector<observer_control::Presentation> body_presentations(){
        std::vector<observer_control::Presentation> rows;if(!current_frame())return rows;
        const auto links=native::observer_control_links();
        if(links.size>links.members.size())return rows;
        for(std::size_t i=0;i<links.size;++i){
            const auto lease=current_lease(links.members[i].offer.token);if(!lease)continue;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
            if(managed_.held(*lease)){if(auto row=managed_presentation(*lease))rows.push_back(*row);continue;}
#endif
            book_.observe(*lease,[&](Body& b){if(const auto p=b.walk_pose())rows.push_back({*lease,*p,b.walk_moving(),b.walk_direction()});return true;});
        }
        return rows;
    }
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
    // Read-only preparation source. No guest packet pose, no native stock
    // entity or Endpoint borrow here. A future explicit fixture owner may
    // nominate exactly one mutually paired NPSB lease from these fresh rows.
    std::optional<native_guest_seed::Nomination> prepared_seed(const observer_control::Lease& lease)const{
        if(!current(lease))return {};
        const auto seed=preparation_.current_sample(active_scope_,lease,preparation_time(Clock::now()));
        return seed?std::optional<native_guest_seed::Nomination>{{lease,active_scope_,seed->seed,seed->sampled_ms}}:std::nullopt;
    }
    // Actual local clock/context read is separate from the transmitted
    // preparation seed. It cannot nominate a new managed role.
    std::optional<native_guest_seed::Nomination> observed_seed(const observer_control::Lease& lease)const{
        if(!current(lease))return {};
        if(!managed_.held(lease))return prepared_seed(lease);
        const auto seed=managed_.observed_seed(active_scope_,lease,preparation_time(Clock::now()));
        return seed?std::optional<native_guest_seed::Nomination>{{lease,active_scope_,seed->seed,seed->sampled_ms}}:std::nullopt;
    }
    std::vector<native_guest_seed::Nomination> preparation_candidates()const{
        std::vector<native_guest_seed::Nomination> out;if(!current_frame())return out;
        const auto links=native::observer_control_links();if(links.size>links.members.size())return out;
        for(std::size_t n=0;n<links.size;++n)if(auto lease=current_lease(links.members[n].offer.token))
            if(auto sample=prepared_seed(*lease))out.push_back(*sample);
        return out;
    }
#endif
    void update(CActor* actor,bool blocked,bool frozen,native::Logger note){
        frame_live_=false;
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
            auto occupied=reservations(scope,links);
            auto create=[&](const observer_control::Link&){
                if(!occupied.complete())return std::unique_ptr<Body>{};
                const auto clear=[&](const Fvector& a,const Fvector& b){return dynamic_walk::host_allows(a,b)&&occupied.allows(a,b);};
                const auto spawn=dynamic_walk::nearby_spawn(*mesh,bounds,actor->Position(),[&](const Fvector& p){return clear(p,p);});
                if(!spawn)return std::unique_ptr<Body>{};
                auto b=Body::at_host(*spawn,story->m_tClassID);
                const auto facing=actor->XFORM().k;
                const auto angle=std::atan2(facing.x,facing.z)/static_walk::rad;
                if(!b||!std::isfinite(angle)||angle<-18001.f||angle>18001.f)return std::unique_ptr<Body>{};
                companion_input::Move initial{};initial.yaw=std::int16_t(std::clamp(std::lround(angle),-18000L,18000L));
                if(!b->drive(*mesh,bounds,initial,0.f,clear))return std::unique_ptr<Body>{};
                if(!occupied.add(*spawn))return std::unique_ptr<Body>{};return b;
            };
            // Do not permanently reject a new offer merely because the host is
            // temporarily paused. Existing bodies cannot step while paused.
            const auto n=book_.sync(scope,links,create,!frozen&&occupied.complete());report(n,note);
            if(frozen||!n){
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                preparation_.clear();
#endif
                render_.clear();last_step_=frozen?Clock::now():Clock::time_point{};return;
            }
            active_scope_=scope;active_frame_=Device.dwFrame;owner_thread_=std::this_thread::get_id();frame_live_=true;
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
                    if(!native::observer_control_active(*lease)){
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                        preparation_.forget(*lease);
#endif
                        return true;
                    }
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                    if(managed_.held(*lease)){
                        // Arm/consume the legacy input only to retain the same
                        // scoped transport. The actual host controller owns
                        // movement; pending CDB, quest/loot and stale render
                        // state cannot become authority again.
                        if(!managed_.live(scope,*lease)){preparation_.forget(*lease);native::observer_stop_control(*lease);return true;}
                        native::handle_observer_action(*lease,[&](const personal::Binding& member,observer_action::Kind kind){
                            // Only the exact native private read is admitted.
                            // The old observer drop/pick/talk paths stay denied.
                            if(kind!=observer_action::Kind::inspect)return observer_action::Outcome{observer_action::Result::denied};
                            return pending_inventory::handle(*lease,member,kind);
                        });
                        return true;
                    }
#endif
                    const auto neighbors=reservations(scope,links,&links.members[i].offer.token);
                    const auto clear=[&](const Fvector& a,const Fvector& c){return dynamic_walk::host_allows(a,c)&&neighbors.allows(a,c);};
                    // Even a stationary observer has a new native collision-
                    // validated pose for action processing. A missing input is
                    // a zero-duration step at the last accepted body look.
                    companion_input::Move idle{};idle.yaw=b.walk_yaw();idle.pitch=b.walk_pitch();
                    if(!b.drive(*mesh,bounds,cmd?*cmd:idle,cmd&&neighbors.complete()?dt:0.f,clear)){
                        b.disable_walk();native::observer_stop_control(*lease);
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                        preparation_.forget(*lease);
#endif
                        if(note)note("OXRMP: pending observer body refused its local static collision step");
                        return false;
                    }
                    if(const auto pose=b.walk_pose();pose&&native::observer_feedback(*lease,*pose,b.walk_pitch())){
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                        if(neighbors.complete())(void)preparation_.record(scope,*lease,{*pose,b.walk_pitch()},preparation_time(now));
                        else preparation_.forget(*lease); // no new native admission from an unverified party footprint
#endif
                        native::handle_observer_action(*lease,[&](const personal::Binding& member,observer_action::Kind kind){
                            return neighbors.complete()?dispatch_action(*lease,member,kind):observer_action::Outcome{observer_action::Result::denied};
                        });
                    }
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
                    else preparation_.forget(*lease); // never seed from an unreported collision step
#endif
                    return true;
                });
            }
            present(*actor,links);
        }catch(...){reject(note);if(note)note("OXRMP: pending observer bodies withdrawn; stock campaign not changed");}
    }
};
inline PendingResidents& pending_residents(){static PendingResidents instance;return instance;}
}
