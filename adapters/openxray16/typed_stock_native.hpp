#pragma once
#include "typed_stock_quest.hpp"
#include "guest_story_native.hpp"
namespace oxrmp::typed_stock_quest::native {
// No wire/direct pending caller. The future admitted native host owner uses
// the exact registered role ticket and current independent admission witness.
// Request nearby examination (no client-supplied NPC/task/script IDs), then
// accept the returned one-shot token. Unsupported payments/rewards refuse.
enum class Status{unavailable,no_target,unsupported_effect,stale,offered,committed,requires_recovery,missing_member_item,personal_effect_unavailable};
struct Result{Status status=Status::unavailable;std::optional<Offer> offer;};
Result offer(const guest_story::Book::Ticket&,const guest_story::Book::Witness&)noexcept;
Status commit(const guest_story::Book::Ticket&,const guest_story::Book::Witness&,std::uint64_t token)noexcept;
bool poisoned()noexcept;
}
