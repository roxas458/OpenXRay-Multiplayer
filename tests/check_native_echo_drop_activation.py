#!/usr/bin/env python3
"""Read-only actual native OP14 passive Echo drop owner-frame activation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        idx=s.find(token,start);assert idx>=0,token
        start=idx+len(token)
reg=read("adapters/openxray16/managed_medkit_registry.inc")
ready=reg.split("bool managed_echo_drop_ready(")[1].split("native_guest_action::Caps managed_action_caps")[0]
ordered(ready,"managed_action_context()","managed_world_drop_blocked()","managed_world_echo_drop_available(exact)","role_life.mark()","verified_managed_motion_scope","same_owner_scope(*admitted,exact)","acknowledged_motion","role_life.mark().same(owner)","medkit.active()","drop_pending","wound_medicine_.active()","managed_medkit_inventory(*r)","state->detector","count_kind(*state,personal::Kind::echo)!=1","managed_drop_site(*r)","can_drop_echo(*state","exact_supply(*r,e)","owned_supply(*r,e,t,b)")
# Actual frozen existing local model/stock shape is checked without creating
# a duplicate renderer resource or loading ordinary detector sounds each frame.
assert "create_echo_local(" not in ready and "world_loader_ready(" not in ready
coarse=reg.split("static native_guest_action::Outcome world_drop_outcome")[1].split("case Status::recovery")[0]
ordered(coarse,"value.echo_known=result.echo_known;value.echo_carried=result.echo_carried","if(result.moved_kind==personal::Kind::echo)","result.status!=Status::applied","result.moved_box","!result.echo_known","if(result.moved_drop)","result.moved_before!=1","result.echo_carried","value.native_echo_drop=true","result.moved_before!=0","!result.echo_carried","value.native_echo_pickup=true","return value;")
ordered(reg,"set_native_guest_echo_drop_host(lease,r->managed->action_receipt->status!=na::Status::recovery","if(r->managed->drop_pending)","verified_managed_motion_scope","acknowledged_motion","poll_managed_world_drop(*admitted)","outcome.status==na::Status::pending","managed_medkit_inventory(*r)","known_supply_outcome(outcome.status,*state)","complete.echo_carried==outcome.echo_carried","complete.native_echo_drop=outcome.native_echo_drop","na::matches_verb(na::Verb::drop_echo,complete)","na::valid(complete)","echo_drop_pending!=outcome.native_echo_drop","managed_world_postcondition_fault(*admitted,mark)","echo_drop_pending=false","set_native_guest_echo_drop_host","complete_native_guest_action(lease,outcome)")
ordered(reg,"set_native_guest_echo_drop_host(lease,managed_echo_drop_ready(h,lease,binding,exact_scope))","handle_native_guest_action","accepted.lease().same_lifetime(lease)","verified_managed_motion_scope","acknowledged_motion","nr::follows(req.scope,ack->scope)","managed_medkit_inventory(*row)","if(verb==na::Verb::drop_echo)","!denied.echo_known||!denied.echo_carried","managed_echo_drop_ready(h,lease,binding,*admitted)","begin_managed_world_drop(*admitted,personal::Kind::echo)","role_life.mark().same(owner)","echo_drop_pending=row->managed->drop_pending","outcome.status==na::Status::applied","managed_world_postcondition_fault(*admitted,owner)")
assert "echo_drop_pending{}" in read("adapters/openxray16/native_guest_registry.hpp")
ui=read("adapters/openxray16/static_surface_native.inc");assert "SDL_SCANCODE_LEFTBRACKET" in ui and "SDL_SCANCODE_RIGHTBRACKET" in ui
assert "native_echo_drop" in read("adapters/openxray16/managed_action_display.hpp")
print("NATIVE_ECHO_DROP_ACTIVATION_SOURCE_OK scoped actual provider, deferred same-CSE public promotion and full private post-readback, independent [ / ] inputs; no scan/active detector")
