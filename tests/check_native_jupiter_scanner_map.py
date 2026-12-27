"""Read-only proof of the exact one-scanner original Jupiter MapManager path."""
from pathlib import Path
import sys,zipfile,hashlib,argparse
r=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser();ap.add_argument('--scripts',type=Path);ap.add_argument('--engine',type=Path,default=r/'engines/openxray16');args=ap.parse_args()
def read(p):return (r/p).read_text(encoding='utf-8-sig')
def stock(p):return (args.engine/'src/xrGame'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    n=0
    for token in tokens:
        idx=s.find(token,n); assert idx>=0,token;n=idx+len(token)
a='adapters/openxray16/'
level=stock('level_script.cpp')
ordered(level,'void map_add_object_spot(u16 id','Level().MapManager().AddMapLocation(spot_type, id)','ml->SetHint(text)',
        'void map_remove_object_spot','Level().MapManager().RemoveMapLocation(spot_type, id)','map_has_object_spot')
assert 'StringTable().translate(str).c_str()' in level
manager=stock('map_manager.cpp')
ordered(manager,'CMapManager::AddMapLocation','xr_new<CMapLocation>(spot_type.c_str(), id)','Locations().push_back','Actor()->callback(GameObject::eMapLocationAdded)',
        'CMapManager::RemoveMapLocation','MapLocationRelcase((*it).location)','Destroy((*it).location)','Locations().erase(it)')
assert 'm_deffered_destroy_queue.push_back(ml)' in manager
proof=read(a+'cop_medusa_script.hpp')
ordered(proof,'condition_input{"xr_conditions.script",48295','anomaly_slice(cop_supply::inputs[3],21338,21424)','anomaly_slice(condition_input,35703,36397)',
        'return function(story_obj_id)','return function(actor,npc,p)','scanner_marker_target','resolve(vm,method,"get_story_object_id")',
        'exact_anomaly_code(vm,getter,original,3)','get_story_objects_registry','story_obj_registry','id_by_story_id','story_id_by_id','reverse!=target',
        '*value==id','*name!=target','sim.objects().object(id,true)','entity->m_alife_simulator!=&sim','game_graph().vertex(entity->m_tGraphID)->level_id()',
        'scanner_anomaly_predicate','resolve(vm,method,"xr_conditions")','anomaly_has_artefact','exact_anomaly_code(vm,predicate,original,4)','resolve(vm,predicate,"db")')
ordered(proof,'scanner_hint','StringTable().translate(id.c_str())','st_jup_b32_no_af','st_jup_b32_has_af','for(const auto& section:actual)','st_"+section+"_name',
        'scanner_map_owner','OXRMP_NoBoundCallback(GameObject::eMapLocationAdded)','ai().alife().objects().object(id,true)!=expected',
        'scanner_map_roster','OXRMP_MapLocationRows','OXRMP_MapDeferredDestroy','row.object_id','m_owner_task_id','queued','CGameTaskRegistry',
        'stock_quest::owner_rows(tasks)','OXRMP_TaskRows()','row.task_id!=task->m_ID','GetObjectivesCount(false)','m_linked_map_location',
        'scanner_marker_layout','typeid(CMapLocation)','marker.Serializable()!=recipe.store','OXRMP_MapPointer','OXRMP_MapLocationOwner','OXRMP_MapBorderName',
        'scanner_map_source','map_spot_recipe(CMapManager::m_uiSpotXml,"primary_object")','out.marker=row.marker','wp::valid(out)','OXRMP_MapOwnerEntity()!=target.entity',
        'scanner_map_refresh','scanner_map_source(target,before.hint)','*current==before','expected.roster.erase','expected.deferred.push_back(before.marker)',
        'manager.RemoveMapLocation("primary_object",before.object)','observed==expected','manager.HasMapLocation','manager.AddMapLocation("primary_object",before.object)',
        'added->SetHint(before.hint.c_str())','expected.roster.push_back','recipe->node==before.recipe','scanner_marker_layout(*added,*recipe)',
        'added->OXRMP_MapOwnerEntity()==entity','manager.GetMapLocation','scanner_map_roster(observed)','observed==expected','wp::valid(observed)')
ordered(proof,'remaining_sections','lua_next(vm,local_ways)','art->ID_Parent!=UINT16_MAX','art_id!=out->id','art->s_name.c_str()','remaining_sections.emplace_back(section)',
        'source.pda->level==wp::PdaLevel::jupiter','source.pda->desired!=(1u<<selected)','original[2]!=zone_name','scanner_anomaly_predicate',
        'scanner_marker_target(vm,pda->method','scanner_hint(original[1],remaining_sections)','source.map=scanner_map_source',
        'source.map==out->prior->map','source.roster!=out->prior->roster','source.map==out->prior->map','erase(vm,ways,out->id)',
        'anomaly_take','AnomalyPhase::after_take','after->roster==expected','scanner_map_refresh(*after->map)')
pure=read(a+'managed_world_drop.hpp')
ordered(pure,'p.level==PdaLevel::jupiter&&(p.desired&(p.desired-1u))','struct AnomalyMap','m.hint.size()>4096','row.type=="primary_object"',
        'task.marker==m.marker','struct AnomalySource','need_map=source.pda','bool(source.map)!=need_map','source.map&&!valid(*source.map)')
assert 'task_owned.tasks.front().marker=native_map.marker' in read('tests/managed_world_pickup.cpp')
assert 'map_anomaly.map=native_map;CHECK(p::valid(map_anomaly,73))' in read('tests/managed_world_pickup.cpp')
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z: cond=z.read('scripts/xr_conditions.script');g=z.read('scripts/_g.script');pda=z.read('scripts/pda.script')
    assert hashlib.sha1(cond).hexdigest()=='eb7df1c98da9b7e3f8766f66f99afd17e4e1a745'
    assert hashlib.sha1(g).hexdigest()=='840c15ba7d40dcafbf675b59c4a10fc0360770db'
    assert b'db.anomaly_by_name[az_name]' in cond[35703:36397] and b'table.insert(af_table, alife():object(tonumber(k)):section_name())' in cond[35703:36397]
    assert b'get_story_objects_registry().id_by_story_id[story_obj_id]' in g[21338:21424]
    assert b'map_remove_object_spot' in pda[11444:12586] and b'map_add_object_spot' in pda[11444:12586] and b'"st_"..v.."_name"' in pda[11444:12586]
print('NATIVE_JUPITER_SCANNER_MAP_SOURCE_OK exact first active original scanner, canonical target and remaining artifact hint, actual stock deferred remove/new marker with no task backlink; no all-scanner/runtime claim')
