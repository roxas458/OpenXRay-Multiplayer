#pragma once
#include "oxrmp/session.hpp"
#include "oxrmp/motion.hpp"
#include "oxrmp/equipment.hpp"
#include "oxrmp/world_state.hpp"
#include "oxrmp/inventory_state.hpp"
#include "oxrmp/native_items.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/dialogue.hpp"
#include <vector>
#include <optional>
#include <array>
namespace oxrmp {
enum class Kind : std::uint8_t { hello=1, welcome=2, reject=3, joined=4, left=5, ready=6, pose=7, action=8, interact=9, world_snapshot=10, item_transfer=11, item_snapshot=12, contents_snapshot=13, native_item=14, agent_batch=15, quest_batch=16, dialogue_offer=17, dialogue_request=18, dialogue_reply=19, dialogue_event=20, dialogue_invite=21, dialogue_invite_reply=22 };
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
    std::vector<AgentState> agents{};
    std::vector<QuestState> quests{};
    DialogueOffer offer{};
    DialogueChoice choice{};
    DialogueReply reply{};
    DialogueEvent event{};
    DialogueInvite invite{};
    DialogueInviteReply invite_reply{};
};
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t max_packet = 1024;
static_assert(max_packet>=13+campaign_batch_size*51 && max_packet>=13+campaign_quest_batch_size*(22+max_campaign_objectives) && max_packet>=267 && max_packet>=25+24*10,"Largest v13 messages must fit");
static_assert(43+dialogue_name_max+dialogue_options_max*(9+dialogue_label_max)<=max_packet,"Dialogue offer must fit");
Bytes encode(const Message&);
std::optional<Message> decode(const std::uint8_t*, std::size_t);
}
