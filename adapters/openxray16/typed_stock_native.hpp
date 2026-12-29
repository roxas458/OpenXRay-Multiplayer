#pragma once
#include "typed_stock_quest.hpp"
#include "stock_dialogue_graph.hpp"
#include "oxrmp/native_guest_dialogue.hpp"
#include "guest_story_native.hpp"
#include "oxrmp/checkpoint_transfer.hpp"
class CGameTask;
namespace oxrmp::typed_stock_quest::native {
// Native owner-frame guard visible to checkpoint/teardown paths. Not a
// general role permission and does not suppress our own canonical readback.
inline thread_local bool effect_window=false;
inline bool transaction_active()noexcept{return effect_window;}
// A narrower owner-only call window for the exact original checked item
// handoff. Between frames the real provider's pending world custody fence
// disallows saves and other inventory mutations, not this transient flag.
inline thread_local bool npc_handoff_window=false;
inline bool npc_handoff_active()noexcept{return effect_window&&npc_handoff_window;}


// No wire/direct pending caller. The future admitted native host owner uses
// the exact registered role ticket and current independent admission witness.
// Request nearby examination (no client-supplied NPC/task/script IDs), then
// accept the returned one-shot token. Unsupported payments/rewards refuse.
enum class Status{unavailable,no_target,unsupported_effect,stale,offered,committed,requires_recovery,missing_member_item,personal_effect_unavailable,spoken,closed,pending};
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
    native_guest_dialogue::Contact contact{};
    std::optional<native_guest_dialogue::WalletDelta> wallet{};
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
// Actual Registry owner invokes this on its independently admitted managed
// client/actor frame. Exact OV4 lease and role witness mandatory.
bool conversation_update_managed(Endpoint&,const observer_control::Lease&,const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
// Only the already-admitted authenticated native Registry owns this
// synchronous readback. The private stock ruck is never substituted by an
// actor0 bag or by a capability from the legacy fixture. A second exact
// quiescent native wallet read admits only the existing stock money effect.
// The two readers are synchronous, never registered as item/debit providers.
// An optional separate physical provider below is meaningful only on the
// exact retained signed deferred transport and original native Gate.
using RemoteBagReader=std::function<std::optional<personal::State>(const guest_story::Scope&)>;
using RemoteWalletReader=std::function<std::optional<personal::State>(const guest_story::Scope&)>;
// Exact actual owner-frame provider for the one already-reviewed physical
// supply transfer. No callback or pointer is retained across frames; only
// actual original request/stock unit/ticket values are retained by their owners.
struct RemoteHandoffProvider {
    using Scope=guest_story::Scope;using Plan=managed_supply::debit::Plan;
    using Outcome=managed_supply::npc_handoff::Outcome;using Receipt=managed_supply::npc_handoff::Receipt;
    std::function<bool(const Scope&)> available;
    std::function<std::optional<Plan>(const Scope&,const personal::State&,personal::Kind,std::uint16_t)> plan;
    std::function<Outcome(const Scope&,CGameObject&,const Plan&)> begin;
    std::function<Outcome(const Scope&,CGameObject&)> poll;
    std::function<bool(const Scope&,CGameObject&,const Receipt&,bool,std::optional<std::uint32_t>)> finish;
    std::function<void()> abort;
    explicit operator bool()const noexcept{return available&&plan&&begin&&poll&&finish&&abort;}
};
bool conversation_update_remote(Endpoint&,const checkpoint_transfer::NativeReceipt&,const observer_control::Lease&,
    const guest_story::Book::Ticket&,const guest_story::Book::Witness&,const RemoteBagReader&,const RemoteWalletReader&,
    const RemoteHandoffProvider& handoff={})noexcept;
void conversation_cancel_managed(const observer_control::Lease&)noexcept;
bool poisoned()noexcept;
// Exact currently contacted original script-registered Vano only, called
// by the finite native personal/NPC wallet provider at each read/write.
bool registered_wallet_contact(const guest_story::Scope&,const typed_stock_quest::Scope&,CActor&)noexcept;
// The original stock task manager can earn a previously claimed fixed
// member reward on a later owner frame. Only its actual native root enters
// this callback; no packet carries a task ID or amount for mutation.
int dynamic_reward_due(CGameTask*,const char*,double,bool)noexcept;
bool dynamic_reward_pending()noexcept;
bool shared_turnin_pending()noexcept;
bool dynamic_reward_faulted()noexcept;
void dynamic_reward_tick()noexcept;
void dynamic_reward_verified_load(personal::Guid,const party_profile::World&,std::uint64_t)noexcept;
void dynamic_reward_new_game()noexcept;
}
