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
enum class HostState{off,checking,offering,refused};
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
    unsigned next_invite_{};
    std::vector<remote_member_auth::CredentialPtr> approved_;
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    remote_native_owner_startup::Bank startup_;
#endif
    std::string ip_;std::uint16_t port_{};
    HostState state_=HostState::off;
    Clock::time_point checked_{};
    bool source_current()const noexcept{
        try{
            if(!source_||!scene_||g_pGameLevel!=scene_||!native::is_host()||!native::shared_campaign()||
               !native::session_ready()||connection_!=native::connection_epoch()||party_rollback::actions_blocked()||
               !party_rollback::native_custody_clear()||party_rollback::host_package_directory()!=root_)return false;
            const auto actual=party_rollback::host_local_package();
            const auto world=party_rollback::host_world_proof();
            return actual&&world&&world->data&&dropin_local::same(*actual,*source_)&&
                world->base==source_->base&&world->campaign==source_->campaign;
        }catch(...){return false;}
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
        copied_.fill(false);fresh_.fill(false);next_invite_=0;
        if(content_id_)mounted_content::host_job().cancel();
        content_id_=connection_=0;mounted_.reset();source_.reset();root_.clear();scene_=nullptr;
        ip_.clear();port_=0;state_=result;checked_={};
        // An existing read-only worker is left to drain. Nothing from a
        // retired session may be consumed until a new explicit request.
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
public:
    HostState state()const noexcept{return state_;}
    void stop()noexcept{close(HostState::off);}
    bool start(std::string_view ip,std::uint16_t port){
        try{
            if(state_==HostState::checking||state_==HostState::offering||!disk_available()||
               !g_pGameLevel||!port||ip.empty()||ip.size()>15||ip.find('\0')!=std::string_view::npos||
               !local_ipv4(std::string(ip).c_str())||ip.substr(0,4)=="127.")return false;
            auto actual=party_rollback::host_local_package();
            if(!actual)return false;
            source_=*actual;scene_=g_pGameLevel;connection_=native::connection_epoch();
            root_=party_rollback::host_package_directory();ip_.assign(ip);port_=port;
            if(root_.empty()||!connection_||!source_current()){close(HostState::refused);return false;}
            const auto level=std::string_view(source_->target.adapter).substr(11);
            content_id_=mounted_content::host_job().start(level,scene_);
            if(!content_id_){close(HostState::refused);return false;}
            disk_=std::async(std::launch::async,[root=root_,source=*source_]{
                return dropin_local::detail::load_image(root,source);
            });
            state_=HostState::checking;return true;
        }catch(...){close(HostState::refused);return false;}
    }
    void tick()noexcept{
        if(state_!=HostState::checking&&state_!=HostState::offering)return;
        try{
            if(!source_current()){close(HostState::refused);return;}
            if(state_==HostState::checking){
                if(!mounted_){
                    auto result=mounted_content::host_job().poll(content_id_);if(!result)return;
                    content_id_=0;if(!result->proof){close(HostState::refused);return;}
                    mounted_.emplace(std::move(*result->proof));
                }
                if(!disk_.valid()||disk_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
                const auto image=disk_.get();const auto session=fresh_session();
                if(!image||!session||image->receipt!=source_->base.receipt||image->bytes.size()!=source_->base.byte_count||
                   !mounted_->current(scene_)||mounted_->witness().world!=source_->world||!source_current()){
                    close(HostState::refused);return;
                }
                // Explicit owner action preserves previous durable members
                // and fills only empty slots. A failed batch revokes just the
                // newly enrolled, unpublished rows, never returning members.
                approved_.reserve(invitation_count);
                const auto existing=remote_member_auth::members(remote_member_auth::Role::host,source_->target,source_->campaign,true);
                if(!existing||existing->size()>invitation_count){close(HostState::refused);return;}
                for(unsigned n=0;n<invitation_count;++n){
                    const bool existing_member=n<existing->size();
                    auto invitation=existing_member?remote_member_auth::recover_host_invitation(source_->target,source_->campaign,(*existing)[n],true):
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
                state_=HostState::offering;checked_=Clock::now();
            }
            if(state_==HostState::offering){
                const auto now=Clock::now();
                if(now>=checked_+std::chrono::seconds(1)){
                    if(!mounted_||!mounted_->current(scene_)){close(HostState::refused);return;}
                    checked_=now;
                }
                if(!listener_life_||!source_life_||!source_life_->mark().alive()||
                   !native::pump_remote_checkpoint_listener(connection_,listener_life_->mark())){
                    close(HostState::refused);return;
                }
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
                // Independently prepare a bounded member-specific custody
                // source once per authenticated request. A ready source
                // does not activate a CActor, lease, or multiplayer Ready.
                if(mounted_&&party_rollback::menu_host_package_requested()&&
                   startup_.begin(listener_life_->mark(),mounted_->witness().digest,true)){
                    const bool visited=native::visit_remote_checkpoint_native_requests(connection_,listener_life_->mark(),
                        [this](const Endpoint& actual,const checkpoint_transfer::NativeRequest& request){
                            startup_.observe(actual,request);return true;
                        });
                    if(visited)startup_.finish();else startup_.clear();
                }else startup_.clear();
#endif
            }
        }catch(...){close(HostState::refused);}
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
    static constexpr unsigned guest_slots()noexcept{return invitation_count;}
    std::optional<std::string> invitation(unsigned index,bool consent)const noexcept{
        if(!consent||state_!=HostState::offering||index!=next_invite_||index>=invitation_count||
           !invites_[index]||!source_current())return {};
        return remote_member_auth::export_invitation(*invites_[index],true);
    }
    // Only the result of the explicitly requested clipboard write advances
    // the slot. The next click copies the next distinct guest's credential.
    void invitation_copied(unsigned index,bool success)noexcept{
        if(!success||state_!=HostState::offering||index!=next_invite_||index>=invitation_count||!invites_[index])return;
        copied_[index]=true;next_invite_=(index+1)%invitation_count;
    }
};
inline HostTransfer& host_transfer(){static HostTransfer transfer;return transfer;}
}
