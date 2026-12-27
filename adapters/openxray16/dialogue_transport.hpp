#pragma once
#include "oxrmp/dialogue.hpp"
#include "oxrmp/dialogue_observation.hpp"
#include "oxrmp/native_guest_dialogue.hpp"
#include "oxrmp/remote_dialogue_watch.hpp"
#include "dialogue_feed.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>
namespace oxrmp::native {
struct TalkRequest {std::uint64_t peer=0; DialogueChoice choice{};};
struct TalkInvite {std::uint64_t peer=0;DialogueInvite invite{};};
std::optional<TalkInvite> talk_invitation();
bool talk_invite(std::uint64_t level,std::uint64_t npc);
bool talk_accept_invite(const TalkInvite&);
bool talk_enabled() noexcept;
void talk_barrier(bool blocked,bool passive_seal=false);
DialogueOffer talk_offer();
bool talk_publish(const DialogueOffer&);
void talk_watch_seen(const DialogueOffer&)noexcept;
void talk_watch_end()noexcept;
std::optional<remote_dialogue_watch::Conversation> talk_watch(const std::optional<remote_dialogue_watch::Key>&);
bool talk_publish_for(const DialogueOffer&,std::uint64_t recipient);
std::uint64_t talk_offer_owner()noexcept;
bool talk_request(std::size_t row);
std::optional<TalkRequest> talk_next();
bool talk_claim(const TalkRequest&);
bool talk_claim_current(const TalkRequest&);
bool talk_finish_checked(const TalkRequest&,DialogueResult,std::uint64_t task=0,const TaskCard& card={});
void talk_finish(const TalkRequest&,DialogueResult,std::uint64_t task=0,const TaskCard& card={});
void talk_announce(const DialogueChoice&,const std::string&,const std::string&,std::uint64_t,const TaskCard& card={},const std::optional<native_guest_dialogue::Contact>& host_contact={});
std::vector<std::pair<std::string,TaskCard>> talk_task_cards();
std::vector<std::string> talk_notices();
bool talk_observe(const std::string& npc,const std::string& phrase,const std::optional<native_guest_dialogue::Contact>& host_contact={});
std::vector<dialogue_feed::Line> talk_spoken();
void talk_local(std::string notice);
}
