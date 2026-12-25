#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <array>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <thread>

namespace oxrmp::native_guest_lifecycle {
// This is an in-process, owner-thread PRE-admission guard. It never grants
// Ready, changes native ownership, handles stock packets, or constructs actors.
// Track exact native client and entity identities BEFORE insertion; untrack
// AFTER native unlink/ID release, but BEFORE retiring the native client mark.
enum class Boundary {quickload,level_stop,level_remove,level_destroy,server_clear,server_disconnect,server_destroy,
    client_disconnect,client_destroy,alife_unload,alife_restart,id_reset,save,travel,native_load};
struct Target {
    enum class Kind {server,server_base,level};
    Kind kind;const void* pointer;
    static Target server(const void* p)noexcept{return {Kind::server,p};}
    static Target server_base(const void* p)noexcept{return {Kind::server_base,p};}
    static Target level(const void* p)noexcept{return {Kind::level,p};}
};
struct Scope {
    const void* server;const void* server_base;const void* level;const void* host_client;const void* story;
    std::uint16_t story_id=UINT16_MAX;
    bool valid()const noexcept{return server&&server_base&&level&&host_client&&story&&host_client!=story&&story_id!=UINT16_MAX;}
    bool matches(Target t)const noexcept{
        switch(t.kind){case Target::Kind::server:return t.pointer==server;
            case Target::Kind::server_base:return t.pointer==server_base;
            case Target::Kind::level:return t.pointer==level;}
        return false;
    }
};
class Gate final {
public:
    using RetireAll=bool(*)(void*,Boundary); // trusted local native owner callback, no network dispatch
    class CandidateTicket final {
        friend class Gate;
        const Gate* gate_;std::uint64_t serial_;const void* client_;
        CandidateTicket(const Gate* gate,std::uint64_t serial,const void* client):gate_(gate),serial_(serial),client_(client){}
    };
    class RowTicket final {
        friend class Gate;
        const Gate* gate_;std::uint64_t serial_;std::uint16_t id_;const void* entity_;
        RowTicket(const Gate* gate,std::uint64_t serial,std::uint16_t id,const void* entity):gate_(gate),serial_(serial),id_(id),entity_(entity){}
    };
    class ChildTicket final {
        friend class Gate;
        const Gate* gate_;std::uint64_t serial_;
        ChildTicket(const Gate* gate,std::uint64_t serial):gate_(gate),serial_(serial){}
    public:
        bool same(const ChildTicket& other)const noexcept{return gate_==other.gate_&&serial_==other.serial_;}

    };
private:
    static constexpr std::size_t capacity=7,max_children_per_row=64;
    struct Child {std::uint64_t serial,parent;std::uint16_t id;const void* entity;lifetime::Mark life;};
    std::vector<Child> children_; // empty fast path; only iterate actual owned units
    bool child_alias(std::uint16_t id,const void* pointer,const lifetime::Mark& life) const noexcept {
        for(const auto& child:children_)if(child.id==id||child.entity==pointer||child.life.same(life))return true;
        return false;
    }
    struct Candidate {CandidateTicket ticket;lifetime::Mark life;};
    struct Row {RowTicket ticket;std::uint64_t candidate;lifetime::Mark life;};
    mutable std::mutex mutex_;
    std::optional<Scope> scope_;
    std::thread::id thread_{};
    lifetime::Mark owner_;
    void* context_{};RetireAll retire_{};
    std::uint64_t serial_{};
    bool closing_=false,fault_=false;
    std::array<std::optional<Candidate>,capacity> candidates_{};
    std::array<std::optional<Row>,capacity> rows_{};
    bool owner(const lifetime::Mark& mark)const noexcept{
        return scope_&&thread_==std::this_thread::get_id()&&owner_.same(mark);
    }
    bool empty()const noexcept{
        if(!children_.empty())return false;
        for(const auto& row:rows_)if(row)return false;
        for(const auto& candidate:candidates_)if(candidate)return false;
        return true;
    }
    void clear()noexcept{scope_.reset();owner_={};thread_={};context_=nullptr;retire_=nullptr;closing_=fault_=false;}
    std::optional<Candidate>* find(const CandidateTicket& t)noexcept{
        if(t.gate_!=this)return nullptr;
        for(auto& c:candidates_)if(c&&c->ticket.serial_==t.serial_&&c->ticket.client_==t.client_)return &c;
        return nullptr;
    }
    std::optional<Row>* find(const RowTicket& t)noexcept{
        if(t.gate_!=this)return nullptr;
        for(auto& r:rows_)if(r&&r->ticket.serial_==t.serial_&&r->ticket.id_==t.id_&&r->ticket.entity_==t.entity_)return &r;
        return nullptr;
    }
    bool has_row(std::uint64_t c)const noexcept{
        for(const auto& r:rows_)if(r&&r->candidate==c)return true;
        return false;
    }
public:
    Gate()=default;Gate(const Gate&)=delete;Gate& operator=(const Gate&)=delete;
    // Never call a native callback in the Gate destructor. The native owner is
    // responsible for explicit close/retirement BEFORE destruction of borrowed
    // references. An empty normal build does not install any callback at all.
    bool install(Scope scope,lifetime::Mark mark,void* context,RetireAll retire)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(scope_||!empty()||!scope.valid()||!mark.alive()||!context||!retire)return false;
            scope_=scope;owner_=mark;context_=context;retire_=retire;thread_=std::this_thread::get_id();return true;
        }catch(...){return false;}
    }
    // A stock boundary may clear an installed but empty gate without calling
    // the owner retirement callback. The next frame must not reuse that old
    // attachment/grant or implicitly install a successor.
    bool attached(const lifetime::Mark& mark)const noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);return owner(mark);}
        catch(...){return false;}
    }
    bool accepting(const lifetime::Mark& mark)const noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);return owner(mark)&&!fault_&&!closing_;}
        catch(...){return false;}
    }
    std::optional<CandidateTicket> track_candidate(const lifetime::Mark& mark,const void* client,lifetime::Mark life)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||closing_||fault_||!client||client==scope_->host_client||!life.alive()||owner_.same(life)||serial_==UINT64_MAX)return {};
            std::optional<Candidate>* vacant=nullptr;
            for(auto& c:candidates_){if(!c){if(!vacant)vacant=&c;continue;}
                if(c->ticket.client_==client||c->life.same(life))return {};}
            for(const auto& r:rows_)if(r&&r->life.same(life))return {};
            if(!vacant||child_alias(UINT16_MAX,client,life))return {};
            CandidateTicket t(this,++serial_,client);vacant->emplace(Candidate{t,life});return t;
        }catch(...){return {};}
    }
    std::optional<RowTicket> track_row(const lifetime::Mark& mark,const CandidateTicket& candidate,std::uint16_t id,
                                      const void* entity,lifetime::Mark life)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||closing_||fault_||id==UINT16_MAX||id==scope_->story_id||!entity||entity==scope_->story||
               !life.alive()||owner_.same(life)||serial_==UINT64_MAX)return {};
            const auto* c=find(candidate);if(!c||!(*c)->life.alive()||(*c)->life.same(life)||has_row(candidate.serial_))return {};
            std::optional<Row>* vacant=nullptr;
            for(auto& r:rows_){if(!r){if(!vacant)vacant=&r;continue;}
                if(r->ticket.id_==id||r->ticket.entity_==entity||r->life.same(life))return {};}
            for(const auto& item:candidates_)if(item&&item->life.same(life))return {};
            if(!vacant||child_alias(id,entity,life))return {};
            RowTicket t(this,++serial_,id,entity);vacant->emplace(Row{t,candidate.serial_,life});return t;
        }catch(...){return {};}
    }
    // Reserve BEFORE publishing the native child; retain until after exact unlink
    // and ID release. A parent ticket identifies one specific actor incarnation.
    std::optional<ChildTicket> track_child(const lifetime::Mark& mark,const RowTicket& parent,std::uint16_t id,
                                          const void* entity,lifetime::Mark life)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||closing_||fault_||!id||id==UINT16_MAX||id==scope_->story_id||!entity||
               entity==scope_->story||entity==scope_->host_client||!life.alive()||owner_.same(life)||serial_==UINT64_MAX)return {};
            const auto* actor=find(parent);if(!actor||!(*actor)->life.alive()||child_alias(id,entity,life))return {};
            bool client_alive=false;
            for(const auto& c:candidates_)if(c){
                if(c->life.same(life)||c->ticket.client_==entity)return {};
                if(c->ticket.serial_==(*actor)->candidate)client_alive=c->life.alive();
            }
            if(!client_alive)return {};
            for(const auto& row:rows_)if(row&&(row->ticket.id_==id||row->ticket.entity_==entity||row->life.same(life)))return {};
            unsigned count=0;for(const auto& child:children_)if(child.parent==parent.serial_)++count;
            if(count>=max_children_per_row)return {};
            const auto serial=++serial_;children_.push_back({serial,parent.serial_,id,entity,life});return ChildTicket(this,serial);
        }catch(...){return {};}
    }
    // Two independently tracked companion rows in the SAME gate. Only the
    // native owner thread may migrate an existing exact child. The stock
    // export exclusion applies throughout the transition; the old ticket
    // becomes invalid immediately, even when the child later returns.
    struct ChildOwner {RowTicket ticket;std::uint16_t id;const void* entity;const void* client;};
    bool owns_child(const lifetime::Mark& mark,const ChildOwner& expected,const ChildTicket& receipt,
                    std::uint16_t id,const void* entity,const lifetime::Mark& birth)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||closing_||fault_||receipt.gate_!=this||!id||id==UINT16_MAX||!entity||!birth.alive())return false;
            const auto* row=find(expected.ticket);
            if(!row||!(*row)->life.alive()||(*row)->ticket.id_!=expected.id||(*row)->ticket.entity_!=expected.entity)return false;
            bool client=false;for(const auto& c:candidates_)if(c&&c->ticket.serial_==(*row)->candidate&&
                c->ticket.client_==expected.client&&c->life.alive())client=true;
            if(!client)return false;
            for(const auto& child:children_)if(child.serial==receipt.serial_&&child.parent==(*row)->ticket.serial_&&child.id==id&&
                child.entity==entity&&child.life.same(birth))return true;
        }catch(...){}
        return false;
    }
    std::optional<ChildTicket> move_child(const lifetime::Mark& mark,const ChildOwner& from,const ChildOwner& to,
          const ChildTicket& previous,std::uint16_t id,const void* entity,const lifetime::Mark& birth)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||closing_||fault_||previous.gate_!=this||serial_==UINT64_MAX||
               !id||id==UINT16_MAX||!entity||!birth.alive()||from.id==to.id||from.entity==to.entity||from.client==to.client)return {};
            auto checked=[&](const ChildOwner& o)->const Row*{
                const auto* row=find(o.ticket);
                if(!row||!(*row)->life.alive()||(*row)->ticket.id_!=o.id||(*row)->ticket.entity_!=o.entity)return nullptr;
                for(const auto& client:candidates_)if(client&&client->ticket.serial_==(*row)->candidate&&
                    client->life.alive()&&client->ticket.client_==o.client)return &**row;
                return nullptr;
            };
            auto* source=checked(from);auto* destination=checked(to);
            if(!source||!destination||source==destination)return {};
            unsigned count=0;Child* selected=nullptr;
            for(auto& child:children_){
                if(child.parent==destination->ticket.serial_)++count;
                if(child.serial==previous.serial_&&child.parent==source->ticket.serial_&&child.entity==entity&&child.id==id&&child.life.same(birth))
                    selected=&child;
            }
            if(!selected||count>=max_children_per_row)return {};
            selected->parent=destination->ticket.serial_;selected->serial=++serial_;
            return ChildTicket(this,selected->serial);
        }catch(...){return {};}
    }
    bool untrack_child(const lifetime::Mark& mark,const ChildTicket& t)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark)||t.gate_!=this)return false;
            for(auto child=children_.begin();child!=children_.end();++child)if(child->serial==t.serial_){
                for(const auto& row:rows_)if(row&&row->ticket.serial_==child->parent&&row->life.alive()){
                    for(const auto& c:candidates_)if(c&&c->ticket.serial_==row->candidate&&c->life.alive()){children_.erase(child);return true;}
                }
                return false;
            }
        }catch(...){return false;}return false;
    }
    // Row lifetime may already have expired: revoke evidence before native
    // erasure, then consume the opaque tracking ticket after exact unlink.
    // The independently tracked native client must still exist at this point.
    bool untrack_row(const lifetime::Mark& mark,const RowTicket& t)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark))return false;
            auto* r=find(t);if(!r)return false;
            for(const auto& child:children_)if(child.parent==t.serial_)return false;
            for(const auto& c:candidates_)if(c&&c->ticket.serial_==(*r)->candidate&&c->life.alive()){
                r->reset();return true;}
            return false;
        }catch(...){return false;}
    }
    bool untrack_candidate(const lifetime::Mark& mark,const CandidateTicket& t)noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!owner(mark))return false;
            auto* c=find(t);if(!c||!(*c)->life.alive()||has_row(t.serial_))return false;
            c->reset();return true;
        }catch(...){return false;}
    }
    bool close(const lifetime::Mark& mark)noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);if(!owner(mark)||closing_||!empty())return false;clear();return true;}
        catch(...){return false;}
    }
    // Called before an exact stock lifecycle boundary. No callback on foreign
    // threads, stale owner marks, reentry or previously failed partial close.
    // Native retirement is synchronous on the owner thread; a callback saying
    // "success" cannot bypass leftover exact candidate or row tickets.
    bool before(Target target,Boundary event)noexcept{
        try{
            std::unique_lock<std::mutex> lock(mutex_);
            if(!scope_)return true;
            if(target.pointer&&!scope_->matches(target))return true; // unrelated verified scope
            if(!target.pointer||closing_||fault_)return false;
            if(empty()){clear();return true;}
            if(thread_!=std::this_thread::get_id()||!owner_.alive()||!retire_||!context_)return false;
            // Client objects must still exist through native owner unlink. A
            // row mark may already be revoked, but an expired native client
            // mark cannot authorize dereferencing its old stock owner pointer.
            for(const auto& c:candidates_)if(c&&!c->life.alive())return false;
            const auto retire=retire_;auto* context=context_;closing_=true;
            lock.unlock();bool ok=false;try{ok=retire(context,event);}catch(...){}
            lock.lock();closing_=false;
            if(ok&&empty()){clear();return true;}
            fault_=true;return false;
        }catch(...){return false;}
    }
    // Cross-thread filter is read-only and compares opaque exact identities.
    // A withdrawn/expired mark does NOT make an unremoved row exportable.
    bool exclude_connect(const void* server,std::uint16_t id,const void* entity)const noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!scope_||scope_->server!=server||!entity)return false;
            for(const auto& r:rows_)if(r&&r->ticket.id_==id&&r->ticket.entity_==entity)return true;
            for(const auto& child:children_)if(child.id==id&&child.entity==entity)return true;
        }catch(...){return true;}return false; // uncertain fixture state cannot be exported
    }
    bool has_staged_clients(const void* server)const noexcept{
        try{std::lock_guard<std::mutex> lock(mutex_);if(!scope_||scope_->server!=server)return false;
            for(const auto& c:candidates_)if(c)return true;
        }catch(...){return true;}return false;
    }
    bool staged_client(const void* server,const void* client)const noexcept{
        try{
            std::lock_guard<std::mutex> lock(mutex_);
            if(!scope_||scope_->server!=server||!client)return false;
            for(const auto& c:candidates_)if(c&&c->ticket.client_==client)return true;
        }catch(...){return true;}return false; // uncertain candidate cannot enter stock connect
    }
};

// The checked stock hooks below are available ONLY in the explicitly selected
// full-engine lifecycle fixture overlay. Normal Windows/xrGame overlay does
// not install the hooks or define this macro; no production Registry is
// attached. Non-vetoable stock destruction cannot safely continue on a failed
// owner unwind; fail fast in the fixture, never enable this for live gameplay.
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
// Exactly one engine-module definition, emitted by the opt-in xrServer.cpp patch.
Gate& fixture_engine_gate();
inline bool engine_before(Target target,Boundary event)noexcept{return fixture_engine_gate().before(target,event);}
inline bool engine_exclude_connect(const void* server,std::uint16_t id,const void* entity)noexcept{
    return fixture_engine_gate().exclude_connect(server,id,entity);
}
inline bool engine_has_staged_clients(const void* server)noexcept{return fixture_engine_gate().has_staged_clients(server);}
inline bool engine_staged_client(const void* server,const void* client)noexcept{return fixture_engine_gate().staged_client(server,client);}
#else
inline bool engine_before(Target,Boundary)noexcept{return true;}
inline bool engine_exclude_connect(const void*,std::uint16_t,const void*)noexcept{return false;}
inline bool engine_has_staged_clients(const void*)noexcept{return false;}
inline bool engine_staged_client(const void*,const void*)noexcept{return false;}
#endif
inline void engine_require(Target target,Boundary event)noexcept{if(!engine_before(target,event))std::abort();}
inline void engine_require_no_staged_entity(const void* server,std::uint16_t id,const void* entity)noexcept{
    if(engine_exclude_connect(server,id,entity))std::abort();
}
inline void engine_require_not_candidate(const void* server,const void* client)noexcept{if(engine_staged_client(server,client))std::abort();}
}
