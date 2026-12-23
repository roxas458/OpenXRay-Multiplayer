#pragma once
#include "oxrmp/personal_profile.hpp"
#include <array>
#include <memory>

namespace oxrmp { class Endpoint; }
namespace oxrmp::companion_native { struct Inspect; }
namespace oxrmp::companion {
// Game-owner thread only. None of these types is serialized, accepted in a
// packet, or a permit to move an item, spawn an entity or execute player input.
struct Authority {
    const Endpoint* endpoint{};
    std::uint64_t session{};
    std::uint32_t world{};
    bool open()const{return endpoint&&session&&(world&1u);}
};
inline bool operator==(const Authority& a,const Authority& b){
    return a.endpoint==b.endpoint&&a.session==b.session&&a.world==b.world;
}
class HostBook;
class Incarnation final {
    bool claimed_=false;
    friend class HostBook;
public:
    Incarnation()=default;
    Incarnation(const Incarnation&)=delete;
    Incarnation& operator=(const Incarnation&)=delete;
};
// Host game thread domain persists through endpoint replacement. Do not retain
// entities: a new endpoint may not bind fresh actors while old native instances
// still exist from a quarantined/disconnected earlier session.
class Cohort final {
    friend class HostBook;
    struct Record {std::weak_ptr<Incarnation> instance;std::weak_ptr<const unsigned char> scope;};
    std::array<Record,7> claims_{};
    bool claim(const std::shared_ptr<Incarnation>& actor,const std::shared_ptr<const unsigned char>& scope){
        Record* empty=nullptr;
        for(auto& c:claims_){
            if(c.instance.expired()){if(!empty)empty=&c;continue;}
            if(c.scope.lock()!=scope)return false;
        }
        if(!empty)return false;
        *empty={actor,scope};return true;
    }
public:
    Cohort()=default;
    Cohort(const Cohort&)=delete;
    Cohort& operator=(const Cohort&)=delete;
};
class Evidence final {
    friend struct companion_native::Inspect;
    friend class ::oxrmp::Endpoint;
    friend class HostBook;
    std::weak_ptr<Incarnation> instance_;
    std::uint16_t id_;
    const void* server_;
    const void* story_;
    Authority authority_;
    Cohort* cohort_;
    bool (*valid_)(const Evidence&);
    Evidence(const std::shared_ptr<Incarnation>& i,std::uint16_t id,const void* server,const void* story,Authority authority,Cohort& cohort,bool (*valid)(const Evidence&))
        :instance_(i),id_(id),server_(server),story_(story),authority_(authority),cohort_(&cohort),valid_(valid){}
};
class Lease final {
    friend class HostBook;
    friend class ::oxrmp::Endpoint;
    bool same_lifetime(const Lease& b)const{
        return peer_==b.peer_&&!scope_.owner_before(b.scope_)&&!b.scope_.owner_before(scope_)&&
          !instance_.owner_before(b.instance_)&&!b.instance_.owner_before(instance_);
    }
    std::weak_ptr<Incarnation> instance_;
    std::weak_ptr<const unsigned char> scope_;
    std::uint64_t peer_;
    Lease(const std::weak_ptr<Incarnation>& instance,const std::shared_ptr<const unsigned char>& scope,std::uint64_t peer)
        :instance_(instance),scope_(scope),peer_(peer){}
};
// Cold factory fixture only: proves an explicitly chosen logical member + true
// loopback link, never a playable CActor, live lease, ownership or restored bag.
class LabLink final {
    friend class ::oxrmp::Endpoint;
    const Endpoint* source_;
    std::weak_ptr<const unsigned char> scope_;
    std::uint64_t peer_;
    std::uint32_t world_;
    personal::Binding member_;
    LabLink(const Endpoint* source,std::weak_ptr<const unsigned char> scope,std::uint64_t peer,
            std::uint32_t world,const personal::Binding& member)
        :source_(source),scope_(std::move(scope)),peer_(peer),world_(world),member_(member){}
public:
    std::uint64_t peer()const{return peer_;}
};
class HostBook final {
    template<class P> static bool same(const P& a,const P& b){return !a.owner_before(b)&&!b.owner_before(a);}
    struct Row {
        personal::Guid player{};
        std::uint64_t peer{};
        std::uint32_t epoch{};
        Evidence e;
    };
    personal::Guid campaign_{},host_{};
    std::string manifest_;
    std::shared_ptr<const unsigned char> scope_;
    std::array<std::optional<Row>,7> rows_{};
public:
    HostBook()=default;
    HostBook(const HostBook&)=delete;
    HostBook& operator=(const HostBook&)=delete;
    HostBook(HostBook&&)=default;
    HostBook& operator=(HostBook&&)=default;
private:
    friend class ::oxrmp::Endpoint;
    // Once per endpoint lifetime, from trusted local campaign enrollment.
    bool configure(const Profile& p,personal::Guid campaign,personal::Guid host){
        if(!party_profile::is_campaign(p)||campaign==personal::Guid{}||host==personal::Guid{})return false;
        if(scope_)return campaign==campaign_&&host==host_&&manifest_==p.manifest;
        auto scope=std::make_shared<const unsigned char>(0);
        manifest_=p.manifest;campaign_=campaign;host_=host;scope_=std::move(scope);return true;
    }
    template<class Live> void reconcile(std::uint32_t epoch,const Live& live){
        for(auto& row:rows_)if(row){
            if(row->e.instance_.expired()){row.reset();continue;}
            if(!epoch||row->epoch!=epoch||!live(row->peer))row->epoch=0;
        }
    }
    template<class Live> std::optional<Lease> enroll(std::uint32_t epoch,const Live& live,std::uint64_t peer,
                                                     const personal::Binding& key,const Evidence& e){
        reconcile(epoch,live);
        auto obj=e.instance_.lock();
        if(!scope_||!epoch||!(epoch&1u)||peer<=1||!live(peer)||!obj||obj->claimed_||
           key.campaign()!=campaign_||key.manifest()!=manifest_||key.player()==host_||
           e.id_==UINT16_MAX||!e.server_||!e.story_||!e.valid_(e))return {};
        std::optional<Row>* free=nullptr;
        for(auto& row:rows_){
            if(!row){if(!free)free=&row;continue;}
            // Keep a disconnected or rolled-back native incarnation quarantined
            // until its destructor retires it. Do not silently adopt stale gear.
            if(row->player==key.player()||row->peer==peer||row->e.id_==e.id_||
               row->e.server_!=e.server_||row->e.story_!=e.story_)return {};
        }
        if(!free||!e.cohort_->claim(obj,scope_))return {};
        free->emplace(Row{key.player(),peer,epoch,e});obj->claimed_=true;
        return Lease(e.instance_,scope_,peer);
    }
    template<class Live> bool matches(std::uint32_t epoch,const Live& live,const Lease& lease,
                                      std::uint64_t peer,const Evidence& e,const personal::Binding* expected=nullptr){
        reconcile(epoch,live);
        if(!scope_||!epoch||peer<=1||peer!=lease.peer_||!live(peer)||lease.scope_.lock()!=scope_||
           e.instance_.expired()||!same(lease.instance_,e.instance_)||!e.valid_(e))return false;
        for(const auto& row:rows_)if(row&&row->peer==peer&&row->epoch==epoch&&
            (!expected||(row->player==expected->player()&&manifest_==expected->manifest()&&campaign_==expected->campaign()))&&
            row->e.id_==e.id_&&row->e.server_==e.server_&&row->e.story_==e.story_&&same(row->e.instance_,e.instance_))return true;
        return false;
    }
};
}
