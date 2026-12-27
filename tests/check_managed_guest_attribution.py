#!/usr/bin/env python3
"""Read-only source guard: actual checked stock writer/load, no kill replay."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
paths=root/'adapters/openxray16'
header=paths/'managed_guest_attribution.hpp'
assert header.is_file(), 'missing stable managed guest attribution ledger'
def read(p):return p.read_text(encoding='utf-8-sig')
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)
ledger=read(header)
receipt=between(ledger,'struct Receipt {','struct Source {')
assert 'personal::Guid member' in receipt and 'Target target' in receipt and 'std::uintptr_t' not in receipt and 'void*' not in receipt
assert 'actor_id' not in receipt and 'weapon_id' not in receipt and 'native_client' not in receipt
ordered(ledger,'class Ledger','std::optional<Attempt> begin(','source.valid()','source.serial','entries.reserve','std::optional<Receipt> commit(','same(source)','target==','push_back','std::optional<Fault> fault(')
ordered(ledger,'Bytes encode(','context.campaign','context.world.spawn','context.world.graph','r.member','r.target','r.before','r.after','r.alive')
ordered(ledger,'Read inspect_root(','raw&0x7fffffffu','raw!=chunk_tag','decode(')
rollback=read(paths/'party_rollback_runtime.inc')
ordered(rollback,'static bool native_checkpoint_inputs_blocked(','managed_guest_attribution::ledger().blocked()','pending_inventory::managed_world_drop_blocked()')
ordered(rollback,'void local_lineage_loaded(','managed_guest_attribution::stage_loaded(','bool managed_attribution_load_completed(')
ordered(rollback,'managed_attribution_begin(','managed_attribution_context(','ledger().begin(','managed_attribution_commit(','managed_attribution_context(','ledger().commit(')
ordered(rollback,'bool recovery_image(','managed_guest_attribution::begin_native_load()','pending_inventory::native_shutdown()')
ordered(rollback,'void loaded(','managed_emission_native_history_loaded()','managed_attribution_load_completed(')
patch=read(root/'tools/patch_checkpoints.py')
ordered(patch,'registry().save(stream);','local_lineage_for_write','managed_attribution_for_write','managed_guest_attribution::chunk_tag')
base=read(paths/'host_save_baseline.hpp');ordered(base,'managed_guest_attribution::inspect_root','attribution_world','world==*f.attribution_world')
stock=read(engine/'src/xrGame/alife_storage_manager.cpp');ordered(stock,'IReader source(buffer, buffer_size);','header().load(source);','time_manager().load(source);','spawns().load(source, file_name);','objects().load(source);','registry().load(source);')
for file,chunk in [('alife_time_manager.cpp','GAME_TIME_CHUNK_DATA'),('alife_spawn_registry.cpp','SPAWN_CHUNK_DATA'),('alife_object_registry.cpp','OBJECT_CHUNK_DATA'),('alife_registry_container.cpp','REGISTRY_CHUNK_DATA')]:
    assert f'file_stream.find_chunk({chunk})' in read(engine/'src/xrGame'/file)
assert 'OXRMP' not in stock
assert 'static Ledger value' in ledger and 'thread_local Ledger' not in ledger
# Old V1 histories remain exact; only genuinely witnessed canonical native
# corpses carry the V2 extension. No old unknown death is promoted.
for token in ('struct NativeDeath {','std::optional<NativeDeath> death','death_row_size','r.after==-1.f','r.death.has_value()','entry.death=','death.game_time','death.level_time','NativeDeathWitness','friend class ::oxrmp::managed_projectile_native::TargetReceiver'):
    assert token in ledger, token
ordered(ledger,'std::optional<Receipt> commit(','receipt.after=actual_after','receipt.death=death','!actual_alive&&!death','valid(receipt)','push_back')
assert 'native_death&&after==-1.f&&native_death->matches(source,target)' in rollback
assert 'if(context&&observed&&source.domain==managed_guest_attribution::SourceDomain::gear&&pending_inventory::managed_discharge_custody_current(source.transaction))' in rollback # actual sealed stock death only
assert 'source.role' not in receipt and 'destroy_revision' in ledger and 'life_.mark().same(a.owner_)' in ledger
assert 'outgoing_live()' in ledger and 'row->source.role' in ledger and 'role.alive()' in ledger
assert 'managed_guest_attribution::ledger().faulted()' in between(rollback,'bool recovery_required()','bool blocks_travel()')
assert 'route_.source.party.world==*facts.attribution_world' in read(paths/'native_arrival_writer.hpp')
print('MANAGED_GUEST_ATTRIBUTION_SOURCE_OK immutable history in actual optional ALife root chunk; exact member/world, one native receipt, no stock killer ID, real load replaces prior history')
