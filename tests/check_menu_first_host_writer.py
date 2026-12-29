#!/usr/bin/env python3
"""A real explicit native New Game may publish one safe first host checkpoint."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
menu=(a/'coop_menu.hpp').read_text()
order(menu,'inline void finish_host_route(Dialog& d,Entry entry) {','d.HideDialog()', 'native_create_entry(entry==Entry::create&&!g_pGameLevel)', 'entry==Entry::continue_campaign','OXRMPShowStockLoad()','entry==Entry::create&&!g_pGameLevel','epi_new_game')
session=(a/'menu_session.inc').read_text()
order(session,'bool native_menu_host_requested()', 'selected.role==Role::host&&selected.shared_campaign','void native_create_entry(bool requested)', 'requested&&native_menu_host_requested()', 'bool take_native_create_entry()', 'native_create_pending&&native_menu_host_requested()', 'native_create_pending=false;return requested;', 'void select(', 'native_create_pending=false;')
native=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(native,'struct MenuNewGame','pending_inventory::ReaderWorld before,complete;', 'std::optional<MenuNewGame> menu_new_game','reject_native_create_fallback()', 'take_native_create_entry()', 'local_lineage_new_game()', 'menu_new_game.reset()', 'take_native_create_entry()', 'native_reader_world()', 'MenuNewGame{before,{}', 'local_lineage_new_game_completed()', 'Kind::unmarked', 'history.scene!=menu_new_game->before.scene', 'history.load<=menu_new_game->before.load','menu_new_game->complete=history')
order(native,'bool first_host_writer_entered()', 'r.first_writer->entered', 'r.first_writer->history==native_reader_world()', 'r.first_writer->generation==baseline_sequence+1', 'bool enter_rejoin_writer(', 'if(r.first_writer)', 'r.first_writer->slot!=local_slot', 'Kind::unmarked', 'r.first_writer->owner==host_writer_scope()', 'private_owner_retired()', 'return r.first_writer->entered=true')
order(native,'void menu_first_export(', 'Kind::unmarked','native_reader_world()==pending.complete', 'native_write_blocked()', 'native_custody_clear()', 'safe_save()', 'Device.Paused()', 'pending_inventory::managed_requested()', 'private_owner_retired()', 'matching_host_actor()', 'host_writer_scope()', 'server.ID_to_entity(0)!=story', 'pending.stable=owner', 't-pending.since<1500', 'menu_new_game.reset(); // one attempt','std::random_device', 'slot="oxrmp_cp_154_', 'valid_slot(slot)', 'Runtime::FirstWriter', 'host_save_started()', 'oxrmp_checkpoint(slot.c_str(),true)', 'r.first_writer->entered', 'host_save_completed()', 'r.first_writer.reset()')
order(native,'bool recovery_image(', 'menu_new_game.reset()', 'take_native_create_entry()', 'private_loaded.clear()')
order(native,'remote_manual_tick(t);','menu_first_export(t);','menu_rejoin_export(t);')
patch=(r/'tools/patch_checkpoints.py').read_text()
order(patch,'oxrmp_cp_154_', '!rejoin', 'firstHost=exclusive && rejoin && oxrmp::party_rollback::first_host_writer_entered()', 'local_lineage_for_write(verify && (!exclusive || firstHost))', '!lineage && (firstHost || oxrmp::party_rollback::preserve_marked_lineage())', 'writeOXRMPChunk(oxrmp::dropin_lineage::tag', 'if (!new_only) oxrmp::party_rollback::reject_native_create_fallback()')
completion=(r/'tools/patch_transfer_preview.py').read_text()
order(completion,'local_lineage_new_game()', 'New game is successfully created!', 'managed_emission_native_history_loaded()', 'local_lineage_new_game_completed()')
print('MENU_FIRST_HOST_WRITER_SOURCE_OK explicit stock Create/new-only intent, exact actual scene/read completion, one safe exclusive common first writer; no Continue or failed load fallback')

# Separate, explicit cold Continue can publish a fresh common source from
# the exact original loaded checkpoint, not a New Game or old socket.
order(menu,'inline void finish_host_route(Dialog& d,Entry entry) {','native_continue_entry(entry==Entry::continue_campaign&&!g_pGameLevel)','OXRMPShowStockLoad()')
order(session,'void native_continue_entry(bool requested)','requested&&native_menu_host_requested()','bool take_native_continue_entry()','native_continue_pending&&native_menu_host_requested()','native_continue_pending=false;return requested;','void select(','native_continue_pending=false;')
order(native,'struct MenuContinue','pending_inventory::ReaderWorld before','std::optional<pending_inventory::LoadedCheckpoint> selected','std::optional<MenuContinue> menu_continue')
order(native,'void host_save_started()','menu_continue.reset()','bool reject_native_continue_fallback()','take_native_continue_entry()','impl::menu_continue_reading','menu_continue.reset()','void local_lineage_new_game()','menu_continue.reset()','take_native_continue_entry()')
order(native,'void manual_cross_scene_birth','menu_continue.reset()','void manual_cross_scene_teardown','menu_continue.reset()','void manual_cross_load_returned','menu_continue->selected','menu_continue->returned=true')
order(native,'bool enter_rejoin_writer','if(r.first_writer)','if(r.continue_writer)','menu_loaded_group_scope()','menu_host_loaded_group::same','private_owner_retired()','r.continue_writer->entered=true','if(r.late_writer)')
order(native,'void menu_continue_export','pending.returned','native_reader_world()==pending.selected->reader','menu_loaded_group_scope()','same_loaded_checkpoint','native::remote_load_no_guests()','native_checkpoint_inputs_blocked(false)','native_custody_clear()','pending.stable','t-pending.since<1500','std::random_device','valid_slot(slot)','Runtime::ContinueWriter','host_save_started()','oxrmp_checkpoint(slot.c_str(),true)','r.continue_writer->entered','host_save_completed()')
order(native,'bool recovery_image(','menu_continue.reset()','take_native_continue_entry()','private_loaded.begin','const bool native_input','if(explicit_continue','!tagged','!native::session_ready()','MenuContinue{')
order(native,'void loaded(','menu_continue_reading=false','private_loaded.finish','private_route_native::loaded_checkpoint','if(menu_continue)','native_reader_world()','menu_continue->selected=*actual','if(cold_load)')
order(native,'remote_manual_tick(t);','menu_first_export(t);','menu_continue_export(t);','menu_rejoin_export(t);')
assert 'bool reject_native_continue_fallback()' in (a/'party_rollback_hooks.hpp').read_text()
order(patch,'oxrmp_pinned_required','oxrmp_arrival_required','reject_native_continue_fallback()','no new-game fallback')
print('MENU_COLD_CONTINUE_SOURCE_OK explicit cold Continue, actual marked stock reader and load-return, complete dormant group, no-clobber fresh writer and no implicit new world')

# Cold Continue binds the in-memory stock read to the archived full roster
# at the writer entrance (not just to a 64-bit checkpoint key).
reader=(a/'pending_inventory_startup.hpp').read_text()
order(reader,'checkpoint_digest::sha256(bytes,n)','pending_=Pending','pending->stock_image')
order(native,'if(explicit_continue&&native_input','MenuContinue{slot','if(native_input&&dropin_local::opt_in()')
order(native,'if(r.continue_writer){','menu_loaded_group_scope()','unused_for_closed_group()','continue_receipt_matches(scope->transfer,scope->reader.stock_image','return r.continue_writer->entered=true')
order(native,'void menu_continue_export','same_loaded_checkpoint(scope->reader,*pending.selected)','menu_continue.reset();','Runtime::ContinueWriter{','host_save_started()')
archive=(a/'remote_common_archive.hpp').read_text()
order(archive,'inline bool continue_receipt_matches','inspect_digest','probe.image!=stock','if(!probe.receipt)return probe.absent','m.campaign==campaign','m.world==world','m.target.adapter==profile.adapter','m.base.level==key.level','m.base.receipt==key.receipt','m.base.byte_count==key.byte_count','matches_group')
