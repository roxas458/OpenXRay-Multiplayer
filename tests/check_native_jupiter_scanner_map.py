"""Read-only proof of the exact complete scanner original Jupiter MapManager path."""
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
ordered(proof,'scanner_zone(lua_State* vm','exact_table(vm,lua_gettop(vm),"anomaly_by_name")','if(lua_isnil(vm,-1))','candidate->GetScriptBinderObject()==native',
        'objects.net_Find(zone_id)!=&zone','sim.objects().object(zone_id,true)!=entity','storage(vm,zone_id,native->m_object)','local_ways=exact_table(vm,fields','spawned_count',
        'lua_next(vm,local_ways)','global_way','global_point','lua_rawequal(vm,parent,-1)','server_art!=static_cast<const CSE_Abstract*>(art)','full.push_back(item)',
        'if(zone_id!=selected.zone||!present)','out.remaining.push_back','full.size()!=*count','full!=selected.roster','lua_next(vm,local_points)','lua_next(vm,parents)','w!=p','has(target)!=present',
        'scanner_hint','StringTable().translate(id.c_str())','st_jup_b32_no_af','st_jup_b32_has_af','for(const auto& section:actual)','st_"+section+"_name',
        'scanner_map_owner','OXRMP_NoBoundCallback(GameObject::eMapLocationAdded)','ai().alife().objects().object(id,true)!=expected',
        'scanner_map_roster','OXRMP_MapLocationRows','OXRMP_MapDeferredDestroy','row.object_id','m_owner_task_id','queued','CGameTaskRegistry',
        'stock_quest::owner_rows(tasks)','OXRMP_TaskRows()','row.task_id!=task->m_ID','GetObjectivesCount(false)','m_linked_map_location',
        'scanner_marker_layout','typeid(CMapLocation)','marker.Serializable()!=recipe.store','OXRMP_MapPointer','OXRMP_MapLocationOwner','OXRMP_MapBorderName',
        'scanner_map_source','map_spot_recipe(CMapManager::m_uiSpotXml,"primary_object")','out.marker=row.marker','wp::valid(out)','if(!marker)return !Level().MapManager().HasMapLocation','OXRMP_MapOwnerEntity()!=target.entity',
        'scanner_map_refresh','scanner_map_source(target,before.hint)','*current==before','if(before.marker)','expected.roster.erase','expected.deferred.push_back(before.marker)',
        'manager.RemoveMapLocation("primary_object",before.object)','observed==expected','manager.HasMapLocation','manager.AddMapLocation("primary_object",before.object)',
        'added->SetHint(before.hint.c_str())','expected.roster.push_back','recipe->node!=before.recipe','scanner_marker_layout(*added,*recipe)',
        'added->OXRMP_MapOwnerEntity()!=entity','manager.GetMapLocation','scanner_map_roster(observed)','observed==expected','wp::valid(observed)',
        'scanner_maps_refresh','if(settled)','next.roster=settled->roster','next.deferred=settled->deferred','next.tasks=settled->tasks','same_map_roster(next,*settled)','settled=scanner_map_refresh(next)')
ordered(proof,'remaining_sections','lua_next(vm,local_ways)','art->ID_Parent!=UINT16_MAX','art_id!=out->id','art->s_name.c_str()','remaining_sections.emplace_back(section)',
        'source.pda->level==wp::PdaLevel::jupiter','scanner_anomaly_predicate','for(const auto index:source.pda->order)','source.pda->desired&(1u<<index)',
        'scanner_zone(vm,original[2]','scanner_marker_target(vm,pda->method','live->zone==source.zone&&sections!=remaining_sections','scanner_hint(original[1],sections)',
        'scanner_map_source(*target,*hint)','source.scanners.push_back','source.scanners==out->prior->scanners','source.roster!=out->prior->roster',
        'source.scanners==out->prior->scanners','erase(vm,ways,out->id)','anomaly_take','AnomalyPhase::after_take','after->roster==expected','scanner_maps_refresh(after->scanners)')
pure=read(a+'managed_world_drop.hpp')
ordered(pure,'for(auto i:p.order)','struct AnomalyMap','m.hint.size()>4096','row.type=="primary_object"','task.marker==m.marker','found==(m.marker?1u:0u)',
        'struct ScannerZone','struct AnomalyScanner','same_map_roster','struct AnomalySource','need_map=source.pda','source.scanners.size()>5',
        'scanner_seen&(1u<<scanner.row)','source.pda->order[next++]!=scanner.row','scanner.zone.zone==source.zone','scanner.zone.remaining.size()!=count',
        'removed>8192-scanner.map.deferred.size()','same_map_roster(prior.map,scanner.map)','prior.map.object==scanner.map.object','prior.zone.name==scanner.zone.name',
        'a.row.id==b.row.id','scanner_seen!=need_map')
fixture=read('tests/managed_world_pickup.cpp')
for token in ('task_owned.tasks.front().marker=native_map.marker','CHECK(p::valid(multiple,73))','CHECK(!p::valid(missing_row,73))',
              'CHECK(!p::valid(swapped,73))','CHECK(!p::valid(duplicate_target,73))','CHECK(!p::valid(changed_roster,73))',
              'CHECK(!p::valid(stale_absent,73))','CHECK(!p::valid(bad_projection,73))','CHECK(p::valid(unordered,73))'):
    assert token in fixture
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z: cond=z.read('scripts/xr_conditions.script');g=z.read('scripts/_g.script');pda=z.read('scripts/pda.script')
    assert hashlib.sha1(cond).hexdigest()=='eb7df1c98da9b7e3f8766f66f99afd17e4e1a745'
    assert hashlib.sha1(g).hexdigest()=='840c15ba7d40dcafbf675b59c4a10fc0360770db'
    assert b'db.anomaly_by_name[az_name]' in cond[35703:36397] and b'table.insert(af_table, alife():object(tonumber(k)):section_name())' in cond[35703:36397]
    assert b'get_story_objects_registry().id_by_story_id[story_obj_id]' in g[21338:21424]
    assert b'map_remove_object_spot' in pda[11444:12586] and b'map_add_object_spot' in pda[11444:12586] and b'"st_"..v.."_name"' in pda[11444:12586]
print('NATIVE_JUPITER_SCANNER_MAP_SOURCE_OK complete enabled original scanner subset, distinct exact native zone/target and ordered remaining artifact hint, actual stock deferred remove/new marker with no task backlink; no retail runtime claim')
