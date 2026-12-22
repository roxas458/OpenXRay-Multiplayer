#include "oxrmp/endpoint.hpp"
#include "oxrmp/world_runtime.hpp"
#include <enet/enet.h>
#include <chrono>
#include <deque>
#include <set>
#include <algorithm>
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
bool send_bytes(ENetPeer* peer,const Bytes& b) {
    if(!peer || b.empty()) return false;
    auto* p=enet_packet_create(b.data(),b.size(),ENET_PACKET_FLAG_RELIABLE);
    if(!p) return false;
    if(enet_peer_send(peer,0,p)!=0) { enet_packet_destroy(p); return false; }
    return true;
}
bool send(ENetPeer* peer,const Message& m) { return send_bytes(peer,encode(m)); }
bool v11_header(const ENetPacket& p,Kind kind) {
    return p.dataLength>=4 && p.data[0]=='O' && p.data[1]=='X' && p.data[2]==11 &&
           p.data[3]==static_cast<unsigned>(kind);
}
// The only v11 message understood is an explicit refusal during handshake;
// no older actor/inventory data ever enters a v12 session.
bool legacy_refusal(const ENetPacket& p) {
    if(p.dataLength!=12 || !v11_header(p,Kind::reject) || p.data[4]!=1) return false;
    for(unsigned i=5;i<12;++i) if(p.data[i]) return false;
    return true;

}
}
bool local_ipv4(const char* address) {
    if(!address) return false;
    unsigned parts[4]{};
    const char* s=address;
    for(unsigned i=0;i<4;++i) {
        unsigned digits=0;
        const char* first=s;
        while(*s>='0' && *s<='9') {
            if(++digits>3) return false;
            parts[i]=parts[i]*10+unsigned(*s++-'0');
        }
        if(!digits || parts[i]>255 || (digits>1 && *first=='0')) return false;
        if(i<3) { if(*s!='.') return false; ++s; }
    }
    if(*s) return false;
    return parts[0]==127 || parts[0]==10 || (parts[0]==192 && parts[1]==168)
        || (parts[0]==172 && parts[1]>=16 && parts[1]<=31);
}
struct Endpoint::Impl {
    // Unique per-peer dirty queues. Replacing a moving entity does not append
    // another entry or move it past later entities; replay and live updates use
    // the same FIFO and fetch the newest revision at send time.
    struct Dirty {
        std::deque<std::uint64_t> queue;
        std::set<std::uint64_t> known;
        void note(std::uint64_t id) { if(known.insert(id).second) queue.push_back(id); }
        void pop(std::size_t n) { while(n--){known.erase(queue.front());queue.pop_front();} }
    };
    struct Member { Dirty agents,quests; Clock::time_point next_campaign{}; std::uint64_t id=0; bool ready=false; Clock::time_point since=Clock::now(); std::uint32_t sequence=0; Clock::time_point last{}, last_pose_relay{}; bool pose_pending=false; std::uint32_t action_sequence=0; Clock::time_point action_window{}; unsigned action_count=0; Pose pose{}; std::uint32_t interaction_sequence=0; Clock::time_point last_interaction{}; std::uint32_t transfer_sequence=0; Clock::time_point last_transfer{}; };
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
    CampaignState campaign{};
    WorldRuntime world;
    void queue_campaign(Member& m) const {
        for(const auto& e:campaign.agents()) m.agents.note(e.first);
        for(const auto& e:campaign.quests()) m.quests.note(e.first);
    }
    void flush_campaign(ENetPeer* peer,Member& m,Clock::time_point now) {
        if(!m.ready || (m.agents.queue.empty() && m.quests.queue.empty()) || now<m.next_campaign) return;
        m.next_campaign=now+std::chrono::milliseconds(200);
        // Retain latest snapshots locally rather than appending unbounded ENet
        // buffers for a slow receiver. Peer removal drops the pending backlog.
        if(peer->reliableDataInTransit>=32*1024 || enet_list_size(&peer->outgoingSendReliableCommands)>=64) return;
        for(unsigned batch=0;batch<4 && !m.quests.queue.empty();++batch) {
            Message packet{Kind::quest_batch,1};
            const auto count=std::min(campaign_quest_batch_size,m.quests.queue.size());
            for(std::size_t i=0;i<count;++i) packet.quests.push_back(campaign.quests().at(m.quests.queue[i]));
            if(!send(peer,packet)) return;
            m.quests.pop(count);
        }
        for(unsigned batch=0;batch<12 && !m.agents.queue.empty();++batch) {
            Message packet{Kind::agent_batch,1};
            const auto count=std::min(campaign_batch_size,m.agents.queue.size());
            for(std::size_t i=0;i<count;++i) packet.agents.push_back(campaign.agents().at(m.agents.queue[i]));
            if(!send(peer,packet)) return;
            m.agents.pop(count);
        }
    }

    WorldMirror mirror;
    InventoryLedger inventory;
    InventoryMirror item_mirror;
    ContentsMirror contents;
    NativeItemMirror native_items;
    std::map<std::uint64_t,std::array<std::int32_t,3>> item_positions;
    std::map<std::uint64_t,std::array<std::int32_t,3>> container_positions;
    std::uint32_t local_transfer=0;
    Clock::time_point last_transfer{};
    Clock::time_point started;
    static bool within_interaction_radius(const Pose& a,const std::array<std::int32_t,3>& b) {
        double d2=0; for(unsigned k=0;k<3;++k) { double d=double(a.position[k])-b[k]; d2+=d*d; }
        return valid_pose(a) && a.health && d2<=90000.0;
    }
    bool transfer(std::uint64_t sender,const Pose& pose,const ItemTransfer& t) {
        if(!valid_pose(pose) || !pose.health) return false;
        auto item=inventory.get(t.item); if(!item) return false;
        auto accessible_container=[&](std::uint64_t id) {
            auto pos=container_positions.find(id); auto state=world.snapshot(id);
            return pos!=container_positions.end() && state && state->state.kind==ObjectKind::container
                && state->state.open && !state->state.locked && within_interaction_radius(pose,pos->second);
        };
        bool access=false;
        if(item->owner.kind==OwnerKind::ground) {
            auto pos=item_positions.find(t.item); access=pos!=item_positions.end() && within_interaction_radius(pose,pos->second);
        } else if(item->owner.kind==OwnerKind::container) access=accessible_container(item->owner.id);
        else if(item->owner.id==sender) {
            if(t.destination.kind==OwnerKind::ground) access=true;
            else if(t.destination.kind==OwnerKind::container) access=accessible_container(t.destination.id);
            else if(t.destination.id==self) access=sent_ready && Clock::now()-last_publish<=std::chrono::seconds(2) && within_interaction_radius(local_pose,pose.position);
            else for(const auto& e:members) if(e.second.id==t.destination.id && e.second.ready &&
                Clock::now()-e.second.last<=std::chrono::seconds(2) && within_interaction_radius(e.second.pose,pose.position)) access=true;
        }
        if(!inventory.transfer(sender,t,access)) return false;
        if(t.destination.kind==OwnerKind::ground) item_positions[t.item]=pose.position;
        Message state{Kind::item_snapshot,1}; state.item=*inventory.get(t.item); broadcast(state); return true;
    }
    void release_items(const Member& member) {
        // A logical pickup/transfer requires a recent valid pose. If none was
        // ever accepted, do not invent a drop position.
        if(!member.sequence || !valid_pose(member.pose)) return;
        for(const auto& item:inventory.release_player(member.id)) {
            item_positions[item.item]=member.pose.position;
            Message state{Kind::item_snapshot,1}; state.item=item; broadcast(state);
        }
    }
    void broadcast(const Message& m, ENetPeer* except=nullptr) {
        const bool membership=m.kind==Kind::joined || m.kind==Kind::ready || m.kind==Kind::left;
        for(auto& entry:members)
            if(entry.first!=except && entry.second.id && (membership || entry.second.ready)) send(entry.first,m);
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
    p_->campaign=CampaignState(campaign_level_id(profile.adapter));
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
    p_->campaign=CampaignState(campaign_level_id(profile.adapter));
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
bool Endpoint::is_ready() const { return active() && p_->self && p_->sent_ready; }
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
    // Do not depend on the next game frame to put the pose on the wire.
    enet_host_flush(p_->host);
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
    if(kind==ObjectKind::container && requestable) p_->container_positions.emplace(id,pos);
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
bool Endpoint::register_item(const ItemState& item,const std::array<std::int32_t,3>& pos) {
    if(!active() || !p_->server || item.owner.kind!=OwnerKind::ground) return false;
    for(auto x:pos) if(x < -100000000 || x > 100000000) return false;
    if(!p_->inventory.add(item)) return false;
    p_->item_positions.emplace(item.item,pos);
    Message m{Kind::item_snapshot,1}; m.item=item; p_->broadcast(m); return true;
}
std::optional<ItemState> Endpoint::item_state(std::uint64_t id) const {
    return p_->server?p_->inventory.get(id):p_->item_mirror.get(id);
}
bool Endpoint::transfer_item(const ItemTransfer& t) {
    if(!active() || !p_->self || !p_->sent_ready || !valid_transfer(t) || t.sequence<=p_->local_transfer) return false;
    const auto now=Clock::now();
    if(now-p_->last_transfer<std::chrono::milliseconds(100)) return false;
    if(p_->server) {
        if(now-p_->last_publish>std::chrono::seconds(2) || !p_->transfer(p_->self,p_->local_pose,t)) return false;
    } else {
        Message m{Kind::item_transfer,p_->self}; m.transfer=t; if(!send(p_->remote,m)) return false;
    }
    p_->local_transfer=t.sequence; p_->last_transfer=now; return true;
}
bool Endpoint::observe_contents(std::uint64_t id,const std::vector<SectionCount>& sections) {
    if(!active() || !p_->server) return false;
    auto world=p_->world.snapshot(id);
    if(!world || world->state.kind!=ObjectKind::container || p_->container_positions.count(id)) return false;
    auto old=p_->contents.get(id);
    if(old && old->sections==sections) return true;
    if(old && old->revision==0xffffffffu) return false;
    ContentsSnapshot state{id,old?old->revision+1:1,sections};
    if(!p_->contents.apply(state)) return false;
    Message m{Kind::contents_snapshot,1}; m.contents=state; p_->broadcast(m); return true;
}
std::optional<ContentsSnapshot> Endpoint::container_contents(std::uint64_t id) const { return p_->contents.get(id); }
bool Endpoint::observe_native_item(const NativeItem& item) {
    if(!active() || !p_->server || !p_->native_items.apply(item)) return false;
    Message m{Kind::native_item,1}; m.native=item; p_->broadcast(m); return true;
}
std::optional<NativeItem> Endpoint::native_item(std::uint64_t id) const { return p_->native_items.get(id); }
std::vector<NativeItem> Endpoint::native_item_snapshots() const { return p_->native_items.snapshots(); }
bool Endpoint::observe_agent(const AgentState& state) {
    if(!p_->server || !is_ready() || !p_->campaign.observe(state)) return false;
    for(auto& e:p_->members) if(e.second.ready) e.second.agents.note(state.id);
    return true;
}
bool Endpoint::observe_quest(const QuestState& state) {
    if(!p_->server || !is_ready() || !p_->campaign.observe(state)) return false;
    for(auto& e:p_->members) if(e.second.ready) e.second.quests.note(state.id);
    return true;
}
std::vector<AgentState> Endpoint::agent_snapshots() const {
    std::vector<AgentState> rows; rows.reserve(p_->campaign.agents().size());
    for(const auto& e:p_->campaign.agents()) rows.push_back(e.second);
    return rows;
}
std::vector<QuestState> Endpoint::quest_snapshots() const {
    std::vector<QuestState> rows; rows.reserve(p_->campaign.quests().size());
    for(const auto& e:p_->campaign.quests()) rows.push_back(e.second);
    return rows;
}
std::vector<Message> Endpoint::poll() {
    std::vector<Message> out;
    if(!active()) return out;
    ENetEvent e{};
    auto reject=[&](ENetPeer* peer,bool v11=false) {
        auto it=p_->members.find(peer);
        if(it!=p_->members.end() && it->second.id) {
            auto member=it->second; auto id=member.id; p_->session->leave(id); p_->members.erase(it);
            p_->release_items(member);
            Message m{Kind::left,id}; p_->broadcast(m); out.push_back(m);
        } else if(it!=p_->members.end()) p_->members.erase(it);
        auto refusal=encode({Kind::reject,1});
        if(v11) refusal[2]=11; // fixed v11/v12 refusal layout
        send_bytes(peer,refusal); enet_peer_disconnect_later(peer,0);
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
                auto member=it->second; auto id=member.id; p_->members.erase(it);
                if(id) { p_->release_items(member); p_->session->leave(id); Message m{Kind::left,id}; p_->broadcast(m); out.push_back(m); }
            }
        } else if(e.type==ENET_EVENT_TYPE_RECEIVE) {
            std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> packet(e.packet,&enet_packet_destroy);
            auto m=e.channelID==0 && packet?decode(packet->data,packet->dataLength):std::nullopt;
            if(!p_->server) {
                if(!m && !p_->self && packet && e.channelID==0 && legacy_refusal(*packet)) {
                    out.push_back({Kind::reject,1}); close(); return out;
                }
                if(!m || m->kind==Kind::hello || m->kind==Kind::interact || m->kind==Kind::item_transfer || (m->kind==Kind::welcome && p_->self)
                    || (!p_->self && m->kind!=Kind::welcome && m->kind!=Kind::reject)) { close(); return out; }
                if(m->kind==Kind::welcome) p_->self=m->id;
                if(m->kind==Kind::agent_batch || m->kind==Kind::quest_batch) {
                    if(!p_->sent_ready) continue;
                    // Keep the accepted event view and the inspectable mirror in agreement.
                    if(m->kind==Kind::agent_batch) {
                        auto& rows=m->agents;
                        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const AgentState& s){return !p_->campaign.apply(s);}),rows.end());
                        if(rows.empty()) continue;
                    } else {
                        auto& rows=m->quests;
                        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const QuestState& s){return !p_->campaign.apply(s);}),rows.end());
                        if(rows.empty()) continue;
                    }
                }
                if(m->kind==Kind::world_snapshot && !p_->mirror.apply(m->world)) continue;
                if(m->kind==Kind::item_snapshot && !p_->item_mirror.apply(m->item)) continue;
                if(m->kind==Kind::contents_snapshot && !p_->contents.apply(m->contents)) continue;
                if(m->kind==Kind::native_item && !p_->native_items.apply(m->native)) continue;
                out.push_back(*m);
                if(m->kind==Kind::reject) { close(); return out; }
                continue;
            }
            auto it=p_->members.find(e.peer);
            if(it==p_->members.end()) continue;
            if(!m) {
                const bool legacy=!it->second.id && packet && e.channelID==0 && v11_header(*packet,Kind::hello);
                reject(e.peer,legacy);continue;
            }
            auto& member=it->second;
            if(!member.id) {
                if(m->kind!=Kind::hello || p_->next==0 || p_->session->join(p_->next,m->profile)!=Admission::accepted) {
                    reject(e.peer); continue;
                }
                member.id=p_->next++; member.since=Clock::now();
                if(!send(e.peer,{Kind::welcome,member.id})) { reject(e.peer); continue; }
                send(e.peer,{Kind::joined,p_->self});
                if(p_->sent_ready) send(e.peer,{Kind::ready,p_->self});
                for(auto& other:p_->members) if(other.first!=e.peer && other.second.id) {
                    send(e.peer,{Kind::joined,other.second.id});
                    if(other.second.ready) send(e.peer,{Kind::ready,other.second.id});
                }
                Message joined{Kind::joined,member.id}; p_->broadcast(joined,e.peer); out.push_back(joined);
            } else if(m->kind==Kind::ready && m->id==member.id && !member.ready) {
                member.ready=true; p_->queue_campaign(member); p_->broadcast(*m); out.push_back(*m);
                const auto now=Clock::now();
                if(p_->sent_ready && p_->local_sequence && now-p_->last_publish<=std::chrono::seconds(2)) {
                    Message state{Kind::pose,1}; state.pose=p_->local_pose; send(e.peer,state);
                }
                for(const auto& other:p_->members) {
                    if(other.first!=e.peer && other.second.ready && other.second.sequence && now-other.second.last<=std::chrono::seconds(2)) {
                        Message state{Kind::pose,other.second.id}; state.pose=other.second.pose; send(e.peer,state);
                    }
                }
                for(const auto& snapshot:p_->world.snapshots()) {
                    Message state{Kind::world_snapshot,1}; state.world=snapshot; send(e.peer,state);
                }
                for(const auto& item:p_->inventory.snapshots()) {
                    Message state{Kind::item_snapshot,1}; state.item=item; send(e.peer,state);
                }
                for(const auto& contents:p_->contents.snapshots()) {
                    Message state{Kind::contents_snapshot,1}; state.contents=contents; send(e.peer,state);
                }
                for(const auto& item:p_->native_items.snapshots()) {
                    Message state{Kind::native_item,1}; state.native=item; send(e.peer,state);
                }
            } else if(m->kind==Kind::pose && m->id==member.id && member.ready) {
                auto now=Clock::now();
                if(m->pose.sequence<=member.sequence) continue;
                // Arrival time is not the sender's frame clock. A slow host
                // can receive several valid, well-spaced updates in one poll.
                // Retain the newest position, including for game interactions
                // later in this batch; limit *relay* rate, not state acceptance.
                member.sequence=m->pose.sequence; member.last=now; member.pose=m->pose;
                member.pose_pending=true;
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
            } else if(m->kind==Kind::item_transfer && m->id==member.id && member.ready) {
                const auto now=Clock::now();
                const auto& t=m->transfer;
                if(t.sequence<=member.transfer_sequence) continue;
                member.transfer_sequence=t.sequence;
                if(now-member.last_transfer<std::chrono::milliseconds(100)) continue;
                member.last_transfer=now;
                if(member.sequence && now-member.last<=std::chrono::seconds(2)) p_->transfer(member.id,member.pose,t);
            } else { reject(e.peer); }
        }
    }
    if(p_->server) {
        const auto now=Clock::now();
        for(auto& entry:p_->members) {
            auto& member=entry.second;
            p_->flush_campaign(entry.first,member,now);
            if(!member.pose_pending) continue;
            if(now-member.last>std::chrono::seconds(2)) { member.pose_pending=false; continue; }
            if(now-member.last_pose_relay<std::chrono::milliseconds(40)) continue;
            Message newest{Kind::pose,member.id}; newest.pose=member.pose;
            p_->broadcast(newest,entry.first); out.push_back(newest);
            member.last_pose_relay=now; member.pose_pending=false;
        }
        std::vector<ENetPeer*> expired;
        for(auto& entry:p_->members)
            if(!entry.second.ready && Clock::now()-entry.second.since>std::chrono::seconds(5)) expired.push_back(entry.first);
        for(auto* peer:expired) reject(peer);
    } else if(!p_->self && Clock::now()-p_->started>std::chrono::seconds(5)) { close(); return out; }
    enet_host_flush(p_->host);
    return out;
}
}
