#pragma once
#include "mounted_content_native.hpp"
#include "dropin_local_package.hpp"
#include "party_rollback_hooks.hpp"
#include "bridge.hpp"
#include "remote_host_transport.hpp"
#include "remote_native_owner_startup.hpp"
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
    Clock::time_point checked_{},next_resume_{};
    // Process-local continuation of an explicitly opened host session.
    // No password/invitation secret, no automatically minted new members.
    // A real newer stock checkpoint in the same canonical campaign/root is
    // mandatory after the old native writer and listener are retired.
    struct ResumePlan{
        dropin_local::Manifest previous;
        std::filesystem::path root;
        std::string ip;
        std::uint16_t port{};
        std::vector<personal::Guid> approved;
        Clock::time_point deadline{};
    };
    std::optional<ResumePlan> resume_;
    bool resuming_{};
    bool source_current()const noexcept{
        try{
            if(!source_||!scene_||g_pGameLevel!=scene_||!native::is_host()||!native::shared_campaign()||
               !native::session_ready()||connection_!=native::connection_epoch()||party_rollback::actions_blocked()||
               party_rollback::host_package_directory()!=root_)return false;
            const auto actual=party_rollback::host_local_package();
            const auto world=party_rollback::host_world_proof();
            return actual&&world&&world->data&&dropin_local::same(*actual,*source_)&&
                world->base==source_->base&&world->campaign==source_->campaign;
        }catch(...){return false;}
    }
    bool new_admission_current()const noexcept{
        // A live authenticated role may perform ordinary native custody
        // transactions. That is not a change to the immutable common source
        // and must not tear down the whole party. Only NEW admission and
        // snapshot publication wait for the exact stock custody barrier.
        return source_current()&&party_rollback::native_custody_clear();
    }
    void close(HostState result)noexcept{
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
        if(content_id_)mounted_content::host_job().cancel();
        content_id_=connection_=0;mounted_.reset();source_.reset();root_.clear();scene_=nullptr;
        ip_.clear();port_=0;state_=result;checked_={};
        // An existing read-only worker is left to drain. A later exact
        // continuation may only use a newly captured canonical package.
    }
    bool disk_available(){
        if(!disk_.valid())return true;
        if(disk_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
        (void)disk_.get();return true;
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
    bool begin_package(const dropin_local::Manifest& actual,std::string_view ip,std::uint16_t port,bool returning){
        if(!disk_available()||!g_pGameLevel)return false;
        source_=actual;scene_=g_pGameLevel;connection_=native::connection_epoch();
        root_=party_rollback::host_package_directory();ip_.assign(ip);port_=port;resuming_=returning;
        state_=HostState::checking;
        if(root_.empty()||!connection_||!new_admission_current()){suspend();return false;}
        const auto level=std::string_view(source_->target.adapter).substr(11);
        content_id_=mounted_content::host_job().start(level,scene_);
        if(!content_id_){suspend();return false;}
        disk_=std::async(std::launch::async,[root=root_,source=*source_]{
            return dropin_local::detail::load_image(root,source);
        });
        state_=HostState::checking;return true;
    }
    void resume_tick(){
        if(!resume_||!party_rollback::menu_host_package_requested()||Clock::now()>=resume_->deadline){
            resume_.reset();close(HostState::refused);return;
        }
        const auto now=Clock::now();if(now<next_resume_)return;
        next_resume_=now+std::chrono::milliseconds(500);
        if(!g_pGameLevel||!native::is_host()||!native::shared_campaign()||!disk_available())return;
        const auto actual=party_rollback::host_local_package();
        if(!actual)return; // actual stock writer/load is not ready yet
        const auto& prior=resume_->previous;
        if(actual->campaign!=prior.campaign||!(actual->world==prior.world)||
           !bootstrap::compatible_world(actual->target,prior.target)||party_rollback::host_package_directory()!=resume_->root){
            resume_.reset();close(HostState::refused);return; // changed campaign: no automatic listener
        }
        if(!bootstrap::newer(actual->base,prior.base))return; // never reopen stale source on mere socket reset
        const auto ip=resume_->ip;const auto port=resume_->port;
        (void)begin_package(*actual,ip,port,true);
    }
public:
    HostState state()const noexcept{return state_;}
    void stop()noexcept{resume_.reset();next_resume_={};close(HostState::off);}
    // The real native Level can retire on a stock save/load/travel. An
    // explicitly cancelled menu session instead calls stop() and forgets
    // this continuation. No preference survives process exit or new world.
    void scene_lost()noexcept{
        if(state_==HostState::waiting_resume)return;
        if(resume_&&party_rollback::menu_host_package_requested())suspend();
        else stop();
    }
    bool start(std::string_view ip,std::uint16_t port){
        try{
            if(state_==HostState::checking||state_==HostState::offering||state_==HostState::waiting_resume||
               !disk_available()||!g_pGameLevel||!port||ip.empty()||ip.size()>15||ip.find('\0')!=std::string_view::npos||
               !local_ipv4(std::string(ip).c_str())||ip.substr(0,4)=="127.")return false;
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
            if(!source_current()){suspend();return;}
            if(state_==HostState::checking){
                if(!mounted_){
                    auto result=mounted_content::host_job().poll(content_id_);if(!result)return;
                    content_id_=0;if(!result->proof){close(HostState::refused);return;}
                    mounted_.emplace(std::move(*result->proof));
                }
                if(!disk_.valid()||disk_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
                const auto image=disk_.get();const auto session=fresh_session();
                if(!image||!session||image->receipt!=source_->base.receipt||image->bytes.size()!=source_->base.byte_count||
                   !mounted_->current(scene_)||mounted_->witness().world!=source_->world||!new_admission_current()){
                    close(HostState::refused);return;
                }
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
                    if(!invitation){close(HostState::refused);return;}
                    invites_[n].emplace(std::move(*invitation));fresh_[n]=!existing_member;
                    auto approved=remote_member_auth::load(remote_member_auth::Role::host,source_->target,source_->campaign,invites_[n]->member,true);
                    if(!approved){close(HostState::refused);return;}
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
                if(!published){close(HostState::refused);return;}
                state_=HostState::offering;checked_=Clock::now();remember_resume_plan();resuming_=false;
            }
            if(state_==HostState::offering){
                const auto now=Clock::now();
                if(now>=checked_+std::chrono::seconds(1)){
                    if(!mounted_||!mounted_->current(scene_)){suspend();return;}
                    checked_=now;
                }
                if(!listener_life_||!source_life_||!source_life_->mark().alive()||
                   !native::pump_remote_checkpoint_listener(connection_,listener_life_->mark())){
                    suspend();return;
                }
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
                // Independently prepare a bounded member-specific custody
                // source once per authenticated request. A ready source
                // does not activate a CActor, lease, or multiplayer Ready.
                if(mounted_&&party_rollback::menu_host_package_requested()&&new_admission_current()&&
                   startup_.begin(listener_life_->mark(),mounted_->witness().digest,true)){
                    const bool visited=native::visit_remote_checkpoint_native_requests(connection_,listener_life_->mark(),
                        [this](const Endpoint& actual,const checkpoint_transfer::NativeRequest& request){
                            startup_.observe(actual,request);return true;
                        });
                    if(visited)startup_.finish();else startup_.clear();
                }else if(!party_rollback::menu_host_package_requested())startup_.clear();
                // During actual pending inventory/ground custody, do not
                // attempt a new startup inspection or disconnect active roles.

#endif
            }
        }catch(...){suspend();}
    }
    // Called only on an explicit local copy action. The caller must wipe
    // this temporary string and never put it in status text or logs.
    unsigned waiting_for_native_owner()const noexcept{
        if(state_!=HostState::offering||!listener_life_||!source_current())return 0;
        return native::remote_checkpoint_native_waiting(connection_,listener_life_->mark());
    }
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    // Called only by the actual Level owner frame (never a menu tick).
    // Pass the independently verified immutable custody source bank and
    // exact writer/listener marks to the native body constructor path.
    template<class Visitor>bool visit_native_owner(Visitor&& visit)noexcept{
        try{
            if(state_!=HostState::offering||!listener_life_||!source_life_||!mounted_||
               !party_rollback::menu_host_package_requested()||!source_current())return false;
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
        return state_==HostState::offering&&listener_life_&&source_current()?startup_.count():0;
#else
        return 0;
#endif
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
