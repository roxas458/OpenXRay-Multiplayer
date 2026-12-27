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
        "if(exact_native_witness)","observer_owner()","pending_inventory::managed_first_kit()", "personal_checkpoint_native::unused_sealed()",
        "observer_checkpoint.await_first(*owner,life,candidate,*kit)", "else if(r.observer_checkpoint.arm(")
assert "void fence_local" in native and "r.observer_checkpoint.fence()" in native
receipt=fn(native,"bool managed_first_enrolled(","void managed_presence(")
ordered(receipt,"session()","r.managed_frozen","r.package->base==base","managed_requested()","observer_owner()",
        "observer_checkpoint.confirm_first(")
provider=read("adapters/openxray16/personal_checkpoint_native.hpp")
assert "current_&&attempted_&&sealed_&&current_->state==CaptureState::unused" in provider
startup=read("adapters/openxray16/pending_inventory_startup.hpp")
assert "mode==Approval::first&&pristine&&!known" in startup
prepare=read("adapters/openxray16/pending_inventory_activation.hpp")
ordered(prepare,"class FirstEnrollment final","bool consume(","std::exchange(spent_,true)",
        "inline std::optional<std::vector<personal::CheckpointMember>> prepare(",
        "if(initial)initial->reset()","exact_group(group,party,managed)&&witness()","approval!=Approval::first",
        "kit==personal::StarterKit::managed_armed","first_equipment_ready()","store.join(key_member,personal::Arrival::first","created.status!=personal::Status::created",
        "store.seal_checkpoint(","store.load_checkpoint(profile,campaign,key)",
        "sealed.status==personal::Status::created","expected_revision==1","personal::managed_recipe(kit)",
        "initial->emplace(FirstEnrollment(")
pending=read("adapters/openxray16/pending_inventory_native.inc")
ordered(pending,"managed_first_kit() noexcept","managed-first","StarterKit::managed_supplies","managed-first-armed","StarterKit::managed_armed")
acquire=fn(pending,"std::optional<personal::State> acquire(","bool confirm_first(")
ordered(acquire,"current_anchor(&key)","native::observer_action_binding(lease)","native::observer_control_active(lease)",
        "managed_first_kit()","!known_&&pristine_namespace()","first_equipment_ready()&&witness()&&pristine_namespace()",
        "prepare(store","true,&first,kit,fresh_equipment","live_transport_world()","!witness()","custody_.acquire(","if(state)",
        "if(first)pending_first_.emplace(")
assert "managed_first_enrolled(" not in acquire
confirm_actual=fn(pending,"bool confirm_first(","bool bind_view(")
ordered(confirm_actual,"std::move(*pending_first_)","pending_first_.reset()","pending.owner.same(owner)","view_life_.same(owner)",
        "active_anchor()","package.base==pending.base","managed_source(*a)","source->member.state==audited","custody_.snapshot_live(","party_rollback::managed_first_enrolled(")
assert "clear_view(){pending_first_.reset()" in pending
managed=read("adapters/openxray16/managed_ruck_registry.inc")
frame=read("adapters/openxray16/native_guest_managed_frame.inc")
ordered(frame,"bool begin_managed(","install_ruck(*r)","activate_body(role)","bind_profile_wounds(*r,wound_step)","controller.open(")
ordered(managed,"const auto preflight=","find(h)","gate_ready()","StockRuck trial(","trial.prepare(personal::managed_armed_starter())",
        "pending_inventory::acquire_managed(lease,member,owner,preflight)","managed_first_pending(owner)","inventory_source.wounds.reset()","bag->prepare(inventory_source)","bag->link(","complete_supply_scene(r)",
        "bind_managed_view(owner","const auto stocked=complete_supply_scene(r)","*stocked==inventory_source","confirm_managed_first(owner,*stocked)","cancel.done=true")
store=read("core/src/personal_profile_store.cpp")
ordered(store,"Store::access(","kit==StarterKit::managed_armed&&(visit!=Arrival::first||next)","fresh_namespace=fs::create_directory(dir)",
        "kit==StarterKit::managed_armed&&!fresh_namespace","Status::conflict","Guard lock(","visit!=Arrival::first||next", "kit==StarterKit::managed_armed&&files","managed_recipe(kit)")
launcher=read("tools/start-native-host-contact.ps1")
ordered(launcher,"ValidateSet('first','first-armed','returning')","function Get-OxrContactLaunch","$role -eq 'host'","$inventory -eq 'first-armed'",
        "EnumerateFileSystemEntries($p.Home)","oxrmp-personal-v1","Get-OxrFixtureLaunch $p host","'managed-'+$inventory")
assert "first-armed" not in read("tools/start-local-dropin.ps1")
gate=read("adapters/openxray16/host_only_rollback.hpp")
regular=fn(gate,"bool arm(","bool await_first(")
ordered(regular,"fence()","greatest_generation_","greatest_generation_=","local_checkpoint(c,&party)")
reservation=fn(gate,"bool await_first(","bool confirm_first(")
ordered(reservation,"fence()","managed_supplies","native_source(","greatest_generation_=",
        "dropin_member::binding(","file_type::not_found","Status::missing","first_=First")
confirm=fn(gate,"bool confirm_first(","take_death()")
ordered(confirm,"std::move(first_)","first_.reset()","owner_->same(owner)","Life::alive","package.base==base",
        "native_source(","local_checkpoint(","matching_binding(","expected_revision!=1","managed_recipe(saved->kit)",
        "receipt.consume(","armed_=Armed")
assert "first_.reset()" in fn(gate,"void fence()","bool arm(")
assert "positive_=false;first_.reset()" in gate
print("FIRST_MANAGED_ENROLLMENT_SOURCE_OK pristine verified writer, native actual captured bag, explicit fresh selected starter, no ordinary re-arm")
