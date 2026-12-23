#pragma once
#include "oxrmp/session.hpp"
#include "oxrmp/motion.hpp"
#include "oxrmp/equipment.hpp"
#include "oxrmp/party_identity.hpp"
#include "oxrmp/environment.hpp"
#include "oxrmp/world_state.hpp"
#include "oxrmp/inventory_state.hpp"
#include "oxrmp/native_items.hpp"
#include "oxrmp/ground_loot.hpp"
#include "oxrmp/party_reserve.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/agent_roster.hpp"
#include "oxrmp/dialogue.hpp"
#include "oxrmp/dialogue_observation.hpp"
#include "oxrmp/handoff_wire.hpp"
#include "oxrmp/checkpoint_wire.hpp"
#include "oxrmp/rescue_wire.hpp"
#include "oxrmp/journal.hpp"
#include <vector>
#include <optional>
#include <array>
namespace oxrmp {
enum class Kind : std::uint8_t { hello=1, welcome=2, reject=3, joined=4, left=5, ready=6, pose=7, action=8, interact=9, world_snapshot=10, item_transfer=11, item_snapshot=12, contents_snapshot=13, native_item=14, agent_batch=15, quest_batch=16, dialogue_offer=17, dialogue_request=18, dialogue_reply=19, dialogue_event=20, dialogue_invite=21, dialogue_invite_reply=22, agent_motion=23, sync_command=25, sync_reply=26, journal_header=31, journal_row=32, handoff_request=35, handoff_event=36, identity_request=37, identity=38,environment=39,dialogue_observation=40,rescue_command=41,rescue_reply=42,reserve_snapshot=43,ground_gate=44,ground_report=45,ground_snapshot=46,agent_roster=47 };
inline constexpr bool wire_kind(unsigned k) {return (k>=1 && k<=23) || k==25 || k==26 || k==31 || k==32 || (k>=35 && k<=47);}
// Channel zero is reliable ordered. Independent sequenced state channels carry
// disposable motion; missing a pose never delays a quest, membership or save.
inline constexpr unsigned wire_channel(Kind k) noexcept {return k==Kind::pose?1:k==Kind::agent_motion?2:0;}
constexpr unsigned wire_channels=3,agent_motion_batch_size=16;
struct AgentMotion {std::uint64_t id=0;std::uint32_t revision=0,baseline=0,stamp=0;
    std::array<std::int32_t,3> position{};std::int16_t yaw=0;};
inline bool valid_agent_motion(const AgentMotion& m) {
    if(!m.id || !m.revision || !m.baseline || m.revision<m.baseline || m.yaw< -18000 || m.yaw>18000)return false;
    for(auto v:m.position)if(v< -100000000 || v>100000000)return false;
    return true;
}
struct Pose {
    std::uint32_t sequence=0;
    std::array<std::int32_t,3> position{}; // centimeters
    std::array<std::int32_t,3> look{}; // direction, thousandths
    std::uint8_t moving=0;
    std::int16_t body_yaw=0; // signed centidegrees in [-18000,18000]
    Motion motion=Motion::idle;
    Direction direction=Direction::forward;
    std::uint64_t appearance=0; // local catalog fingerprint, zero means fallback
    Equipment equipment{};
    std::uint16_t health=1000; // normalized game health, thousandths; observational only
    std::uint32_t capture_ms=0; // sender monotonic milliseconds, not a wall clock
    LoadoutDetail detail{};
};
bool valid_pose(const Pose&);
struct Action { std::uint32_t sequence=0; Motion motion=Motion::idle; };
inline bool valid_action(const Action& a) { return a.sequence && (a.motion==Motion::jump || a.motion==Motion::landing); }
struct Interaction { std::uint32_t sequence=0; std::uint64_t object=0; std::uint32_t revision=0; ObjectAction action=ObjectAction::open; };
struct WorldSnapshot { std::uint64_t object=0; WorldObject state{ObjectKind::door,false,false,1}; };
inline bool valid_interaction(const Interaction& r) {
    return r.sequence && r.object && r.revision && (r.action==ObjectAction::open || r.action==ObjectAction::close);
}
inline bool valid_snapshot(const WorldSnapshot& s) {
    return s.object && s.state.revision && (s.state.kind==ObjectKind::door || s.state.kind==ObjectKind::container);
}
struct Message {
    Kind kind;
    std::uint64_t id = 0;
    Profile profile{Game::custom,"","",1};
    Pose pose{};
    Action action{};
    Interaction interaction{};
    WorldSnapshot world{};
    ItemTransfer transfer{};
    ItemState item{};
    ContentsSnapshot contents{};
    NativeItem native{};
    ground_loot::Frame ground{};
    agent_roster::Frame agent_roster{};
    std::vector<AgentState> agents{};
    std::vector<QuestState> quests{};
    std::vector<AgentMotion> motions{};
    JournalHeader journal_header{};
    JournalPiece journal_piece{};
    reserve::Counts reserve_counts{};
    SyncFrame sync{};
    RescueFrame rescue{};
    handoff_wire::Packet handoff{};
    DialogueObservation observation{};
    PartyIdentity identity{};
    EnvironmentState environment{};
    DialogueOffer offer{};
    DialogueChoice choice{};
    DialogueReply reply{};
    DialogueEvent event{};
    DialogueInvite invite{};
    DialogueInviteReply invite_reply{};
};
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t max_packet = 1024;
static_assert(max_packet>=13+campaign_batch_size*(52+64) && max_packet>=13+campaign_quest_batch_size*(22+max_campaign_objectives) && max_packet>=267 && max_packet>=25+24*10,"Largest v15 messages must fit");
// Only host answer lists and online agent roster receipts may exceed 1 KiB.
constexpr std::size_t max_offer_packet=42+dialogue_name_max+dialogue_options_max*(9+dialogue_label_max);
constexpr std::size_t packet_limit(Kind k) noexcept {return k==Kind::dialogue_offer?max_offer_packet:k==Kind::agent_roster?agent_roster::max_packet:max_packet;}
static_assert(agent_roster::max_packet<=max_offer_packet);
static_assert(max_offer_packet<=8*1024,"Bound reliable reply list and reassembly");
Bytes encode(const Message&);
std::optional<Message> decode(const std::uint8_t*, std::size_t);
}
