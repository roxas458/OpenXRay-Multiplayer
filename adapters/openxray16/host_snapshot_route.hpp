#pragma once
#include "entity_probe_hooks.hpp"
#include <algorithm>
#include <array>
#include <memory>

// Isolated host-side contract, not a second network transport. Never consumes a
// socket packet, calls SendConnectionData/SendTo_LL, creates a CSE or grants
// LOCAL/ASPLAYER. Only the native writer-provenanced stock getter may supply
// the SAMPLE itself; callers cannot give an old pose a new independent permit.
namespace oxrmp::host_snapshot_route {
class Link final { // one local lifetime per accepted *probe* connection (not a gameplay member)
public:
    Link()=default;Link(const Link&)=delete;Link& operator=(const Link&)=delete;
};
class Host;
class Captured final {
    friend class Host;
    std::weak_ptr<const unsigned char> domain_;
    stock_probe::Sample sample_;
    std::uint64_t stamp_;
    Captured(std::weak_ptr<const unsigned char> domain,stock_probe::Sample sample,std::uint64_t stamp):
        domain_(std::move(domain)),sample_(std::move(sample)),stamp_(stamp){}
};
class Addressed final {
    friend class Host;
    std::weak_ptr<Link> link_;bootstrap::Offer offer_;Captured captured_;
    Addressed(const std::shared_ptr<Link>& l,bootstrap::Offer o,Captured c):link_(l),offer_(std::move(o)),captured_(std::move(c)){}
public:
    const bootstrap::Offer& offer()const{return offer_;}
    // No implicit raw/stock packet conversion, actor reference, or mutation API.
    // Inspect an observation only through Host::visit with a live route.
};
class Host final {
    struct Recipient {std::weak_ptr<Link> link;bootstrap::Offer offer;};
    std::shared_ptr<const unsigned char> domain_;
    std::array<std::optional<Recipient>,bootstrap::max_guests> peers_{};
    std::uint64_t session_{},last_serial_{},stamp_{};
    Profile profile_{};entity_probe::Source source_{};
    static bool profile_equal(const Profile& a,const Profile& b){
        return std::tie(a.game,a.protocol,a.adapter,a.manifest)==std::tie(b.game,b.protocol,b.adapter,b.manifest);
    }
    const Recipient* recipient(const std::shared_ptr<Link>& socket)const{
        if(!socket)return nullptr;
        for(const auto& r:peers_)if(r&&r->link.lock()==socket)return &*r;
        return nullptr;
    }
    bool witness(const Captured& c)const{
        if(!domain_||c.domain_.lock()!=domain_||!c.stamp_||c.stamp_!=stamp_)return false;
        const auto now=stock_probe::current();if(!now||!entity_probe::same(now->source,source_))return false;
        const auto& row=c.sample_.row;const auto& live=now->row;
        return entity_probe::same(c.sample_.source,now->source)&&entity_probe::valid(live)&&entity_probe::identity(row,live)&&
               row.graph==live.graph&&row.node==live.node&&row.values==live.values;
    }
public:
    Host()=default;Host(const Host&)=delete;Host& operator=(const Host&)=delete;
    // Keep the retired campaign/session, last base and issued serial floor.
    // Rebuilding an identical view after rollback must not revive old tickets.
    void fence(){domain_.reset();peers_={};stamp_=0;}
    bool install(std::uint64_t session,const Profile& p,const entity_probe::Source& s){
        if(domain_||!session||!bootstrap::valid_base(p,s.base)||!s.world.valid()||s.campaign==party_profile::Guid{})return false;
        if(session_&&(session_!=session||s.campaign!=source_.campaign||!(s.world==source_.world)||
                      p.manifest!=profile_.manifest||!bootstrap::newer(s.base,source_.base)))return false;
        const auto at=p.manifest.rfind(':');
        if(at==std::string::npos||p.manifest!=party_profile::manifest(s.world,std::string_view(p.manifest).substr(at+1)))return false;
        profile_=p;source_=s;session_=session;domain_=std::make_shared<const unsigned char>(0);return true;
    }
    // Called at *local issuance* in the issuing host order, not on a peer's
    // claimed token/subscription. Serial never wraps or re-enrolls an old link.
    bool bind(const std::shared_ptr<Link>& socket,const bootstrap::Offer& o){
        if(!domain_||!socket||o.token.session!=session_||o.token.epoch!=source_.base.epoch||
           o.token.peer<=1||!o.token.serial||o.token.serial<=last_serial_||!o.checksum||
           o.campaign!=source_.campaign||!(o.base==source_.base)||!profile_equal(o.target,profile_)||
           o.basis!=bootstrap::Basis::live_after_save)return false;
        std::optional<Recipient>* empty=nullptr;
        for(auto& r:peers_){
            if(r&&r->link.expired())r.reset();
            if(!r){if(!empty)empty=&r;continue;}
            if(r->link.lock()==socket||r->offer.token.peer==o.token.peer)return false;
        }
        if(!empty)return false;
        empty->emplace(Recipient{socket,o});last_serial_=o.token.serial;return true;
    }
    bool leave(const std::shared_ptr<Link>& socket){
        if(!socket)return false;
        for(auto& r:peers_)if(r&&r->link.lock()==socket){r.reset();return true;}
        return false;
    }
    std::optional<Captured> capture(){
        if(!domain_||stamp_==UINT64_MAX)return {};
        ++stamp_; // every fresh observation attempt retires earlier enqueued views
        auto n=stock_probe::current();
        if(!n||!entity_probe::valid(n->row)||!entity_probe::same(n->source,source_))return {};
        return Captured(domain_,std::move(*n),stamp_);
    }
    std::optional<Addressed> for_peer(const std::shared_ptr<Link>& socket,const Captured& capture)const{
        const auto* r=recipient(socket);
        if(!r||!witness(capture))return {};
        return Addressed(socket,r->offer,capture);
    }
    bool still_current(const std::shared_ptr<Link>& socket,const Addressed& snapshot)const{
        const auto* r=recipient(socket);
        return r&&snapshot.link_.lock()==socket&&bootstrap::same(snapshot.offer_,r->offer)&&witness(snapshot.captured_);
    }
    // Inline presentation on the host's owner thread; do not retain references.
    // No CSE, stock packet, local avatar role, native ready or command exists here.
    template<class Visitor>bool visit(const std::shared_ptr<Link>& socket,const Addressed& snapshot,Visitor visitor)const{
        if(!still_current(socket,snapshot))return false;
        visitor(snapshot.offer_.token,static_cast<const entity_probe::Stalker&>(snapshot.captured_.sample_.row));return true;
    }
};
} // namespace oxrmp::host_snapshot_route
