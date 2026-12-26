#pragma once
#include "managed_sleep_state.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_sleep_zone.hpp"
#include "managed_sleep_story_native.hpp"
#include "native_guest_host_runtime.hpp"
#include "party_rollback_hooks.hpp"
#include "checkpoint_hooks.hpp"
#include <chrono>
#include <cmath>
#endif

namespace oxrmp::managed_sleep_native {
// Button presentation only. No value returned here is a native sleep grant.
enum class HostView {solo,request,waiting,confirm,declined,expired,cancelled,unavailable,running,recovery,changed};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
using Registry=native_guest::Registry;
using Membership=managed_sleep_zone::Membership;
using Scope=managed_sleep::Scope;
using Phase=managed_sleep::Phase;
using Vote=native_party_sleep::Vote;
std::uint64_t now_ms()noexcept{return std::uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count());}
std::optional<std::uint8_t> hours(double value)noexcept{
    if(!std::isfinite(value)||value<1||value>24||std::floor(value)!=value)return {};
    return static_cast<std::uint8_t>(value);
}
bool stock_owner(const void* scene,const void* server)noexcept{
    return scene&&server&&g_pGameLevel&&scene==static_cast<const void*>(&Level())&&server==Level().Server&&
        Level().game&&native::is_host()&&native::shared_campaign()&&native::session_ready()&&
        !native::ordinary_host_pending()&&!checkpoints::travel_active()&&!party_rollback::recovery_required();
}
std::optional<Membership> live_zone(){
    if(!g_pGameLevel||!stock_owner(&Level(),Level().Server)||party_rollback::actions_blocked()||
       !party_rollback::native_custody_clear()||managed_clock_change::checkpoint_blocked())return {};
    const auto zone=managed_sleep_zone::current();if(!zone)return {};
    // A real common checkpoint and its exact admitted offer remain the
    // recovery basis. A sleep vote is not permission to invent a new world.
    const auto package=party_rollback::host_local_package();const auto proof=party_rollback::host_world_proof();
    if(!package||!proof||!proof->data||!(package->base==zone->lease.offer().base)||
       !(proof->base==package->base)||proof->campaign!=package->campaign||proof->data->party.members!=std::vector<std::uint64_t>{1})return {};
    return zone;
}
bool matches(const Scope& scope,const Membership& zone)noexcept{
    return scope.valid()&&scope.epoch==zone.world.epoch&&scope.level==zone.world.level&&scope.generation==zone.world.generation&&
        scope.scene==zone.world.scene&&scope.load==zone.world.load&&scope.lease.same(zone.lease.body_lifetime());
}
class Session final{
    std::optional<Membership> zone_;
    std::optional<Scope> scope_;
    std::optional<Registry::SleepPrepared> prepared_;
    std::uint64_t ticket_{},settled_step_{};
    std::uint8_t hours_{};
    bool callback2_seen_{};
    struct Cancellation {observer_control::Lease lease;Scope scope;std::uint64_t ticket;};
    // Allocate the exact undo identity BEFORE minting the network request.
    // An exception copying the later scene receipt must not lose an already
    // executing ballot. The transition to negative-only cleanup never copies
    // a Lease or calls a native body/ACK witness.
    std::optional<Cancellation> ballot_;
    bool cancelling_{};
    struct Notice {HostView view;std::uint8_t hours;std::uint64_t epoch,scene,load,until;};
    std::optional<Notice> notice_;
    void note(HostView view,std::uint8_t h)noexcept{
        const auto now=now_ms();
        if(!h||!g_pGameLevel||now>UINT64_MAX-8000)return;
        notice_=Notice{view,h,native::connection_epoch(),private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial(),now+8000};
    }
    std::optional<Vote> vote_view()const noexcept{
        if(!ballot_||!ballot_->ticket||cancelling_||!scope_||!scope_->valid())return {};
        return native::observe_native_sleep_vote(ballot_->lease,ballot_->scope.epoch,ballot_->ticket);
    }

    bool reserve_cancel(const observer_control::Lease& lease,const Scope& scope){
        if(ballot_||!scope.valid()||lease.session()!=scope.epoch)return false;
        ballot_.emplace(Cancellation{lease,scope,0});return true;
    }
    void remember_cancelled()noexcept{
        if(ballot_&&ballot_->ticket)cancelling_=true;
        else{ballot_.reset();cancelling_=false;}
    }
    bool retry_cancelled()noexcept{
        if(!cancelling_)return true;
        if(!ballot_)return false;
        const auto& c=*ballot_;
        const bool plan=native_guest_host_runtime::runtime().cancel_sleep_plan(c.lease,c.scope);
        const bool ballot=native::cancel_native_sleep_vote(c.lease,c.scope.epoch,c.ticket);
        if(!plan||!ballot)return false;
        ballot_.reset();cancelling_=false;return true;
    }
    template<class Callback>bool borrow(const Membership& zone,Callback&& cb){
        return native_guest_host_runtime::runtime().with_sleep_party(zone.lease,std::forward<Callback>(cb));
    }
    void forget()noexcept{remember_cancelled();zone_.reset();scope_.reset();prepared_.reset();ticket_=settled_step_=0;hours_=0;callback2_seen_=false;}
    std::optional<Membership> current(){
        if(!zone_||!scope_||!ticket_||!scope_->valid())return {};
        auto actual=live_zone();if(!actual||!zone_->same_scope(*actual)||!matches(*scope_,*actual))return {};
        return actual;
    }
    bool current_role(Registry& r,const observer_control::Lease& lease,const Membership& zone){
        const auto actual=r.sleep_current(lease);
        return scope_&&actual&&actual->same(*scope_)&&matches(*actual,zone)&&managed_sleep::gate().matching(*actual,ticket_,hours_,now_ms());
    }
    bool executing(Registry& r,const observer_control::Lease& lease,const Membership& zone){
        return current_role(r,lease,zone)&&r.sleep_vote(lease,ticket_)==std::optional<Vote>(Vote::executing);
    }
    bool input_phase(bool sleeping)const{
        const auto flags=managed_sleep_story::flags();return flags&&flags->active&&flags->sleeping==sleeping;
    }
    bool completed_flags()const{
        const auto flags=managed_sleep_story::flags();return flags&&!flags->active&&!flags->sleeping&&flags->tutorial;
    }
    bool wake_owner_current()const noexcept{
        // Unlike the pre-clock common restrictor proof, this is a final
        // same-world owner check. Actual original callback2 has enabled
        // input again; a harmless host step out of bed cannot undo sleep.
        return zone_&&scope_&&scope_->valid()&&settled_step_&&g_pGameLevel&&stock_owner(&Level(),Level().Server)&&
            scope_->epoch==native::connection_epoch()&&scope_->level==native::campaign_level()&&scope_->generation==native::ground_generation()&&
            scope_->scene==private_route_native::scene_serial(&Level())&&scope_->load==managed_scripted_emission::native_load_serial();
    }
public:
    HostView status(double value)const noexcept{
        const auto& gate=managed_sleep::gate();
        if(!menu_session::wants_campaign()&&!native::shared_campaign()&&!gate.busy())return HostView::solo;
        if(gate.faulted())return HostView::recovery;
        const auto h=hours(value);if(!h||!native::is_host()||!native::shared_campaign()||!g_pGameLevel)return HostView::unavailable;
        if(gate.phase()==Phase::proposal){
            if(*h!=hours_)return HostView::changed;
            if(gate.expired(now_ms()))return HostView::expired;
            const auto vote=vote_view();if(!vote)return HostView::unavailable;
            switch(*vote){
            case Vote::pending:return HostView::waiting;
            case Vote::consented:return HostView::confirm;
            case Vote::declined:return HostView::declined;
            case Vote::cancelled:return HostView::cancelled;
            default:return HostView::unavailable;
            }
        }
        if(gate.busy())return HostView::running;
        if(cancelling_)return HostView::cancelled;
        if(notice_&&notice_->hours==*h&&notice_->epoch==native::connection_epoch()&&
           notice_->scene==private_route_native::scene_serial(&Level())&&notice_->load==managed_scripted_emission::native_load_serial()&&now_ms()<notice_->until)return notice_->view;
        return HostView::request;
    }
    void cancel()noexcept{
        try{
            auto& gate=managed_sleep::gate();
            // Negative cancellation owns only this old lease/ticket and its
            // local plan. Losing the current body ACK/standing position is
            // precisely when a vote must still be cancelable; never require
            // sleep_current/visit on this inverse. Retry if the owner stack
            // is temporarily borrowed. A successor lease is never touched.
            remember_cancelled();
            gate.cancel();
            (void)retry_cancelled();
            if(gate.phase()==Phase::cancelled_ui||gate.phase()==Phase::cancelled_echo){prepared_.reset();return;}
            forget();
            if(gate.faulted())Msg("! OXRMP: incomplete shared sleep after native clock mutation; restore previous verified common checkpoint");
        }catch(...){managed_sleep::gate().cancel();forget();}
    }
    // Patched stock button, before HideDialog, disable_ui and camera. Solo
    // retains the original behavior; shared mode never falls back to solo.
    int request(double value){
        auto& gate=managed_sleep::gate();
        if(gate.phase()==Phase::idle)forget(); // successful native stock load reset, cancel stale exact ballot only
        if(!retry_cancelled())return 0;
        if(!menu_session::wants_campaign()&&!native::shared_campaign())return gate.busy()?0:1;
        const auto requested=hours(value);if(!requested||gate.faulted())return 0;
        if(gate.busy()&&gate.phase()!=Phase::proposal)return 0; // original button cannot replay a running sleep
        if(gate.phase()==Phase::proposal&&*requested!=hours_){cancel();if(!retry_cancelled())return 0;}
        if(gate.expired(now_ms())){note(HostView::expired,hours_);cancel();return 0;}
        if(!input_phase(false)||!managed_sleep_story::echo_idle()){note(HostView::unavailable,*requested);return 0;}
        if(gate.phase()==Phase::idle){
            notice_.reset(); // deliberate new request, not an automatic retry
            if(party_rollback::native_sleep_preflight_blocked()){note(HostView::unavailable,*requested);return 0;}
            const auto zone=live_zone();if(!zone){note(HostView::unavailable,*requested);return 0;}
            std::optional<Scope> exact;std::optional<std::uint64_t> ticket;
            const bool sent=borrow(*zone,[&](Registry& r,const observer_control::Lease& lease){
                const auto candidate=r.sleep_prepare(lease,*requested,Level().GetGameTime(),false);
                if(!candidate||!matches(candidate->scope,*zone)||!reserve_cancel(lease,candidate->scope))return false;
                exact=candidate->scope;ticket=r.sleep_request(lease,*requested);
                if(ticket)ballot_->ticket=*ticket;
                return ticket.has_value();
            });
            if(!sent||!exact||!ticket){
                remember_cancelled();(void)retry_cancelled();note(HostView::unavailable,*requested);return 0;
            }
            zone_=*zone;scope_=*exact;ticket_=*ticket;hours_=*requested;
            if(!gate.propose(*scope_,ticket_,hours_,now_ms())){cancel();return 0;}
            Msg("OXRMP: shared sleep vote requested; confirm again after the companion accepts");
            return 0;
        }
        // Explicit SECOND click after consent. Transient missing ACK/zone
        // cannot count as consent and does not auto-trigger the original UI.
        const auto zone=current();if(!zone)return 0;
        bool accepted=false;std::optional<Vote> terminal;
        const bool ok=borrow(*zone,[&](Registry& r,const observer_control::Lease& lease){
            if(!current_role(r,lease,*zone))return false;
            const auto vote=r.sleep_vote(lease,ticket_);
            if(!vote)return false;
            if(*vote==Vote::declined||*vote==Vote::cancelled){terminal=*vote;return true;}
            if(*vote!=Vote::consented)return true;
            const auto candidate=r.sleep_prepare(lease,hours_,Level().GetGameTime(),false);
            if(!candidate||!candidate->scope.same(*scope_)||!r.sleep_begin(lease,ticket_))return false;
            accepted=true;return true;
        });
        if(terminal){note(*terminal==Vote::declined?HostView::declined:HostView::cancelled,hours_);cancel();return 0;}
        if(!accepted)return 0;
        // Do not enter the original UI-start phase merely because the
        // network ballot consumed consent inside the Registry borrow. The
        // outer current-owner postcheck may still refuse the second click;
        // the original Lua button has not run and will never call callback2.
        if(!ok||!gate.begin(*scope_,ticket_,hours_,now_ms())){cancel();return 0;}
        return 2;
    }
    bool time_begin(double value){
        const auto h=hours(value);auto& gate=managed_sleep::gate();
        const auto zone=current();
        if(!h||*h!=hours_||!zone||gate.phase()!=Phase::started||!input_phase(true)){cancel();return false;}
        if(!borrow(*zone,[&](Registry& r,const observer_control::Lease& lease){
            return executing(r,lease,*zone)&&gate.authorize(*scope_,ticket_,hours_,now_ms());
        })){cancel();return false;}
        return true;
    }
    // Same exact stock level.change_game_time call. The plan is prepared
    // using the actual ALife clock immediately BEFORE both original native
    // clock mutations. No other script time call inherits this permission.
    int clock_prepare(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before){
        auto& gate=managed_sleep::gate();if(gate.phase()!=Phase::authorized)return 0; // unrelated stock operation
        const auto zone=current();
        if(!zone||!stock_owner(scene,server)||!input_phase(true)||seconds!=std::uint32_t(hours_)*3600u||ms!=seconds*1000u){cancel();return -1;}
        const bool ok=borrow(*zone,[&](Registry& r,const observer_control::Lease& lease){
            if(!executing(r,lease,*zone))return false;
            auto plan=r.sleep_prepare(lease,hours_,before,true);
            if(!plan||!plan->scope.same(*scope_))return false;
            prepared_=std::move(plan);return true;
        });
        // Only enter the potentially-mutating phase once the entire exact
        // registry reborrow returned successfully, immediately before the
        // original native clock call. A prior refusal is not a death/fault.
        if(!ok||!gate.prepare_clock(*scope_,ticket_,hours_,now_ms(),seconds,ms,before)){cancel();return -1;}
        return 1;
    }
    bool clock_applied(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after){
        auto& gate=managed_sleep::gate();
        if(gate.phase()!=Phase::applying)return false;
        // Zone membership/ACK and exact native body are checked again after
        // the actual stock clock call; no claimed elapsed duration or HP.
        const auto zone=current();
        if(!zone||!stock_owner(scene,server)||!prepared_||!input_phase(true)||
           !gate.clock_matches(*scope_,ticket_,hours_,now_ms(),seconds,ms,before,after)){cancel();return false;}
        const bool ok=borrow(*zone,[&](Registry& r,const observer_control::Lease& lease){
            if(!executing(r,lease,*zone)||!r.sleep_commit(lease,*prepared_,before,after))return false;
            return gate.applied(*scope_,ticket_,hours_,now_ms(),seconds,ms,before,after);
        });
        if(!ok){cancel();return false;}
        settled_step_=prepared_->step;prepared_.reset();return true; // sole exact success bypasses the existing clock discontinuity fence
    }
    bool time_end(double value){
        const auto h=hours(value);auto& gate=managed_sleep::gate();
        // Synchronous immediately after the exact settled clock. HP may now
        // differ from the previous acknowledged native pose until the next
        // solved frame. Do not demand a fabricated new observation or use
        // old HP. Reborrow the same actual body/role, consumed clock and CSE.
        if(!h||*h!=hours_||!zone_||!scope_||!settled_step_||gate.phase()!=Phase::applied||!g_pGameLevel||
           !stock_owner(&Level(),Level().Server)||scope_->scene!=private_route_native::scene_serial(&Level())||
           scope_->load!=managed_scripted_emission::native_load_serial()||!input_phase(true)||
           !borrow(*zone_,[&](Registry& r,const observer_control::Lease& lease){
               return r.sleep_post_clock_current(lease,*scope_,settled_step_)&&r.sleep_vote(lease,ticket_)==std::optional<Vote>(Vote::executing)&&
                   gate.end_clock(*scope_,ticket_,hours_,now_ms());
           })){cancel();return false;}
        return true; // original weather/surge/power callbacks run only now
    }
    void stock_ui_finished(){
        auto& gate=managed_sleep::gate();
        if(gate.phase()==Phase::idle||gate.faulted())return;
        if(gate.phase()==Phase::cancelled_ui){
            if(completed_flags()&&g_pGameLevel&&gate.cancelled_ui_finished(private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial()))callback2_seen_=true;
            return;
        }
        if(gate.phase()!=Phase::finishing||callback2_seen_||!completed_flags()){cancel();return;}
        // Original callback2 has locally removed both flags but its native
        // GE_INFO_TRANSFER self-echo has not necessarily drained. Wait for
        // a fresh actual owner frame rather than authorizing a save here.
        callback2_seen_=true;
    }
    void tick(){
        (void)retry_cancelled();
        auto& gate=managed_sleep::gate();
        if(gate.phase()==Phase::idle){forget();(void)retry_cancelled();return;}
        if(gate.faulted())return;
        if(gate.phase()==Phase::cancelled_ui||gate.phase()==Phase::cancelled_echo){
            // No clock was applied. The actual original host UI cleanup may
            // finish after the guest disconnected; do not regrant its lease.
            if(gate.phase()==Phase::cancelled_echo&&callback2_seen_&&g_pGameLevel&&completed_flags()&&managed_sleep_story::echo_idle()&&
                gate.cancelled_echo_drained(private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial()))forget();
            return;
        }
        if(gate.expired(now_ms())){note(HostView::expired,hours_);cancel();return;}
        if(!zone_||!scope_||!scope_->valid()||scope_->epoch!=native::connection_epoch()||
           scope_->level!=native::campaign_level()||scope_->generation!=native::ground_generation()){note(HostView::unavailable,hours_);cancel();return;}
        if(gate.phase()==Phase::proposal){
            const auto vote=vote_view();
            if(vote&&(*vote==Vote::declined||*vote==Vote::cancelled)){
                note(*vote==Vote::declined?HostView::declined:HostView::cancelled,hours_);cancel();return;
            }
        }
        if(!callback2_seen_)return;
        if(!completed_flags()||!wake_owner_current())return;
        if(gate.phase()==Phase::finishing){
            if(!borrow(*zone_,[&](Registry& r,const observer_control::Lease& lease){
                return r.sleep_wake_current(lease,*scope_,settled_step_)&&r.sleep_vote(lease,ticket_)==std::optional<Vote>(Vote::executing)&&
                    gate.ui_finished(*scope_,ticket_,hours_,now_ms());
            }))return;
        }
        if(gate.phase()!=Phase::echo_wait||!managed_sleep_story::echo_idle())return;
        const bool ok=borrow(*zone_,[&](Registry& r,const observer_control::Lease& lease){
            return r.sleep_wake_current(lease,*scope_,settled_step_)&&r.sleep_vote(lease,ticket_)==std::optional<Vote>(Vote::executing)&&
                r.sleep_finish(lease,ticket_,true);
        });
        if(!ok||!gate.finish(*scope_,ticket_,hours_,now_ms())){cancel();return;}
        // This is the only success path: the old exact ballot was already
        // committed. Discard its negative-only custody without cancellation.
        ballot_.reset();cancelling_=false;forget();Msg("OXRMP: original shared sleep completed, exact private condition and native story cleanup verified");
    }
};
Session& session(){static Session instance;return instance;}
}
inline HostView status(double value)noexcept{return session().status(value);}
inline int request(double value)noexcept{try{return session().request(value);}catch(...){session().cancel();return 0;}}
inline bool time_begin(double value)noexcept{try{return session().time_begin(value);}catch(...){session().cancel();return false;}}
inline int clock_prepare(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before)noexcept{
    try{return session().clock_prepare(scene,server,seconds,ms,before);}catch(...){session().cancel();return -1;}}
inline bool clock_applied(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after)noexcept{
    try{return session().clock_applied(scene,server,seconds,ms,before,after);}catch(...){session().cancel();return false;}}
inline bool time_end(double value)noexcept{try{return session().time_end(value);}catch(...){session().cancel();return false;}}
inline void finish()noexcept{try{session().stock_ui_finished();}catch(...){session().cancel();}}
inline void cancel()noexcept{session().cancel();}
inline void tick()noexcept{try{session().tick();}catch(...){session().cancel();}}
#else
inline HostView status(double)noexcept{return !menu_session::wants_campaign()&&!native::shared_campaign()?HostView::solo:HostView::unavailable;}
inline int request(double)noexcept{return !menu_session::wants_campaign()&&!native::shared_campaign()?1:0;}
inline bool time_begin(double)noexcept{return false;}
inline int clock_prepare(const void*,const void*,std::uint32_t,std::uint32_t,std::uint64_t)noexcept{return 0;}
inline bool clock_applied(const void*,const void*,std::uint32_t,std::uint32_t,std::uint64_t,std::uint64_t)noexcept{return false;}
inline bool time_end(double)noexcept{return false;}
inline void finish()noexcept{}
inline void cancel()noexcept{}
inline void tick()noexcept{}
#endif
}
