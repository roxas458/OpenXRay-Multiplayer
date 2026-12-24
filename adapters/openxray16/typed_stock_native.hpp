#pragma once
#include "typed_stock_quest.hpp"
#include "stock_dialogue_graph.hpp"
#include "guest_story_native.hpp"
namespace oxrmp::typed_stock_quest::native {
// No wire/direct pending caller. The future admitted native host owner uses
// the exact registered role ticket and current independent admission witness.
// Request nearby examination (no client-supplied NPC/task/script IDs), then
// accept the returned one-shot token. Unsupported payments/rewards refuse.
enum class Status{unavailable,no_target,unsupported_effect,stale,offered,committed,requires_recovery,missing_member_item,personal_effect_unavailable,spoken,closed};
struct Result{Status status=Status::unavailable;std::optional<Offer> offer;};
Result offer(const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
Status commit(const guest_story::Book::Ticket&,const guest_story::Book::Witness&,std::uint64_t token)noexcept;
// Actual managed owner can bind this to its typed in-game response transport.
// Tokens/options are host-generated; the request carries only token and row.
// No graph/task/script/actor/NPC identifier is accepted from a remote player.
struct ConversationResult {
    Status status=Status::unavailable;
    std::optional<stock_dialogue::Offer> offer;
    std::string npc,selected,npc_reply;
};
ConversationResult conversation_begin(const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
ConversationResult conversation_choose(const guest_story::Book::Ticket&,const guest_story::Book::Witness&,std::uint64_t token,std::size_t row)noexcept;
bool conversation_active()noexcept;
void conversation_cancel()noexcept;
// Optional normal admitted-socket adapter. A real role owner calls this on
// its owner frame with the current independent ticket/witness, never a
// pending observer. Managed OV4 UI/transport uses the neutral APIs above.
ConversationResult conversation_begin_normal(const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
std::optional<ConversationResult> conversation_update_normal(const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
bool poisoned()noexcept;
}
