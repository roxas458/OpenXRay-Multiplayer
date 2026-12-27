#pragma once
#include "dropin_menu_flow.hpp"
#include "dropin_local_package.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/personal_apply.hpp"
#include "static_surface_ticket.hpp"
#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <future>
#include <memory>
#include <string>

namespace oxrmp::dropin_menu {
using Mono=std::chrono::steady_clock;
inline std::uint64_t time_ms(){return static_cast<std::uint64_t>(
    std::chrono::duration_cast<std::chrono::milliseconds>(Mono::now().time_since_epoch()).count());}
inline bool opted_in(){return dropin_local::opt_in();}
inline bool exact(const dropin_local::Manifest& m,const bootstrap::Offer& o){
    return bootstrap::compatible_world(m.target,o.target)&&m.target.adapter==o.target.adapter&&m.campaign==o.campaign&&m.base==o.base;
}
// At most one bounded read-only disk job. No game/UI objects or sockets on its thread.
// Closing a dialog cannot block on a large local read, and a stale job cannot finish a
// new attempt. The process-static future joins on DLL exit, not after every cancel.
class FileCheck {
    std::future<bool> work_;
    std::uint64_t id_=0;
public:
    void drain() noexcept {try{if(work_.valid())(void)work_.get();}catch(...){} }
    bool available() noexcept {
        try{
            if(!work_.valid())return true;
            if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
            (void)work_.get();return true;
        }catch(...){return false;}
    }
    std::uint64_t start(std::filesystem::path root,dropin_local::Manifest m,bootstrap::Offer offer) noexcept{
        try{
        if(!available()||id_==UINT64_MAX)return 0;
        work_=std::async(std::launch::async,[root=std::move(root),m=std::move(m),offer=std::move(offer)]()noexcept{
            try{
                auto rec=dropin_local::read(root,offer.target,offer.base);
                if(!rec||!exact(*rec,offer)||!dropin_local::same(m,*rec)||!dropin_local::verify_export(root,*rec))return false;
                const auto current=dropin_local::discover(root);
                return current&&dropin_local::same(*current,*rec);
            }catch(...){return false;}
        });return ++id_;
        }catch(...){return 0;}
    }
    std::optional<bool> result(std::uint64_t id) noexcept{
        try{
        if(!id||id!=id_||!work_.valid())return false;
        if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return {};
        return work_.get();
        }catch(...){return false;}
    }
};
inline FileCheck& file_check(){static FileCheck job;return job;}
class Probe {
    std::filesystem::path dir_;
    std::optional<dropin_local::Manifest> candidate_,required_;
    std::unique_ptr<Endpoint> socket_;
    std::unique_ptr<static_surface::Ticket> checked_;
    std::optional<bootstrap::Offer> verifying_;
    std::uint64_t job_=0;bool entity_log_=false, control_requested_=false,actions_requested_=false,native_actor_requested_=false;
    std::string observed_level_;std::uint16_t observed_port_=0;
    party_profile::World observed_world_{};
public:
    using Ticket=bootstrap::Offer;
    std::uint16_t observed_port()const noexcept{return observed_port_;}
    const std::string& observed_level()const noexcept{return observed_level_;}
    const party_profile::World& observed_world()const noexcept{return observed_world_;}
    // Only the automatic coordinator supplies a required local generation.
    // The title's normal/manual flow never retains a restriction.
    void require_candidate(const dropin_local::Manifest& expected){required_=expected;}
    void clear_requirement()noexcept{required_.reset();}
    Result begin(std::uint16_t port){
        checked_.reset();stop();observed_port_=port;observed_level_.clear();observed_world_={};dir_=dropin_local::configured();
        if(!dir_.is_absolute())return Result::no_candidate;
        candidate_=dropin_local::discover(dir_);
        if(!candidate_)return Result::no_candidate;
        if(required_&&!dropin_local::same(*required_,*candidate_))return Result::changed;
        socket_=std::make_unique<Endpoint>();
        // The metadata selects which world to ask about. It does NOT prove membership,
        // authorize a level load, or provide an address/name for a stock console command.
        const auto* const flag=std::getenv("OXRMP_LOCAL_STATIC_MAP");
        const bool scene=flag&&std::string_view(flag)=="1";
        control_requested_=scene&&static_surface::control_requested();
        actions_requested_=control_requested_&&static_surface::actions_requested();
        native_actor_requested_=actions_requested_&&static_surface::native_actor_requested();
        const auto* const visuals=std::getenv("OXRMP_LOCAL_ANIMATION_VIEW");
        const bool observed=control_requested_&&!actions_requested_&&visuals&&std::string_view(visuals)=="1";
        const auto* const corpses=std::getenv("OXRMP_LOCAL_CORPSE_POSE");
        const bool settled=observed&&corpses&&std::string_view(corpses)=="1";
        // Visual/corpse require !actions; native preparation requires actions.
        return socket_->connect_dropin(port,candidate_->target,"127.0.0.1",scene,control_requested_,actions_requested_,observed,native_actor_requested_,settled)?Result::connecting:Result::offline;
    }
    void stop(){verifying_.reset();entity_log_=false;socket_.reset();candidate_.reset();dir_.clear();job_=0;}
    bool poll(){
        if(!socket_)return false;
        for(const auto& m:socket_->poll())if(m.kind==Kind::reject)return false;
        // Optional observation during the existing preflight only; never hold
        // the dialog open, press Play, or make file verification depend on an NPC.
        const auto* flag=std::getenv("OXRMP_LOCAL_ENTITY_PROBE");
        if(flag&&std::string_view(flag)=="1"&&socket_->dropin_snapshot_complete()){
            (void)socket_->subscribe_entity();
            if(!entity_log_)if(auto sample=socket_->entity_view()){
                entity_log_=true;std::fprintf(stderr,"OXRMP: read-only host stalker %s, id %u, save ordinal %u (no guest actor)\n",
                    sample->row.section.c_str(),unsigned(sample->row.entity),unsigned(sample->row.ordinal));
            }
        }
        return socket_->active();
    }
    std::optional<Ticket> current()const{return socket_?socket_->dropin_offer():std::nullopt;}
    bool same(const Ticket& a,const Ticket& b)const{return bootstrap::same(a,b);}
    bool match(const Ticket& t){
        if(!candidate_||!exact(*candidate_,t))return false;
        observed_world_=candidate_->world;observed_level_=t.target.adapter.substr(11);return true; // validated ASCII map label
    }
    bool complete()const{return socket_&&socket_->dropin_snapshot_complete();}
    bool verify(const Ticket& t){if(!candidate_)return false;verifying_=t;job_=file_check().start(dir_,*candidate_,t);return job_!=0;}
    std::optional<bool> verified(){
        auto r=file_check().result(job_);
        if(r&&*r&&static_surface::enabled()){
            auto now=current();if(!verifying_||!now||!same(*now,*verifying_)||!candidate_||!complete()||!match(*now))return false;
            checked_.reset(new static_surface::Ticket(std::move(socket_),*now,observed_world_,observed_level_,control_requested_,actions_requested_,native_actor_requested_,candidate_->target,candidate_->campaign,dir_,observed_port_));
        }
        return r;
    }
    void forget_surface(){checked_.reset();}
    bool has_surface()const{return bool(checked_);}
    bool surface_current(){return checked_&&checked_->current();}
    std::unique_ptr<static_surface::Ticket> take_surface(){return std::move(checked_);}
};
static_assert(!personal_apply::native_isolation_available(),
    "Audit native isolation, world application and host acknowledgement before adding any stock Load action here");
}
