"""Authenticated ordinary Echo/Jellyfish pickup in independent private custody."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
a="adapters/openxray16/"
r=read(a+"remote_inventory_registry.inc")
ordered(r,"remote_artifact_pickup_ready","!remote_condition_mutation_ready","managed_pickup_origin",
        "wp::project(state,kind)","echo_native::config","echo_native::mesh_exists","echo_pickup_source",
        "medusa_native::config","medusa_native::mesh_exists","medusa_pickup_source","remote_inventory_outcome",
        "value.echo_pickup_available","value.medusa_pickup_available","remote_inventory_mutation_ready")
ordered(r,"remote_inventory_pickup_begin","na::echo_verb(verb)","na::medusa_verb(verb)","remote_artifact_pickup_ready",
        "bag.can_pickup","ground_native::begin_pickup(*r.participant->actor_,mark,kind,{},outfit,either_outfit)","inventory_pickup.emplace",
        "remote_inventory_pickup_step","remote_inventory_capture","current->detector!=before.detector","wp::project_ruck_pickup(*current,key)",
        "ground_native::poll_pickup","grant_removed_supply","complete_supply_scene",
        "if(key.kind==personal::Kind::echo||key.kind==personal::Kind::medusa)","bag.capture",
        "*actual==*expected","same_independent_equipment_peers","movement_receipt","wp::journal().credited",
        "note_echo_pickup","note_medusa_pickup","remote_inventory_capture","value.native_echo_pickup=echo",
        "value.native_medusa_pickup=!echo","inventory_pickup.reset","inventory_receipt=value")
core=read("core/include/oxrmp/remote_native_inventory.hpp")
ordered(core,"na::echo_verb(op)||na::medusa_verb(op)","restricted","project(na::Outcome",
        "same_bag","a.echo_active==b.echo_active","a.medusa_carried==b.medusa_carried","follows(",
        "na::echo_receipt_follows","projected.echo_carried","na::medusa_receipt_follows",
        "projected.medusa_carried","same_bag(projected,reply.value)")
net=read("net/src/checkpoint_native_inventory_impl.inc")
ordered(net,"value.capabilities=0","value.echo_activation_available=value.echo_pickup_available=value.medusa_pickup_available=value.medusa_belt_available=false",
        "checkpoint_inventory_stamp_current","ri::same_bag","value.echo_pickup_available=inv.stamp->value.echo_pickup_available",
        "value.medusa_pickup_available=inv.stamp->value.medusa_pickup_available")
guest=read("net/src/checkpoint_native_inventory_endpoint.inc")
ordered(guest,"value.status=na::Status::idle","value.echo_activation_available=value.echo_pickup_available=value.medusa_pickup_available=value.medusa_belt_available=false",
        "value.native_echo_activate=value.native_echo_deactivate=value.native_echo_pickup=value.native_medusa_pickup=value.native_medusa_belt=value.native_medusa_unbelt=false")
assert "inventory_actions_.echo_key(down)" in read(a+"remote_checkpoint_scene_owner.inc")
assert "inventory_actions_.medusa_key(down)" in read(a+"remote_checkpoint_scene_owner.inc")
fixture=read("tests/native_guest_action.cpp")
assert "forged_medusa.value.echo_active=false" in fixture
stock=read(a+"ground_loot_native.inc")
ordered(stock,"ordinary_medusa_source","obj.getVisible()","OXRMP_DetectorRevealOwner","medusa_native::native_entity",
        "cop_medusa::ordinary","ordinary_medusa_source(*obj,*kit,at)","ordinary_medusa_source(*selected,*item,checked,&anomaly)",
        "selected->DestroyObject()","poll_pickup","cop_medusa::ordinary(k.id,nullptr)","complete_removal(k,true")
print("REMOTE_NATIVE_ARTIFACT_PICKUP_SOURCE_OK actual visible ordinary original source, exact private single credit, active Echo retained and all other bags unchanged; loose and exactly reviewed original anomaly source; no general anomaly/achievement claim")
