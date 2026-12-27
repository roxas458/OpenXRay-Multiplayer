#!/usr/bin/env python3
"""Read-only check of the actual stock reader for an already sealed private route."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
from patch_checkpoints import checkpoint_edits
def text(name):return (root/'adapters/openxray16'/name).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
gate=text('personal_route_carry.hpp')
assert 'party_disk::Pinned pin_input(' in gate,'actual native arrival still reopens mutable stock save'
ordered(gate,'party_disk::Pinned pin_input(', 'knows(t)', 'Phase::sealed','reader_pinned_','slot_name(*route_)','reader_pinned_=true','return image_')
ordered(gate,'bool load_input(', 'phase_=Phase::failed','std::move(image_)','reader_pinned_','bytes!=image->bytes.data()','image_valid(image)','phase_=Phase::read','bool stock_loaded(', 'target_current(store)')
run=text('private_route_run.hpp')
assert 'bool requires_reader(const char* slot)' in run,'the consumed arrival reader remains required by a loaded Run'
ordered(run,'bool requires_reader(const char* slot)','!owner()','phase_!=Phase::loaded','expected_slot(slot)','bool completed_reader()','allowed(Phase::loaded)','party_disk::Pinned pin_input(', 'Phase::departing','expected_slot(slot)','gate_->pin_input(*ticket_,slot)')
native=text('private_route_native.inc')
ordered(native,'std::optional<std::string> expected_departure','void departed(bool ok)','expected_departure=pr::slot_name(*run->description())','scenes.departed(actual_scene())','void invalidate()','void abandon_arrival_input()','expected_departure.reset();invalidate()','bool requires_arrival_pin(', '*expected_departure==slot','run->requires_reader(slot)', 'party_disk::Pinned loading_image(', 'run->expected_slot(slot)','scenes.destination(actual_scene())','run->pin_input(slot)')
assert 'expected_departure.reset()' not in native[native.index('void invalidate()'):native.index('void abandon_arrival_input()')]
ordered(native,'bool load_input(', 'if(!run)', '*expected_departure==slot)return false','expected_departure.reset();return true','if(!run->owner_thread())','if(!expected_departure&&run->completed_reader()){abandon_arrival_input();return true;}','if(!expected){abandon_arrival_input();return true;}','!scenes.destination(actual_scene())','run->load_input(')
assert 'private_route_native::abandon_arrival_input()' in text('party_rollback_runtime.inc')
# The pre-freeze bag can differ from the actual final native inverse
# snapshot. Compare the exact final retired custody before the arrival
# group seal AND again before destroying that custody on success.
provider=text('pending_inventory_native.inc')
seal=provider[provider.index('bool route_seal_current('):provider.index('bool route_current(')]
ordered(seal,'route_frozen(src)', 'world_busy()', 'custody_.engaged()', 'managed_source(*route_anchor_)',
        'custody_.snapshot(*durable)', 'private_route_run::same_capture(src.capture,*retired)')
assert 'current_anchor()' not in seal # normal travel has already fenced it
assert 'sealed?route_seal_current(src)' in provider
assert 'party_runtime().route_seal_current(source):runtime().route_seal_current(source)' in provider
ordered(native,'const bool sealed=proof&&run->seal(*proof,&pending_inventory::route_source_frozen)',
        'pending_inventory::finish_route_source(source,sealed,false)', 'if(sealed&&retired)return true')
patched=checkpoint_edits(engine)
stock=patched[engine/'src/xrGame/alife_storage_manager.cpp'].decode()
load=stock[stock.index('bool CALifeStorageManager::load(LPCSTR'):stock.index('void CALifeStorageManager::save(NET_Packet&')]
ordered(load,'private_route_native::requires_arrival_pin(save_name)','party_rollback::loading(save_name)','private_route_native::loading_image(save_name)','arrival_required&&(!arrival_image||party_image)','return false;','const auto stock_image=party_image?party_image:arrival_image','IReader party_reader(stock_image ? const_cast','stock_image ? &party_reader : FS.r_open(file_name)','party_rollback::recovery_image(save_name,stream->begin(),stream->length(),bool(party_image))','arrival_required&&!oxrmp::private_route_native::arrival_input_consumed(save_name)','return false;','unload();','if (!stock_image) FS.r_close(stream)','party_rollback::loaded(save_name,party_image,party_recovery_match)')
update=patched[engine/'src/xrGame/alife_update_manager.cpp'].decode()
ordered(update,'const bool oxrmp_arrival_required=!new_only&&','if (new_only || !CALifeStorageManager::load(game_name))','if (oxrmp_arrival_required)','return;','new_game(game_name)')
reader=(engine/'src/xrCore/FS.h').read_text()
assert 'data = (char*)_data;' in reader and 'IC void* begin() const { return data; }' in reader
print('PRIVATE_ARRIVAL_PIN_SOURCE_OK actual same reserved route/stock reader shares exact immutable image, no mutable-file fallback or new-game replacement')
