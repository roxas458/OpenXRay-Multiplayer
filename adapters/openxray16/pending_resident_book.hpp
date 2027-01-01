#pragma once
#include "oxrmp/observer_control.hpp"
#include <memory>
#include <optional>

namespace oxrmp::observer_control {
// This scope belongs to the already-running host only. The numeric observer
// peer field is from a bootstrap offer, never a gameplay player or CSE ID.
struct Scope {
    const void* server{}; const void* scene{}; const void* story{};
    std::uint64_t session{};std::uint32_t world{};std::uint64_t level{};
    bool active()const{return server&&scene&&story&&session&&(world&1u)&&level;}
    bool same(const Scope& b)const{return server==b.server&&scene==b.scene&&story==b.story&&
        session==b.session&&world==b.world&&level==b.level;}
};
inline bool matching(const Scope& s,const Link& l){
    const auto& o=l.offer;
    return s.active()&&l.socket.alive()&&l.world==s.world&&o.token.peer>1&&o.token.session&&o.token.serial&&
        o.token.epoch==s.session&&o.base.epoch==s.session&&o.base.level==s.level&&
        o.basis==bootstrap::Basis::live_after_save&&bootstrap::wire::codec::offer_ok(o);
}
inline bool same(const Link& a,const Link& b){
    return a.world==b.world&&a.socket.same(b.socket)&&bootstrap::same(a.offer,b.offer);
}
// Closed native owner-thread registry, separate from ordinary Resident Book.
// An unconstructable body is remembered for its exact offer and never acquires
// a control lease by retrying the same rejected spawn on later frames.
template<class Body>class Book final{
    struct Slot {
        std::optional<Link> link;std::unique_ptr<Body> body;std::optional<lifetime::Owner> lifetime;
        void retire(){if(lifetime)lifetime->retire();body.reset();lifetime.reset();link.reset();}
    };
    Scope scope_{};std::array<Slot,bootstrap::max_guests> slots_{};
public:
    void clear(){for(auto& r:slots_)r.retire();scope_={};}
    // sync() alone never asks a factory again for a link it has refused. An
    // owner whose refusal can pass (no free spot yet) releases it here.
    void release_refused(){for(auto& r:slots_)if(r.link&&!r.body)r.retire();}
    template<class Factory>std::size_t sync(const Scope& scope,const Links& links,Factory make,bool may_create=true){
        if(!scope.active()||scope.world!=links.world||links.size>slots_.size()){clear();return 0;}
        if(!scope.same(scope_)){clear();scope_=scope;}
        for(std::size_t i=0;i<links.size;++i){
            const auto& x=links.members[i];
            if(!matching(scope,x)){clear();return 0;}
            for(std::size_t j=0;j<i;++j){
                const auto& y=links.members[j];
                if(x.offer.token.peer==y.offer.token.peer||x.socket.same(y.socket)){clear();return 0;}
            }
            for(const auto& r:slots_)if(r.link&&r.link->offer.token==x.offer.token&&!same(*r.link,x)){
                // An offer's identity and attributes are immutable.
                clear();return 0;
            }
        }
        for(auto& row:slots_)if(row.link){
            bool keep=false;for(std::size_t j=0;j<links.size;++j)if(same(*row.link,links.members[j]))keep=true;
            if(!keep)row.retire();
        }
        std::size_t count=0;
        for(std::size_t i=0;i<links.size;++i){
            const auto& l=links.members[i];Slot* available=nullptr;bool exists=false;
            for(auto& row:slots_){
                if(!row.link&&!available)available=&row;
                if(row.link&&same(*row.link,l)){exists=true;if(row.body)++count;break;}
            }
            if(!exists&&available&&may_create){
                available->link=l;
                auto b=make(l);
                if(b){available->lifetime.emplace();available->body=std::move(b);++count;}
            }
        }
        return count;
    }
    std::optional<Lease> lease(const bootstrap::Token& token)const{
        for(const auto& row:slots_)if(row.link&&row.body&&row.lifetime&&row.link->offer.token==token&&matching(scope_,*row.link))
            return Lease(*row.link,row.lifetime->mark(),scope_.session);
        return {};
    }
    std::optional<Link> local_link(const Lease& l)const{
        const auto now=lease(l.offer().token);
        if(!now||!now->same_lifetime(l))return {};
        for(const auto& row:slots_)if(row.link&&row.body&&row.link->offer.token==l.offer().token)return row.link;
        return {};
    }
    template<class Visit>bool observe(const Lease& l,Visit f){
        const auto now=lease(l.offer().token);
        if(!now||!now->same_lifetime(l))return false;
        for(auto& row:slots_)if(row.link&&row.body&&row.link->offer.token==l.offer().token)return f(*row.body);
        return false;
    }
};
}
