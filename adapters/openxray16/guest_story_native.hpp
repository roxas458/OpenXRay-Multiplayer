#pragma once
#include "guest_story_scope.hpp"
class CGameObject;
class CInventoryOwner;
namespace oxrmp::guest_story::native {
// No active caller. A future admitted owner must independently prove exact
// live campaign/peer/world/lease, then these checks prove the native actor and
// its actual independent registered inventory owner. A detached Prepared
// CActor/CSE, wire Ready or OJ/NPSB cannot satisfy registration.
std::optional<Book::Ticket> claim(Scope,const Book::Witness& admission_current)noexcept;
// Read-only exact active role; rechecks actual native registration around
// the independent admission witness. Not a request to admit or mutate.
std::optional<Scope> verified_scope(const Book::Ticket&,const Book::Witness& admission_current)noexcept;
bool enter(const Book::Ticket&,const Book::Witness& admission_current)noexcept;
void leave(const Book::Ticket&)noexcept;
bool release(const Book::Ticket&)noexcept;
bool active()noexcept;
bool blocked_object(const CGameObject*)noexcept;
bool blocked_owner(const CInventoryOwner*)noexcept;
}
