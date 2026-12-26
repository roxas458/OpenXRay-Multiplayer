#!/usr/bin/env python3
"""Read-only actual native OP12 host provider activation and final receipt."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        idx=s.find(token,start);assert idx>=0,token
        start=idx+len(token)
reg=read("adapters/openxray16/managed_medkit_registry.inc")
ready=reg.split("bool managed_jacket_drop_ready(")[1].split("native_guest_action::Caps managed_action_caps")[0]
ordered(ready,"managed_action_context()","managed_world_drop_blocked()","managed_world_jacket_drop_available(exact)","role_life.mark()","verified_managed_motion_scope","same_owner_scope(*admitted,exact)","acknowledged_motion","role_life.mark().same(owner)","medkit.active()","drop_pending","wound_medicine_.active()","managed_medkit_inventory(*r)","state->outfit","count_kind(*state,personal::Kind::jacket)!=1","managed_drop_site(*r)","can_drop_jacket(*state","exact_supply(*r,e)","owned_supply(*r,e,t,b)")
# Before native readback only coarse provider evidence; no claimed applied
# from a transport press, no hand/armor slot update and no immediate begin.
map=reg.split("static native_guest_action::Outcome world_drop_outcome")[1].split("case Status::recovery")[0]
ordered(map,"result.moved_kind==personal::Kind::jacket","result.status!=Status::applied","result.moved_box","!result.jacket_known","if(result.moved_drop)","result.moved_before!=1","result.jacket_carried","value.native_jacket_drop=true","else{","result.moved_before!=0","!result.jacket_carried","value.native_jacket_pickup=true","return value;")
ordered(reg,"set_native_guest_jacket_drop_host(lease,r->managed->action_receipt->status!=na::Status::recovery","if(r->managed->drop_pending)","verified_managed_motion_scope","acknowledged_motion","poll_managed_world_drop(*admitted)","outcome.status==na::Status::pending","managed_medkit_inventory(*r)","known_supply_outcome(outcome.status,*state)","complete.jacket_carried==outcome.jacket_carried","complete.native_jacket_drop=outcome.native_jacket_drop","na::matches_verb(na::Verb::drop_jacket,complete)","na::valid(complete)","jacket_drop_pending!=outcome.native_jacket_drop","managed_world_postcondition_fault(*admitted,mark)","jacket_drop_pending=false","set_native_guest_jacket_drop_host","complete_native_guest_action(lease,outcome)")
ordered(reg,"set_native_guest_jacket_drop_host(lease,managed_jacket_drop_ready(h,lease,binding,exact_scope))","handle_native_guest_action","accepted.lease().same_lifetime(lease)","verified_managed_motion_scope","acknowledged_motion","nr::follows(req.scope,ack->scope)","managed_medkit_inventory(*row)","if(verb==na::Verb::drop_jacket)","!denied.jacket_known||!denied.jacket_carried","managed_jacket_drop_ready(h,lease,binding,*admitted)","begin_managed_world_drop(*admitted,personal::Kind::jacket)","role_life.mark().same(owner)","jacket_drop_pending=row->managed->drop_pending","outcome.status==na::Status::applied","managed_world_postcondition_fault(*admitted,owner)")
assert "jacket_drop_pending{}" in read("adapters/openxray16/native_guest_registry.hpp")
assert "SDL_SCANCODE_9" in read("adapters/openxray16/static_surface_native.inc")
assert "na::Verb::drop_jacket" in reg and "9: drop carried outfit" in read("adapters/openxray16/managed_action_display.hpp")
print("NATIVE_JACKET_DROP_ACTIVATION_SOURCE_OK scoped actual provider, exact deferred native public promotion and full private post-readback, independent 9 key, old 0 pickup")
