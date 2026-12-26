#!/usr/bin/env python3
"""Exact existing native stock task-owned map location and one pointer removal."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    position=0
    for key in keys:
        position=source.index(key,position)+len(key)

stock=(engine/'src/xrGame/GameTask.cpp').read_text()
assert 'objective.m_map_object_id = storyId2GameId(_sid)' in stock
ordered(stock[stock.index('void SGameTaskObjective::SetTaskState('):],'RemoveMapLocations(false)','m_FinishTime = Level().GetGameTime()','ChangeStateCallback()')
ordered(stock[stock.index('void SGameTaskObjective::RemoveMapLocations('):],'RemoveMapLocation(m_linked_map_location)','m_map_location = nullptr','m_linked_map_location = nullptr','m_map_object_id = u16(-1)')
manager=(engine/'src/xrGame/map_manager.cpp').read_text()
remove=manager[manager.index('void CMapManager::RemoveMapLocation(CMapLocation* ml)'):manager.index('bool CMapManager::GetMapLocationsForObject(')]
ordered(remove,'FindLocation key(ml)','MapLocationRelcase((*it).location)','Destroy((*it).location)','Locations().erase(it)')
assert 'm_deffered_destroy_queue.push_back(ml)' in manager
story=(engine/'src/xrGame/alife_simulator_script.cpp').read_text()
assert 'STORY_PAIRS story_ids;' in story and 'result.emplace_back(temp.c_str(), atoi(N))' in story
patch=text('tools/patch_typed_stock_metadata.py')
assert 'OXRMP_MapLocationRows() const noexcept { return m_locations; }' in patch
assert 'OXRMP_MapDeferredDestroy() const noexcept { return m_deffered_destroy_queue; }' in patch
assert 'OXRMP_MapOwnerEntity() const noexcept { return m_owner_se_object; }' in patch
assert (engine/'src/xrGame/map_manager.h').read_text().count('void ResetStorage() { m_locations = nullptr; }')==1
assert (engine/'src/xrGame/map_location.h').read_text().count('u16 ObjectID() { return m_objectID; }')==1
model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'std::optional<TaskMap> map' in model and 'd.kind==Kind::grant' in model
assert 'a.icon,a.map' in model and 'b.icon,b.map' in model
assert "'stock_task_marker.hpp'" in text('tools/patch_openxray.py')
roster=text('adapters/openxray16/stock_task_marker.hpp')
assert 'selected_marker' in roster and 'exact_marker_removed' in roster
assert 'expected.rows.erase' in roster and 'expected.deferred.push_back' in roster
assert 'expected==after' in roster
md=text('adapters/openxray16/typed_stock_metadata.hpp')
assert 'std::optional<TaskMapSource> map' in md
assert 'map_location_type' in md and 'object_story_id' in md and 'loaded_map_fields' in md
assert 'task.m_map_object_id==map->object' in md and '!task.m_linked_map_location' in md
native=text('adapters/openxray16/typed_stock_native.inc')
assert 'extern xr_vector<std::pair<shared_str,int>> story_ids;' in native
assert 'sim.story_objects().object' in native and 'sim.objects().object' in native
assert 'OXRMP_MapOwnerEntity()' in native and 'typeid(*marker)==typeid(CMapLocation)' in native
assert 'marker_task_refs' in native and 'selected_marker' in native
assert 'if(d.map&&(d.kind==Kind::grant' in model and 'map_grant_witness(*tx,story)' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'active_task_marker','EffectWindow effect','story->TransferInfo','active_task_marker','Level().GameTaskManager().SetTaskState','exact_task_marker_removed','gate().claim_reward','gate().finish','stock_quest::refresh_canonical_journal')
assert 'RemoveMapLocation(' not in execute and 'AddMapLocation(' not in execute
print('STOCK_TASK_MARKER_SOURCE_OK real original CSE marker owner, exact native task inverse and roster/queue, no script lookup, separate grant proof')
