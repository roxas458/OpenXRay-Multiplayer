#pragma once
#include "remote_join_flow.hpp"
#include "checkpoint_preflight_recovery.hpp"
#include "saved_guest_profiles.hpp"
#include "mounted_content_native.hpp"
#include "remote_checkpoint_import.hpp"
#include "remote_checkpoint_scene_native.hpp"
#include "world_asset_native.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <string>

namespace oxrmp::remote_join_menu {
namespace ct=checkpoint_transfer;
namespace mc=mounted_content;
namespace ra=remote_member_auth;
namespace cp=remote_checkpoint;
using Clock=std::chrono::steady_clock;
// One protected disk worker shared by title dialogs. Cancellation expires
// its exact value-only witness; closing a menu never waits on or reuses
// the worker. Stock FS/Level and Endpoint are not touched by this worker.
class ImportJob final {
    // MSVC future's stored result needs a move assignment. The native
    // VerifiedImport is intentionally only move-constructible; move a
    // unique owner rather than adding any way to overwrite its witness.
    std::future<std::unique_ptr<cp::VerifiedImport>> work_;
    std::shared_ptr<std::atomic_bool> live_;
    // Written by the worker before its result is ready, read only after that.
    std::shared_ptr<cp::ImportError> why_;
    std::uint64_t id_{};
public:
    bool available()noexcept{
        if(live_&&live_->load(std::memory_order_acquire))return false;
        return remote_worker::drained(work_);
    }
    void cancel(std::uint64_t id)noexcept{
        if(id&&id==id_&&live_)live_->store(false,std::memory_order_release);
    }
    std::uint64_t start(std::filesystem::path root,std::filesystem::path saves,
        const ct::Selection& selected,const party_profile::World& world,const ct::Digest& installed_content,const personal::Binding& member,ct::Completed completed){
        if(!available()||id_==UINT64_MAX||!completed.live())return 0;
        live_=std::make_shared<std::atomic_bool>(true);
        try{
            why_=std::make_shared<cp::ImportError>(cp::ImportError::invalid);
            work_=std::async(std::launch::async,[root=std::move(root),saves=std::move(saves),selected,world,installed_content,member,
                completed=std::move(completed),live=live_,why=why_]()mutable{
                const cp::Witness witness=[live,selected,member](const bootstrap::Offer& offer,const personal::Binding& actual){
                    return live->load(std::memory_order_acquire)&&bootstrap::same(offer,selected.offer)&&observer_action::same(actual,member);
                };
                auto checked=cp::stage(root,saves,selected.offer.target,world,installed_content,selected.offer,member,completed,witness,why.get());
                return checked?std::make_unique<cp::VerifiedImport>(std::move(*checked)):std::unique_ptr<cp::VerifiedImport>{};
            });
            return ++id_;
        }catch(...){live_->store(false,std::memory_order_release);live_.reset();return 0;}
    }
    // nullopt = worker busy; a present result with empty proof = refused.
    std::optional<std::optional<cp::VerifiedImport>> poll(std::uint64_t id)noexcept{
        try{
            if(!id||id!=id_||!work_.valid())return std::optional<std::optional<cp::VerifiedImport>>(std::in_place);
            if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
            if(!live_||!live_->load(std::memory_order_acquire))return std::optional<std::optional<cp::VerifiedImport>>(std::in_place);
            auto checked=work_.get();live_.reset();
            if(!checked){
                Msg("! OXRMP: guest checkpoint import refused: %s",cp::describe(why_?*why_:cp::ImportError::invalid));
                return std::optional<std::optional<cp::VerifiedImport>>(std::in_place);
            }
            return std::optional<std::optional<cp::VerifiedImport>>(std::in_place,std::in_place,std::move(*checked));
        }catch(...){live_.reset();return std::optional<std::optional<cp::VerifiedImport>>(std::in_place);}
    }
};
inline ImportJob& import_job(){static ImportJob job;return job;}
inline std::filesystem::path stock_saves(){
    string_path filename{};if(!FS.update_path(filename,"$game_saves$","oxrmp.remote"))return {};
    return world_asset::file_path(filename).parent_path();
}
enum class SceneQueueStatus{waiting,queued,refused};
class Probe final {
    std::unique_ptr<Endpoint> socket_;
    std::string host_;std::uint16_t port_{};
    std::uint64_t owner_{},world_id_{},content_id_{},import_id_{};
    InviteEntry invite_;
    std::optional<mc::WorldMatch> world_;
    std::optional<mc::Match> mounted_;
    ra::CredentialPtr credential_;
    preflight_recovery::Scope recovery_;
    bool invited_{},saved_member_{},ip_approval_{},ip_started_{},selection_logged_{};
    std::optional<ResumeOrigin> resume_required_;
    SavedGuestProfiles saved_picker_;
    IpGuestProfiles ip_profiles_;
    std::optional<cp::VerifiedImport> verified_;
    std::optional<lifetime::Owner> route_owner_;
    Clock::time_point route_deadline_{};
    Clock::time_point rechecked_{},credential_retry_at_{};
    bool mounted_current(bool force=false){
        if(!mounted_)return false;
        const auto now=Clock::now();
        if(force||now>=rechecked_+std::chrono::seconds(1)){
            if(!mounted_->current()||!world_||!world_->current())return false;
            rechecked_=now;
        }
        return true;
    }
    static bool import_refused(const char* step){
        Msg("! OXRMP: guest checkpoint import refused: %s",step);return false;
    }
    bool exact(const ct::Selection& s)const{
        const auto actual=socket_?socket_->checkpoint_transfer_selection():std::nullopt;
        return actual&&ct::same(*actual,s);
    }
public:
    using Offer=ct::Selection;
    ~Probe(){stop();}
    bool valid_endpoint(std::string_view host)const{
        if(host.empty()||host.size()>15||host.find('\0')!=std::string_view::npos)return false;
        return checkpoint_guest_ipv4(std::string(host).c_str());
    }
    bool begin(std::string_view host,std::uint16_t port,std::string_view code,std::uint64_t owner){
        stop();
        if(!owner||!port||g_pGameLevel||!valid_endpoint(host)||!invite_.append(code)||!invite_.complete())return false;
        host_.assign(host);port_=port;owner_=owner;
        Msg("OXRMP: cold native checkpoint join started endpoint=%s:%u mode=invitation",host_.c_str(),unsigned(port_));return true;
    }
    bool begin_ip(std::string_view host,std::uint16_t port,std::uint64_t owner){
        stop();
        if(!owner||!port||g_pGameLevel||!valid_endpoint(host))return false;
        ip_approval_=true;host_.assign(host);port_=port;owner_=owner;
        Msg("OXRMP: cold native checkpoint join started endpoint=%s:%u mode=IP",host_.c_str(),unsigned(port_));return true;
    }
    bool waiting_ip_approval()const noexcept{return ip_approval_&&ip_started_&&!invited_;}
    bool returning_ip_profile()const noexcept{return owner_&&ip_profiles_.returning();}
    std::string pairing_code()const{return waiting_ip_approval()&&socket_?socket_->checkpoint_ip_pairing_code():std::string{};}
    void require_resume(ResumeOrigin origin){resume_required_=std::move(origin);}
    bool begin_saved(std::string_view host,std::uint16_t port,std::uint64_t owner){
        auto resume=std::move(resume_required_);stop();resume_required_=std::move(resume);
        if(resume_required_&&(!resume_required_->durable()||resume_required_->host!=host||resume_required_->port!=port))return false;
        if(!owner||!port||g_pGameLevel||!valid_endpoint(host))return false;
        saved_member_=true;host_.assign(host);port_=port;owner_=owner;
        Msg("OXRMP: cold native checkpoint join started endpoint=%s:%u mode=saved",host_.c_str(),unsigned(port_));return true;
    }
    void stop()noexcept{
        import_job().cancel(import_id_);if(world_id_)mc::world_job().cancel(world_id_);if(content_id_)mc::guest_job().cancel(content_id_);
        import_id_=world_id_=content_id_=owner_=0;
        if(route_owner_)route_owner_->retire();
        route_owner_.reset();route_deadline_={};
        verified_.reset();credential_.reset();invite_.clear();socket_.reset();world_.reset();mounted_.reset();
        host_.clear();port_=0;invited_=saved_member_=ip_approval_=ip_started_=selection_logged_=false;rechecked_={};credential_retry_at_={};
        resume_required_.reset();saved_picker_.clear();ip_profiles_.clear();recovery_.clear();
    }
    bool poll(std::uint64_t owner){
        if(!owner_||owner!=owner_||g_pGameLevel)return false;
        if(!socket_){
            if(recovery_.retrying()){
                const auto now=Clock::now();
                if(!recovery_.may_connect(now))return true;
                // Do not redo a full world scan or use a stale mounted
                // witness after a network interruption. Both retained pins
                // must still match before any fresh socket/OM is opened.
                if(!world_||!credential_||!mounted_current(true)||!recovery_.connecting(now)){recovery_.clear();return false;}
            }else{
                if(!world_id_){
                    // A just-cancelled read can still own the disk worker. The
                    // original Flow timeout bounds this wait; no socket or
                    // credential is opened until this attempt has its own proof.
                    if(!import_job().available()||!mc::world_job().available())return true;
                    world_id_=mc::world_job().start();if(!world_id_){Msg("OXRMP: local world proof could not start");return false;}
                }
                auto ready=mc::world_job().poll(world_id_);if(!ready)return true;
                world_id_=0;if(!ready->proof||!ready->proof->current()){Msg("OXRMP: local world proof refused");return false;}
                world_.emplace(std::move(*ready->proof));
            }
            socket_=std::make_unique<Endpoint>();
            if(!socket_->connect_checkpoint_transfer(port_,host_.c_str(),world_->world(),true)){
                Msg("OXRMP: checkpoint dial refused endpoint=%s:%u",host_.c_str(),unsigned(port_));return false;
            }
            Msg("OXRMP: checkpoint dial started endpoint=%s:%u",host_.c_str(),unsigned(port_));
        }
        for(const auto& message:socket_->poll())if(message.kind==Kind::reject)return false;
        // An old still-open host source, reused token or foreign offer is
        // not an eligible reconnect. Drop this fresh probe before exposing
        // the saved credential; the bounded title retry can await a newer source.
        if(const auto selected=socket_->checkpoint_transfer_selection()){
            if(!selection_logged_){selection_logged_=true;Msg("OXRMP: checkpoint selection received; validating mounted content");}
            if(resume_required_&&(!world_||!resume_required_->candidate(selected->offer,world_->world())))return false;
            if(recovery_.awaiting_offer()&&(!credential_||!recovery_.accept(*selected,credential_->binding()))){
                recovery_.clear();return false;
            }
        }
        if(!socket_->active())Msg("OXRMP: cold checkpoint transport closed endpoint=%s:%u",host_.c_str(),unsigned(port_));
        return socket_->active();
    }
    bool retry_preflight(std::uint64_t owner){
        // Retry only an actual closed transport, with the original
        // locally authorized opaque credential. A changed offer/content,
        // unknown/unapproved peer, failed credential proof on a live
        // socket, staging job or stock/native owner is never retried.
        // The independent post-admission auto-rejoin runner already has
        // its own durable profile, exact source succession and global dial
        // budget. Never add nested retries to that runner's accounting.
        if(owner!=owner_||resume_required_||g_pGameLevel||!socket_||socket_->active()||!credential_||!world_||!mounted_||
           import_id_||verified_||route_owner_||!mounted_current(true)||!recovery_.interrupt(Clock::now()))return false;
        socket_.reset();invited_=false;ip_started_=false;selection_logged_=false;credential_retry_at_={};return true;
    }
    std::optional<Offer> offer()const{return socket_?socket_->checkpoint_transfer_selection():std::nullopt;}
    bool same(const Offer& a,const Offer& b)const{return ct::same(a,b);}
    std::optional<bool> content_matches(std::uint64_t owner,const Offer& selected){
        if(owner!=owner_||!exact(selected)||!world_||!ct::world_matches(world_->world(),selected.offer.target))return false;
        if(resume_required_&&!resume_required_->candidate(selected.offer,world_->world()))return false; // no old or foreign campaign credential
        if(!mounted_){
            if(!content_id_){
                if(!mc::guest_job().available())return {};
                const auto level=std::string_view(selected.offer.target.adapter).substr(11);
                content_id_=mc::guest_job().start(level);if(!content_id_)return false;
            }
            auto decoded=mc::guest_job().poll(content_id_);if(!decoded)return {};
            content_id_=0;if(!decoded->proof){Msg("OXRMP: local target-level content proof refused");return false;}
            mounted_.emplace(std::move(*decoded->proof));if(!mounted_current(true))return false;
        }
        const bool matches=mounted_current()&&mounted_->witness().world==world_->world()&&mounted_->witness().digest==selected.content;
        if(!matches)Msg("OXRMP: checkpoint mounted content does not match");
        return matches;
    }
    std::vector<personal::Guid> saved_choices()const{
        if(!saved_member_||resume_required_||invited_||!socket_||!owner_)return {};
        const auto selected=offer();
        return selected?saved_picker_.choices(owner_,*selected):std::vector<personal::Guid>{};
    }
    bool choose_saved_member(personal::Guid member,bool consent){
        if(!consent||!saved_member_||resume_required_||invited_||g_pGameLevel||!owner_||!socket_||!world_||!mounted_||
           !mounted_current(true))return false;
        const auto selected=offer();
        if(!selected||!exact(*selected)||!saved_picker_.current(owner_,*selected))return false;
        const auto ids=ra::members(ra::Role::guest,selected->offer.target,selected->offer.campaign,true);
        return ids&&saved_picker_.choose(owner_,*selected,member,*ids,true);
    }
    std::string current_member_code()const{
        return credential_?profile_display_code(credential_->binding().player()):std::string{};
    }
    std::optional<bool> authenticated(std::uint64_t owner,const Offer& selected){
        if(owner!=owner_||!exact(selected)||!mounted_)return false;
        if(!invited_){
            // During an explicit choice wait, use the normal periodic
            // mounted/current proof, not a full forced recheck of all
            // installed VFS pins every UI frame. Force at click/auth below.
            if(!recovery_.retrying()&&saved_member_&&!resume_required_&&saved_picker_.staged()&&!saved_picker_.has_choice())
                return saved_picker_.current(owner,selected)&&mounted_current()?std::optional<bool>{}:std::optional<bool>{false};
            // Rejoining with a temporarily unavailable protected profile is
            // also a wait, not a fresh authorization on every rendered frame.
            if(!recovery_.retrying()&&saved_member_&&resume_required_){
                if(!world_||!resume_required_->candidate(selected.offer,world_->world()))return false;
                if(Clock::now()<credential_retry_at_)
                    return mounted_current()?std::optional<bool>{}:std::optional<bool>{false};
            }
            if(!recovery_.retrying()&&ip_approval_){
                if(ip_started_){
                    if(!mounted_current())return false;
                    credential_=socket_->checkpoint_ip_pairing_credential();
                    if(!credential_)return {}; // same selected owner, still awaiting comparison + approval
                }
                // VFS and Credential Manager checks are bounded on an
                // unavailable protected read. Wait inside the original
                // selection deadline; never assume that the vault is empty.
                if(Clock::now()<credential_retry_at_)
                    return mounted_current()?std::optional<bool>{}:std::optional<bool>{false};
            }
            if(!mounted_current(true))return false;
            if(recovery_.retrying()){
                if(!credential_||!recovery_.current(selected,credential_->binding()))return false;
            }else if(ip_approval_){
                using Decision=IpGuestProfiles::Decision;
                credential_retry_at_=Clock::now()+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);
                const auto ids=ra::members(ra::Role::guest,selected.offer.target,selected.offer.campaign,true);
                const auto choice=ip_profiles_.observe(owner,selected,ids);
                if(choice==Decision::waiting)return {};
                if(choice==Decision::changed||!ids)return false;
                if(ip_started_){
                    // The originally proven-empty vault may have changed
                    // while the host's approval was in flight. Never spend
                    // a second identity or silently replace a durable one.
                    if(choice!=Decision::fresh||!credential_||credential_->durable())return false;
                    // Newly paired ephemeral credential still needs OM.
                }else if(choice==Decision::multiple){
                    // Reuse the exact current, explicit GUID chooser. The
                    // old IP route can no longer fall through to OE2.
                    if(!saved_picker_.begin(owner,selected,*ids))return false;
                    saved_member_=true;ip_approval_=false;return {};
                }else if(choice==Decision::single){
                    const auto member=ip_profiles_.single();if(!member)return false;
                    credential_=ra::load(ra::Role::guest,selected.offer.target,selected.offer.campaign,*member,true);
                    if(!credential_)return {}; // same pinned singleton; no fresh enrollment
                    if(!credential_->durable()||credential_->binding().player()!=*member||
                       credential_->binding().manifest()!=selected.offer.target.manifest||
                       credential_->binding().campaign()!=selected.offer.campaign)return false;
                    const auto confirmed=ra::members(ra::Role::guest,selected.offer.target,selected.offer.campaign,true);
                    const auto proof=ip_profiles_.observe(owner,selected,confirmed);
                    if(proof==Decision::waiting)return {};
                    if(proof!=Decision::single)return false;
                    // Continue with the actual prior key via ordinary OM;
                    // host never creates another invitation/guest slot.
                }else if(choice==Decision::fresh){
                    if(!socket_->begin_checkpoint_ip_pairing(selected,mounted_->witness().digest,true))return false;
                    ip_started_=true;return {};
                }else return false;
            }else if(saved_member_){
                // Explicit saved-profile button: resolve only this mounted,
                // exact offered campaign. Never silently choose between two
                // identities or fall back from an invalid pasted invitation.
                if(resume_required_){
                    // The actual earlier admitted stable member, not the
                    // first arbitrary entry in a multi-profile local vault.
                    credential_retry_at_=Clock::now()+std::chrono::milliseconds(managed_rejoin_timing::probe_retry_ms);
                    credential_=ra::load(ra::Role::guest,selected.offer.target,selected.offer.campaign,resume_required_->member.player(),true);
                    // The actual durable member lookup raced the prior
                    // title preflight. No credential has been sent yet:
                    // a protected read may recover inside Flow's original
                    // selecting timeout. A mismatching key/identity or
                    // rejected authenticated handshake still fails closed.
                    if(!credential_)return {};
                    if(!observer_action::same(credential_->binding(),resume_required_->member))return false;
                }else{
                    // An explicit saved-profile check with more than one
                    // durable identity pauses before any credential can be
                    // loaded/sent. Keep the exact offered campaign and local
                    // roster until the user actually chooses a member.
                    if(saved_picker_.staged()){
                        if(!saved_picker_.current(owner,selected))return false;
                        const auto ids=ra::members(ra::Role::guest,selected.offer.target,selected.offer.campaign,true);
                        if(!ids)return false;
                        const auto chosen=saved_picker_.selected(owner,selected,*ids);if(!chosen)return false;
                        credential_=ra::load(ra::Role::guest,selected.offer.target,selected.offer.campaign,*chosen,true);
                    }else{
                        const auto ids=ra::members(ra::Role::guest,selected.offer.target,selected.offer.campaign,true);
                        if(!ids||ids->empty())return false;
                        if(ids->size()>1){
                            if(!saved_picker_.begin(owner,selected,*ids))return false;
                            return {};
                        }
                        // Explicit saved-profile button for exactly one
                        // actual local member needs no ambiguous selection.
                        credential_=ra::load(ra::Role::guest,selected.offer.target,selected.offer.campaign,ids->front(),true);
                    }
                }
            }else{
                if(!invite_.complete())return false;
                credential_=ra::import_invitation(selected.offer.target,selected.offer.campaign,invite_.view(),true);
            }
            invite_.clear();
            if(!credential_||!socket_->authorize_checkpoint_transfer(selected,mounted_->witness().digest,credential_,true)){
                Msg("OXRMP: checkpoint member proof could not start");return false;
            }
            Msg("OXRMP: checkpoint member proof started");
            if(!recovery_.retrying()&&!recovery_.arm(selected,credential_->binding()))return false;
            invited_=true;saved_picker_.clear();
        }else if(!mounted_current())return false;
        const auto proof=socket_->checkpoint_transfer_offer();
        return proof?std::optional<bool>(bootstrap::same(*proof,selected.offer)):std::nullopt;
    }
    Progress progress(std::uint64_t owner,const Offer& selected){
        if(owner!=owner_||!exact(selected))return {};
        const auto p=socket_->checkpoint_transfer_progress();return {p.received,p.total};
    }
    std::optional<bool> transfer_complete(std::uint64_t owner,const Offer& selected){
        if(owner!=owner_||!exact(selected)||!socket_->active())return false;
        const auto done=socket_->received_checkpoint_transfer();
        if(!done)return {};
        return done->live()&&bootstrap::same(done->offer(),selected.offer)&&done->digest()==selected.digest&&
            done->content_digest()==selected.content&&credential_&&observer_action::same(done->member(),credential_->binding());
    }
    // Explicit second click reserves a bounded, authenticated native loading
    // window. The ordinary Completed proof remains strict; a stalled local
    // loader is never allowed to extend its own network authority.
    bool reserve_verified_scene(bool consent){
        if(!consent||g_pGameLevel||route_owner_||!verified_||!socket_||!socket_->active()||!owner_||!credential_||
           !mounted_||!world_||mounted_->witness().world!=world_->world())return false;
        const auto selected=offer();
        const auto completed=socket_->received_checkpoint_transfer();
        if(!selected||!completed||!completed->live()||!exact(*selected)||
           !bootstrap::same(completed->offer(),verified_->offer())||
           !bootstrap::same(selected->offer,verified_->offer())||
           completed->digest()!=selected->digest||completed->content_digest()!=selected->content||
           mounted_->witness().digest!=selected->content||
           !observer_action::same(completed->member(),credential_->binding())||
           !observer_action::same(verified_->member(),credential_->binding()))return false;
        try{
            route_owner_.emplace();
            if(!socket_->reserve_checkpoint_native_load(*completed,route_owner_->mark(),true)){
                route_owner_->retire();route_owner_.reset();return false;
            }
            route_deadline_=Clock::now()+std::chrono::seconds(15);return true;
        }catch(...){if(route_owner_)route_owner_->retire();route_owner_.reset();return false;}
    }
    SceneQueueStatus poll_verified_scene(ResumeOrigin* runner_owned=nullptr){
        try{
            if(!route_owner_||!route_owner_->mark().alive()||g_pGameLevel||!socket_||!verified_||!credential_||
               !mounted_||!world_||mounted_->witness().world!=world_->world()||Clock::now()>=route_deadline_)return SceneQueueStatus::refused;
            for(const auto& message:socket_->poll())if(message.kind==Kind::reject)return SceneQueueStatus::refused;
            if(!socket_->active())return SceneQueueStatus::refused;
            auto reservation=socket_->checkpoint_native_load_reservation();
            if(!reservation)return SceneQueueStatus::waiting;
            if(!reservation->live()||!reservation->owner_lifetime().same(route_owner_->mark())||
               !bootstrap::same(reservation->offer(),verified_->offer())||
               !observer_action::same(reservation->member(),credential_->binding())||
               reservation->digest()!=verified_->digest()||
               reservation->content_digest()!=verified_->content_digest()||
               reservation->content_digest()!=mounted_->witness().digest)return SceneQueueStatus::refused;
            // Do not redo a full VFS census while the short generic link
            // proof is running. The retained mounted witness is only a
            // precondition, not admission. Exact ownership moves to the native route. It will
            // independently verify current Completed, begin the signed load
            // window, then demand a fresh challenged proof after map install.
            ResumeOrigin origin{host_,port_,verified_->offer(),world_->world(),credential_->binding()};
            if(!origin.matches(verified_->offer(),world_->world(),verified_->member())||
               (resume_required_&&!resume_required_->candidate(origin.previous,origin.world)))return SceneQueueStatus::refused;
            std::optional<ResumeOrigin> fallback;
            if(resume_required_){
                // The caller's exact previously admitted retry budget
                // advances before moving the verified candidate. If the
                // queue fails, the same title runner keeps this newer floor.
                if(!runner_owned||!runner_owned->same_retry(*resume_required_)||
                   !runner_owned->note_candidate(origin.previous,origin.world,origin.member,Clock::now()))return SceneQueueStatus::refused;
                fallback=*runner_owned;
            }else if(runner_owned)return SceneQueueStatus::refused;
            auto socket=std::move(socket_);
            auto imported=std::move(*verified_);
            auto resources=std::move(*mounted_);
            auto route=std::move(*route_owner_);
            stop();
            return static_surface::queue_remote(std::move(socket),std::move(imported),std::move(resources),std::move(*reservation),std::move(route),true,std::move(origin),std::move(fallback))?
                SceneQueueStatus::queued:SceneQueueStatus::refused;
        }catch(...){return SceneQueueStatus::refused;}
    }
    bool remember_member(bool consent){
        if(!consent||!verified_||!socket_||!mounted_current(true))return false;
        const auto done=socket_->received_checkpoint_transfer();
        return done&&done->live()&&bootstrap::same(done->offer(),verified_->offer())&&
            observer_action::same(done->member(),verified_->member())&&socket_->persist_checkpoint_transfer_member(true);
    }
    std::optional<bool> start_import(std::uint64_t owner,const Offer& selected){
        if(import_id_||owner!=owner_||!exact(selected)||!credential_)return import_refused("join session changed");
        if(!import_job().available())return {};
        if(!mounted_current(true))return import_refused("installed map resources changed");
        auto complete=socket_->received_checkpoint_transfer();
        if(!complete||!complete->live())return import_refused("transfer receipt expired");
        const auto saves=stock_saves();const auto cache=cp::cache_root(saves);
        if(!cache)return import_refused("game saves folder or private cache folder");
        import_id_=import_job().start(*cache,saves,selected,world_->world(),mounted_->witness().digest,credential_->binding(),std::move(*complete));
        return import_id_?true:import_refused("disk worker did not start");
    }
    std::optional<bool> verified_import(std::uint64_t owner,const Offer& selected){
        if(owner!=owner_||!exact(selected)||!mounted_current()||!credential_)return false;
        const auto exact_receipt=socket_->received_checkpoint_transfer();
        if(!exact_receipt||!exact_receipt->live())return false;
        if(!verified_){
            auto result=import_job().poll(import_id_);if(!result)return {};
            if(!*result)return false;
            verified_.emplace(std::move(**result));
        }
        // Full stage readback occurred on the worker; never reread a large
        // file at UI frame rate. A future native installer must independently
        // revalidate private disk bytes and all live authority, not use this.
        return bootstrap::same(verified_->offer(),selected.offer)&&observer_action::same(verified_->member(),credential_->binding())&&
            verified_->image()&&bootstrap::same(exact_receipt->offer(),selected.offer)&&exact_receipt->digest()==selected.digest;
    }
};
}
