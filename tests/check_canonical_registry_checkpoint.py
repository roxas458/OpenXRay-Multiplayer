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
extra={}
patch_save_world_witness.save_world_edits(engine,p,extra)
storage=p[engine/'src/xrGame/alife_storage_manager.cpp'].decode()
ordered(storage,'save_world_witness::Writer worldPass(','worldPass.registry_begin(', 'objects().save(stream);','registry().save(stream);','worldPass.registry_end(','worldPass.freeze(')
ordered(storage,'objects().load(source);','register_object(object.second, false);','registry().load(source);','save_world_witness::verify_loaded_registry(','local_lineage_loaded(','object.second->on_register()')
h=(a/'save_world_witness.hpp').read_text()
for token in ('struct RegistryRow','persistent_registry','row.children','seen','registry_begin(','registry_end(','verify_loaded_registry(','same_object','expected_.size()','stock_root_save','stock_root_redundant','stock_child_save','stock_object_enter'):
    assert token in h,token
# Script-backed CSE can_save is a Lua virtual: observe the original
# branch decisions rather than invoking it a second/third time.
assert '->can_save()' not in h and '->redundant()' not in h
registry=extra[engine/'src/xrGame/alife_object_registry.cpp'].decode()
stock=(engine/'src/xrGame/alife_object_registry.cpp').read_text()
assert registry.count('->can_save()')==stock.count('->can_save()')==2
assert registry.count('->redundant()')==stock.count('->redundant()')==1
ordered(registry,'stock_object_enter(','object->Spawn_Write','child->can_save()','stock_child_save(','save(memory_stream, child')
ordered(registry,'(*I).second->can_save()','stock_root_save(','(*I).second->redundant()','stock_root_redundant(','save(memory_stream, (*I).second')
rollback=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
ordered(rollback,'void local_lineage_loaded(','loaded_registry_bad=', 'stage_loaded(')
ordered(rollback,'static bool native_checkpoint_inputs_blocked(','loaded_registry_bad')
ordered(rollback,'bool publish_local()','const bool exact_native_witness','if(!exact_native_witness)','personal_checkpoint_native::seal(','dropin_local::publish(','native::stage_dropin_base(')
assert 'loaded_registry_bad' in rollback.split('bool recovery_required()',1)[1].split('bool blocks_travel()',1)[0]
print('CANONICAL_REGISTRY_CHECKPOINT_SOURCE_OK all persistent native object identities checked with stock tree and actual loaded map; first export requires proof')
# The canonical saved object row includes the original CSE instance alias
# (the Lua/script identity) as well as native creatures' exact transform.
# Unlike creatures, stock inventory physics may rewrite o_Position in
# UPDATE_Read, so a generic item transform cannot be compared at load time.
ordered(h,'struct Object','alias','transform','check_transform','same_identity','a.alias==b.alias','same_object','a.check_transform==b.check_transform','matches_packet','!native.check_transform||saved.transform==native.transform')
ordered(h,'registry_object','entity->name_replace()','checkpoint_file::fingerprint(alias,alias_size)','entity->cast_creature_abstract()','entity->o_Position','entity->o_Angle','float_bits(position.x)','float_bits(angle.x)')
# View::le peeks without consuming. Each position/angle component must
# advance its own four bytes before the fixed u16 entity fields are read.
pose=h.split('for(auto& part:row.transform)',1)[1].split('}',1)[0]
ordered(pose,'{','s.le(4)','s.skip(4);')
ordered(h,'string0(s,255,false,&row.alias)','s.skip(2)','row.transform','s.le(4)','s.skip(4);','s.skip(2)','row.id')
ordered(h,'verify_loaded_registry','registry_object(it->second,saved.id)','matches_packet(saved,*native)','same_packet_objects(f->objects,expected_)')

# Confirm the pinned real packet and native type-query contracts. Do not
# infer CSE layout from a synthetic fixture or call script eligibility twice.
base=(engine/'src/xrServerEntities/xrServer_Object_Base.cpp').read_text()
ordered(base,'void CSE_Abstract::Spawn_Write(','w_stringZ(s_name);','w_stringZ(s_name_replace ? s_name_replace : "");','w_vec3(o_Position);','w_vec3(o_Angle);','w_u16(RespawnTime);','w_u16(ID);','BOOL CSE_Abstract::Spawn_Read(','r_stringZ(s_name);','r_stringZ(temp);','set_name_replace(temp);','r_vec3(o_Position);','r_vec3(o_Angle);')
creatures=(engine/'src/xrServerEntities/xrServer_Objects_ALife_Monsters.cpp').read_text()
ordered(creatures,'void CSE_ALifeCreatureAbstract::UPDATE_Write(','w_vec3(o_Position);','void CSE_ALifeCreatureAbstract::UPDATE_Read(','r_vec3(o_Position);')
items=(engine/'src/xrServerEntities/xrServer_Objects_ALife_Items.cpp').read_text()
ordered(items,'void CSE_ALifeInventoryItem::UPDATE_Read(','base()->o_Position.set(State.position)')
print('CANONICAL_NPC_IDENTITY_SOURCE_OK original named CSE identity and native creature spawn transform checked against saved registry; stock item physics remains untouched')

# Every marked stock load must verify both native storyline registries
# after all registry readers returned, before any on_register callback.
ordered(storage,'save_world_witness::StoryReader','registry().load(source);','storyRead.complete()',
        'exact_story&&graph().actor()', 'verify_loaded_registry(','local_lineage_loaded(','object.second->on_register()')
story=extra[engine/'src/xrGame/alife_registry_container.cpp'].decode()
ordered(story,'std::is_same_v<Head,CGameTaskRegistry>','read_story_registry','StoryRegistry::tasks',
        'std::is_same_v<Head,CInfoPortionRegistry>','read_story_registry','StoryRegistry::info',
        'RegistryHelper<CALifeRegistryContainer, TYPE_LIST>::Load(this, file_stream);',
        'verify_story_registry<CMemoryWriter>','StoryRegistry::tasks',
        'verify_story_registry<CMemoryWriter>','StoryRegistry::info')
ordered(h,'enum class StoryRegistry','class StoryReader','if((tag&0x7fffffffu)!=9)','tag!=9||found',
        'void captured(', 'end-first>32u*1024u*1024u','bool compare(',
        'std::memcmp(data_+range.first,bytes,size)==0','bool complete()',
        'read_story_registry(', 'original();','read->captured',
        'verify_story_registry(', 'books.Registry::save(exact);','read->compare')
task_code=(engine/'src/xrGame/GameTask.cpp').read_text()
info_code=(engine/'src/xrGame/InfoPortion.cpp').read_text()
for begin,end in [('void SGameTaskObjective::save','void SGameTaskObjective::load'),
                  ('void CGameTask::save','void CGameTask::load'),
                  ('void SScriptTaskHelper::save','void SGameTaskKey::save'),
                  ('void SGameTaskKey::save','void SGameTaskKey::load')]:
    body=task_code[task_code.index(begin):task_code.index(end)]
    assert 'save_data(' in body
    for forbidden in ('CallAllFuncs','SendInfo','ScriptEngine','functor(','ChangeStateCallback','SetTaskState'):
        assert forbidden not in body
assert 'save_data(info_id, stream);' in info_code and 'save_data(receive_time, stream);' in info_code
print('STORY_REGISTRY_READBACK_OK exact all native task roots/objectives and original info portions, before any stock on_register; no Lua replay')
