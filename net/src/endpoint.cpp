#include "oxrmp/endpoint.hpp"
#include "oxrmp/ranked_prefix.hpp"
#include "agent_dirty_queue.hpp"
#include "agent_repair_schedule.hpp"
#include "agent_motion_pending.hpp"
#include "oxrmp/world_runtime.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/observer_journal.hpp"
#include "oxrmp/entity_probe_wire.hpp"
#include "oxrmp/companion_input_wire.hpp"
#include <cstring>
#include "oxrmp/party_profile.hpp"
#include <enet/enet.h>
#include "checkpoint_vpn.hpp"
#include "probe_reliable_budget.hpp"
#include "checkpoint_disposable_budget.hpp"
#include "checkpoint_read_schedule.hpp"
#include "probe_scene_schedule.hpp"
#include "oxrmp/motion_stream.hpp"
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
// Across distinct checkpoint listeners in this process, one actual
// authenticated stable member owns at most one still-live transfer link.
// Dead weak marks are reaped; unproved claims never reserve a member.
struct CheckpointReadClaim{personal::Binding member;lifetime::Mark link;};
std::mutex checkpoint_claim_mutex;
std::vector<CheckpointReadClaim> checkpoint_claims;
bool reserve_checkpoint_member(const personal::Binding& member,const lifetime::Mark& link){
    std::lock_guard<std::mutex> lock(checkpoint_claim_mutex);
    checkpoint_claims.erase(std::remove_if(checkpoint_claims.begin(),checkpoint_claims.end(),[](const auto& c){return !c.link.alive();}),checkpoint_claims.end());
    if(!link.alive()||checkpoint_claims.size()>=64)return false;
    for(const auto& old:checkpoint_claims)if(observer_action::same(old.member,member))return old.link.same(link);
    checkpoint_claims.push_back({member,link});return true;
}
bool acquire() {
    std::lock_guard<std::mutex> lock(library_mutex);
    if(!refs && enet_initialize()!=0) return false;
    ++refs; return true;
}
void release() {
    std::lock_guard<std::mutex> lock(library_mutex);
    if(--refs==0) enet_deinitialize();
}
bool send_bytes(ENetPeer* peer,const Bytes& b,unsigned channel=0) {
    if(!peer || b.empty() || channel>=peer->channelCount) return false;
    auto* p=enet_packet_create(b.data(),b.size(),channel?0:ENET_PACKET_FLAG_RELIABLE);
    if(!p) return false;
    if(enet_peer_send(peer,static_cast<enet_uint8>(channel),p)!=0) { enet_packet_destroy(p); return false; }
    return true;
}
void discard_dialogue_feed(std::vector<Message>& messages){
    messages.erase(std::remove_if(messages.begin(),messages.end(),[](const Message& row){
        return row.kind==Kind::dialogue_event||row.kind==Kind::dialogue_observation;
    }),messages.end());
}
bool send(ENetPeer* peer,const Message& m) { return send_bytes(peer,encode(m),wire_channel(m.kind)); }
// ENet ACKs out-of-order reliable commands, releasing reliableDataInTransit
// before the receiver can dispatch them. Bound the *sequence span* behind the
// oldest unresolved command, including rows ACKed out of order. Counting
// only sent bytes or unsent nodes can fill the receiver's 64 KiB waiting-data
// limit and prevent the very missing command from arriving.
enum class ReliableUse { mixed_gameplay, isolated_checkpoint_image, native_proof };
bool bulk_room(const ENetPeer* peer,std::size_t encoded,ReliableUse use=ReliableUse::mixed_gameplay) {
    if(!peer||!peer->channelCount||!peer->channels||peer->mtu<=64||!encoded)return false;
    const auto tail=peer->channels[0].outgoingReliableSequenceNumber;
    std::size_t span=0;
    const auto include=[&](const ENetList& list){
        for(auto at=enet_list_begin(&list);at!=enet_list_end(&list);at=enet_list_next(at)){
            const auto* c=reinterpret_cast<const ENetOutgoingCommand*>(at);
            if(c->command.header.channelID!=0||!(c->command.header.command&ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE))continue;
            span=std::max(span,std::size_t(std::uint16_t(tail-c->reliableSequenceNumber))+1);
        }
    };
    include(peer->sentReliableCommands);
    include(peer->outgoingSendReliableCommands);
    // During the authenticated image phase only, this dedicated peer cannot
    // receive gameplay/presentation. A larger window helps high-RTT guests
    // transfer a full save within the unchanged preflight deadline. Keep
    // 16 KiB of the 64 KiB receive budget free even in this isolated phase.
    // Small native receipt/heartbeat packets may use a bounded 8 KiB part
    // of the normal reserve. This does not bypass reliable ordering, grant
    // freshness, or any authentication. Mixed gameplay stays at 32 KiB.
    const std::size_t span_bytes=(use==ReliableUse::isolated_checkpoint_image?48u:
        use==ReliableUse::native_proof&&encoded<=512u?40u:32u)*1024u;
    const std::size_t limit=span_bytes/peer->mtu;
    const std::size_t payload=peer->mtu-64u; // conservative ENet command/header allowance
    const std::size_t commands=1+(encoded-1)/payload;
    return span<=limit&&commands<=limit-span;
}
bool send_bulk(ENetPeer* peer,const Message& m) {
    const auto bytes=encode(m);
    return wire_channel(m.kind)==0&&bulk_room(peer,bytes.size())&&send_bytes(peer,bytes);
}
// This server has no local CLevel or CActor. Only presentation messages
// and transport lifecycle are valid after ordinary Free Play admission.
bool relay_client_message(Kind kind) noexcept {
    switch(kind){
    case Kind::ready:case Kind::pose:case Kind::action:case Kind::identity_request:case Kind::dialogue_observation:return true;
    default:return false;
    }
}
bool legacy_header(const ENetPacket& p,Kind kind) {
    return p.dataLength>=4 && p.data[0]=='O' && p.data[1]=='X' && (p.data[2]>=11 && p.data[2]<wire_version) &&
           p.data[3]==static_cast<unsigned>(kind);
}
// Old peers can exchange only a handshake refusal, never session state.
bool legacy_refusal(const ENetPacket& p) {
    if(p.dataLength!=12 || !legacy_header(p,Kind::reject) || p.data[4]!=1) return false;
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
static bool checkpoint_local_ipv4(const char* address){
    // Native same-PC play has a single exact local endpoint, not 127/8 aliases.
    return local_ipv4(address)&&(std::strncmp(address,"127.",4)!=0||std::strcmp(address,"127.0.0.1")==0);
}
bool checkpoint_ipv4_candidate(const char* address){
    if(checkpoint_local_ipv4(address))return true;
    const auto value=checkpoint_vpn::canonical(address);
    return value&&checkpoint_vpn::provider(*value)!=checkpoint_vpn::Provider::none;
}
bool checkpoint_host_ipv4(const char* address){return checkpoint_local_ipv4(address)||bool(checkpoint_vpn::local(address));}
bool checkpoint_guest_ipv4(const char* address){return checkpoint_local_ipv4(address)||bool(checkpoint_vpn::peer(address));}
struct Endpoint::Impl {
    // Unique per-peer dirty queues. Replacing a moving entity does not append
    // another entry or move it past later entities; replay and live updates use
    // the same FIFO and fetch the newest revision at send time.
    struct Dirty {
        std::deque<std::uint64_t> queue;
        std::set<std::uint64_t> known;
        void note(std::uint64_t id) { if(known.insert(id).second) queue.push_back(id); }
        void erase(std::uint64_t id) {
            if(known.erase(id))queue.erase(std::remove(queue.begin(),queue.end(),id),queue.end());
        }
        void pop(std::size_t n) { while(n--){known.erase(queue.front());queue.pop_front();} }
    };
    #include "journal_sender.inc"
    #include "companion_input_types.inc"
    struct Member {
        lifetime::Owner resident_socket;
        std::optional<personal::Guid> cold_member; // local enrollment for this real connection only
        bool control_wanted=false;
        std::optional<BoundInput> input;
        std::optional<companion::Lease> previous_input;
        std::optional<BoundResidentInput> resident_input;
        std::optional<resident::ControlLease> previous_resident;
        JournalStream journal;
        std::pair<std::uint32_t,std::uint32_t> agent_roster_sent{};Clock::time_point agent_roster_next{};
        std::uint32_t ground_gate_sent=0;
        std::map<std::uint64_t,std::uint32_t> ground_sent;
        std::uint32_t rescue_dead_seen=0;Clock::time_point rescue_window{};unsigned rescue_count=0;
        std::optional<reserve::Counts> reserve_sent;
        std::uint32_t sky_revision=0;std::optional<PartyIdentity> desired_identity;Clock::time_point next_identity{};
        std::uint32_t last_report_sequence=0; unsigned report_count=0; Clock::time_point report_window{};
        std::uint32_t dialogue_sequence=0;
        Clock::time_point last_dialogue{},last_invite{};
        std::uint32_t invite_sequence=0;Clock::time_point sync_window{};unsigned sync_count=0;
        DialogueReply last_reply{};
        AgentRepairSchedule repairs;
        AgentDirtyQueue agents,movement; Dirty quests; Clock::time_point next_campaign{},next_motion{}; std::uint64_t id=0; bool ready=false; Clock::time_point since=Clock::now(); std::uint32_t sequence=0; Clock::time_point last{}, last_pose_relay{}; bool pose_pending=false; std::uint32_t action_sequence=0; Clock::time_point action_window{}; unsigned action_count=0; Pose pose{}; std::uint32_t interaction_sequence=0; Clock::time_point last_interaction{}; std::uint32_t transfer_sequence=0; Clock::time_point last_transfer{}; };
    ENetHost* host=nullptr;
    std::uint16_t native_control_port{}; // actual owner-only primary bind; zero for legacy paths
    ENetPeer* remote=nullptr;
    bool acquired=false, server=false, relay=false, sent_ready=false, travel_frozen=false;
    Profile profile{Game::custom,"","",1};
    std::unique_ptr<Session> session;
    std::unordered_map<ENetPeer*,Member> members;
    std::uint64_t next=2, self=0;
    std::uint32_t local_sequence=0, local_action=0;
    Clock::time_point last_publish{}, last_interaction{};
    Pose local_pose{};
    struct RescueHealth {std::uint32_t serial=0,alive=0,dead=0; bool watching=false,authorized=false,positive=false;RescueFrame key{}; } rescue_health;
    std::map<std::uint64_t,PartyIdentity> roster;
    std::optional<PartyIdentity> last_identity;
    std::optional<EnvironmentState> sky;Clock::time_point sky_at{};
    Clock::time_point next_identity{};
    void snapshot_identity(std::uint64_t who,const PartyIdentity& identity) {
        auto i=roster.find(who);if(i!=roster.end()&&i->second==identity)return;
        roster[who]=identity;Message msg{Kind::identity,who};msg.identity=identity;
        for(auto& row:members)if(row.second.ready)send(row.first,msg);
    }
    std::uint32_t local_interaction=0;
    CampaignState campaign{};
    JournalStore journal_host{};Clock::time_point journal_observed{};
    std::optional<reserve::Counts> reserve_view;
    JournalReceiver journal_guest{};
    std::optional<lifetime::Owner> admitted_journal_link; // normal campaign guest only
    void invalidate_journal(){
        journal_guest=JournalReceiver{};journal_host=JournalStore{};journal_observed={};native_quest_marker_source={};
        for(auto& row:members)row.second.journal=JournalStream{};
    }
    std::map<std::uint64_t,Clock::time_point> agent_observed;
    #include "movement_impl.inc"
    // Coalesce superseded lifetimes before a flush can look up an evicted
    // token. On the guest discard its path as well, even when no retirement
    // reached this peer (join/backpressure). Never transfer paths to a new ID.
    void discard_agent(std::uint64_t old) {
        agent_observed.erase(old);actor_base.erase(old);actor_emitted.erase(old);actor_tracks.erase(old);
        pending_actor_motion.erase(old);
        for(auto& row:members){
            row.second.agents.erase(old);row.second.repairs.erase(old);row.second.movement.erase(old);
        }
    }
    bool apply_agent_lifecycle(const AgentState& state) {
        const auto old=campaign.slot_token(state.id);
        if(!campaign.apply(state))return false;
        if(old && old!=state.id)discard_agent(old);
        // Metadata and lossy motion are different ENet channels. A matching
        // genuinely received motion may now be promoted without refreshing
        // its original presentation lifetime. Dead/retired rows revoke it.
        if(state.life==AgentLife::alive){
            if(auto sample=pending_actor_motion.take(state,Clock::now()))accept_motion(sample->motion,sample->received);
        }else pending_actor_motion.erase(state.id);
        return true;
    }
    struct PendingChoice {
        std::uint64_t peer; DialogueChoice choice; std::string label,npc_label;
        Clock::time_point expires; bool claimed=false;
    };
    struct PendingInvite { std::uint64_t peer; DialogueInvite target; Clock::time_point expires; };
    std::optional<PendingInvite> invitation{};
    std::uint32_t local_invite=0,awaiting_invite=0;
    DialogueOffer offer{};std::uint64_t offer_owner{};
    std::optional<PendingChoice> pending;
    bool dialogue_blocked=false;
    std::uint32_t local_dialogue_sequence=0,host_event_sequence=0;
    std::map<std::uint32_t,std::uint32_t> outstanding;
    std::map<std::uint64_t,std::uint32_t> last_event;
    std::vector<Message> local_feed;
    std::uint64_t level() const { return campaign_level_id(profile.adapter); }
    bool live_npc(std::uint64_t id) const {
        auto npc=campaign.agent(id);
        auto seen=agent_observed.find(id);
        return npc && seen!=agent_observed.end() && Clock::now()-seen->second<=std::chrono::seconds(2) &&
               npc->level==level() && npc->kind==AgentKind::stalker && npc->life==AgentLife::alive && npc->health>0;
    }
    DialogueResult proximity(const Member& m,std::uint64_t target,Clock::time_point now) const {
        const auto npc=campaign.agent(target);
        if(!m.ready || !m.sequence || !m.pose.health || now-m.last>std::chrono::seconds(2) ||
           !npc || !live_npc(target)) return DialogueResult::unavailable;
        double d2=0; for(unsigned i=0;i<3;++i) {
            const auto v=double(m.pose.position[i])-npc->position[i];d2+=v*v;
        }
        return d2<=400.0*400.0 ? DialogueResult::accepted : DialogueResult::too_far;
    }
    DialogueResult check_choice(const Member& m,const DialogueChoice& c,Clock::time_point now) const {
        if(offer_owner&&m.id!=offer_owner)return DialogueResult::unavailable;
        if(dialogue_blocked || !dialogue_option(offer,c) || c.level!=level()) return DialogueResult::stale;
        return proximity(m,c.npc,now);
    }
    DialogueResult check_invite(const Member& m,const DialogueInvite& v,Clock::time_point now) const {
        if(dialogue_blocked || v.level!=level() ||
            (party_profile::is_campaign(profile) && v.generation!=offer.generation))return DialogueResult::stale;
        if(offer.npc || pending) return DialogueResult::busy;
        const auto npc=campaign.agent(v.npc);
        if(!npc || npc->story==UINT32_MAX || npc->hostile_to_host) return DialogueResult::unavailable;
        return proximity(m,v.npc,now);
    }
    auto member_by_id(std::uint64_t id) {
        return std::find_if(members.begin(),members.end(),[&](const auto& entry){return entry.second.id==id;});
    }

    companion::HostBook companion_book;
    bool companion_live_link(std::uint64_t id) {
        auto row=member_by_id(id);
        return row!=members.end()&&row->second.ready&&row->first&&row->first->state==ENET_PEER_STATE_CONNECTED;
    }
    void reply_to(ENetPeer* peer,Member& m,const DialogueChoice& c,DialogueResult why) {
        Message result{Kind::dialogue_reply,m.id}; result.reply={c.sequence,c.generation,why};
        if(c.sequence==m.dialogue_sequence) m.last_reply=result.reply;
        send(peer,result);
    }
    void cancel_choice(DialogueResult reason) {
        if(!pending) return;
        auto it=member_by_id(pending->peer);
        if(it!=members.end())reply_to(it->first,it->second,pending->choice,reason);
        pending.reset();
    }
    DialogueOffer offer_for(std::uint64_t member)const{
        if(!offer_owner||offer_owner==member)return offer;
        return DialogueOffer{offer.generation,offer.level,0,0,{},{}};
    }
    void publish_offer(){
        for(auto& row:members)if(row.second.ready){Message msg{Kind::dialogue_offer,1};msg.offer=offer_for(row.second.id);send(row.first,msg);}
    }
    void close_offer(bool force=false) {
        if(!offer.npc && !force)return;
        const auto gen=offer.generation;offer=DialogueOffer{};offer_owner=0;
        offer.generation=gen==UINT32_MAX?gen:gen+1;offer.level=level();
        publish_offer();
    }
    void committed(std::uint64_t speaker,const DialogueChoice& c,std::uint64_t task,
                   const std::string& label,const std::string& name,const TaskCard& card) {
        Message event{Kind::dialogue_event,1};event.event={speaker,c,task,label,name,card};
        broadcast(event);
        if(local_feed.size()==32) local_feed.erase(local_feed.begin());
        local_feed.push_back(std::move(event));
    }

    WorldRuntime world;
    #include "journal_flush.inc"
#include "dialogue_observation_impl.inc"
    void queue_campaign(Member& m) const {
        for(const auto& e:campaign.agents()){m.agents.note(e.first);if(e.second.life==AgentLife::alive)m.movement.note(e.first);}
        for(const auto& e:campaign.quests()) m.quests.note(e.first);
    }
    void flush_campaign(ENetPeer* peer,Member& m,Clock::time_point now) {
        if(!m.ready || (m.agents.empty() && m.quests.queue.empty()) || now<m.next_campaign) return;
        // Retain latest snapshots locally rather than appending unbounded ENet
        // buffers for a slow receiver. Peer removal drops the pending backlog.
        if(peer->reliableDataInTransit>=32*1024 || enet_list_size(&peer->outgoingSendReliableCommands)>=64) return;
        for(unsigned batch=0;batch<4 && !m.quests.queue.empty();++batch) {
            Message packet{Kind::quest_batch,1};
            const auto count=std::min(campaign_quest_batch_size,m.quests.queue.size());
            for(std::size_t i=0;i<count;++i) packet.quests.push_back(campaign.quests().at(m.quests.queue[i]));
            if(!send_bulk(peer,packet)) return;
            m.next_campaign=now+std::chrono::milliseconds(200);
            m.quests.pop(count);
        }
        for(unsigned batch=0;batch<12 && !m.agents.empty();++batch) {
            Message packet{Kind::agent_batch,1};
            const auto count=std::min(campaign_batch_size,m.agents.size());
            for(std::size_t i=0;i<count;++i) packet.agents.push_back(campaign.agents().at(m.agents[i]));
            if(!send_bulk(peer,packet)) return;
            m.next_campaign=now+std::chrono::milliseconds(200);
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
    void release_items(std::uint64_t id,std::uint32_t sequence,const Pose& pose) {
        // A logical pickup/transfer requires a recent valid pose. If none was
        // ever accepted, do not invent a drop position.
        if(!sequence || !valid_pose(pose)) return;
        for(const auto& item:inventory.release_player(id)) {
            item_positions[item.item]=pose.position;
            Message state{Kind::item_snapshot,1}; state.item=item; broadcast(state);
        }
    }
    void broadcast(const Message& m, ENetPeer* except=nullptr) {
        const bool membership=m.kind==Kind::joined || m.kind==Kind::ready || m.kind==Kind::left;
        for(auto& entry:members)
            if(entry.first!=except && entry.second.id && (membership || entry.second.ready)) send(entry.first,m);
    }
    #include "ground_impl.inc"
    #include "agent_roster_impl.inc"
    #include "dropin_impl.inc"
    #include "checkpoint_transfer_impl.inc"
    #include "companion_input_impl.inc"
    #include "handoff_impl.inc"
};
#include "ground_endpoint.inc"
#include "dropin_endpoint.inc"
#include "checkpoint_transfer_endpoint.inc"
#include "checkpoint_native_motion_endpoint.inc"
#include "checkpoint_native_scene_endpoint.inc"
#include "checkpoint_native_scene_detail_endpoint.inc"
#include "checkpoint_native_scene_death_endpoint.inc"
#include "checkpoint_native_party_endpoint.inc"
#include "checkpoint_native_inventory_endpoint.inc"
#include "checkpoint_native_bag_endpoint.inc"
#include "checkpoint_native_gift_endpoint.inc"
#include "checkpoint_native_dialogue_endpoint.inc"
#include "checkpoint_native_journal_endpoint.inc"
#include "checkpoint_native_markers_endpoint.inc"
#include "checkpoint_dialogue_watch_endpoint.inc"
#include "checkpoint_native_load_vote_endpoint.inc"
#include "checkpoint_native_sleep_endpoint.inc"
#include "checkpoint_native_weather_endpoint.inc"
#include "checkpoint_native_artifacts_endpoint.inc"
#include "checkpoint_native_pending_endpoint.inc"
#include "checkpoint_native_role_endpoint.inc"
#include "checkpoint_native_context_endpoint.inc"
#include "checkpoint_native_late_first_endpoint.inc"
#include "companion_endpoint.inc"
#include "companion_input_endpoint.inc"
#include "agent_roster_endpoint.inc"
#include "handoff_endpoint.inc"
#include "rescue_endpoint.inc"
bool Endpoint::freeze_travel(const std::vector<std::uint64_t>& expected) {
    if(!p_->server || !is_ready() || !party_profile::is_campaign(p_->profile) ||
       p_->travel_frozen || p_->members.size()!=expected.size()) return false;
    auto ids=expected;std::sort(ids.begin(),ids.end());
    if(ids!=sync_members()) return false;
    p_->travel_frozen=true;p_->invalidate_probe();for(auto& x:p_->members)p_->retire_input(x.first,x.second);return true;
}
void Endpoint::thaw_travel() {p_->travel_frozen=false;}
std::vector<std::uint64_t> Endpoint::sync_members() const {
    std::vector<std::uint64_t> ids;if(!p_->server || !is_ready())return ids;
    for(const auto& e:p_->members)if(e.second.ready)ids.push_back(e.second.id);
    std::sort(ids.begin(),ids.end());return ids;
}
bool Endpoint::sync_send(std::uint64_t recipient,const SyncFrame& f) {
    if(!is_ready() || f.level!=p_->level() || !sync_valid(p_->server,id(),f))return false;
    Message msg{p_->server?Kind::sync_command:Kind::sync_reply,id()};msg.sync=f;
    ENetPeer* dest=p_->remote;
    if(p_->server){auto e=p_->member_by_id(recipient);if(e==p_->members.end() || !e->second.ready)return false;dest=e->first;}
    else if(recipient!=1)return false;
    if(!send(dest,msg))return false;
    enet_host_flush(p_->host);return true;
}
Endpoint::Endpoint():p_(std::make_unique<Impl>()) {}
Endpoint::~Endpoint() { release_transport(); }
void Endpoint::release_transport() noexcept {
    p_->checkpoint_stop_attached(); // secondary never outlives the actual game Endpoint
    if(p_->host) {
        if(p_->remote) enet_peer_disconnect_now(p_->remote,0);
        for(auto& e:p_->members) enet_peer_disconnect_now(e.first,0);
        for(auto& e:p_->probes) enet_peer_disconnect_now(e.first,0);
        for(auto& e:p_->checkpoint_peers) enet_peer_disconnect_now(e.first,0);
        p_->checkpoint_peers.clear();p_->checkpoint_link.reset();p_->checkpoint_live.reset();
        enet_host_destroy(p_->host);
        p_->host=nullptr;
        p_->remote=nullptr;
    }
    if(p_->acquired){release();p_->acquired=false;}
}
void Endpoint::close() {
    // Build the new, fully initialized state before retiring the exact old
    // connection. Destruction itself does not allocate a replacement.
    auto fresh=std::make_unique<Impl>();
    release_transport();
    p_=std::move(fresh);
}
bool Endpoint::listen(std::uint16_t port,const Profile& profile,const char* ip) {
    return listen_impl(port,profile,ip,false);
}
bool Endpoint::listen_native_menu_control(std::uint16_t public_port,const Profile& profile){
    if(!public_port||active()||!bootstrap::campaign_profile(profile)||profile.game!=Game::call_of_pripyat)return false;
    // Do not guess or reserve a neighbouring port. The OS assigns the
    // internal port; reject the configured public port even if it is free.
    for(unsigned attempt=0;attempt<8;++attempt){
        if(!listen_impl(0,profile,"127.0.0.1",false,wire_channels,false,true))return false;
        if(native_menu_control_port()!=public_port)return true;
        close();
    }
    return false;
}
std::uint16_t Endpoint::native_menu_control_port()const noexcept{
    return active()&&p_->server?p_->native_control_port:0;
}
bool Endpoint::listen_freeplay_relay(std::uint16_t port,const Profile& profile){
    const std::string_view adapter=profile.adapter;
    if(profile.game!=Game::call_of_pripyat||profile.protocol!=wire_version||adapter.substr(0,11)!="openxray16:"||
       !party_profile::label_ok(adapter.substr(11))||party_profile::reserved(profile.manifest)||!party_profile::label_ok(profile.manifest))return false;
    return listen_impl(port,profile,"127.0.0.1",true);
}
bool Endpoint::relay_listening() const noexcept{return active()&&p_->server&&p_->relay;}
std::size_t Endpoint::relay_peer_count() const noexcept{
    if(!relay_listening())return 0;
    return static_cast<std::size_t>(std::count_if(p_->members.begin(),p_->members.end(),[](const auto& member){
        return member.second.id>1&&member.second.ready&&member.first->state==ENET_PEER_STATE_CONNECTED;
    }));
}
bool Endpoint::listen_impl(std::uint16_t port,const Profile& profile,const char* ip,bool relay,unsigned channels,bool checkpoint,bool native_control) {
    const auto vpn=checkpoint&&!local_ipv4(ip)?checkpoint_vpn::local(ip):std::optional<checkpoint_vpn::Binding>{};
    if(active() || (!port&&!native_control) || (!local_ipv4(ip)&&!vpn) || (relay&&std::strcmp(ip,"127.0.0.1")) ||
       (native_control&&(port||relay||checkpoint||std::strcmp(ip,"127.0.0.1")||!bootstrap::campaign_profile(profile))) ||
       encode({Kind::hello,0,profile}).empty()) return false;
    if(!acquire()) return false;
    p_->acquired=true;
    p_->campaign=CampaignState(campaign_level_id(profile.adapter));
    ENetAddress address{};
    address.port=port;
    if(enet_address_set_host_ip(&address,ip)!=0) { close(); return false; }
    p_->host=enet_host_create(&address,relay?8:7,channels,0,0);
    if(!p_->host||(vpn&&!checkpoint_vpn::bind(p_->host,*vpn))) { close(); return false; }
    if(native_control){
        ENetAddress bound{};
        if(enet_socket_get_address(p_->host->socket,&bound)!=0||bound.host!=address.host||!bound.port||
           p_->host->address.host!=bound.host||p_->host->address.port!=bound.port){close();return false;}
        p_->native_control_port=bound.port;
    }
    p_->checkpoint_vpn_scope=vpn;
    p_->host->maximumPacketSize=max_offer_packet;
    p_->host->maximumWaitingData=64*1024;
    p_->local_control_address=std::strcmp(ip,"127.0.0.1")==0;
    p_->server=true;p_->relay=relay;p_->profile=profile;p_->session=std::make_unique<Session>(profile,8);
    // Keep ID 1 reserved for the established wire's host/control sentinel.
    // Unlike a listen host, this relay never joins or readies that ID.
    if(!relay){p_->self=1;p_->session->join(1,profile);}
    return true;
}
bool Endpoint::connect(std::uint16_t port,const Profile& profile,const char* ip) {
    if(!connect_with_data(port,profile,ip,0))return false;
    if(party_profile::is_campaign(profile)){
        try{p_->admitted_journal_link.emplace();}catch(...){close();return false;}
    }
    return true;
}
bool Endpoint::connect_with_data(std::uint16_t port,const Profile& profile,const char* ip,std::uint32_t connect_data,unsigned channels,bool checkpoint) {
    const auto vpn=checkpoint&&!local_ipv4(ip)?checkpoint_vpn::peer(ip):std::optional<checkpoint_vpn::Binding>{};
    if(active() || !port || (!local_ipv4(ip)&&!vpn) || encode({Kind::hello,0,profile}).empty()) return false;
    if(!acquire()) return false;
    p_->acquired=true;
    p_->campaign=CampaignState(campaign_level_id(profile.adapter));
    ENetAddress address{};
    address.port=port;
    if(enet_address_set_host_ip(&address,ip)!=0) { close(); return false; }
    ENetAddress local{};
    if(vpn)local.host=ENET_HOST_TO_NET_32(vpn->local); // explicit source, ephemeral port
    p_->host=enet_host_create(vpn?&local:nullptr,1,channels,0,0);
    if(!p_->host||(vpn&&(!checkpoint_vpn::bind(p_->host,*vpn)||!checkpoint_vpn::peer_allowed(*vpn,address.host)))) { close(); return false; }
    p_->checkpoint_vpn_scope=vpn;
    p_->host->maximumPacketSize=max_offer_packet;
    p_->host->maximumWaitingData=64*1024;
    p_->remote=enet_host_connect(p_->host,&address,channels,connect_data);
    if(!p_->remote) { close(); return false; }
    p_->local_control_address=std::strcmp(ip,"127.0.0.1")==0;
    p_->profile=profile; p_->started=Clock::now();
    return true;
}
bool Endpoint::observe_journal(JournalBook book) {
    if(!p_->server || !is_ready())return false;
    p_->native_quest_marker_source={}; // fresh marker capture must accompany the exact canonical edition
    const bool party=party_profile::is_campaign(p_->profile);
    const auto epoch=party?ground_generation():0u;
    if(party&&!epoch)return false;
    const auto previous=p_->journal_host.book();
    const bool unchanged=previous&&!book.revision&&!book.epoch&&previous->epoch==epoch&&
        previous->omitted==book.omitted&&previous->rows==book.rows;
    const bool changed=p_->journal_host.observe(std::move(book),epoch);
    p_->journal_observed=changed||unchanged?Clock::now():Clock::time_point{};
    return changed;
}
void Endpoint::invalidate_journal_observation() noexcept {
    if(p_->server&&party_profile::is_campaign(p_->profile)){p_->journal_observed={};p_->native_quest_marker_source={};}
}
JournalPtr Endpoint::journal()const {
    if(!is_ready() || (party_profile::is_campaign(p_->profile)&&!ground_generation()))return {};
    return p_->server?p_->journal_host.book():p_->journal_guest.book();
}
JournalPtr Endpoint::campaign_quest_baseline(const Profile& expected,std::uint32_t epoch)const {
    // Exact world GUIDs and adapter/level were checked by Session on this connection.
    // Never use a previous edition, truncated native capture or New Game's local task list for admission.
    if(!epoch || ground_generation()!=epoch || expected.game!=p_->profile.game ||
       expected.protocol!=p_->profile.protocol || expected.adapter!=p_->profile.adapter ||
       expected.manifest!=p_->profile.manifest)return {};
    if(p_->server&&(p_->journal_observed==Clock::time_point{}||Clock::now()-p_->journal_observed>=Impl::probe_ttl))return {};
    const auto b=p_->server?p_->journal_host.book():p_->journal_guest.complete_book();
    return b && b->epoch==epoch && !b->omitted?b:JournalPtr{};
}
lifetime::Mark Endpoint::admitted_journal_socket(const Profile& expected,std::uint32_t epoch)const noexcept{
    if(p_->server||p_->dropin||!p_->admitted_journal_link||!p_->remote||p_->remote->state!=ENET_PEER_STATE_CONNECTED||
       !epoch||ground_generation()!=epoch||id()<=1||!p_->roster.count(id())||!p_->roster.count(1)||
       expected.game!=p_->profile.game||expected.protocol!=p_->profile.protocol||expected.adapter!=p_->profile.adapter||
       expected.manifest!=p_->profile.manifest||!p_->remote->lastReceiveTime||
       enet_uint32(enet_time_get()-p_->remote->lastReceiveTime)>=Impl::probe_ttl.count())return {};
    return p_->admitted_journal_link->mark();
}
std::map<std::uint64_t,PartyIdentity> Endpoint::identities()const{return is_ready()?p_->roster:std::map<std::uint64_t,PartyIdentity>{};}
bool Endpoint::observe_reserve(reserve::Counts value){
    if(!p_->server||!is_ready()||!party_profile::is_campaign(p_->profile)||!reserve::valid(value))return false;
    p_->reserve_view=value;return true;
}
std::optional<reserve::Counts> Endpoint::party_reserve()const{
    return is_ready()&&party_profile::is_campaign(p_->profile)?p_->reserve_view:std::nullopt;
}
bool Endpoint::set_identity(const PartyIdentity& value){
 if(!is_ready()||!valid_party_identity(value))return false;
 if(p_->last_identity&&*p_->last_identity==value)return true;
 const auto now=Clock::now();if(now<p_->next_identity)return false;
 if(p_->server)p_->snapshot_identity(id(),value);
 else {Message msg{Kind::identity_request,id()};msg.identity=value;if(!send(p_->remote,msg))return false;}
 p_->last_identity=value;p_->next_identity=now+std::chrono::seconds(1);return true;
}
std::optional<EnvironmentState> Endpoint::environment()const {
 if(!is_ready()||!p_->sky||Clock::now()-p_->sky_at>std::chrono::milliseconds(environment_ttl))return {};
 return p_->sky;
}
bool Endpoint::observe_environment(const EnvironmentState& v,const remote_live_weather::HostExtras& extra){
 if(!is_ready()||!p_->server||v.level!=p_->level()||!valid_environment(v))return false;
 const auto now=Clock::now();
 if(p_->sky && (v.revision<=p_->sky->revision||now-p_->sky_at<std::chrono::milliseconds(200)))return false;
 // One replaceable unsent observation per peer. Never append a backlog of
 // weather clocks behind a stalled connection's reliable control queue.
 p_->sky=v;p_->sky_at=now;
 p_->publish_checkpoint_native_weather(v,now,extra);
 return true;
}
LinkStats Endpoint::link_stats()const{
 LinkStats s;if(!is_ready()&&!relay_listening())return s;
 auto scan=[&](ENetPeer* peer){if(!peer||peer->state!=ENET_PEER_STATE_CONNECTED||!peer->lastReceiveTime)return;
  s.available=true;s.rtt_ms=(std::max)(s.rtt_ms,peer->roundTripTime);s.jitter_ms=(std::max)(s.jitter_ms,peer->roundTripTimeVariance);};
 if(p_->server){for(const auto& row:p_->members)if(row.second.ready)scan(row.first);}else scan(p_->remote);
 return s;
}
bool Endpoint::active() const { return p_->host!=nullptr; }
#include "dialogue_observation_endpoint.inc"
bool Endpoint::is_ready() const { return active() && p_->self && p_->sent_ready; }
std::uint64_t Endpoint::id() const { return p_->self; }
bool Endpoint::ready() {
    if(!active() || !p_->self || p_->sent_ready || (p_->dropin&&!p_->server)) return false;
    if(p_->server) { p_->ground_generation=p_->ground_blocked?2u:1u;p_->sent_ready=true; p_->roster.emplace(id(),PartyIdentity{});p_->broadcast({Kind::ready,p_->self}); return true; }
    p_->sent_ready=send(p_->remote,{Kind::ready,p_->self});
    return p_->sent_ready;
}
bool Endpoint::publish(const Pose& pose) {
    if(!active() || !p_->self || !p_->sent_ready || !valid_pose(pose) || pose.sequence<=p_->local_sequence) return false;
    const auto now=Clock::now();
    rescue_observe_health(pose.health);
    if(now-p_->last_publish<std::chrono::milliseconds(45)) return false;
    Message m{Kind::pose,p_->self}; m.pose=pose;m.pose.capture_ms=Impl::capture_ms(now);
    if(p_->server) p_->broadcast(m); else if(!send(p_->remote,m)) return false;
    p_->local_sequence=pose.sequence; p_->last_publish=now; p_->local_pose=m.pose;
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
    if(!active() || !p_->server || p_->relay || !p_->world.add(id,kind,pos,open,locked,requestable)) return false;
    if(kind==ObjectKind::container && requestable) p_->container_positions.emplace(id,pos);
    Message m{Kind::world_snapshot,1}; m.world=*p_->world.snapshot(id); p_->broadcast(m); return true;
}
bool Endpoint::observe_world_object(std::uint64_t id,bool open,bool locked) {
    if(!active() || !p_->server || p_->relay) return false;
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
    if(!active() || !p_->server || p_->relay || item.owner.kind!=OwnerKind::ground) return false;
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
    if(!active() || !p_->server || p_->relay) return false;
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
    if(!active() || !p_->server || p_->relay || !p_->native_items.apply(item)) return false;
    Message m{Kind::native_item,1}; m.native=item; p_->broadcast(m); return true;
}
std::optional<NativeItem> Endpoint::native_item(std::uint64_t id) const { return p_->native_items.get(id); }
std::vector<NativeItem> Endpoint::native_item_snapshots() const { return p_->native_items.snapshots(); }
bool Endpoint::observe_agent(const AgentState& state) {
    if(!p_->server || !is_ready() || state.revision) return false;
    const auto prior=p_->campaign.slot_token(state.id);
    const auto old=p_->campaign.agent(state.id);
    const auto now=Clock::now();
    if(!p_->campaign.observe(state)){
        if(old && Impl::same_metadata(*old,state) && old->position==state.position && old->yaw==state.yaw)p_->mark_motion(*old,false,false,now);
        return false;
    }
    if(prior && prior!=state.id)p_->discard_agent(prior);
    p_->mark_motion(*p_->campaign.agent(state.id),!old || !Impl::same_metadata(*old,state),true,now);
    return true;
}
bool Endpoint::observe_quest(const QuestState& state) {
    // An unversioned compact observation cannot describe a same-level rewind.
    // Shared Campaign uses the epoch-bound host journal instead.
    if(!p_->server || !is_ready() || party_profile::is_campaign(p_->profile) || !p_->campaign.observe(state)) return false;
    for(auto& e:p_->members) if(e.second.ready) e.second.quests.note(state.id);
    return true;
}
std::vector<AgentState> Endpoint::agent_snapshots() const {
    std::vector<AgentState> rows; rows.reserve(p_->campaign.agents().size());
    for(const auto& e:p_->campaign.agents()) rows.push_back(e.second);
    return rows;
}
std::vector<AgentState> Endpoint::agent_presentations() const {
    std::vector<AgentState> out;const auto now=Clock::now();
    for(const auto& e:p_->campaign.agents()){
        auto a=e.second;if(a.life!=AgentLife::alive)continue;
        if(p_->server){auto seen=p_->agent_observed.find(a.id);if(seen==p_->agent_observed.end() || now-seen->second>std::chrono::seconds(2))continue;}
        else{auto it=p_->actor_tracks.find(a.id);if(it==p_->actor_tracks.end())continue;
            const auto& track=it->second;const auto at=Impl::seconds(now);
            const auto point=track.path.sample(at,Impl::npc_render_delay_s);if(!point)continue;
            // Keep the stream's visibility/expiry rules; a repair cannot create
            // or revive an actor. If the motion channel stalled, the accepted
            // reliable row already contains a more recent position and yaw.
            if(!track.use_repair(a.revision,at)){
                for(unsigned i=0;i<3;++i)a.position[i]=std::int32_t(std::lround(point->p[i]*100.));
                a.yaw=std::int16_t(std::lround(point->yaw*18000./pi));
            }
        }
        out.push_back(std::move(a));
    }
    return out;
}
std::vector<QuestState> Endpoint::quest_snapshots() const {
    if(party_profile::is_campaign(p_->profile))return {}; // Free Play compact telemetry only
    std::vector<QuestState> rows; rows.reserve(p_->campaign.quests().size());
    for(const auto& e:p_->campaign.quests()) rows.push_back(e.second);
    return rows;
}
// Only owning gameplay code can raise the fence. Never execute an action while
// discarding a lease. Rotate even an empty offer so in-flight invites are stale.
void Endpoint::dialogue_barrier(bool blocked,bool passive_seal) {
    if(!party_profile::is_campaign(p_->profile))return;
    // Taking an ordinary snapshot freezes quest/ownership actions but does
    // not replace the game world. A transition directly from sealing to
    // death/recovery MUST rotate the loot gate, even though dialogue never
    // reopened between those phases. Unknown callers default to destructive.
    const bool reset_ground=blocked && !passive_seal;
    if(p_->ground_blocked!=reset_ground){
        p_->ground_blocked=reset_ground;
        if(reset_ground){discard_dialogue_feed(p_->local_feed);p_->invalidate_probe();p_->guest_permit.reset();p_->guest_feedback.reset();for(auto& x:p_->members)p_->retire_input(x.first,x.second);}
        if(p_->server || reset_ground)p_->invalidate_journal();
        if(p_->server && p_->sent_ready){
            // Odd generations are open, even are sealed. Exhaustion stays sealed.
            if(p_->ground_generation<UINT32_MAX-1)++p_->ground_generation;
            p_->ground_clear();
        }else if(!p_->server && reset_ground){
            // Local stock recovery can complete before the remote reliable
            // epoch arrives. Never reopen the pre-load odd generation. A
            // genuinely newer host baseline may still be cached while loading.
            p_->guest_ground_floor=p_->ground_generation;
            p_->ground_clear();
        }
    }
    if(p_->dialogue_blocked==blocked)return;
    if(blocked)p_->checkpoint_stop_attached(); // an ordinary passive writer seal also retires readers of the old source
    p_->dialogue_blocked=blocked;
    if(p_->server){
        p_->invitation.reset();p_->cancel_choice(DialogueResult::stale);p_->close_offer(true);
    }else{
        p_->outstanding.clear();p_->awaiting_invite=0;
    }
}
void Endpoint::flush_world_fence(){
    if(!p_->server || !is_ready() || !p_->ground_blocked || (p_->ground_generation&1u) ||
       !p_->ground_generation || !party_profile::is_campaign(p_->profile))return;
    Message gate{Kind::ground_gate,1};gate.ground.level=p_->level();gate.ground.generation=p_->ground_generation;
    for(auto& row:p_->members){
        auto& m=row.second;
        if(m.ready && m.ground_gate_sent!=p_->ground_generation && send(row.first,gate))
            m.ground_gate_sent=p_->ground_generation;
    }
    enet_host_flush(p_->host);
}
bool Endpoint::set_dialogue_offer(const DialogueOffer& sample){return set_dialogue_offer(sample,0);}
std::uint64_t Endpoint::dialogue_offer_owner()const noexcept{return p_->server?p_->offer_owner:0;}
bool Endpoint::set_dialogue_offer(const DialogueOffer& sample,std::uint64_t recipient) {
    if(!p_->server || !is_ready() || sample.generation || p_->dialogue_blocked) return false;
    if(sample.options.empty()) {
        if((recipient&&recipient!=p_->offer_owner)||sample.npc || sample.dialogue || !sample.npc_label.empty() || (sample.level && sample.level!=p_->level()) || !p_->offer.npc) return false;
        if(p_->pending && !p_->pending->claimed) p_->cancel_choice(DialogueResult::stale);
        p_->close_offer();return true;
    }
    // A normal stock UI cannot take over a member-bound conversation and
    // an unrelated native owner cannot exchange the recipient mid-visit.
    if(p_->offer_owner&&p_->offer_owner!=recipient)return false;
    if(recipient){
        if(recipient<=1||!party_profile::is_campaign(p_->profile)||!p_->ground_open())return false;
        const auto member=p_->member_by_id(recipient);
        if(member==p_->members.end()||p_->proximity(member->second,sample.npc,Clock::now())!=DialogueResult::accepted)return false;
        if(p_->offer.npc&&!p_->offer_owner)return false;
    }
    if(!p_->live_npc(sample.npc) || sample.level!=p_->level() || p_->offer.generation>=UINT32_MAX-1) return false;
    auto next=sample;next.generation=p_->offer.generation+1;
    if(!valid_dialogue_offer(next)) return false;
    if(next.level==p_->offer.level && next.npc==p_->offer.npc && next.dialogue==p_->offer.dialogue &&
       next.npc_label==p_->offer.npc_label && next.options==p_->offer.options) return false;
    if(p_->pending && !p_->pending->claimed) p_->cancel_choice(DialogueResult::stale);
    p_->invitation.reset();
    p_->offer=std::move(next);p_->offer_owner=recipient;p_->publish_offer();return true;
}
DialogueOffer Endpoint::dialogue_offer() const { return p_->offer; }
bool Endpoint::request_dialogue(const DialogueChoice& c) {
    if(p_->server || p_->dialogue_blocked || !is_ready() || !valid_dialogue_choice(c) || c.sequence<=p_->local_dialogue_sequence ||
       p_->outstanding.size()>=4) return false;
    Message request{Kind::dialogue_request,id()};request.choice=c;
    if(!send(p_->remote,request)) return false;
    p_->local_dialogue_sequence=c.sequence;p_->outstanding[c.sequence]=c.generation;enet_host_flush(p_->host);return true;
}
bool Endpoint::invite_dialogue(std::uint64_t level,std::uint64_t npc) {
    if(p_->server || p_->dialogue_blocked || !is_ready() || !level || !npc || p_->awaiting_invite || p_->local_invite==UINT32_MAX) return false;
    Message msg{Kind::dialogue_invite,id()};msg.invite={p_->local_invite+1,level,npc,p_->offer.generation};
    if(!send(p_->remote,msg)) return false;
    p_->awaiting_invite=++p_->local_invite;enet_host_flush(p_->host);return true;
}
bool Endpoint::claim_dialogue_invite(std::uint64_t peer,std::uint32_t seq) {
    if(!p_->server || !p_->invitation || p_->invitation->peer!=peer || p_->invitation->target.sequence!=seq) return false;
    const auto invite=*p_->invitation;p_->invitation.reset();
    const auto it=p_->member_by_id(peer); const auto now=Clock::now();
    return now<=invite.expires && it!=p_->members.end() &&
        p_->check_invite(it->second,invite.target,now)==DialogueResult::accepted;
}
bool Endpoint::claim_dialogue(std::uint64_t peer,std::uint32_t seq) {
    auto& p=p_->pending;
    if(!p_->server || !p || p->peer!=peer || p->choice.sequence!=seq || p->claimed) return false;
    auto it=p_->member_by_id(peer); const auto now=Clock::now();
    if(it==p_->members.end() || now>p->expires) {p_->cancel_choice(DialogueResult::stale);return false;}
    const auto status=p_->check_choice(it->second,p->choice,now);
    if(status!=DialogueResult::accepted) {p_->cancel_choice(status); return false;}
    p->claimed=true;return true;
}
bool Endpoint::confirm_dialogue_claim(std::uint64_t peer,const DialogueChoice& c) {
    auto& p=p_->pending;
    if(!p_->server||!party_profile::is_campaign(p_->profile)||!p||!p->claimed||p->peer!=peer)return false;
    const auto& original=p->choice;
    if(std::tie(original.sequence,original.generation,original.level,original.npc,original.dialogue,original.phrase)!=
        std::tie(c.sequence,c.generation,c.level,c.npc,c.dialogue,c.phrase))return false;
    const auto it=p_->member_by_id(peer);const auto now=Clock::now();
    if(it==p_->members.end()||now>p->expires||!p_->ground_open()) {p_->cancel_choice(DialogueResult::stale);return false;}
    const auto status=p_->check_choice(it->second,c,now);
    if(status!=DialogueResult::accepted){p_->cancel_choice(status);return false;}
    return true; // no second claim, no offer republish, no native callback
}
bool Endpoint::resolve_dialogue(std::uint64_t peer,std::uint32_t seq,DialogueResult status,std::uint64_t task,const TaskCard& card) {
    if(!p_->server || !p_->pending || p_->pending->peer!=peer || p_->pending->choice.sequence!=seq ||
       status<DialogueResult::accepted || status>DialogueResult::duplicate ||
       (status==DialogueResult::accepted && !p_->pending->claimed) || (status!=DialogueResult::accepted && task) ||
       (card.change!=TaskChange::none && (!party_profile::is_campaign(p_->profile) || !task || !valid_dialogue_label(card.title))) ||
       card.change>TaskChange::failed || (card.change==TaskChange::none && !card.title.empty()))return false;
    const auto entry=*p_->pending;
    // A native call may itself close/switch the talk window. Once claimed, the
    // receipt and feed use its captured offer; never reinterpret it in a new one.
    if(status==DialogueResult::accepted) {
        p_->committed(peer,entry.choice,task,entry.label,entry.npc_label,card);
        if(p_->offer.generation==entry.choice.generation) p_->close_offer();
    }
    p_->cancel_choice(status);return true;
}
bool Endpoint::announce_dialogue(const DialogueChoice& observed,const std::string& label,std::uint64_t task,const std::string& npc_label,const TaskCard& card,const std::optional<native_guest_dialogue::Contact>& host_contact) {
    if(!p_->server || p_->offer_owner || p_->dialogue_blocked || !is_ready() || (p_->pending && p_->pending->claimed) || p_->host_event_sequence==UINT32_MAX)return false;
    auto c=observed;c.sequence=p_->host_event_sequence+1;
    const auto* option=dialogue_option(p_->offer,c);
    if((card.change!=TaskChange::none && !party_profile::is_campaign(p_->profile)) || card.change>TaskChange::failed || (card.change==TaskChange::none ? !card.title.empty() : !task || !valid_dialogue_label(card.title)))return false;
    if(!option || option->label!=label || (!npc_label.empty()&&npc_label!=p_->offer.npc_label))return false;
    if(p_->pending)p_->cancel_choice(DialogueResult::stale);
    p_->host_event_sequence=c.sequence;p_->committed(1,c,task,option->label,p_->offer.npc_label,card);
    // Original local stock answer, already confirmed against this exact
    // offer. Read-only watcher presentation does not need a story-id NPC.
    if(p_->checkpoint_watch_host_agent==c.npc&&p_->checkpoint_watch_host_visit&&p_->checkpoint_watch_host_generation==c.generation)
        try{p_->checkpoint_watch_speech=Impl::WatchHostSpeech{c.npc,p_->checkpoint_watch_host_visit,option->label,Clock::now()};}catch(...){}
    if(host_contact&&host_contact->agent==c.npc&&host_contact->npc==p_->offer.npc_label)
        p_->publish_native_host_dialogue_speech(*host_contact,option->label,Clock::now());
    p_->close_offer();return true;
}
std::vector<Message> Endpoint::poll() {
    std::vector<Message> out;
    if(!active()) return out;
    // A resumed menu must not make queued, pre-pause traffic fresh again.
    const auto poll_at=Clock::now();
    if(p_->checkpoint_only){
        if(!p_->checkpoint_vpn_current(poll_at)){close();return {};}
        if(!p_->server&&!p_->checkpoint_client_current(poll_at)){close();return {};}
        if(p_->server)p_->checkpoint_reap_expired_host_rows(poll_at);
        ENetEvent checkpoint_event{};
        for(unsigned budget=0;budget<64;++budget){
            const auto rc=enet_host_service(p_->host,&checkpoint_event,0);
            if(rc<0){close();return {};}
            if(!rc)break;
            if(!p_->service_checkpoint_transfer(checkpoint_event)){close();return {};}
        }
        if(p_->server)p_->flush_checkpoint_transfer(Clock::now());
        else if(!p_->checkpoint_client_current(Clock::now())||!p_->flush_checkpoint_native_guest(Clock::now())){close();return {};}
        enet_host_flush(p_->host);return {}; // never ordinary/OB/OV dispatch
    }
    p_->poll_attached_checkpoint_transfer(); // own distinct ENetHost, never primary game events
    if(p_->dropin&&!p_->server&&(!p_->managed_probe_lifetime.open(Impl::millis(p_->started),Impl::millis(poll_at))||
       (p_->remote_offer&&poll_at-p_->last_probe_frame>=Impl::probe_ttl))){
        close();return {};
    }
    out.swap(p_->local_feed);
    ENetEvent e{};
    auto reject=[&](ENetPeer* peer,unsigned legacy=0) {
        auto it=p_->members.find(peer);
        if(it!=p_->members.end() && it->second.id) {
            const auto id=it->second.id;const auto sequence=it->second.sequence;const auto pose=it->second.pose;
            if(!p_->relay){
                if(p_->pending && p_->pending->peer==id)p_->pending.reset();
                if(p_->invitation && p_->invitation->peer==id)p_->invitation.reset();
                if(p_->offer_owner==id&&id)p_->close_offer();
                p_->ground_leave(id);
            }
            p_->roster.erase(id);if(!p_->relay)p_->handoff_left(id);
            p_->session->leave(id);p_->members.erase(it);
            if(!p_->relay)p_->release_items(id,sequence,pose);
            Message m{Kind::left,id}; p_->broadcast(m); out.push_back(m);
        } else if(it!=p_->members.end()) p_->members.erase(it);
        auto refusal=encode({Kind::reject,1});
        if(legacy) refusal[2]=static_cast<std::uint8_t>(legacy);
        send_bytes(peer,refusal); enet_peer_disconnect_later(peer,0);
    };
    for(unsigned budget=0;budget<64;++budget) {
        const auto rc=enet_host_service(p_->host,&e,0);
        if(rc<0) { close(); return out; }
        if(rc==0) break;
        // The separate, authenticated attached listener was serviced above.
        // Never allow an OX or legacy probe to become a local ordinary guest
        // merely because it discovered the owner's internal UDP port.
        if(p_->native_control_port){
            if(e.type==ENET_EVENT_TYPE_CONNECT&&e.peer)enet_peer_disconnect_now(e.peer,0);
            if(e.type==ENET_EVENT_TYPE_RECEIVE&&e.packet)enet_packet_destroy(e.packet);
            continue;
        }
        if(p_->dropin){if(!p_->service_probe(e)){close();return {};}continue;}
        if(e.type==ENET_EVENT_TYPE_CONNECT) {
            if(p_->server && p_->travel_frozen){enet_peer_disconnect_now(e.peer,0);continue;}
            if(p_->relay&&e.data!=0){enet_peer_disconnect_now(e.peer,0);continue;} // no native probe capabilities
            if(p_->server) p_->members.emplace(e.peer,Impl::Member{});
            else if(!send(e.peer,{Kind::hello,0,p_->profile})) { close(); return out; }
        } else if(e.type==ENET_EVENT_TYPE_DISCONNECT) {
            if(!p_->server) { close(); return out; }
            auto it=p_->members.find(e.peer);
            if(it!=p_->members.end()) {
                const auto id=it->second.id;const auto sequence=it->second.sequence;const auto pose=it->second.pose; p_->members.erase(it);
                if(!p_->relay){
                    if(p_->pending && p_->pending->peer==id)p_->pending.reset();
                    if(p_->invitation && p_->invitation->peer==id)p_->invitation.reset();
                    if(p_->offer_owner==id&&id)p_->close_offer();
                    if(id)p_->ground_leave(id);
                }
                if(id){
                    p_->roster.erase(id);
                    if(!p_->relay){p_->handoff_left(id);p_->release_items(id,sequence,pose);}
                    p_->session->leave(id);Message m{Kind::left,id};p_->broadcast(m);out.push_back(m);
                }
            }
        } else if(e.type==ENET_EVENT_TYPE_RECEIVE) {
            std::unique_ptr<ENetPacket,decltype(&enet_packet_destroy)> packet(e.packet,&enet_packet_destroy);
            if(packet&&companion_input::wire::prefix(packet->data,packet->dataLength)){
                if(!p_->relay)p_->service_input(*this,e,*packet);continue;
            }
            // Only the host can send a large, fragmented dialogue or agent roster.
            auto m=packet && (!p_->server || packet->dataLength<=max_packet)?
                decode(packet->data,packet->dataLength):std::nullopt;
            if(m && wire_channel(m->kind)!=e.channelID)m.reset();
            // Disposable traffic can race welcome/ready or a leave on channel 0.
            // Never use it to create membership, admit/mutate an unknown NPC or disconnect a healthy peer.
            if(e.channelID!=0){
                if(!m)continue;
                if(p_->server){auto it=p_->members.find(e.peer);
                    if(m->kind!=Kind::pose || it==p_->members.end() || !it->second.ready || it->second.id!=m->id)continue;}
                else if(!p_->self || !p_->sent_ready)continue;
            }
            if(!p_->server) {
                if(!m && !p_->self && packet && e.channelID==0 && legacy_refusal(*packet)) {
                    out.push_back({Kind::reject,1}); close(); return out;
                }
                if(!m || m->kind==Kind::hello || m->kind==Kind::dialogue_invite || m->kind==Kind::dialogue_request || m->kind==Kind::interact || m->kind==Kind::item_transfer || (m->kind==Kind::welcome && p_->self)
                    || (!p_->self && m->kind!=Kind::welcome && m->kind!=Kind::reject)) { close(); return out; }
                if(m->kind==Kind::welcome) p_->self=m->id;
                if(m->kind==Kind::left) { p_->ground_leave(m->id);p_->last_event.erase(m->id);p_->seen_reports.erase(m->id);p_->roster.erase(m->id); }
                if(m->kind==Kind::ready && p_->roster.size()<8)p_->roster.try_emplace(m->id);
                if(m->kind==Kind::environment){
                    if(p_->sent_ready&&m->environment.level==p_->level()&&(!p_->sky||m->environment.revision>p_->sky->revision)){
                        p_->sky=m->environment;p_->sky_at=Clock::now();
                    }
                    continue;
                }
                if(m->kind==Kind::agent_roster){
                    // Store while locally loading, but never expose before the matching gate opens.
                    if(p_->sent_ready&&party_profile::is_campaign(p_->profile)&&
                       p_->agent_roster_guest.receive(m->agent_roster,p_->level(),p_->ground_generation))
                        p_->agent_roster_sampled=Clock::now();
                    continue;
                }
                if(m->kind==Kind::ground_report){close();return out;}
                if(m->kind==Kind::ground_gate){
                    if(p_->sent_ready && party_profile::is_campaign(p_->profile) && m->ground.level==p_->level()
                       && m->ground.generation>p_->ground_generation){
                        discard_dialogue_feed(out);p_->ground_clear();p_->ground_generation=m->ground.generation;p_->guest_permit.reset();p_->guest_feedback.reset();p_->invalidate_journal();
                    }
                    continue;
                }
                if(m->kind==Kind::ground_snapshot){
                    const auto& f=m->ground;
                    // Accept the new post-load baseline even if this guest's
                    // native loading UI is slower. No scene can render until
                    // ground_generation() also sees the local fence open.
                    if(p_->sent_ready && party_profile::is_campaign(p_->profile) && f.generation==p_->ground_generation
                       && f.level==p_->level()&&f.owner!=p_->self&&p_->roster.count(f.owner)){
                        auto& row=p_->ground_mirror[f.owner];if(f.revision>row.revision)row=f;
                    }
                    continue;
                }
                if(m->kind==Kind::reserve_snapshot){
                    if(p_->sent_ready&&party_profile::is_campaign(p_->profile))p_->reserve_view=m->reserve_counts;
                    continue;
                }
                if(m->kind==Kind::identity_request){close();return out;}
                if(m->kind==Kind::identity){
                    auto i=p_->roster.find(m->id);
                    if(p_->sent_ready&&i!=p_->roster.end())i->second=m->identity;
                    continue;
                }
                if(m->kind==Kind::dialogue_observation&&((party_profile::is_campaign(p_->profile)&&!p_->ground_open())||!p_->receive_report(*m)))continue;
                if(m->kind==Kind::dialogue_offer) {
                    if(!p_->sent_ready || m->offer.level!=p_->level() || m->offer.generation<=p_->offer.generation)continue;
                    p_->offer=m->offer;
                } else if(m->kind==Kind::dialogue_invite_reply) {
                    if(m->id!=p_->self || m->invite_reply.sequence!=p_->awaiting_invite)continue;
                    p_->awaiting_invite=0;
                } else if(m->kind==Kind::dialogue_reply) {
                    auto wait=p_->outstanding.find(m->reply.sequence);
                    if(m->id!=p_->self || wait==p_->outstanding.end() || wait->second!=m->reply.generation)continue;
                    p_->outstanding.erase(wait);
                } else if(m->kind==Kind::dialogue_event) {
                    auto& ev=m->event;
                    if(!p_->sent_ready || ev.choice.level!=p_->level() ||
                       (party_profile::is_campaign(p_->profile)?!p_->ground_open():ev.card.change!=TaskChange::none))continue;
                    auto last=p_->last_event.find(ev.speaker);
                    if(last==p_->last_event.end() && p_->last_event.size()>=8)continue;
                    if(last!=p_->last_event.end() && ev.choice.sequence<=last->second)continue;
                    p_->last_event[ev.speaker]=ev.choice.sequence;
                }
                if(m->kind==Kind::rescue_reply){close();return out;}
                if(m->kind==Kind::rescue_command){
                    if(!p_->sent_ready||!party_profile::is_campaign(p_->profile)||m->rescue.level!=p_->level())continue;
                    auto& health=p_->rescue_health;
                    const auto& f=m->rescue;
                    const bool same_candidate=health.watching && health.key.session==f.session && health.key.level==f.level &&
                        health.key.roster==f.roster && health.key.generation==f.generation && health.key.episode==f.episode;
                    const bool observing=f.verb==RescueVerb::seal||f.verb==RescueVerb::rebind||
                        f.verb==RescueVerb::armed||f.verb==RescueVerb::finish;
                    // Motion can stop immediately when a local actor dies while
                    // a seal is in flight. Preserve a genuinely observed edge
                    // inside this exact candidate, but never send before quorum.
                    if(!observing||!same_candidate||f.verb==RescueVerb::finish){
                        health.alive=health.dead=0;health.positive=false;
                    }
                    health.watching=observing;health.authorized=f.verb==RescueVerb::armed||f.verb==RescueVerb::finish;
                    health.key=f;
                }
                if(m->kind==Kind::sync_reply){close();return out;}
                if(m->kind==Kind::sync_command && (!p_->sent_ready || m->sync.level!=p_->level()))continue;
                if(m->kind==Kind::handoff_request){close();return out;}
                if(m->kind==Kind::handoff_event && (!p_->sent_ready || m->id!=p_->self))continue;
                if(m->kind==Kind::agent_motion){if(p_->sent_ready)p_->accept_motions(m->motions,Clock::now());continue;}
                if(m->kind==Kind::agent_batch || m->kind==Kind::quest_batch) {
                    if(!p_->sent_ready) continue;
                    // Keep the accepted event view and the inspectable mirror in agreement.
                    if(m->kind==Kind::agent_batch) {
                        auto& rows=m->agents;
                        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const AgentState& s){if(!p_->apply_agent_lifecycle(s))return true;if(s.life!=AgentLife::alive)p_->actor_tracks.erase(s.id);return false;}),rows.end());
                        if(rows.empty()) continue;
                        // A promoted real pre-baseline sample may have already
                        // advanced position/revision on this exact alive row.
                        // Keep accepted event and inspectable mirror in agreement.
                        for(auto& row:rows)if(auto current=p_->campaign.agent(row.id))row=std::move(*current);
                    } else {
                        if(party_profile::is_campaign(p_->profile))continue;
                        auto& rows=m->quests;
                        rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const QuestState& s){return !p_->campaign.apply(s);}),rows.end());
                        if(rows.empty()) continue;
                    }
                }
                if(m->kind==Kind::journal_header || m->kind==Kind::journal_row) {
                    const bool party=party_profile::is_campaign(p_->profile);
                    const auto epoch=party?p_->ground_generation:0u;
                    // Stage a strictly newer world behind a slow local load fence. journal() and
                    // campaign_quest_baseline() remain empty until the stock recovery completes.
                    if(p_->sent_ready && (!party || ((epoch&1u) && epoch>p_->guest_ground_floor))) {
                        if(m->kind==Kind::journal_header)p_->journal_guest.begin(p_->level(),m->journal_header,epoch);
                        else p_->journal_guest.append(p_->level(),m->journal_piece,epoch);
                    }
                    continue;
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
                const unsigned legacy=!it->second.id && packet && e.channelID==0 && legacy_header(*packet,Kind::hello)?packet->data[2]:0;
                reject(e.peer,legacy);continue;
            }
            auto& member=it->second;
            if(p_->relay&&member.id&&!relay_client_message(m->kind)){
                if(!member.ready||m->id!=member.id){reject(e.peer);continue;}
                // Current Free Play clients may still request a nearby NPC
                // or native object. There is deliberately no host game to
                // own that effect. Answer only a bounded, typed refusal;
                // world/item requests have no authoritative state to return.
                const auto now=Clock::now();
                if(m->kind==Kind::dialogue_invite){
                    if(m->invite.sequence>member.invite_sequence&&now-member.last_invite>=std::chrono::milliseconds(300)&&probe_control_room(e.peer)){
                        member.invite_sequence=m->invite.sequence;member.last_invite=now;
                        Message reply{Kind::dialogue_invite_reply,member.id};reply.invite_reply={m->invite.sequence,DialogueResult::unavailable};send(e.peer,reply);
                    }
                }else if(m->kind==Kind::dialogue_request){
                    if(m->choice.sequence>member.dialogue_sequence&&now-member.last_dialogue>=std::chrono::milliseconds(300)&&probe_control_room(e.peer)){
                        member.dialogue_sequence=m->choice.sequence;member.last_dialogue=now;p_->reply_to(e.peer,member,m->choice,DialogueResult::unavailable);
                    }
                }else if(m->kind!=Kind::interact&&m->kind!=Kind::item_transfer){reject(e.peer);}
                continue;
            }
            if(!member.id) {
                if(m->kind!=Kind::hello || e.peer->channelCount<wire_channels || p_->next==0 || p_->session->join(p_->next,m->profile)!=Admission::accepted) {
                    reject(e.peer); continue;
                }
                member.id=p_->next++; member.since=Clock::now();
                if(!send(e.peer,{Kind::welcome,member.id})) { reject(e.peer); continue; }
                if(!p_->relay){
                    send(e.peer,{Kind::joined,p_->self});
                    if(p_->sent_ready) send(e.peer,{Kind::ready,p_->self});
                }
                for(auto& other:p_->members) if(other.first!=e.peer && other.second.id) {
                    send(e.peer,{Kind::joined,other.second.id});
                    if(other.second.ready) send(e.peer,{Kind::ready,other.second.id});
                }
                Message joined{Kind::joined,member.id}; p_->broadcast(joined,e.peer); out.push_back(joined);
            } else if(m->kind==Kind::ready && m->id==member.id && !member.ready) {
                member.ready=true;if(!p_->relay)p_->queue_campaign(member);p_->broadcast(*m);out.push_back(*m);
                p_->roster.try_emplace(member.id);
                for(const auto& row:p_->roster){Message state{Kind::identity,row.first};state.identity=row.second;send(e.peer,state);}
                if(!p_->relay&&p_->offer.generation) { Message current{Kind::dialogue_offer,1};current.offer=p_->offer_for(member.id);send(e.peer,current); }
                const auto now=Clock::now();
                if(!p_->relay&&p_->sent_ready && p_->local_sequence && now-p_->last_publish<=std::chrono::seconds(2)) {
                    Message state{Kind::pose,1}; state.pose=p_->local_pose; send(e.peer,state);
                }
                for(const auto& other:p_->members) {
                    if(other.first!=e.peer && other.second.ready && other.second.sequence && now-other.second.last<=std::chrono::seconds(2)) {
                        Message state{Kind::pose,other.second.id}; state.pose=other.second.pose; send(e.peer,state);
                    }
                }
                if(p_->relay)continue; // no native/stock host snapshots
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
            } else if(m->kind==Kind::ground_report && member.ready && m->id==member.id) {
                const auto now=Clock::now();
                p_->ground_observe(m->ground,member.pose,member.sequence&&now-member.last<=std::chrono::seconds(2));
            } else if(m->kind==Kind::identity_request&&member.ready&&m->id==member.id) {
                member.desired_identity=m->identity; // keep the newest; bounded to one pending change per slot
            } else if(m->kind==Kind::rescue_reply && m->id==member.id && member.ready) {
                if(!p_->sent_ready || !party_profile::is_campaign(p_->profile) || m->rescue.level!=p_->level())continue;
                const auto now=Clock::now();
                if(now-member.rescue_window>=std::chrono::seconds(1)){member.rescue_window=now;member.rescue_count=0;}
                if(member.rescue_count>=24)continue;
                ++member.rescue_count;
                if(m->rescue.verb==RescueVerb::death){
                    if(m->rescue.dead_sample<=member.rescue_dead_seen)continue;
                    member.rescue_dead_seen=m->rescue.dead_sample;
                }
                out.push_back(*m);
            } else if(m->kind==Kind::sync_reply && m->id==member.id && member.ready) {
                if(!p_->sent_ready || m->sync.level!=p_->level())continue;
                auto now=Clock::now();if(now-member.sync_window>=std::chrono::seconds(1)){member.sync_window=now;member.sync_count=0;}
                if(member.sync_count<16){++member.sync_count;out.push_back(*m);}
            } else if(m->kind==Kind::handoff_request && m->id==member.id && member.ready) {
                p_->handoff_request(member.id,m->handoff,Clock::now());
            } else if(m->kind==Kind::dialogue_observation && m->id==member.id && member.ready) {
                if(p_->admit_report(member,*m,Clock::now())){p_->broadcast(*m,e.peer);out.push_back(*m);}
            } else if(m->kind==Kind::dialogue_invite && m->id==member.id && member.ready) {
                const auto& v=m->invite;const auto now=Clock::now();
                auto status=DialogueResult::duplicate;
                if(v.sequence>member.invite_sequence) {
                    member.invite_sequence=v.sequence;
                    if(now-member.last_invite<std::chrono::seconds(3)) status=DialogueResult::rate_limited;
                    else {
                        member.last_invite=now;status=p_->check_invite(member,v,now);
                        if(status==DialogueResult::accepted && p_->invitation && now<=p_->invitation->expires)
                            status=DialogueResult::busy;
                        if(status==DialogueResult::accepted) {
                            p_->invitation=Impl::PendingInvite{member.id,v,now+std::chrono::seconds(8)};out.push_back(*m);
                        }
                    }
                }
                Message ack{Kind::dialogue_invite_reply,member.id};ack.invite_reply={v.sequence,status};send(e.peer,ack);
            } else if(m->kind==Kind::dialogue_request && m->id==member.id && member.ready) {
                const auto& c=m->choice;const auto now=Clock::now();
                if(c.sequence<=member.dialogue_sequence) {
                    if(member.last_reply.sequence==c.sequence && member.last_reply.generation==c.generation) {
                        auto ack=Message{Kind::dialogue_reply,member.id};ack.reply=member.last_reply;send(e.peer,ack);
                    } else if(!p_->pending || p_->pending->peer!=member.id || p_->pending->choice.sequence!=c.sequence) {
                        p_->reply_to(e.peer,member,c,DialogueResult::duplicate);
                    }
                    continue;
                }
                member.dialogue_sequence=c.sequence;member.last_reply={};
                if(now-member.last_dialogue<std::chrono::milliseconds(200)) {p_->reply_to(e.peer,member,c,DialogueResult::rate_limited);continue;}
                member.last_dialogue=now;
                const auto why=p_->check_choice(member,c,now);
                if(why!=DialogueResult::accepted) {p_->reply_to(e.peer,member,c,why);continue;}
                if(p_->pending) {p_->reply_to(e.peer,member,c,DialogueResult::busy);continue;}
                const auto* opt=dialogue_option(p_->offer,c);
                p_->pending=Impl::PendingChoice{member.id,c,opt->label,p_->offer.npc_label,now+std::chrono::seconds(2),false};
                out.push_back(*m);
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
    if(p_->dropin){
        auto now=Clock::now();
        if(p_->server)p_->flush_probes(now);
        else if(!p_->managed_probe_lifetime.open(Impl::millis(p_->started),Impl::millis(now)) ||
                (p_->remote_offer&&now-p_->last_probe_frame>=Impl::probe_ttl)||!p_->refresh_probe(now)){
            close();return {};
        }
        enet_host_flush(p_->host);return {};
    }
    if(p_->server) {
        const auto now=Clock::now();
        if(!p_->relay){
            p_->handoff_tick(now);p_->ground_tick(now);
            if(p_->invitation && (now>p_->invitation->expires || !p_->live_npc(p_->invitation->target.npc)))p_->invitation.reset();
            if(p_->pending && now>p_->pending->expires) {
                if(p_->pending->claimed && p_->pending->choice.generation==p_->offer.generation) p_->close_offer();
                p_->cancel_choice(DialogueResult::stale);
            }
            if(p_->offer.npc && !p_->live_npc(p_->offer.npc)) {
                if(p_->pending && !p_->pending->claimed)p_->cancel_choice(DialogueResult::unavailable);
                p_->close_offer();
            }
        }
        for(auto& entry:p_->members) {
            auto& member=entry.second;
            if(!p_->relay&&member.ready&&p_->sky&&p_->sky->revision!=member.sky_revision&&
               now-p_->sky_at<=std::chrono::milliseconds(environment_ttl)&&entry.first->reliableDataInTransit<12288&&
               enet_list_size(&entry.first->outgoingCommands)<32) {
                Message m{Kind::environment,1};m.environment=*p_->sky;if(send(entry.first,m))member.sky_revision=m.environment.revision;
            }
            if(member.desired_identity&&now>=member.next_identity){p_->snapshot_identity(member.id,*member.desired_identity);
                member.desired_identity.reset();member.next_identity=now+std::chrono::seconds(1);}
            if(!p_->relay){
                if(member.ready&&p_->reserve_view&&(!member.reserve_sent||!(*member.reserve_sent==*p_->reserve_view))&&
                   entry.first->reliableDataInTransit<12288&&enet_list_size(&entry.first->outgoingCommands)<32){
                    Message state{Kind::reserve_snapshot,1};state.reserve_counts=*p_->reserve_view;
                    if(send(entry.first,state))member.reserve_sent=state.reserve_counts;
                }
                p_->flush_input(*this,entry.first,member,now);
                p_->ground_flush(entry.first,member);
                p_->flush_movement(entry.first,member,now);
                p_->flush_agent_roster(entry.first,member,now);
                const bool awaiting_world_gate=member.ready&&p_->sent_ready&&party_profile::is_campaign(p_->profile)&&
                    member.ground_gate_sent!=p_->ground_generation;
                // Keep the existing ordered channel and freshness limits. Drain
                // reliable bulk when an exact gate/census is due but backpressure
                // prevented it entering the queue. Disposable movement continues.
                if(!awaiting_world_gate&&!p_->agent_roster_due(member,now)){
                    p_->flush_campaign(entry.first,member,now);
                    p_->flush_journal(entry.first,member,now);
                }
            }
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
