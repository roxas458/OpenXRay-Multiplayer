#pragma once
#include "oxrmp/resident_links.hpp"
#include <utility>
namespace oxrmp { class Endpoint; }
namespace oxrmp::resident {
template<class Body>class Book;
// A local, weak transport binding to one native owner-thread Book slot. It
// carries neither stock actor ID nor durable inventory/campaign ownership.
class ControlLease final {
    template<class>friend class Book;
    friend class ::oxrmp::Endpoint;
    Link link_;
    lifetime::Mark body_;
    std::uint64_t session_;
    std::uint32_t world_;
    ControlLease(Link link,lifetime::Mark body,std::uint64_t session,std::uint32_t world)
        :link_(std::move(link)),body_(std::move(body)),session_(session),world_(world){}
public:
    std::uint64_t peer()const noexcept{return link_.id;}
    std::uint64_t session()const noexcept{return session_;}
    std::uint32_t world()const noexcept{return world_;}
    bool alive()const noexcept{return link_.id>1&&session_&&(world_&1u)&&link_.socket.alive()&&body_.alive();}
    bool same_lifetime(const ControlLease& other)const noexcept{
        return alive()&&other.alive()&&link_.id==other.link_.id&&session_==other.session_&&world_==other.world_&&
            link_.socket.same(other.link_.socket)&&body_.same(other.body_);
    }
};
}
