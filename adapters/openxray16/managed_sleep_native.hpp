#pragma once
#include "managed_sleep_state.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "managed_sleep_zone.hpp"
#include "managed_sleep_story_native.hpp"
#include "native_guest_host_runtime.hpp"
#include "party_rollback_hooks.hpp"
#include "checkpoint_hooks.hpp"
#include <algorithm>
#include <chrono>
#include <vector>
#include <cmath>
#endif

namespace oxrmp::managed_sleep_native {
// Button presentation only. No value returned here is a native sleep grant.
enum class HostView {solo,request,waiting,confirm,declined,expired,cancelled,unavailable,running,recovery,changed};
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
namespace {
using Registry=native_guest::Registry;
using Membership=managed_sleep_zone::Membership;
using Members=std::vector<Membership>;
using Leases=std::vector<observer_control::Lease>;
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
std::optional<Members> live_zone(){
    if(!g_pGameLevel||!stock_owner(&Level(),Level().Server)||party_rollback::actions_blocked()||
       !party_rollback::native_custody_clear()||managed_clock_change::checkpoint_blocked())return {};
    const auto zone=managed_sleep_zone::current();if(!zone)return {};
    // A real common checkpoint and its exact admitted offer remain the
    // recovery basis. A sleep vote is not permission to invent a new world.
    const auto package=party_rollback::host_local_package();const auto proof=party_rollback::host_world_proof();
    if(!package||!proof||!proof->data||zone->empty()||!(proof->base==package->base)||
       proof->campaign!=package->campaign||proof->data->party.members!=std::vector<std::uint64_t>{1})return {};
    // Managed guests are private native roles, not stock Ready members in
    // this save witness. Require the exact current recovery offer for ALL.
    for(const auto& row:*zone)if(!(package->base==row.lease.offer().base))return {};
    return zone;
}
bool matches(const Scope& scope,const Membership& zone)noexcept{
    return scope.valid()&&scope.epoch==zone.world.epoch&&scope.level==zone.world.level&&scope.generation==zone.world.generation&&
        scope.scene==zone.world.scene&&scope.load==zone.world.load&&scope.lease.same(zone.lease.body_lifetime());
}
class Session final{
    Members zone_;
    std::vector<Scope> scopes_;
    std::vector<Registry::SleepPrepared> prepared_;
    std::vector<std::uint64_t> settled_steps_;
    std::uint64_t ticket_{};
    std::uint8_t hours_{};
    bool callback2_seen_{},remote_{};
    struct Cancellation {observer_control::Lease lease;Scope scope;std::uint64_t ticket;bool remote;};
    // Allocate every exact undo identity BEFORE minting the group request.
    // Negative cleanup can discard each old plan/ballot even after its own
    // ACK, geometry or role disappeared; no successor may inherit a vote.
    std::vector<Cancellation> ballots_;
    bool cancelling_{};
    struct Notice {HostView view;std::uint8_t hours;std::uint64_t epoch,scene,load,until;};
    std::optional<Notice> notice_;
    void note(HostView view,std::uint8_t h)noexcept{
        const auto now=now_ms();
        if(!h||!g_pGameLevel||now>UINT64_MAX-8000)return;
        notice_=Notice{view,h,native::connection_epoch(),private_route_native::scene_serial(&Level()),managed_scripted_emission::native_load_serial(),now+8000};
    }
    bool scope_valid()const noexcept{
        if(scopes_.empty()||scopes_.size()!=zone_.size())return false;
        for(const auto& scope:scopes_)if(!scope.valid())return false;
        return true;
    }
    std::optional<Vote> vote_view()const noexcept{
        if(ballots_.empty()||!ticket_||cancelling_||!scope_valid())return {};
        bool pending=false,unknown=false;
        for(const auto& row:ballots_){
            std::optional<Vote> v;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
            if(row.remote)v=native_guest_host_runtime::remote_pending::native_owner().sleep_vote(row.lease,row.ticket);
            else
#endif
            v=native::observe_native_sleep_vote(row.lease,row.scope.epoch,row.ticket);
            if(!v){unknown=true;continue;}
            if(*v==Vote::declined||*v==Vote::cancelled)return v;
            if(*v==Vote::pending)pending=true;
            else if(*v!=Vote::consented)unknown=true;
        }
        if(unknown)return {};
        return pending?Vote::pending:Vote::consented;
    }
    bool reserve_cancel(const observer_control::Lease& lease,const Scope& scope){
        if(!scope.valid()||lease.session()!=scope.epoch||ballots_.size()>=bootstrap::max_managed_guests)return false;
        for(const auto& row:ballots_)if(row.lease.same_lifetime(lease))return false;
        ballots_.push_back(Cancellation{lease,scope,0,remote_});return true;
    }
    void remember_cancelled()noexcept{
        if(std::any_of(ballots_.begin(),ballots_.end(),[](const auto& row){return row.ticket!=0;}))cancelling_=true;
        else{ballots_.clear();cancelling_=false;}
    }
    bool retry_cancelled()noexcept{
        if(!cancelling_)return true;
        bool cleared=true;
        for(const auto& c:ballots_){
            bool plan=false,ballot=false;
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
            if(c.remote){
                auto& owner=native_guest_host_runtime::remote_pending::native_owner();
                plan=owner.cancel_sleep_plan(c.lease,c.scope);ballot=!c.ticket||owner.cancel_sleep_vote(c.lease,c.ticket);
            }else
#endif
            {
                plan=native_guest_host_runtime::runtime().cancel_sleep_plan(c.lease,c.scope);
                ballot=!c.ticket||native::cancel_native_sleep_vote(c.lease,c.scope.epoch,c.ticket);
            }
            if(!plan||!ballot)cleared=false;
        }
        if(!cleared)return false;
        ballots_.clear();cancelling_=false;return true;
    }
    template<class Callback>bool borrow(const Members& zone,Callback&& cb){
        Leases leases;leases.reserve(zone.size());
        for(const auto& row:zone)leases.push_back(row.lease);
#if defined(OXRMP_REMOTE_NATIVE_ACTIVE_ROLE_PRESENT) && defined(OXRMP_CHECKPOINT_NATIVE_SLEEP_PRESENT)
        if(remote_){
            if(!native_guest_host_runtime::runtime().idle())return false;
            return native_guest_host_runtime::remote_pending::native_owner().with_sleep_party(leases,std::forward<Callback>(cb));
        }
#endif
        return native_guest_host_runtime::runtime().with_sleep_party(leases,std::forward<Callback>(cb));
    }
    void forget()noexcept{remember_cancelled();zone_.clear();scopes_.clear();prepared_.clear();settled_steps_.clear();ticket_=0;hours_=0;callback2_seen_=false;}
    std::optional<Members> current(){
        if(!scope_valid()||!ticket_||remote_!=native_guest_host_runtime::remote_manual_load_required())return {};
        auto actual=live_zone();if(!actual||actual->size()!=zone_.size())return {};
        for(std::size_t n=0;n<actual->size();++n)
            if(!zone_[n].same_scope((*actual)[n])||!matches(scopes_[n],(*actual)[n]))return {};
        return actual;
    }
    bool current_role(Registry& r,const observer_control::Lease& lease,const Membership& zone,std::size_t n){
        const auto actual=r.sleep_current(lease);
        return scope_valid()&&n<scopes_.size()&&actual&&actual->same(scopes_[n])&&matches(*actual,zone)&&
            managed_sleep::gate().matching(scopes_.front(),ticket_,hours_,now_ms());
    }
    bool executing(Registry& r,const Leases& leases,const Members& zone){
        if(leases.size()!=scopes_.size()||leases.size()!=zone.size())return false;
        for(std::size_t n=0;n<leases.size();++n)if(!current_role(r,leases[n],zone[n],n)||
           r.sleep_vote(leases[n],ticket_)!=std::optional<Vote>(Vote::executing))return false;
        return true;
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
        return scope_valid()&&settled_steps_.size()==scopes_.size()&&g_pGameLevel&&stock_owner(&Level(),Level().Server)&&
            scopes_.front().epoch==native::connection_epoch()&&scopes_.front().level==native::campaign_level()&&scopes_.front().generation==native::ground_generation()&&
            scopes_.front().scene==private_route_native::scene_serial(&Level())&&scopes_.front().load==managed_scripted_emission::native_load_serial();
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
            if(gate.phase()==Phase::cancelled_ui||gate.phase()==Phase::cancelled_echo){prepared_.clear();return;}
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
            remote_=native_guest_host_runtime::remote_manual_load_required();
            if(remote_&&!native_guest_host_runtime::runtime().idle()){note(HostView::unavailable,*requested);return 0;}
            if(remote_?party_rollback::native_remote_sleep_preflight_blocked():party_rollback::native_sleep_preflight_blocked()){note(HostView::unavailable,*requested);return 0;}
            const auto zone=live_zone();if(!zone){note(HostView::unavailable,*requested);return 0;}
            std::optional<std::uint64_t> ticket;
            zone_=*zone;scopes_.reserve(zone_.size());ballots_.reserve(zone_.size());
            const bool sent=borrow(*zone,[&](Registry& r,const Leases& leases){
                if(leases.size()!=zone->size())return false;
                for(std::size_t n=0;n<leases.size();++n){
                    const auto candidate=r.sleep_prepare(leases[n],*requested,Level().GetGameTime(),false);
                    if(!candidate||!matches(candidate->scope,(*zone)[n])||!reserve_cancel(leases[n],candidate->scope))return false;
                    scopes_.push_back(candidate->scope);
                }
                ticket=r.sleep_request(leases,*requested);
                if(ticket)for(auto& row:ballots_)row.ticket=*ticket;
                return ticket.has_value();
            });
            if(!sent||!scope_valid()||!ticket){
                forget();(void)retry_cancelled();note(HostView::unavailable,*requested);return 0;
            }
            ticket_=*ticket;hours_=*requested;
            if(!gate.propose(scopes_.front(),ticket_,hours_,now_ms())){cancel();return 0;}
            Msg("OXRMP: shared sleep vote requested; confirm again after every companion accepts");
            return 0;
        }
        // Explicit SECOND click after consent. Transient missing ACK/zone
        // cannot count as consent and does not auto-trigger the original UI.
        const auto zone=current();if(!zone)return 0;
        bool accepted=false;std::optional<Vote> terminal;
        const bool ok=borrow(*zone,[&](Registry& r,const Leases& leases){
            if(leases.size()!=scopes_.size())return false;
            bool all=true;
            for(std::size_t n=0;n<leases.size();++n){
                if(!current_role(r,leases[n],(*zone)[n],n))return false;
                const auto vote=r.sleep_vote(leases[n],ticket_);
                if(!vote)return false;
                if(*vote==Vote::declined||*vote==Vote::cancelled){terminal=*vote;return true;}
                if(*vote!=Vote::consented)all=false;
            }
            if(!all)return true;
            for(std::size_t n=0;n<leases.size();++n){
                const auto candidate=r.sleep_prepare(leases[n],hours_,Level().GetGameTime(),false);
                if(!candidate||!candidate->scope.same(scopes_[n]))return false;
            }
            if(!r.sleep_begin(leases,ticket_))return false;
            accepted=true;return true;
        });
        if(terminal){note(*terminal==Vote::declined?HostView::declined:HostView::cancelled,hours_);cancel();return 0;}
        if(!accepted)return 0;
        // The entire network quorum consumed consent. Only now may one
        // original host UI sequence start, after the outer roster recheck.
        if(!ok||!gate.begin(scopes_.front(),ticket_,hours_,now_ms())){cancel();return 0;}
        return 2;
    }
    bool time_begin(double value){
        const auto h=hours(value);auto& gate=managed_sleep::gate();
        const auto zone=current();
        if(!h||*h!=hours_||!zone||gate.phase()!=Phase::started||!input_phase(true)){cancel();return false;}
        if(!borrow(*zone,[&](Registry& r,const Leases& leases){
            return executing(r,leases,*zone)&&gate.authorize(scopes_.front(),ticket_,hours_,now_ms());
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
        prepared_.clear();prepared_.reserve(scopes_.size());
        settled_steps_.clear();settled_steps_.reserve(scopes_.size());
        const bool ok=borrow(*zone,[&](Registry& r,const Leases& leases){
            if(!executing(r,leases,*zone))return false;
            for(std::size_t n=0;n<leases.size();++n){
                auto plan=r.sleep_prepare(leases[n],hours_,before,true);
                if(!plan||!plan->scope.same(scopes_[n]))return false;
                prepared_.push_back(std::move(*plan));
            }
            return prepared_.size()==scopes_.size();
        });
        // Every private condition plan must be staged, with the same exact
        // actual pre-clock timestamp, BEFORE one stock world clock effect.
        if(!ok||!gate.prepare_clock(scopes_.front(),ticket_,hours_,now_ms(),seconds,ms,before)){cancel();return -1;}
        return 1;
    }
    bool clock_applied(const void* scene,const void* server,std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after){
        auto& gate=managed_sleep::gate();
        if(gate.phase()!=Phase::applying)return false;
        // Zone membership/ACK and exact native body are checked again after
        // the actual stock clock call; no claimed elapsed duration or HP.
        const auto zone=current();
        if(!zone||!stock_owner(scene,server)||prepared_.size()!=scopes_.size()||!input_phase(true)||
           !gate.clock_matches(scopes_.front(),ticket_,hours_,now_ms(),seconds,ms,before,after)){cancel();return false;}
        const bool ok=borrow(*zone,[&](Registry& r,const Leases& leases){
            if(!executing(r,leases,*zone))return false;
            // Commit each actual private condition exactly once against the
            // SAME stock clock interval. A partial failure after the world
            // clock is irreversible; preserve the prior common checkpoint.
            for(std::size_t n=0;n<leases.size();++n){
                if(!r.sleep_commit(leases[n],prepared_[n],before,after))return false;
                settled_steps_.push_back(prepared_[n].step);
            }
            for(std::size_t n=0;n<leases.size();++n)
                if(!r.sleep_post_clock_current(leases[n],scopes_[n],settled_steps_[n]))return false;
            return gate.applied(scopes_.front(),ticket_,hours_,now_ms(),seconds,ms,before,after);
        });
        if(!ok){cancel();return false;}
        prepared_.clear();return true;
    }
    bool time_end(double value){
        const auto h=hours(value);auto& gate=managed_sleep::gate();
        // Synchronous immediately after the exact settled clock. HP may now
        // differ from the previous acknowledged native pose until the next
        // solved frame. Do not demand a fabricated new observation or use
        // old HP. Reborrow the same actual body/role, consumed clock and CSE.
        if(!h||*h!=hours_||!scope_valid()||settled_steps_.size()!=scopes_.size()||gate.phase()!=Phase::applied||!g_pGameLevel||
           !stock_owner(&Level(),Level().Server)||scopes_.front().scene!=private_route_native::scene_serial(&Level())||
           scopes_.front().load!=managed_scripted_emission::native_load_serial()||!input_phase(true)||
           !borrow(zone_,[&](Registry& r,const Leases& leases){
               for(std::size_t n=0;n<leases.size();++n)if(!r.sleep_post_clock_current(leases[n],scopes_[n],settled_steps_[n])||
                  r.sleep_vote(leases[n],ticket_)!=std::optional<Vote>(Vote::executing))return false;
               return gate.end_clock(scopes_.front(),ticket_,hours_,now_ms());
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
        if(!scope_valid()||scopes_.front().epoch!=native::connection_epoch()||
           scopes_.front().level!=native::campaign_level()||scopes_.front().generation!=native::ground_generation()){note(HostView::unavailable,hours_);cancel();return;}
        if(gate.phase()==Phase::proposal){
            const auto vote=vote_view();
            if(vote&&(*vote==Vote::declined||*vote==Vote::cancelled)){
                note(*vote==Vote::declined?HostView::declined:HostView::cancelled,hours_);cancel();return;
            }
        }
        if(!callback2_seen_)return;
        if(!completed_flags()||!wake_owner_current())return;
        const auto awake=[&](Registry& r,const Leases& leases){
            for(std::size_t n=0;n<leases.size();++n)if(!r.sleep_wake_current(leases[n],scopes_[n],settled_steps_[n])||
                r.sleep_vote(leases[n],ticket_)!=std::optional<Vote>(Vote::executing))return false;
            return true;
        };
        if(gate.phase()==Phase::finishing){
            if(!borrow(zone_,[&](Registry& r,const Leases& leases){
                return awake(r,leases)&&gate.ui_finished(scopes_.front(),ticket_,hours_,now_ms());
            }))return;
        }
        if(gate.phase()!=Phase::echo_wait||!managed_sleep_story::echo_idle())return;
        const bool ok=borrow(zone_,[&](Registry& r,const Leases& leases){
            return awake(r,leases)&&r.sleep_finish(leases,ticket_);
        });
        if(!ok||!gate.finish(scopes_.front(),ticket_,hours_,now_ms())){cancel();return;}
        // All exact ballots committed atomically. No subset may be
        // published as complete while another lacks a fresh wake proof.
        ballots_.clear();cancelling_=false;forget();Msg("OXRMP: original shared sleep completed, every private condition and native story cleanup verified");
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
