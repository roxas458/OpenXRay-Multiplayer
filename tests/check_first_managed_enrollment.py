#!/usr/bin/env python3
"""Verify the actual first private enrollment -> native checkpoint gate seams."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(name):return (root/name).read_text(encoding="utf-8-sig")
def ordered(s,*keys):
    at=0
    for key in keys:at=s.index(key,at)+len(key)
def fn(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
native=read("adapters/openxray16/party_rollback_runtime.inc")
publish=fn(native,"bool publish_local()","void host_save_completed()")
ordered(publish,"personal_checkpoint_native::seal(","dropin_local::publish(","r.package=*m;",
        "if(exact_native_witness)","observer_owner()","managed-first", "personal_checkpoint_native::unused_sealed()",
        "observer_checkpoint.await_first(", "else if(r.observer_checkpoint.arm(")
assert "void fence_local" in native and "r.observer_checkpoint.fence()" in native
receipt=fn(native,"void managed_first_enrolled(","void managed_presence(")
ordered(receipt,"session()","r.managed_frozen","r.package->base==base","managed_requested()","observer_owner()",
        "observer_checkpoint.confirm_first(")
provider=read("adapters/openxray16/personal_checkpoint_native.hpp")
assert "current_&&attempted_&&sealed_&&current_->state==CaptureState::unused" in provider
startup=read("adapters/openxray16/pending_inventory_startup.hpp")
assert "mode==Approval::first&&pristine&&!known" in startup
prepare=read("adapters/openxray16/pending_inventory_activation.hpp")
ordered(prepare,"class FirstEnrollment final","bool consume(","std::exchange(spent_,true)",
        "inline std::optional<std::vector<personal::CheckpointMember>> prepare(",
        "if(initial)initial->reset()","exact_group(group,member,managed)&&witness()","approval!=Approval::first",
        "store.join(member,personal::Arrival::first","created.status!=personal::Status::created",
        "store.seal_checkpoint(","store.load_checkpoint(profile,campaign,key)",
        "sealed.status==personal::Status::created","expected_revision==1","personal::managed_starter()",
        "initial->emplace(FirstEnrollment(")
acquire=fn(read("adapters/openxray16/pending_inventory_native.inc"),"std::optional<personal::State> acquire(","bool bind_view(")
ordered(acquire,"current_anchor()","native::observer_action_binding(lease)","native::observer_control_active(lease)",
        "prepare(store","true,&first","live_transport_world()","!witness()","custody_.acquire(","if(state)",
        "if(first)party_rollback::managed_first_enrolled(")
managed=read("adapters/openxray16/managed_ruck_registry.inc")
frame=read("adapters/openxray16/native_guest_managed_frame.inc")
ordered(frame,"bool begin_managed(","install_ruck(*r)","activate_body(role)")
assert "pending_inventory::acquire_managed(" in managed
gate=read("adapters/openxray16/host_only_rollback.hpp")
regular=fn(gate,"bool arm(","bool await_first(")
ordered(regular,"fence()","greatest_generation_","greatest_generation_=","local_checkpoint(c)")
reservation=fn(gate,"bool await_first(","bool confirm_first(")
ordered(reservation,"fence()","managed_supplies","native_source(","greatest_generation_=",
        "dropin_member::binding(","file_type::not_found","Status::missing","first_=First")
confirm=fn(gate,"bool confirm_first(","take_death()")
ordered(confirm,"std::move(first_)","first_.reset()","owner_->same(owner)","Life::alive","package.base==base",
        "native_source(","local_checkpoint(","matching_binding(","expected_revision!=1","managed_starter()",
        "receipt.consume(","armed_=Armed")
assert "first_.reset()" in fn(gate,"void fence()","bool arm(")
assert "positive_=false;first_.reset()" in gate
print("FIRST_MANAGED_ENROLLMENT_SOURCE_OK pristine verified writer, one newly sealed paired starter group, no ordinary re-arm")
