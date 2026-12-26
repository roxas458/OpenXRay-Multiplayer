"""Source guard for verified full native persistent ALife roster on save/load."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
sys.path.insert(0,str(root/'tools'))
import patch_checkpoints
import patch_save_world_witness
a=root/'adapters/openxray16'
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
p=patch_checkpoints.checkpoint_edits(engine)
patch_save_world_witness.save_world_edits(engine,p,{})
storage=p[engine/'src/xrGame/alife_storage_manager.cpp'].decode()
ordered(storage,'save_world_witness::Writer worldPass(','worldPass.registry_begin(', 'objects().save(stream);','registry().save(stream);','worldPass.registry_end(','worldPass.freeze(')
ordered(storage,'objects().load(source);','register_object(object.second, false);','registry().load(source);','save_world_witness::verify_loaded_registry(','local_lineage_loaded(','object.second->on_register()')
h=(a/'save_world_witness.hpp').read_text()
for token in ('struct RegistryRow','persistent_registry','can_save()','redundant()','row.children','seen','registry_begin(','registry_end(','verify_loaded_registry(','same_object','expected_.size()'):
    assert token in h,token
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
ordered(rollback,'void local_lineage_loaded(','loaded_registry_bad=', 'stage_loaded(')
ordered(rollback,'bool native_write_blocked()','loaded_registry_bad')
ordered(rollback,'bool publish_local()','const bool exact_native_witness','if(!exact_native_witness)','personal_checkpoint_native::seal(','dropin_local::publish(','native::stage_dropin_base(')
assert 'loaded_registry_bad' in rollback.split('bool recovery_required()',1)[1].split('bool blocks_travel()',1)[0]
print('CANONICAL_REGISTRY_CHECKPOINT_SOURCE_OK all persistent native object identities checked with stock tree and actual loaded map; first export requires proof')
