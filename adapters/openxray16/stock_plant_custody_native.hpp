#pragma once
#include <memory>
#include <optional>
#include <cstdint>
class CActor;
class CGameObject;

// Host-local only. Not a network item ID, guest bag slot or generic trade API.
// The authenticated original dialogue owner supplies actor0 and its matched
// biochemist, holds the deferred quest fence and owns news and story flags.
namespace oxrmp::stock_plant_custody {
struct State;
struct Ticket {std::shared_ptr<State> state;};
enum class Result { pending,delivered,fault };
std::optional<Ticket> inspect(CActor&,CGameObject&) noexcept;
// False means no event was issued. Once stock TransferItem has been entered,
// even an exception is a started operation: observe/fault, never try again.
bool begin(Ticket&,CActor&,CGameObject&) noexcept;
Result observe(const Ticket&,CActor&,CGameObject&) noexcept;
void sold(CGameObject&,CGameObject&) noexcept;
void bought(CGameObject&,CGameObject&) noexcept;
void destroying(CGameObject&) noexcept;
bool checkpoint_blocked() noexcept;
}
