#pragma once
namespace oxrmp::guest_hud {
// No UI construction, transport or actor authority. Only the explicit inert
// guest task-manager role can suppress stock HUD lifecycle. Any existing UI
// or online registration in that prepared role is an incompatible stale
// context, never a UI to reuse or silently detach after the role changed.
enum class Decision { stock, keep_offline, refused };
constexpr Decision decide(bool prepared_frontend,bool online,bool has_stock_ui)noexcept {
    if(!prepared_frontend)return Decision::stock;
    return online||has_stock_ui?Decision::refused:Decision::keep_offline;
}
}
