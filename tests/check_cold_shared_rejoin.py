#!/usr/bin/env python3
"""Read-only integration check: cold title host load, exact stock group, native export."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*keys):
    at=0
    for key in keys:at=s.index(key,at)+len(key)
rollback=read("adapters/openxray16/party_rollback_runtime.inc")
reader=between(rollback,"bool recovery_image(","void loaded(")
ordered(reader,"private_route_native::load_input(","native_shutdown()","private_loaded.clear()",
        'menu_session::launch_value("OXRMP_MODE")',"private_loaded.begin(","!tagged","!native::session_ready()",
        "!r.manual_rejoin","!cross_load","managed_requested()","wants_campaign()","checkpoint_options::shared()",
        "io::separate(","ColdLoad::input(","scene_serial(&Level())","managed_first_kit()")
context=between(rollback,"std::optional<host_only_rollback::Context> observer_context(","bool safe_recovery_slot(")
ordered(context,"observer_owner(closed,authenticated_remote)","dropin_local::configured()","pending_inventory::managed_requested()","pending_inventory::managed_first_kit()")
publish=between(rollback,"bool publish_local()","void host_save_completed()")
ordered(publish,"if(!exact_native_witness)","r.manual_rejoin->pristine_first()","observer_context()","host_loaded_checkpoint()","publication_current(",
        "personal_checkpoint_native::seal(","dropin_local::publish(","unused_sealed()","await_first(")
loaded=between(rollback,"void loaded(","void event_ended(")
# World GUID and a stock actor ID are reusable. Native reader proof must
# not remain complete if actual canonical ALife membership failed, or be
# accepted by a later Level birth / completed stock load.
witness=read("adapters/openxray16/pending_inventory_startup.hpp")
assert "struct ReaderWorld" in witness and "ReaderWorld reader" in witness
ordered(witness,"bool begin(","!before.scene","pending_=Pending{", "bool finish(", "pending->before.scene!=after.scene", "after.load!=pending->before.load+1", "complete_=LoadedCheckpoint", "std::optional<LoadedCheckpoint> current(", "complete_->reader==live")
assert "ReaderWorld native_reader_world()" in rollback
ordered(reader,"private_loaded.begin(slot,bytes,n,native_reader_world())","!tagged","!native::session_ready()")
current=between(rollback,"std::optional<pending_inventory::LoadedCheckpoint> host_loaded_checkpoint()", "void manual_load_requested(")
ordered(current,"sim->graph().actor()","!actor->m_bALifeControl","sim->objects().object(actor->ID,true)!=actor","private_loaded.current(","native_reader_world()")
ordered(loaded,"managed_emission_native_history_loaded()", "actor->m_bALifeControl", "sim->objects().object(actor->ID,true)!=actor", "private_loaded.finish(","private_loaded.current(","private_route_native::loaded_checkpoint(",
        "if(cold_load)","launch_value(","scene_serial(","private_route_native::arrival_rejoin_waiting()",
        "Profile target","cold_load->loaded(")
returned=between(rollback,"void manual_cross_load_returned(","std::optional<personal_checkpoint_native::Capture> manual_rejoin_capture(")
ordered(returned,"scene_serial(scene)","cold_load->returned(birth)")
assert "manual_cross_load_returned(this)" in read("tools/patch_openxray.py")
guard=between(rollback,"void manual_cross_scene_birth(","void manual_cross_load_returned(")
assert "cold_load&&!cold_load->scene(birth)" in guard and "cold_load&&retiring" in guard
tick=rollback[rollback.index("void tick(){"):]
ordered(tick,"if(cold_load)","cold_load->expired(t)","r.package","r.manual_rejoin","cross_load",
        "arrival_rejoin_waiting()","checkpoint_options::shared()","cold_load->awaiting_owner()","safe_save()",
        "companion_authority().open()","ordinary_host_pending()","observer_context()","private_owner_retired()","Life::alive",
        "host_loaded_checkpoint()","scene_serial(","std::random_device","cold_load->adopt(","cold_load.reset()","rejoin_export(t)")
assert "cold_load.reset();" in between(rollback,"void host_save_started()","void local_lineage_new_game()")
assert "cold_load.reset();" in between(rollback,"void local_lineage_new_game()","void local_lineage_loaded(")
assert "cold_load.reset();" in between(rollback,"bool begin_travel(bool remote_carry)","bool awaiting_actor()")
cold=read("adapters/openxray16/cold_shared_rejoin.hpp")
assert "const void*" not in cold and "Context source_" not in cold and "Owner source_" not in cold
ordered(cold,"bool facts_valid(","f.actor==0","bool same_facts(","same_checkpoint(","std::optional<personal::Binding> binding(",
        "dropin_member::binding(","std::optional<pending_inventory::Members> group(","store.load_checkpoint(","exact_group(")
ordered(cold,"static std::optional<ColdLoad> input(","seeded(transfer)","marker(transfer)","personal::managed_kit(*first_kit)","pristine_private_namespace(transfer)",
        "bool loaded(","source_slot_!=slot","scene(birth)","group(target,actual)","first_kit_","pristine_first_checkpoint(","Phase::loaded","bool returned(","Phase::returned",
        "std::optional<Run> adopt(","scene(birth)","live.owner.valid()","same_facts(actual)","group(live.target,actual)",
        "same_members(","live.first_kit!=first_kit_","pristine_first_checkpoint(","Run result(live,","pristine_first_kit_","cold_nonce_=nonce","Phase::restored")
assert "Store::join" not in cold and "personal::starter" not in cold and "candidate.bin" not in cold
manual=read("adapters/openxray16/manual_shared_rejoin.hpp")
pristine=between(manual,"inline bool pristine_first_checkpoint(","class Run final")
ordered(pristine,"pristine_private_namespace(transfer)","dropin_member::binding(","matching_binding(","store.load_checkpoint(","Status::missing","pristine_private_namespace(transfer)")
ordered(manual,"friend class ColdLoad;","cold_nonce_","pristine_first_kit_","live.first_kit==pristine_first_kit_","bool group_exact(","pristine_first_checkpoint(","group_exact(actual)","writer_slot_=\"oxrmp_cp_153_","if(cold_nonce_)","valid_slot(writer_slot_)")
ordered(between(manual,"std::optional<Capture> take(","bool enter("),"current(live,actual)","pristine_first_kit_?Capture{personal_checkpoint_native::CaptureState::unused", "CaptureState::captured", "Phase::captured")
# The private provider can consume a *verified unused* cold writer receipt, but
# it must still be explicit first and completely absent native/durable custody.
provider=read("adapters/openxray16/pending_inventory_native.inc")
unused=between(provider,"if(auto manual=party_rollback::manual_rejoin_capture())","if(auto arrived=private_route_native::capture_for_writer())")
ordered(unused,"manual->state==CaptureState::unused","managed_first_kit()","!known_","!book_","!custody_.engaged()","manual->members.empty()","pristine_namespace()","frozen_=false;capture_pending_=false;","return std::move(*manual)")
assert "Store::join" not in manual
# Process-local epoch/generation may repeat with identical serialized bytes.
# Only a new exact death/group may read an already identical reserved slot.
recovery=read("adapters/openxray16/host_only_recovery.hpp")
prepare=between(recovery,"std::optional<Command> prepare(","bool authorize(")
ordered(prepare,"if(!offered())","exact_dead(live,life)","io::separate(","slot_name(","valid_slot(slot)",
        "command_=Command","std::filesystem::symlink_status(file)","disk_exact()","else{","checkpoint_file::publish(","disk_exact()","Phase::queued")
disk=between(recovery,"bool disk_exact()","bool exact_stock(")
ordered(disk,"safe_dir(","ordinary(file,false)","hard_link_count(file)==1","equal_bytes(")
authorize=between(recovery,"bool authorize(","party_disk::Pinned loading(")
ordered(authorize,"exact_dead(live,life)","disk_exact()","Phase::authorized")
# Extracted writer-guard fixture uses the actual first-wave book, not a
# silently missing declaration or optimistic stub after recent integration.
fixture=read("tests/native_managed_checkpoint_guard.inc")
assert '#include "managed_scripted_first_wave.hpp"' in fixture
ordered(fixture,"first_wave_book().born(wave)","party_rollback::native_write_blocked()", "native::host=false", "native::host=true", "!se::first_wave_book().end(wave.serial,wave.world.scene+1", "first_wave_book().end(wave.serial,wave.world.scene,wave.world.load)")
print("COLD_SHARED_REJOIN_SOURCE_OK actual cold reader/scene, exact prior group or explicit pristine first, one exclusive writer; no guest mint")
