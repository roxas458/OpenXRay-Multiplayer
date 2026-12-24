#pragma once
#include "oxrmp/resident_control.hpp"
#include <optional>
#include <memory>
namespace oxrmp::resident {
struct Domain {
    const void* server{}; const void* scene{}; const void* story{};
    std::uint64_t session{};std::uint32_t world{};
    bool active()const{return server&&scene&&story&&session&&(world&1);}
    bool same(const Domain& b)const{return server==b.server&&scene==b.scene&&story==b.story&&session==b.session&&world==b.world;}
};
// Owned only by the game thread. Has no stock IDs, global A-Life membership,
// socket writers or game-object pointers. Slots die rather than migrate.
template<class Body>class Book final{
    struct Slot {
        Link link{};std::unique_ptr<Body> body;std::optional<lifetime::Owner> lifetime;
        void reset(){if(lifetime)lifetime->retire();body.reset();lifetime.reset();link={};}
    };
    std::array<Slot,7> slots_{};Domain domain_{};
public:
    void clear(){for(auto& r:slots_)r.reset();domain_={};}
    template<class Factory>std::size_t sync(const Domain& d,const Links& links,Factory make){
        if(!d.active()||d.world!=links.world||links.size>slots_.size()){clear();return 0;}
        if(!d.same(domain_)){clear();domain_=d;}
        for(std::size_t i=0;i<links.size;++i){const auto& k=links.members[i];if(k.id<=1||!k.socket.alive()){clear();return 0;}
            for(std::size_t j=0;j<i;++j)if(k.id==links.members[j].id||k.socket.same(links.members[j].socket)){clear();return 0;}}
        for(auto& row:slots_)if(row.body){bool live=false;for(std::size_t j=0;j<links.size;++j){const auto& k=links.members[j];if(row.link.id==k.id&&row.link.socket.same(k.socket))live=true;}if(!live)row.reset();}
        std::size_t count=0;
        for(std::size_t j=0;j<links.size;++j){const auto& link=links.members[j];Slot* available=nullptr;bool exists=false;
            for(auto& row:slots_){if(!row.body&&!available)available=&row;if(row.body&&row.link.id==link.id)exists=true;}
            if(exists){++count;continue;}
            if(available){auto b=make();if(b){available->lifetime.emplace();available->link=link;available->body=std::move(b);++count;}}}
        return count;
    }
    // Expose only the lifetime of the existing private body. The owner still
    // must verify the live engine and body before applying a typed move.
    std::optional<ControlLease> control_lease(std::uint64_t id)const{
        if(!domain_.active())return {};
        for(const auto& row:slots_)if(row.body&&row.lifetime&&row.link.id==id&&row.link.socket.alive())
            return ControlLease(row.link,row.lifetime->mark(),domain_.session,domain_.world);
        return {};
    }
    template<class Visit>bool observe(std::uint64_t id,Visit visit){
        for(auto& row:slots_)if(row.body&&row.link.id==id&&row.link.socket.alive())return visit(*row.body);
        return false;
    }
    template<class Visit>bool with(std::uint64_t id,Visit visit)const{
        for(const auto& row:slots_)if(row.body&&row.link.id==id&&row.link.socket.alive())return visit(static_cast<const Body&>(*row.body));
        return false;
    }
};
}
