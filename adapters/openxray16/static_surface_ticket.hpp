#pragma once
#include "oxrmp/endpoint.hpp"
#include "static_surface_mode.hpp"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string_view>
namespace oxrmp::dropin_menu {class Probe;}
namespace oxrmp::static_surface {
// A successful file check can retain a single exact observation socket for an
// explicitly requested surface validation. This is NOT a gameplay admission.
class Ticket final {
    friend class dropin_menu::Probe;
    std::unique_ptr<Endpoint> socket_;
    bootstrap::Offer offer_;
    lifetime::Mark link_;
    party_profile::World world_;
    std::string level_;
    bool control_capability_=false, control_sent_=false;
    Ticket(std::unique_ptr<Endpoint> socket,bootstrap::Offer offer,party_profile::World world,std::string level,bool control):
        socket_(std::move(socket)),offer_(std::move(offer)),link_(socket_->dropin_link_lifetime()),world_(world),level_(std::move(level)),control_capability_(control){}
public:
    Ticket(const Ticket&)=delete;Ticket& operator=(const Ticket&)=delete;
    const party_profile::World& world()const{return world_;}
    const std::string& level()const{return level_;}
    bool current(){
        if(!socket_||!link_.alive())return false;
        for(const auto& event:socket_->poll())if(event.kind==Kind::reject)return false;
        auto now=socket_->dropin_offer();
        return now&&socket_->active()&&socket_->dropin_snapshot_complete()&&link_.same(socket_->dropin_link_lifetime())&&bootstrap::same(*now,offer_);
    }
    bool control_capable()const noexcept{return control_capability_;}
    // Called only by the locally verified map owner AFTER installing geometry.
    bool request_observer_control(){
        if(!enabled()||!control_requested()||!control_capability_||!current())return false;
        if(control_sent_)return true;
        control_sent_=socket_->request_observer_control(offer_);return control_sent_;
    }
    bool send_observer_control(const companion_input::Move& input,std::uint64_t expected_grant){
        if(!control_sent_||!control_requested()||!expected_grant||!socket_||!link_.alive()||
           !link_.same(socket_->dropin_link_lifetime()))return false;
        const auto view=socket_->observer_control_view(offer_);
        return view&&view->grant_serial==expected_grant&&socket_->has_observer_control(offer_)&&socket_->submit_observer_control(offer_,input);
    }
    template<class Visitor>bool visit(Visitor&& inspect){
        if(!current())return false;
        inspect(static_cast<const Endpoint&>(*socket_),static_cast<const bootstrap::Offer&>(offer_));return true;
    }
};
}
