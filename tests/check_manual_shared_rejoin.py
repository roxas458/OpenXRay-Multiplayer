#!/usr/bin/env python3
"""Read-only source composition audit for ordinary QuickLoad rejoin."""
from pathlib import Path
import argparse
import sys
import subprocess
import tempfile
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--engine',type=Path,required=True)
args=parser.parse_args()
sys.path.insert(0,str(root/'tools'))
from patch_environment import environment_edits
from patch_native_guest_lifecycle import edits as lifecycle_edits
from patch_checkpoints import checkpoint_edits

def ordered(source,*keys):
    at=0
    for key in keys: at=source.index(key,at)+len(key)

def text(name): return (root/'adapters/openxray16'/name).read_text(encoding='utf-8-sig')
# Read the exact pinned stock revision even if the user's local engine has
# already been patched. Only a temporary source tree is populated; no build.
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
files=('GamePersistent.cpp','ui/UIInventoryUtilities.cpp','alife_storage_manager.h','alife_storage_manager.cpp',
       'alife_update_manager.h','alife_update_manager.cpp','game_sv_single.cpp','Level_network_messages.cpp','Level.cpp','Level_network.cpp',
       'xrServer.h','xrServer.cpp','xrServer_sls_clear.cpp','xrServer_Disconnect.cpp','xrServer_CL_disconnect.cpp',
       'xrServer_CL_connect.cpp','alife_simulator_base.cpp','console_commands.cpp')
with tempfile.TemporaryDirectory(prefix='oxrmp-manual-shared-load-source-') as name:
    engine=Path(name);stockdir=engine/'src/xrGame'
    for file in files:
        path=stockdir/file;path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(subprocess.check_output(['git','-C',str(args.engine),'show',PIN+':src/xrGame/'+file]))
    patch=environment_edits(engine)
    checkpoint=checkpoint_edits(engine)
    # The real composer adds the ordinary runtime include before lifecycle.
    prior={**checkpoint,**patch}
    for file in ('Level.cpp','Level_network.cpp'):
        path=stockdir/file;data=path.read_bytes();nl=b'\r\n' if b'\r\n' in data else b'\n'
        key=b'#include "pch_script.h"';assert data.count(key)==1
        prior[path]=data.replace(key,key+nl+b'#include "runtime_api.hpp"',1)
    patched=lifecycle_edits(engine,prior)
    source=patched[stockdir/'GamePersistent.cpp'].decode().replace('\r\n','\n')
    stock=patched[stockdir/'alife_storage_manager.cpp'].decode()
    console=checkpoint[stockdir/'console_commands.cpp'].decode()
    server=patched[stockdir/'game_sv_single.cpp'].decode()
    messages=checkpoint[stockdir/'Level_network_messages.cpp'].decode()
    route_header=checkpoint[stockdir/'alife_update_manager.h'].decode().replace('\r\n','\n')
    route_stock=checkpoint[stockdir/'alife_update_manager.cpp'].decode().replace('\r\n','\n')

# The read-only same-reader reconnect guard observes the ORIGINAL stock
# simulator flag, not a local route bookkeeping bit. Verify that the exact
# pinned declaration and patched change_level preserve the stock ordering.
ordered(route_header,'bool m_changing_level;','bool change_level(NET_Packet& net_packet);',
        'bool OXRMP_ChangingLevel() const noexcept { return m_changing_level; }')
assert route_header.count('OXRMP_ChangingLevel()')==1
ordered(route_stock,'bool CALifeUpdateManager::change_level(NET_Packet& net_packet)',
        'if (m_changing_level)', 'return (false);',
        'if (!oxrmp::checkpoints::begin_native_route(net_packet)) return false;',
        'funct(&net_packet);','if (!oxrmp::checkpoints::confirmed_route(net_packet)) return false;',
        'if (!oxrmp::checkpoints::after_native_route_callback()) return false;',
        'm_changing_level = true;', 'oxrmp::checkpoints::begin_arrival_witness(autoave_name)',
        'oxrmp::checkpoints::finish_arrival_witness(coop_saved)', 'm_changing_level=false;')
print('STOCK_ROUTE_DEPARTURE_FLAG_SOURCE_OK read-only original simulator flag, unchanged route entry/writer order')
quick=source[source.index('if (E == eQuickLoad)'):source.index('if (E == eDemoStart)')]
ordered(quick,'engine_before(', 'const bool party_event=', 'if (!party_event)', 'manual_load_requested(', 'ordinary_load_begin()',
        'Level().remove_objects()', 'game->restart_simulator(saved_name)', 'manual_load_event_ended()')
ordered(stock,'party_rollback::recovery_image(', 'unload();','groups().on_after_game_load()', 'VERIFY(graph().actor())', 'party_rollback::loaded(')
# Pinned xrCore's chunk convenience wrapper accepts mutable void*, whereas
# the underlying raw writer accepts const void*. The failed native MSVC
# compilation was caused by four immutable payloads being sent to w_chunk.
def stock_core(file):
    return subprocess.check_output(['git','-C',str(args.engine),'show',PIN+':src/xrCore/'+file]).decode().replace('\r\n','\n')
assert 'void w_chunk(u32 type, void* data, size_t size);' in stock_core('FS.h')
assert 'virtual void w(const void* ptr, size_t count) = 0;' in stock_core('FS.h')
ordered(stock_core('FS.cpp'),'void IWriter::w_chunk(u32 type, void* data, size_t size)','open_chunk(type);',
        'if (type & CFS_CompressMark)','w_compressed(data, size);','else','w(data, size);','close_chunk();')
ordered(stock,'static_assert(((oxrmp::dropin_lineage::tag','oxrmp::party_rollback::late_writer_chunk',
        'oxrmp::party_rollback::packet_writer_chunk','oxrmp::managed_guest_attribution::chunk_tag) & CFS_CompressMark) == 0',
        'const auto writeOXRMPChunk=[&stream](u32 tag,const void* bytes,size_t size)',
        'stream.open_chunk(tag);','stream.w(bytes,size);','stream.close_chunk();',
        'const auto lineage=','writeOXRMPChunk(oxrmp::dropin_lineage::tag,lineage->data(),lineage->size());',
        'const auto late=','writeOXRMPChunk(oxrmp::party_rollback::late_writer_chunk,late->data(),late->size());',
        'const auto edition=','writeOXRMPChunk(oxrmp::party_rollback::packet_writer_chunk,edition->data(),edition->size());',
        'const auto attribution=','writeOXRMPChunk(oxrmp::managed_guest_attribution::chunk_tag,attribution->data(),attribution->size());')
for marker in ('oxrmp::dropin_lineage::tag','oxrmp::party_rollback::late_writer_chunk',
        'oxrmp::party_rollback::packet_writer_chunk','oxrmp::managed_guest_attribution::chunk_tag'):
    assert 'stream.w_chunk('+marker not in stock
assert 'const_cast' not in stock[stock.index('const auto lineage='):stock.index('source_count = stream.tell();')]
print('STOCK_CONST_SAVE_CHUNKS_SOURCE_OK four unchanged raw native chunks, const buffer and compression-bit guard')
rollback=text('party_rollback_runtime.inc')
request=rollback[rollback.index('void manual_load_requested('):rollback.index('void manual_load_event_ended(')]
ordered(request,'managed_requested()', 'loaded_lineage.kind', 'observer_context()', 'private_owner_retired()', 'io::separate(', 'Run::request(')
read=rollback[rollback.index('bool recovery_image('):rollback.index('void loaded(')]
ordered(read,'native_shutdown()', 'fence_local(true)', 'private_loaded.begin(', 'manual_rejoin->input(')
loaded=rollback[rollback.index('void loaded('):rollback.index('void event_ended(')]
ordered(loaded,'private_loaded.finish(', 'private_loaded.current(', 'manual_rejoin->loaded(', 'native::ordinary_load_verified()')
tick=rollback[rollback.index('else if(r.manual_rejoin&&r.manual_rejoin->awaiting_live())'):]
ordered(tick,'observer_context(true)', 'private_loaded.current(', 'private_owner_retired()', 'Life::alive', 'manual_rejoin->restore(', 'ordinary_load_actor(true)')
export=rollback[rollback.index('void rejoin_export('):rollback.index('bool host_recovery_key()')]
ordered(export,'manual_ready?', 'manual_rejoin->prepare(', 'host_save_started()', 'oxrmp_checkpoint(', 'manual_rejoin->entered()', 'host_save_completed()')
capture=text('pending_inventory_native.inc');capture=capture[capture.index('Capture capture(){'):capture.index('void finish(bool published)')]
ordered(capture,'if(failed_||','manual_rejoin_capture()', 'accept_capture(*manual,true)', 'private_route_native::capture_for_writer()', 'custody_.engaged()')
run=text('manual_shared_rejoin.hpp')
ordered(run,'load_checkpoint(', 'exact_group(', 'group_exact(')
assert 'source_slot_!=slot' in run and 'phase_!=Phase::input' in run and 'phase_!=Phase::loaded' in run
assert 'world_epoch<=source_.owner.world_epoch' in run and 'phase_!=Phase::captured' in run
assert 'oxrmp_cp_153_' in run and 'Store::join' not in run and 'personal::starter' not in run
new_game=rollback[rollback.index('void local_lineage_new_game()'):rollback.index('void local_lineage_loaded(')]
assert 'manual_rejoin.reset()' in new_game
travel=rollback[rollback.index('bool begin_travel(bool remote_carry)'):rollback.index('bool awaiting_actor()')]
assert 'manual_rejoin.reset()' in travel
# Managed travel capture and the independently verified arrival writer must
# use the same provider mode. Legacy-only env parsing used to veto all
# managed-first/managed-returning native arrivals AFTER capture.
checkpoint_runtime=text('checkpoint_runtime.inc')
arrival=checkpoint_runtime[checkpoint_runtime.index('std::optional<native_arrival_writer::Live> arrival_live()'):checkpoint_runtime.index('void prepare_arrival_witness()')]
assert 'pending_inventory::route_enabled()' in arrival and 'OXRMP_HOST_OBSERVER_ITEMS' not in arrival
provider=text('pending_inventory_native.inc')
assert 'managed-first' in provider and 'managed-returning' in provider
# Cross-map ordinary local load: only an actual direct stock console send
# and its accepted server call can authorize the following cross-map message.
ordered(console,'manual_cross_load_requested(saved_game)', 'w_begin(M_LOAD_GAME)', 'Level().Send(net_packet', 'manual_cross_load_dispatched(oxrmp_cross_request)')
ordered(server,'alife().load_game(game_name.c_str(), true)', 'manual_cross_load_accepted(game_name.c_str(),sender.value())')
network=messages[messages.index('case M_LOAD_GAME:'):messages.index('case M_SAVE_GAME:')]
ordered(network,'CSavedGameWrapper wrapper(saved_name)', 'wrapper.level_id() == ai().level_graph().level_id()',
        'manual_cross_load_cancel()', 'Game:QuickLoad', 'Engine.Event.Peek("KERNEL:disconnect")',
        'manual_cross_load_departing(saved_name,wrapper.level_name(),m_caServerOptions.c_str())', 'MakeReconnect()')
requested=rollback[rollback.index('std::uint64_t manual_cross_load_requested('):rollback.index('void manual_cross_load_accepted(')]
ordered(requested,'psNET_direct_connect','observer_context()', 'scene_serial(', 'CrossLoad::request(', 'cross_dispatch_tag=cross_load_sequence')
accepted=rollback[rollback.index('void manual_cross_load_accepted('):rollback.index('void manual_cross_load_dispatched(')]
ordered(accepted,'!cross_dispatch_tag','observer_context()', 'GetServerClient()', '!local->flags.bLocal', 'local->ID.value()!=sender','cross_load->accepted(')
departing=rollback[rollback.index('void manual_cross_load_departing('):rollback.index('void manual_cross_scene_birth(')]
ordered(departing,'cross_load->expecting(', 'ordinary_load_begin()', 'saved_game_full_name(', 'FS.r_open(', 'fingerprint(bytes,n)', 'cross_load->depart(')
ordered(read,'private_loaded.begin(', 'cross_load->input(')
ordered(loaded,'private_loaded.current(', 'cross_load->loaded(')
assert 'manual_cross_load_cancel();' in new_game
native_runtime=text('runtime_impl.hpp')
ordered(native_runtime[native_runtime.index('void route_level_birth('):], 'scene_birth(scene)', 'manual_cross_scene_birth(', 'manual_cross_scene_teardown(', 'native::stop()')
composer=(root/'tools/patch_openxray.py').read_text()
assert 'CLevel::OnAlifeSimulatorLoaded()' in composer and 'manual_cross_load_returned(this)' in composer
cross=text('cross_shared_rejoin.hpp')
assert 'Context source_' not in cross and 'Owner source_' not in cross and 'const void*' not in cross
ordered(cross,'Phase::accepted', 'Phase::dispatched', 'Phase::departing', 'Phase::retired', 'Phase::destination', 'Phase::input', 'Phase::loaded', 'Phase::returned', 'live.owner.epoch<=old_epoch_', 'Run result(live,')
assert 'key.level==old_level_' in cross and 'pending_inventory::exact_group' in cross and 'group_exact()' in cross
print('CROSS_SHARED_REJOIN_SOURCE_OK local stock send/accept/reconnect, pointer-free scene replacement and exact old destination group')
print('MANUAL_SHARED_REJOIN_SOURCE_OK ordinary local load -> exact stock receipt/group -> one exclusive native writer, no guest Ready')
