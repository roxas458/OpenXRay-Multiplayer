"""Check the exact adapter wiring, without treating source checks as native gameplay."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
def source(name):
    return (root / "adapters" / "openxray16" / name).read_text(encoding="utf-8")

registry = source("managed_ruck_registry.inc")
runtime = source("pending_inventory_native.inc")
held = source("pending_resident_actor.hpp")
viewer = source("static_surface_native.inc")
ruck = source("managed_stock_ruck.hpp")
def ordered(text, *seams):
    at = 0
    for seam in seams:
        at = text.index(seam, at) + len(seam)

inspect = runtime[runtime.index("Outcome managed_inspect("):runtime.index("Outcome handle(")]
ordered(inspect, "party_rollback::actions_blocked()", "custody_.owns(view_life_)", "active_anchor()",
        "observer_action_binding(lease)", "matches_offer(*anchor,lease,key)", "scope.lease_life.same(lease.body_lifetime())",
        "if(!witness())", "auto actual=view(scope)", "medkit_count(*actual)")
managed = held[held.index("if(managed_.held(*lease)){\n                        // Arm"):held.index("const auto neighbors=reservations")]
assert "observer_action::Kind::inspect" in managed and "pending_inventory::handle(*lease,member,kind)" in managed
assert "Result::denied" in managed
assert "*key!=ActionPanel::inventory||!persistent_.managed()||!persistent_.motion_receipt()" in viewer
assert "observer_action_display::draw(actions_,true," in viewer
ordered(registry, "verified_managed_dialogue_contact(", "acknowledged_motion(", "complete_supply_scene(*row)",
        "bind_managed_debit(owner", "debit_plan(state", "transaction_active()", "commit_debit(plan",
        "remove_supply(*row,e,t)")
commit = runtime[runtime.index("bool commit_debit("):runtime.index("std::optional<personal::State> view(")]
ordered(commit, "transaction_active()", "plan_debit(exact,plan.before", "debit::same(*fresh,plan)", "apply(exact,plan)",
        "after=view(exact)", "*after==plan.after", "mark_capture_failed();frozen_=true")
debit = ruck[ruck.index("bool commit_debit("):ruck.index("bool unlink(")]
ordered(debit, "debit_plan(plan.before", "debit::same(plan,*fresh,mode)", "owned(*u.entity,*u.ticket", "n!=plan.units.size()",
        "m_all.erase(", "entity.owner=nullptr", "remove(entity,*u.ticket)", "u.born.retire()", "capture(actual)")
assert "H_SetParent(" not in debit and "net_Spawn(" not in debit
print("MANAGED_INVENTORY_SOURCE_OK exact I/ACK path, native debit fence, no legacy mutation or public drop")
