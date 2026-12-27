#pragma once
#include "mounted_content_native.hpp"
#include "dropin_local_package.hpp"
#include "party_rollback_hooks.hpp"
#include "bridge.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <bcrypt.h>
#include <chrono>
#include <future>
#include <memory>
#include <string>

namespace oxrmp::remote_join_menu {
// An explicit read-only checkpoint listener beside the existing native
// host. Never switches that gameplay endpoint to a remote address, never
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
    std::unique_ptr<Endpoint> socket_;
    std::optional<lifetime::Owner> source_life_;
    std::optional<remote_member_auth::Invitation> invite_;
    remote_member_auth::CredentialPtr approved_;
    std::string ip_;std::uint16_t port_{};
    HostState state_=HostState::off;
    Clock::time_point checked_{};
    bool source_current()const noexcept{
        try{
            if(!source_||!scene_||g_pGameLevel!=scene_||!native::is_host()||!native::shared_campaign()||
               !native::session_ready()||connection_!=native::connection_epoch()||party_rollback::actions_blocked()||
               !party_rollback::native_custody_clear()||dropin_local::configured()!=root_)return false;
            const auto actual=party_rollback::host_local_package();
            const auto world=party_rollback::host_world_proof();
            return actual&&world&&world->data&&dropin_local::same(*actual,*source_)&&
                world->base==source_->base&&world->campaign==source_->campaign;
        }catch(...){return false;}
    }
    void close(HostState result)noexcept{
        if(source_life_)source_life_->retire();
        try{if(socket_)socket_->fence_checkpoint_transfer();}catch(...){}
        socket_.reset();source_life_.reset();invite_.reset();approved_.reset();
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
            root_=dropin_local::configured();ip_.assign(ip);port_=port;
            if(!connection_||!source_current()){close(HostState::refused);return false;}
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
                // Owner expressly requested an invitation. Do not write a
                // credential before the native checkpoint and content proof.
                auto invitation=remote_member_auth::enroll_host(source_->target,source_->campaign,true);
                if(!invitation){close(HostState::refused);return;}
                auto approved=remote_member_auth::load(remote_member_auth::Role::host,source_->target,source_->campaign,invitation->member,true);
                if(!approved){(void)remote_member_auth::revoke(remote_member_auth::Role::host,source_->target,source_->campaign,invitation->member,true);close(HostState::refused);return;}
                bool published=false;
                try{
                    source_life_.emplace();socket_=std::make_unique<Endpoint>();
                    auto bytes=std::shared_ptr<const Bytes>(image,&image->bytes);
                    published=socket_->listen_checkpoint_transfer(port_,source_->target,session,ip_.c_str(),{approved},true)&&
                        socket_->publish_checkpoint_transfer(source_->target,source_->campaign,source_->base,mounted_->witness().digest,std::move(bytes),source_life_->mark());
                }catch(...){published=false;}
                if(!published){(void)remote_member_auth::revoke(remote_member_auth::Role::host,source_->target,source_->campaign,invitation->member,true);close(HostState::refused);return;}
                invite_.emplace(std::move(*invitation));approved_=std::move(approved);state_=HostState::offering;checked_=Clock::now();
            }
            if(state_==HostState::offering){
                const auto now=Clock::now();
                if(now>=checked_+std::chrono::seconds(1)){
                    if(!mounted_||!mounted_->current(scene_)){close(HostState::refused);return;}
                    checked_=now;
                }
                if(!socket_||!source_life_||!source_life_->mark().alive()||!socket_->active()){
                    close(HostState::refused);return;
                }
                (void)socket_->poll();
            }
        }catch(...){close(HostState::refused);}
    }
    // Called only on an explicit local copy action. The caller must wipe
    // this temporary string and never put it in status text or logs.
    std::optional<std::string> invitation(bool consent)const noexcept{
        if(!consent||state_!=HostState::offering||!invite_||!source_current())return {};
        return remote_member_auth::export_invitation(*invite_,true);
    }
};
inline HostTransfer& host_transfer(){static HostTransfer transfer;return transfer;}
}
