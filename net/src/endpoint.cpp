#include "oxrmp/endpoint.hpp"
#include "oxrmp/world_runtime.hpp"
#include <enet/enet.h>
#include <chrono>
#include <unordered_map>
#include <mutex>
#include <utility>
namespace oxrmp {
namespace {
using Clock=std::chrono::steady_clock;
std::mutex library_mutex;
unsigned refs=0;
bool acquire() {
    std::lock_guard<std::mutex> lock(library_mutex);
    if(!refs && enet_initialize()!=0) return false;
    ++refs; return true;
}
void release() {
    std::lock_guard<std::mutex> lock(library_mutex);
    if(--refs==0) enet_deinitialize();
}
bool send(ENetPeer* peer, const Message& m) {
    auto b=encode(m);
    if(!peer || b.empty()) return false;
    auto* p=enet_packet_create(b.data(),b.size(),ENET_PACKET_FLAG_RELIABLE);
    if(!p) return false;
    if(enet_peer_send(peer,0,p)!=0) { enet_packet_destroy(p); return false; }
    return true;
}
}
bool local_ipv4(const char* address) {
    if(!address) return false;
    unsigned parts[4]{};
    const char* s=address;
    for(unsigned i=0;i<4;++i) {
        unsigned digits=0;
        while(*s>='0' && *s<='9') {
            if(++digits>3) return false;
            parts[i]=parts[i]*10+unsigned(*s++-'0');
        }
        if(!digits || parts[i]>255) return false;
        if(i<3) { if(*s!='.') return false; ++s; }
    }
    if(*s) return false;
    return parts[0]==127 || parts[0]==10 || (parts[0]==192 && parts[1]==168)
        || (parts[0]==172 && parts[1]>=16 && parts[1]<=31);
}
struct Endpoint::Impl {
    struct Member { std::uint64_t id=0; bool ready=false; Clock::time_point since=Clock::now(); std::uint32_t sequence=0; Clock::time_point last{}; std::uint32_t action_sequence=0; Clock::time_point action_window{}; unsigned action_count=0; Pose pose{}; std::uint32_t interaction_sequence=0; Clock::time_point last_interaction{}; };
    ENetHost* host=nullptr;
    ENetPeer* remote=nullptr;
    bool acquired=false, server=false, sent_ready=false;
    Profile profile{Game::custom,"","",1};
    std::unique_ptr<Session> session;
    std::unordered_map<ENetPeer*,Member> members;
    std::uint64_t next=2, self=0;
    std::uint32_t local_sequence=0, local_action=0;
    Clock::time_point last_publish{}, last_interaction{};
    Pose local_pose{};
    std::uint32_t local_interaction=0;
    WorldRuntime world;
    WorldMirror mirror;
    Clock::time_point started;
    void broadcast(const Message& m, ENetPeer* except=nullptr) {
        for(auto& entry:members)
            if(entry.first!=except && entry.second.id) send(entry.first,m);
    }
};
Endpoint::Endpoint():p_(std::make_unique<Impl>()) {}
Endpoint::~Endpoint() { close(); }
void Endpoint::close() {
    if(p_->host) {
        if(p_->remote) enet_peer_disconnect_now(p_->remote,0);
        for(auto& e:p_->members) enet_peer_disconnect_now(e.first,0);
        enet_host_destroy(p_->host);
    }
    if(p_->acquired) release();
    *p_=Impl{};
}
bool Endpoint::listen(std::uint16_t port,const Profile& profile,const char* ip) {
    if(active() || !port || !local_ipv4(ip) || encode({Kind::hello,0,profile}).empty()) return false;
    if(!acquire()) return false;
    p_->acquired=true;
    ENetAddress address{};
    address.port=port;
    if(enet_address_set_host_ip(&address,ip)!=0) { close(); return false; }
    p_->host=enet_host_create(&address,7,1,0,0);
    if(!p_->host) { close(); return false; }
    p_->host->maximumPacketSize=max_packet;
    p_->host->maximumWaitingData=64*1024;
    p_->server=true; p_->profile=profile; p_->session=std::make_unique<Session>(profile,8);
    p_->self=1; p_->session->join(1,profile);
    return true;
}
bool Endpoint::connect(std::uint16_t port,const Profile& profile,const char* ip) {
    if(active() || !port || !local_ipv4(ip) || encode({Kind::hello,0,profile}).empty()) return false;
    if(!acquire()) return false;
    p_->acquired=true;
    ENetAddress address{};
    address.port=port;
    if(enet_address_set_host_ip(&address,ip)!=0) { close(); return false; }
    p_->host=enet_host_create(nullptr,1,1,0,0);
    if(!p_->host) { close(); return false; }
    p_->host->maximumPacketSize=max_packet;
    p_->host->maximumWaitingData=64*1024;
    p_->remote=enet_host_connect(p_->host,&address,1,0);
    if(!p_->remote) { close(); return false; }
    p_->profile=profile; p_->started=Clock::now();
    return true;
}
bool Endpoint::active() const { return p_->host!=nullptr; }
std::uint64_t Endpoint::id() const { return p_->self; }
bool Endpoint::ready() {
    if(!active() || !p_->self || p_->sent_ready) return false;
    if(p_->server) { p_->sent_ready=true; p_->broadcast({Kind::ready,p_->self}); return true; }
    p_->sent_ready=send(p_->remote,{Kind::ready,p_->self});
    return p_->sent_ready;
}
bool Endpoint::publish(const Pose& pose) {
    if(!active() || !p_->self || !p_->sent_ready || !valid_pose(pose) || pose.sequence<=p_->local_sequence) return false;
    const auto now=Clock::now();
    if(now-p_->last_publish<std::chrono::milliseconds(65)) return false;
    Message m{Kind::pose,p_->self}; m.pose=pose;
    if(p_->server) p_->broadcast(m); else if(!send(p_->remote,m)) return false;
    p_->local_sequence=pose.sequence; p_->last_publish=now; p_->local_pose=pose;
    return true;
}
bool Endpoint::publish_action(const Action& action) {
    if(!active() || !p_->self || !p_->sent_ready || !valid_action(action) || action.sequence<=p_->local_action) return false;
    Message m{Kind::action,p_->self}; m.action=action;
    if(p_->server) p_->broadcast(m); else if(!send(p_->remote,m)) return false;
    p_->local_action=action.sequence;
    return true;
}
bool Endpoint::register_world_object(std::uint64_t id,ObjectKind kind,const std::array<std::int32_t,3>& pos,bool open,bool locked,bool requestable) {
    if(!active() || !p_->server || !p_->world.add(id,kind,pos,open,locked,requestable)) return false;
    Message m{Kind::world_snapshot,1}; m.world=*p_->world.snapshot(id); p_->broadcast(m); return true;
}
bool Endpoint::observe_world_object(std::uint64_t id,bool open,bool locked) {
    if(!active() || !p_->server) return false;
    const auto result=p_->world.observe(id,open,locked);
    if(result==InteractionResult::unchanged) return true;
    if(result!=InteractionResult::applied) return false;
    Message m{Kind::world_snapshot,1}; m.world=*p_->world.snapshot(id); p_->broadcast(m); return true;
}
std::optional<WorldObject> Endpoint::world_object(std::uint64_t id) const {
    if(p_->server) { auto s=p_->world.snapshot(id); if(s) return s->state; return std::nullopt; }
    return p_->mirror.get(id);
}
bool Endpoint::interact(const Interaction& request) {
    if(!active() || !p_->self || !p_->sent_ready || !valid_interaction(request)
       || request.sequence<=p_->local_interaction) return false;
    const auto now=Clock::now();
    if(now-p_->last_interaction<std::chrono::milliseconds(100)) return false;
    if(p_->server) {
        if(now-p_->last_publish>std::chrono::seconds(2)) return false;
        const auto result=p_->world.apply(request,p_->local_pose);
        if(result!=InteractionResult::applied) return false;
        Message m{Kind::world_snapshot,1}; m.world=*p_->world.snapshot(request.object); p_->broadcast(m);
    } else {
        Message m{Kind::interact,p_->self}; m.interaction=request;
        if(!send(p_->remote,m)) return false;
    }
    p_->local_interaction=request.sequence; p_->last_interaction=now; return true;
}
std::vector<Message> Endpoint::poll() {
    std::vector<Message> out;
    if(!active()) return out;
    ENetEvent e{};
    auto reject=[&](ENetPeer* peer) {
        auto it=p_->members.find(peer);
        if(it!=p_->members.end() && it->second.id) {
            auto id=it->second.id; p_->session->leave(id); p_->members.erase(it);
            Message m{Kind::left,id}; p_->broadcast(m); out.push_back(m);
        } else if(it!=p_->members.end()) p_->members.erase(it);
        send(peer,{Kind::reject,1}); enet_peer_disconnect_later(peer,0);
    };
    for(unsigned budget=0;budget<64;++budget) {
        const auto rc=enet_host_service(p_->host,&e,0);
        if(rc<0) { close(); return out; }
        if(rc==0) break;
        if(e.type==ENET_EVENT_TYPE_CONNECT) {
            if(p_->server) p_->members.emplace(e.peer,Impl::Member{});
            else if(!send(e.peer,{Kind::hello,0,p_->profile})) { close(); return out; }
        } else if(e.type==ENET_EVENT_TYPE_DISCONNECT) {
            if(!p_->server) { close(); return out; }
            auto it=p_->members.find(e.peer);
            if(it!=p_->members.end()) {
                auto id=it->second.id; p_->members.erase(it);
                if(id) { p_->session->leave(id); Message m{Kind::left,id}; p_->broadcast(m); out.push_back(m); }
            }
        } else if(e.type==ENET_EVENT_TYPE_RECEIVE) {
            auto m=e.channelID==0?decode(e.packet->data,e.packet->dataLength):std::nullopt;
            enet_packet_destroy(e.packet);
            if(!p_->server) {
                if(!m || m->kind==Kind::hello || m->kind==Kind::interact || (m->kind==Kind::welcome && p_->self)
                    || (!p_->self && m->kind!=Kind::welcome && m->kind!=Kind::reject)) { close(); return out; }
                if(m->kind==Kind::welcome) p_->self=m->id;
                if(m->kind==Kind::world_snapshot && !p_->mirror.apply(m->world)) continue;
                out.push_back(*m);
                if(m->kind==Kind::reject) { close(); return out; }
                continue;
            }
            auto it=p_->members.find(e.peer);
            if(it==p_->members.end()) continue;
            if(!m) { reject(e.peer); continue; }
            auto& member=it->second;
            if(!member.id) {
                if(m->kind!=Kind::hello || p_->next==0 || p_->session->join(p_->next,m->profile)!=Admission::accepted) {
                    reject(e.peer); continue;
                }
                member.id=p_->next++;
                if(!send(e.peer,{Kind::welcome,member.id})) { reject(e.peer); continue; }
                send(e.peer,{Kind::joined,p_->self});
                if(p_->sent_ready) send(e.peer,{Kind::ready,p_->self});
                for(auto& other:p_->members) if(other.first!=e.peer && other.second.id) {
                    send(e.peer,{Kind::joined,other.second.id});
                    if(other.second.ready) send(e.peer,{Kind::ready,other.second.id});
                }
                Message joined{Kind::joined,member.id}; p_->broadcast(joined,e.peer); out.push_back(joined);
            } else if(m->kind==Kind::ready && m->id==member.id && !member.ready) {
                member.ready=true; p_->broadcast(*m); out.push_back(*m);
                for(const auto& snapshot:p_->world.snapshots()) {
                    Message state{Kind::world_snapshot,1}; state.world=snapshot; send(e.peer,state);
                }
            } else if(m->kind==Kind::pose && m->id==member.id && member.ready) {
                auto now=Clock::now();
                if(m->pose.sequence<=member.sequence || now-member.last<std::chrono::milliseconds(40)) continue;
                member.sequence=m->pose.sequence; member.last=now; member.pose=m->pose;
                p_->broadcast(*m,e.peer); out.push_back(*m);
            } else if(m->kind==Kind::action && m->id==member.id && member.ready) {
                if(m->action.sequence<=member.action_sequence) continue;
                const auto now=Clock::now();
                if(now-member.action_window>=std::chrono::seconds(1)) {
                    member.action_window=now; member.action_count=0;
                }
                if(++member.action_count>20) { reject(e.peer); continue; }
                member.action_sequence=m->action.sequence;
                p_->broadcast(*m,e.peer); out.push_back(*m);
            } else if(m->kind==Kind::interact && m->id==member.id && member.ready) {
                const auto now=Clock::now();
                const auto& r=m->interaction;
                if(r.sequence<=member.interaction_sequence) continue;
                member.interaction_sequence=r.sequence;
                if(now-member.last_interaction<std::chrono::milliseconds(100)) continue;
                member.last_interaction=now;
                if(!member.sequence || now-member.last>std::chrono::seconds(2)) continue;
                const auto result=p_->world.apply(r,member.pose);
                if(result==InteractionResult::applied) {
                    Message state{Kind::world_snapshot,1}; state.world=*p_->world.snapshot(r.object);
                    p_->broadcast(state); out.push_back(state);
                } else if(result==InteractionResult::stale || result==InteractionResult::unchanged || result==InteractionResult::locked) {
                    if(auto snapshot=p_->world.snapshot(r.object)) {
                        Message state{Kind::world_snapshot,1}; state.world=*snapshot; send(e.peer,state);
                    }
                }
            } else { reject(e.peer); }
        }
    }
    if(p_->server) {
        std::vector<ENetPeer*> expired;
        for(auto& entry:p_->members)
            if(!entry.second.id && Clock::now()-entry.second.since>std::chrono::seconds(5)) expired.push_back(entry.first);
        for(auto* peer:expired) reject(peer);
    } else if(!p_->self && Clock::now()-p_->started>std::chrono::seconds(5)) { close(); return out; }
    enet_host_flush(p_->host);
    return out;
}
}
