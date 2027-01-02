#pragma once
#include "mounted_content_native.hpp"
#include "dropin_local_package.hpp"
#include "party_rollback_hooks.hpp"
#include "bridge.hpp"
#include "remote_host_transport.hpp"
#include "remote_native_owner_startup.hpp"
#include "join_trace.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <bcrypt.h>
#include <array>
#include <algorithm>
#include <vector>
#include <chrono>
#include <future>
#include <memory>
#include <string>

namespace oxrmp::remote_join_menu {
// An explicit read-only checkpoint listener beside the existing native
// host. The actual native host bridge owns the separate listener. Never
// switches the main gameplay endpoint to a remote address, never
// modifies a save or authorizes a remote actor. The current stock package
// and actual loaded level are independently rechecked while it is open.
enum class HostState{off,checking,offering,waiting_resume,refused};
class HostTransfer final {
    using Clock=std::chrono::steady_clock;
    std::optional<dropin_local::Manifest> source_;
    std::filesystem::path root_;
    const IGame_Level* scene_{};
    std::uint64_t content_id_{},connection_{};
    std::optional<mounted_content::Match> mounted_;
    std::future<party_disk::Pinned> disk_;
    party_disk::Pinned verified_image_; // immutable read may finish while admission is temporarily busy
    std::optional<lifetime::Owner> listener_life_,source_life_;
    static constexpr unsigned invitation_count=bootstrap::max_managed_guests;
    std::array<std::optional<remote_member_auth::Invitation>,invitation_count> invites_{};
    std::array<bool,invitation_count> copied_{},fresh_{};
    unsigned next_invite_{},offered_count_{};
    std::vector<remote_member_auth::CredentialPtr> approved_;
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    remote_native_owner_startup::Bank startup_;
#endif
    std::string ip_;std::uint16_t port_{};
    HostState state_=HostState::off;
    Clock::time_point checked_{},next_resume_{},checking_deadline_{},next_admission_check_{};
    // Process-local continuation of an explicitly opened host session.
    // No password/invitation secret, no automatically minted new members.
    // The usual stock write/load/travel requires a genuinely newer writer.
    // Only an actual listener outage on the SAME verified stock reader can
    // reopen the identical immutable package, with independently audited
    // detached private member values and entirely new link/role lifetimes.
    struct ResumePlan{
        dropin_local::Manifest previous;
        std::filesystem::path root;
        std::string ip;
        std::uint16_t port{};
        std::vector<personal::Guid> approved;
        Clock::time_point deadline{};
        std::optional<pending_inventory::ReaderWorld> same_reader;
    };
    std::optional<ResumePlan> resume_;
    bool resuming_{},auto_ip_approval_{};
    Clock::time_point next_ip_approval_{},last_idle_disk_check_{},next_proof_report_{};
    mutable std::uint32_t proven_frame_{UINT32_MAX}; // engine frame of the last passed disk proof
    // Count only owner-thread proof work, never credentials/paths/addresses.
    struct ProofCost{
        unsigned reads{},idle_hits{},mounts{};
        std::chrono::microseconds disk_time{},mount_time{};
    };
    mutable ProofCost proof_cost_{};
    struct TimedProof {
        unsigned& calls;std::chrono::microseconds& elapsed;
        Clock::time_point start=Clock::now();
        ~TimedProof(){++calls;elapsed+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start);}
    };
    void report_proof_cost(Clock::time_point now)noexcept{
        if(now<next_proof_report_)return;
        if(next_proof_report_!=Clock::time_point{}){
            Msg("OXRMP: listener proof interval disk_checks=%u disk_ms=%u idle_fast=%u mount_checks=%u mount_ms=%u",
                proof_cost_.reads,static_cast<unsigned>(proof_cost_.disk_time.count()/1000),proof_cost_.idle_hits,
                proof_cost_.mounts,static_cast<unsigned>(proof_cost_.mount_time.count()/1000));
        }
        next_proof_report_=now+std::chrono::seconds(5);proof_cost_={};
    }
    bool source_current()const noexcept{
        try{
            if(!source_||!scene_||g_pGameLevel!=scene_||!native::is_host()||!native::shared_campaign()||
               !native::session_ready()||connection_!=native::connection_epoch()||party_rollback::actions_blocked())return false;
            // Menu, transport and character paths all ask within one frame,
            // and repeating the disk proof for each took most of the host's
            // frame time while a guest was joining. One passed proof serves
            // that frame only; the native identity is still re-read here.
            if(proven_frame_==Device.dwFrame&&party_rollback::host_live_package_memory_current(*source_,root_))return true;
            proven_frame_=UINT32_MAX;
            TimedProof cost{proof_cost_.reads,proof_cost_.disk_time};
            // Each active proof still resolves protected ACLs, scope and
            // marker/claim from disk. Compare our expected root during
            // that same actual resolution, instead of doing it twice.
            const auto both=party_rollback::host_live_package_proof(&root_);
            const bool exact=both&&both->proof.data&&dropin_local::same(both->package,*source_)&&
                both->proof.base==source_->base&&both->proof.campaign==source_->campaign;
            if(exact)proven_frame_=Device.dwFrame;
            return exact;
        }catch(...){return false;}
    }
    bool new_admission_current()const noexcept{
        // A live authenticated role may perform ordinary native custody
        // transactions. That is not a change to the immutable common source
        // and must not tear down the whole party. Only NEW admission and
        // snapshot publication wait for the exact stock custody barrier.
        return source_current()&&party_rollback::host_source_admission_idle()&&party_rollback::native_custody_clear();
    }
    // A configured invitation is not a physical peer. This existing endpoint
    // absence witness inspects both ENet hosts, probes, pending handshakes
    // and active control/vote/sleep state without touching disk.
    bool empty_transport()const noexcept{
        return state_==HostState::offering&&listener_life_&&source_life_&&
            listener_life_->mark().alive()&&source_life_->mark().alive()&&
            native::remote_checkpoint_listener_current(connection_,listener_life_->mark())&&native::remote_load_no_guests();
    }
    bool poll_source_current(Clock::time_point now)noexcept{
        // During the checking worker there is no issued socket. While
        // offering, only a proven empty physical transport may use the
        // idle path. An actual/uncertain connected peer NEVER uses it.
        const bool idle=state_==HostState::checking||empty_transport();
        if(!idle){last_idle_disk_check_={};return source_current();}
        if(!source_||!scene_||g_pGameLevel!=scene_||!native::is_host()||!native::shared_campaign()||
           !native::session_ready()||connection_!=native::connection_epoch()||party_rollback::actions_blocked()||
           !party_rollback::host_live_package_memory_current(*source_,root_))return false;
        if(last_idle_disk_check_!=Clock::time_point{}&&now>=last_idle_disk_check_&&
           now-last_idle_disk_check_<std::chrono::seconds(1)){
            ++proof_cost_.idle_hits;return true;
        }
        if(!source_current())return false;
        last_idle_disk_check_=Clock::now();return true;
    }
    void close(HostState result)noexcept{
        if(result!=HostState::waiting_resume)party_rollback::forget_cancelled_remote_route();
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
        startup_.clear();
#endif
        if(listener_life_){
            // Close any real native Registry using the exact current writer
            // and link while its inverse metadata still exists.
            native::stop_remote_checkpoint_listener(connection_,listener_life_->mark());
            listener_life_->retire();
        }
        if(source_life_)source_life_->retire();
        listener_life_.reset();source_life_.reset();approved_.clear();
        // Keep only credentials that the owner actually exported. Unused
        // locally generated invitations are not durable party approvals.
        for(unsigned n=0;n<invitation_count;++n){
            if(source_&&invites_[n]&&fresh_[n]&&!copied_[n])
                (void)remote_member_auth::revoke(remote_member_auth::Role::host,source_->target,source_->campaign,invites_[n]->member,true);
            invites_[n].reset();
        }
        copied_.fill(false);fresh_.fill(false);next_invite_=offered_count_=0;resuming_=false;
        auto_ip_approval_=false;next_ip_approval_={};
        if(content_id_)mounted_content::host_job().cancel(content_id_);
        content_id_=connection_=0;mounted_.reset();verified_image_.reset();source_.reset();root_.clear();scene_=nullptr;
        ip_.clear();port_=0;state_=result;checked_={};checking_deadline_={};next_admission_check_={};
        last_idle_disk_check_={};proven_frame_=UINT32_MAX;next_proof_report_={};proof_cost_={};
        // An existing read-only worker is left to drain. A later exact
        // continuation may only use a newly captured canonical package.
    }
    bool disk_available(){
        return remote_worker::drained(disk_);
    }
    static std::uint64_t fresh_session()noexcept{
        std::uint64_t id{};
        return BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&id),static_cast<ULONG>(sizeof(id)),BCRYPT_USE_SYSTEM_PREFERRED_RNG)>=0?id:0;
    }
    void remember_resume_plan(){
        if(!source_||root_.empty()||!port_||!party_rollback::menu_host_package_requested())return;
        std::vector<personal::Guid> ids;
        for(unsigned n=0;n<offered_count_;++n)if(invites_[n]&&(!fresh_[n]||copied_[n]))
            ids.push_back(invites_[n]->member);
        std::sort(ids.begin(),ids.end());ids.erase(std::unique(ids.begin(),ids.end()),ids.end());
        if(ids.empty())return; // do not reopen for never-exported invitations
        resume_=ResumePlan{*source_,root_,ip_,port_,std::move(ids),{}};
    }
    void suspend()noexcept{
        try{
            if(resume_&&party_rollback::menu_host_package_requested()&&!resume_->approved.empty()){
                if(state_!=HostState::waiting_resume){
                    if(resume_->deadline==Clock::time_point{})resume_->deadline=Clock::now()+std::chrono::minutes(5);
                    next_resume_=Clock::now()+std::chrono::milliseconds(500);close(HostState::waiting_resume);
                }
                return;
            }
        }catch(...){}
        resume_.reset();close(HostState::refused);
    }
    void suspend_listener_outage()noexcept{
        try{
            if(resume_)resume_->same_reader.reset();
            // Capture only the actual immutable live source and native
            // reader behind the failing attached listener. No ordinary
            // save/load/scene retirement, changed map or UI stop can call
            // this path. The following exact close retires all old roles.
            if(resume_&&source_&&listener_life_&&source_life_&&listener_life_->mark().alive()&&source_life_->mark().alive()&&
               source_current()&&dropin_local::same(resume_->previous,*source_)&&root_==resume_->root){
                resume_->same_reader=party_rollback::host_listener_outage_reader(*source_);
            }
        }catch(...){if(resume_)resume_->same_reader.reset();}
        suspend();
    }
    bool returning_source_ready(const dropin_local::Manifest& actual)const noexcept{
        try{
            if(!resume_)return false;
            if(bootstrap::newer(actual.base,resume_->previous.base))return true;
            // An intentional pre-writer route retirement also makes pump
            // fail, but it MUST use the stronger original capture witness.
            // Never fall back to ordinary outage continuity if it disagrees.
            if(party_rollback::host_cancelled_route_pending(actual))
                return dropin_local::same(actual,resume_->previous)&&
                    party_rollback::host_cancelled_route_reopen_current(actual,resume_->approved);
            return resume_->same_reader&&dropin_local::same(actual,resume_->previous)&&
                party_rollback::host_listener_reopen_current(actual,*resume_->same_reader,resume_->approved);
        }catch(...){return false;}
    }
    bool begin_package(const dropin_local::Manifest& actual,std::string_view ip,std::uint16_t port,bool returning){
        if(!g_pGameLevel||(returning&&!resume_))return false;
        source_=actual;scene_=g_pGameLevel;connection_=native::connection_epoch();
        root_=party_rollback::host_package_directory();ip_.assign(ip);port_=port;resuming_=returning;
        state_=HostState::checking;
        checking_deadline_=Clock::now()+std::chrono::minutes(5);
        if(returning)checking_deadline_=(std::min)(checking_deadline_,resume_->deadline);
        if(root_.empty()||!connection_||!source_current()){suspend();return false;}
        last_idle_disk_check_=Clock::now();
        // The exact destination writer may already be live while the host
        // is talking to a stock NPC or finishing a custody operation. That
        // prevents admission, not retention of this immutable source intent.
        next_admission_check_={};
        // The explicit new source intent owns the checking state now. An
        // earlier cancelled immutable read is allowed to drain in tick,
        // never consumed as this source's proof or a reason to block UI.
        return true;
    }
    void resume_tick(){
        if(!resume_||!party_rollback::menu_host_package_requested()||Clock::now()>=resume_->deadline){
            resume_.reset();close(HostState::refused);return;
        }
        const auto now=Clock::now();if(now<next_resume_)return;
        next_resume_=now+std::chrono::milliseconds(500);
        if(!g_pGameLevel||!native::is_host()||!native::shared_campaign())return;
        const auto actual=party_rollback::host_local_package();
        if(!actual)return; // actual stock writer/load is not ready yet
        const auto& prior=resume_->previous;
        if(actual->campaign!=prior.campaign||!(actual->world==prior.world)||
           !bootstrap::compatible_world(actual->target,prior.target)||party_rollback::host_package_directory()!=resume_->root){
            resume_.reset();close(HostState::refused);return; // changed campaign: no automatic listener
        }
        // A temporarily removed VPN must not cause repeated expensive
        // group/content/save scans and failed binds. Preserve the same
        // original five-minute deadline and exact approved identities.
        if(!checkpoint_host_ipv4(resume_->ip.c_str()))return;
        if(!returning_source_ready(*actual))return;
        if(bootstrap::newer(actual->base,prior.base))resume_->same_reader.reset(); // actual successor writer supersedes same-reader outage
        const auto ip=resume_->ip;const auto port=resume_->port;
        (void)begin_package(*actual,ip,port,true);
    }
public:
    HostState state()const noexcept{return state_;}
    // Weak view identity only. A stale UI click cannot close a replacement session.
    lifetime::Mark menu_listener_mark()const noexcept{
        return state_==HostState::offering&&listener_life_?listener_life_->mark():lifetime::Mark{};
    }
    std::string_view menu_listener_address()const noexcept{
        const auto mark=menu_listener_mark();
        return mark.alive()&&native::remote_checkpoint_listener_current(connection_,mark)?std::string_view(ip_):std::string_view{};
    }
    std::uint16_t menu_listener_port()const noexcept{return menu_listener_address().empty()?0:port_;}
    unsigned authenticated_readers()const noexcept{
        const auto mark=menu_listener_mark();
        return mark.alive()?native::remote_checkpoint_authenticated_readers(connection_,mark):0;
    }
    unsigned active_guests()const noexcept{
        const auto mark=menu_listener_mark();
        return mark.alive()?native::remote_checkpoint_native_active_count(connection_,mark):0;
    }
    void stop()noexcept{resume_.reset();next_resume_={};close(HostState::off);}
    // The real native Level can retire on a stock save/load/travel. An
    // explicitly cancelled menu session instead calls stop() and forgets
    // this continuation. No preference survives process exit or new world.
    void scene_lost()noexcept{
        if(resume_)resume_->same_reader.reset(); // an actual stock scene loss always requires a newer writer
        party_rollback::forget_cancelled_remote_route();
        if(state_==HostState::waiting_resume)return;
        if(resume_&&party_rollback::menu_host_package_requested())suspend();
        else stop();
    }
    bool start(std::string_view ip,std::uint16_t port){
        try{
            if(state_==HostState::checking||state_==HostState::offering||state_==HostState::waiting_resume||
               !g_pGameLevel||!port||ip.empty()||ip.size()>15||ip.find('\0')!=std::string_view::npos||
               !checkpoint_host_ipv4(std::string(ip).c_str()))return false;
            const auto actual=party_rollback::host_local_package();
            if(!actual)return false;
            resume_.reset();next_resume_={};
            return begin_package(*actual,ip,port,false);
        }catch(...){stop();state_=HostState::refused;return false;}
    }
    void tick()noexcept{
        try{
            if(state_==HostState::waiting_resume){resume_tick();return;}
            if(state_!=HostState::checking&&state_!=HostState::offering)return;
            const auto tick_time=Clock::now();report_proof_cost(tick_time);
            if(!poll_source_current(tick_time)){suspend();return;}
            if(state_==HostState::checking){
                if(Clock::now()>=checking_deadline_){resume_.reset();close(HostState::refused);return;}
                if(!mounted_){
                    if(!content_id_){
                        // Cancellation does not interrupt an OS disk read.
                        // Both old workers must have drained before a fresh
                        // owner pins new local immutable handles. No proof,
                        // invitation or listener may be published meanwhile.
                        if(!disk_available()||!mounted_content::host_job().available())return;
                        // Do not cancel the actual destination intent during a
                        // temporary original-game busy period. No worker,
                        // credential, socket or enrollment opens meanwhile.
                        if(!new_admission_current())return;
                        const auto level=std::string_view(source_->target.adapter).substr(11);
                        content_id_=mounted_content::host_job().start(level,scene_);
                        if(!content_id_){suspend();return;}
                        disk_=std::async(std::launch::async,[root=root_,source=*source_]{
                            return dropin_local::detail::load_image(root,source);
                        });
                    }
                    auto result=mounted_content::host_job().poll(content_id_);if(!result)return;
                    content_id_=0;if(!result->proof){close(HostState::refused);return;}
                    mounted_.emplace(std::move(*result->proof));
                }
                if(!verified_image_){
                    if(!disk_.valid()||disk_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
                    auto image=disk_.get();
                    if(!image||image->receipt!=source_->base.receipt||image->bytes.size()!=source_->base.byte_count){
                        close(HostState::refused);return; // exact immutable read failure, never a busy retry
                    }
                    verified_image_=std::move(image);
                }
                // A verified destination read is not an admission grant. A
                // host can begin a normal original NPC dialogue/operation
                // while the hash job runs. Wait for the unchanged native
                // writer and custody barrier, not a NEW checkpoint; the
                // old plan's deadline is never extended. All three guests
                // may still be waiting on the same destination listener.
                const auto now=Clock::now();if(now<next_admission_check_)return;
                next_admission_check_=now+std::chrono::milliseconds(500);
                if(!new_admission_current())return;
                // Route may have disappeared during the immutable scan. A
                // returning party retains its exact verified image and
                // original deadline; no wildcard bind or new credentials.
                if(!checkpoint_host_ipv4(ip_.c_str())){if(!resuming_)close(HostState::refused);return;}
                if(!mounted_->current(scene_)||mounted_->witness().world!=source_->world){
                    close(HostState::refused);return; // changed local installed resources are not a retry
                }
                if(!source_current()){suspend();return;}
                if(!new_admission_current())return;
                // The verified image/retained group may have been read
                // before a stock boundary. Re-prove the exact same-reader
                // Handoffs immediately before publishing any credentials.
                if(resuming_&&!returning_source_ready(*source_))return;
                const auto session=fresh_session();if(!session){close(HostState::refused);return;}
                const auto image=verified_image_;
                // Explicit owner action preserves previous durable members
                // and fills only empty slots. A failed batch revokes just the
                // newly enrolled, unpublished rows, never returning members.
                approved_.reserve(invitation_count);
                const auto existing=remote_member_auth::members(remote_member_auth::Role::host,source_->target,source_->campaign,true);
                if(!existing||existing->size()>invitation_count){suspend();return;}
                std::vector<personal::Guid> admitted=*existing;
                if(resuming_){
                    if(!resume_||resume_->approved.empty()||resume_->approved.size()>invitation_count){stop();state_=HostState::refused;return;}
                    for(const auto& id:resume_->approved)if(!std::binary_search(existing->begin(),existing->end(),id)){
                        stop();state_=HostState::refused;return; // revoked owner remains revoked
                    }
                    admitted=resume_->approved;
                }
                offered_count_=resuming_?static_cast<unsigned>(admitted.size()):invitation_count;
                for(unsigned n=0;n<offered_count_;++n){
                    const bool existing_member=n<admitted.size();
                    auto invitation=existing_member?remote_member_auth::recover_host_invitation(source_->target,source_->campaign,admitted[n],true):
                        remote_member_auth::enroll_host(source_->target,source_->campaign,true);
                    if(!invitation){if(resuming_)suspend();else close(HostState::refused);return;}
                    invites_[n].emplace(std::move(*invitation));fresh_[n]=!existing_member;
                    auto approved=remote_member_auth::load(remote_member_auth::Role::host,source_->target,source_->campaign,invites_[n]->member,true);
                    if(!approved){if(resuming_)suspend();else close(HostState::refused);return;}
                    for(const auto& previous:approved_)
                        if(previous->binding().player()==approved->binding().player()){close(HostState::refused);return;}
                    approved_.push_back(std::move(approved));
                }
                bool published=false;
                try{
                    source_life_.emplace();listener_life_.emplace();
                    auto bytes=std::shared_ptr<const Bytes>(image,&image->bytes);
                    published=native::attach_remote_checkpoint_listener(connection_,port_,source_->target,source_->campaign,
                        source_->base,session,ip_.c_str(),approved_,listener_life_->mark(),true)&&
                        native::publish_remote_checkpoint_listener(connection_,listener_life_->mark(),source_->target,
                            source_->campaign,source_->base,mounted_->witness().digest,std::move(bytes),source_life_->mark());
                }catch(...){published=false;}
                if(!published){
                    Msg("OXRMP: native checkpoint service bind/publication refused at %s:%u",ip_.c_str(),unsigned(port_));
                    // Actual exact route/bind may fail after verification.
                    // Retry ONLY the previously authorized returning
                    // members/newer sealed writer, within their original
                    // resume deadline. close() destroys partial attachment
                    // and never preserves a native role or old socket.
                    if(resuming_)suspend();else close(HostState::refused);return;
                }
                verified_image_.reset(); // the attached listener now owns the exact immutable bytes
                party_rollback::forget_cancelled_remote_route();
                state_=HostState::offering;checked_=Clock::now();checking_deadline_={};next_admission_check_={};remember_resume_plan();resuming_=false;
                Msg("OXRMP: authenticated checkpoint listener bound %s:%u (reserved guest slots=%u; waiting for authentication)",
                    ip_.c_str(),unsigned(port_),offered_count_);
            }
            if(state_==HostState::offering){
                const auto now=Clock::now();
                if(now>=checked_+std::chrono::seconds(1)){
                    TimedProof cost{proof_cost_.mounts,proof_cost_.mount_time};
                    if(!mounted_||!mounted_->current(scene_)){suspend();return;}
                    checked_=now;
                }
                if(!listener_life_||!source_life_||!source_life_->mark().alive()||
                   !native::pump_remote_checkpoint_listener(connection_,listener_life_->mark())){
                    suspend_listener_outage();return;
                }
                if(auto_ip_approval_&&now>=next_ip_approval_){
                    next_ip_approval_=now+std::chrono::seconds(2);
                    const auto requests=pending_ip_joins();
                    // Explicit trusted-network policy only for this actual
                    // listener. Never approve more than one exact request
                    // per interval or bypass the private route/roster gate.
                    if(!requests.empty())(void)approve_ip_join(requests.front().id,true);
                }
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
                // Independently prepare a bounded member-specific custody
                // source once per authenticated request. A ready source
                // does not activate a CActor, lease, or multiplayer Ready.
                const auto waiting=native::remote_checkpoint_native_waiting(connection_,listener_life_->mark());
                if(!waiting)startup_.clear(); // no live request: no disk custody/preflight work
                else if(mounted_&&party_rollback::menu_host_package_requested()&&new_admission_current()&&
                   startup_.begin(listener_life_->mark(),mounted_->witness().digest,true)){
                    const bool visited=native::visit_remote_checkpoint_native_requests(connection_,listener_life_->mark(),
                        [this](const Endpoint& actual,const checkpoint_transfer::NativeRequest& request){
                            startup_.observe(actual,request);return true;
                        });
                    if(visited)startup_.finish();else startup_.clear();
                    if(!startup_.count())join_trace::note("host: the guest request has not passed the file check");
                }else{
                    if(waiting)join_trace::note("host: guest request held (dialogue, travel, item custody or menu state)");
                    if(!party_rollback::menu_host_package_requested())startup_.clear();
                }
                // During actual pending inventory/ground custody, do not
                // attempt a new startup inspection or disconnect active roles.

#endif
            }
        }catch(...){suspend();}
    }
    // Called only on an explicit local copy action. The caller must wipe
    // this temporary string and never put it in status text or logs.
    unsigned waiting_for_native_owner()const noexcept{
        if(state_!=HostState::offering||!listener_life_)return 0;
        const auto waiting=native::remote_checkpoint_native_waiting(connection_,listener_life_->mark());
        return waiting&&source_current()?waiting:0; // empty display is not permission
    }
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    // Called only by the actual Level owner frame (never a menu tick).
    // Pass the independently verified immutable custody source bank and
    // exact writer/listener marks to the native body constructor path.
    template<class Visitor>bool visit_native_owner(Visitor&& visit)noexcept{
        try{
            if(state_!=HostState::offering||!listener_life_||!source_life_||!mounted_||
               !party_rollback::menu_host_package_requested()||empty_transport())return false;
            if(!source_current()){join_trace::note("host: the shared checkpoint is no longer current");return false;}
            const auto listener=listener_life_->mark(),writer=source_life_->mark();
            const auto content=mounted_->witness().digest;
            return native::visit_remote_native_owner(connection_,listener,writer,[&](Endpoint& actual){
                return visit(actual,listener,writer,static_cast<const remote_native_owner_startup::Bank&>(startup_),content);
            });
        }catch(...){return false;}
    }
#endif
    unsigned prepared_member_sources()const noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
        if(state_!=HostState::offering||!listener_life_)return 0;
        const auto count=startup_.count();
        return count&&source_current()?count:0;
#else
        return 0;
#endif
    }
    bool can_add_invitation()const noexcept{
        return state_==HostState::offering&&source_&&listener_life_&&source_life_&&
            listener_life_->mark().alive()&&source_life_->mark().alive()&&offered_count_<invitation_count&&
            approved_.size()==offered_count_;
    }
    // Only the explicit host-side "New invitation" menu click enters here.
    // A verified pending IP exchange may also request one exact slot under
    // explicit host approval (or its explicit listener-scoped auto policy).
    // No implicit approval on resume. Existing active/detached members and
    // all local secrets stay untouched; the actual late-first stock trial
    // will independently establish and persist the new member's real bag.
    bool add_invitation(bool consent,std::uint64_t pending_pair=0)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
        try{
            namespace ra=remote_member_auth;
            if(!consent||!can_add_invitation()||!new_admission_current()||!mounted_||!mounted_->current(scene_))return false;
            const auto package=*source_;const auto slot=offered_count_;
            // A free displayed slot is not proof of free durable custody.
            // Compare the entire existing approved vault roster with the
            // actual attached roster, including previously absent players.
            std::vector<personal::Guid> old;old.reserve(invitation_count);
            approved_.reserve(invitation_count);
            for(unsigned n=0;n<offered_count_;++n){
                if(!invites_[n]||!approved_[n]||!approved_[n]->durable()||approved_[n]->role()!=ra::Role::host||
                   approved_[n]->binding().player()!=invites_[n]->member||approved_[n]->binding().campaign()!=package.campaign||
                   approved_[n]->binding().manifest()!=package.target.manifest)return false;
                old.push_back(invites_[n]->member);
            }
            std::sort(old.begin(),old.end());
            const auto actual=ra::members(ra::Role::host,package.target,package.campaign,true);
            if(!actual||*actual!=old||std::adjacent_find(old.begin(),old.end())!=old.end()||invites_[slot])return false;
            const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
            const bool pristine=remote_native_owner_startup::detail::pristine_namespace(root_);
            if(!pristine){
                const auto closed=personal::Store(root_.parent_path()).load_closed_checkpoint(package.target,package.campaign,key,old);
                if(closed.status!=personal::Status::restored||closed.members.size()>=invitation_count)return false;
            }
            auto fresh=ra::enroll_host(package.target,package.campaign,true);if(!fresh)return false;
            if(std::binary_search(old.begin(),old.end(),fresh->member))return false; // never revoke a preexisting identity
            struct Undo {
                const Profile& profile;personal::Guid campaign,member;bool keep{};
                ~Undo(){if(!keep)(void)remote_member_auth::revoke(remote_member_auth::Role::host,profile,campaign,member,true);}
            } undo{package.target,package.campaign,fresh->member};
            old.insert(std::lower_bound(old.begin(),old.end(),fresh->member),fresh->member);
            const auto exact_roster=ra::members(ra::Role::host,package.target,package.campaign,true);
            const auto credential=ra::load(ra::Role::host,package.target,package.campaign,fresh->member,true);
            if(!exact_roster||*exact_roster!=old||!credential||!credential->durable()||
               credential->binding().player()!=fresh->member||!source_current()||!source_||!dropin_local::same(*source_,package)||
               !new_admission_current())return false;
            // Publish the one additional approval to the existing native
            // listener. No stop/start, source change, old role or socket is
            // permitted. Move-only invitation and reserved vector have a
            // nonallocating commit after success.
            if(!native::append_remote_checkpoint_member(connection_,listener_life_->mark(),source_life_->mark(),credential,true,pending_pair))return false;
            undo.keep=true;invites_[slot].emplace(std::move(*fresh));approved_.push_back(credential);
            fresh_[slot]=true;copied_[slot]=false;next_invite_=slot;++offered_count_;
            return true; // clipboard success separately authorizes export/continuation
        }catch(...){return false;}
#else
        (void)consent;(void)pending_pair;return false;
#endif
    }
    bool ip_auto_approval()const noexcept{return auto_ip_approval_;}
    bool set_ip_auto_approval(bool enabled,bool consent)noexcept{
        if(!consent)return false;
        if(!enabled){auto_ip_approval_=false;next_ip_approval_={};return true;}
        if(state_!=HostState::offering||!listener_life_||!source_current())return false;
        auto_ip_approval_=true;next_ip_approval_={};return true;
    }
    std::vector<remote_member_auth::PairingRequest> pending_ip_joins()const{
        if(state_!=HostState::offering||!listener_life_)return {};
        auto pending=native::pending_remote_checkpoint_ip_pairings(connection_,listener_life_->mark());
        if(!pending.empty()&&!source_current())return {};
        return pending; // empty display requires no protected storage proof
    }
    bool approve_ip_join(std::uint64_t id,bool consent)noexcept{
        try{
            if(!consent||!id||!listener_life_||!new_admission_current()||!mounted_||!mounted_->current(scene_))return false;
            const auto requests=pending_ip_joins();
            if(std::none_of(requests.begin(),requests.end(),[&](const auto& request){return request.id==id;}))return false;
            // Each fresh never-exported invitation is a unique random
            // stable member. An explicitly compared peer alone gets its
            // one-time encrypted delivery; returning/exported keys are
            // never selected. Create another free slot only on approval.
            unsigned slot=invitation_count;
            for(unsigned n=0;n<offered_count_;++n)if(fresh_[n]&&!copied_[n]&&invites_[n]&&n<approved_.size()){slot=n;break;}
            if(slot==invitation_count){
                if(!add_invitation(true,id))return false;
                slot=offered_count_-1;
            }
            if(slot>=approved_.size()||!invites_[slot]||!fresh_[slot]||copied_[slot]||
               !native::approve_remote_checkpoint_ip_pairing(connection_,listener_life_->mark(),id,approved_[slot],true))return false;
            copied_[slot]=true; // explicit export to exactly one paired peer
            if(next_invite_==slot)next_invite_=(slot+1)%offered_count_;
            try{remember_resume_plan();}catch(...){}
            return true;
        }catch(...){return false;}
    }
    bool decline_ip_join(std::uint64_t id,bool consent)noexcept{
        return consent&&state_==HostState::offering&&listener_life_&&source_current()&&
            native::decline_remote_checkpoint_ip_pairing(connection_,listener_life_->mark(),id,true);
    }
    unsigned invitation_index()const noexcept{return next_invite_;}
    unsigned offered_invites()const noexcept{return offered_count_;}
    static constexpr unsigned guest_slots()noexcept{return invitation_count;}
    std::optional<std::string> invitation(unsigned index,bool consent)const noexcept{
        if(!consent||state_!=HostState::offering||index!=next_invite_||index>=offered_count_||
           !invites_[index]||!source_current())return {};
        return remote_member_auth::export_invitation(*invites_[index],true);
    }
    // Only the result of the explicitly requested clipboard write advances
    // the slot. The next click copies the next distinct guest's credential.
    void invitation_copied(unsigned index,bool success)noexcept{
        if(!success||state_!=HostState::offering||index!=next_invite_||index>=offered_count_||!invites_[index])return;
        copied_[index]=true;next_invite_=(index+1)%offered_count_;
        try{remember_resume_plan();}catch(...){}
    }
};
inline HostTransfer& host_transfer(){static HostTransfer transfer;return transfer;}
}
