#pragma once
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string_view>
namespace oxrmp::dropin_menu {class Probe;}
namespace oxrmp::static_surface {
inline bool enabled() noexcept {const char* s=std::getenv("OXRMP_LOCAL_STATIC_MAP");return s&&std::string_view(s)=="1";}
// A successful file check can retain a single exact observation socket for an
// explicitly requested surface validation. This is NOT a gameplay admission.
class Ticket final {
    friend class dropin_menu::Probe;
    std::unique_ptr<Endpoint> socket_;
    bootstrap::Offer offer_;
    lifetime::Mark link_;
    party_profile::World world_;
    std::string level_;
    Ticket(std::unique_ptr<Endpoint> socket,bootstrap::Offer offer,party_profile::World world,std::string level):
        socket_(std::move(socket)),offer_(std::move(offer)),link_(socket_->dropin_link_lifetime()),world_(world),level_(std::move(level)){}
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
    template<class Visitor>bool visit(Visitor&& inspect){
        if(!current())return false;
        inspect(static_cast<const Endpoint&>(*socket_),static_cast<const bootstrap::Offer&>(offer_));return true;
    }
};
}
