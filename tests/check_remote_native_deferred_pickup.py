"""Read-only exact pending owner vocabulary and empty shape check."""
from pathlib import Path
import re
R=Path(__file__).resolve().parents[1]
proto=(R/"core/include/oxrmp/remote_native_inventory.hpp").read_text()
allow=proto[proto.index("constexpr bool deferred("):proto.index("// Closed inventory vocabulary")]
assert set(re.findall(r"na::Verb::(\w+)",allow))=={"pickup_medkit","use_medkit","use_bandage","pickup_weapon","pickup_ammo"}
assert "na::consume_verb(op)" in allow and "na::echo_verb(op)" in allow and "na::medusa_verb(op)" in allow and "na::jacket_verb(op)" in allow and "box_action(op)" in allow
assert "drop_supply(op)" in allow and "pickup_supply(op)" in allow and "drop_equipment(op)" in allow
assert "return na::jacket_drop_verb(op)||na::echo_drop_verb(op);" in proto
closed=proto[proto.index("constexpr bool drop_supply("):proto.index("constexpr personal::Kind supply_kind(")]
assert set(re.findall(r"na::Verb::(\w+)",closed))=={"drop_medkit","drop_bandage","pickup_medkit","pickup_bandage"}
assert "na::extended_verb(op)&&na::extended_drop(op)" in closed and "na::extended_verb(op)&&!na::extended_drop(op)" in closed
box=proto[proto.index("constexpr bool box_action("):proto.index("constexpr personal::Kind box_kind(")]
assert set(re.findall(r"na::Verb::(\w+)",box))=={"take_box_medkit","take_box_bandage"} and "na::expanded_box_verb(op)" in box
assert all(x not in allow for x in ("supported(op)","world_verb(op)","combat_verb(op)","subscribe","equip_pm","cycle_weapon","refresh_weapon","reload_pm","drop_jacket","drop_echo"))
verbs=(R/"core/include/oxrmp/native_guest_action.hpp").read_text()
assert "constexpr bool echo_verb(Verb v){return v==Verb::pickup_echo;}" in verbs and "constexpr bool medusa_verb(Verb v){return v==Verb::pickup_medusa;}" in verbs and "constexpr bool jacket_verb(Verb v){return v==Verb::pickup_jacket;}" in verbs
endpoint=(R/"net/src/checkpoint_native_inventory_endpoint.inc").read_text()
block=endpoint[endpoint.index("if(actual.status==na::Status::pending)"):endpoint.index("return complete_checkpoint_native_inventory(receipt,lease,actual)")]
for x in ("empty.status=na::Status::denied","ri::deferred(req.verb)&&ri::restricted(empty)","na::wire::encode(ri::receipt(req.ack,req.ordinal,empty))","na::wire::encode(ri::receipt(req.ack,req.ordinal,{na::Status::denied}))","!expected.empty()&&observed==expected","actual={na::Status::recovery}"):
    assert x in block,x
assert block.count("return true;")==1
print("REMOTE_NATIVE_DEFERRED_PICKUP_SOURCE_OK exact reviewed original physical pending providers only, entire empty receipt shape, unexpected verbs/data recover")
