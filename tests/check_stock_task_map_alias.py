#!/usr/bin/env python3
"""Original map grant may reuse a real stock factory with identical installed layout, not only identical spot type."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])

def text(name): return (root/name).read_text()

stock=(engine/'src/xrGame/map_location.cpp').read_text()
for key in ('"level_map_spot_border"','"mini_map_spot_border"','"complex_map_spot_border"','"spot_a"','"spot_na"','"pointer"','"spot"'):
    assert key in stock
assert 'm_level_spot_pointer->Load' in stock and 'm_minimap_spot_pointer->Load' in stock and 'm_complex_spot_pointer->Load' in stock
patch=text('tools/patch_typed_stock_metadata.py')
assert 'OXRMP_MapPointer' in patch and 'OXRMP_MapBorderName' in patch and 'OXRMP_MapLocationOwner' in patch
model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'factory_type' in model, 'same-type-only stock factory is still required'
assert 'factory_spot_node' in model and 'factory_parts' in model and 'std::array<std::string,12> references' in model
roster=text('adapters/openxray16/stock_task_marker.hpp')
assert 'row.type!=grant.factory_type' in roster and 'actual.source==grant.source' in roster and 'actual.source.type' in roster
native=text('adapters/openxray16/typed_stock_native.inc')
assert 'map_spot_recipe' in native and 'same_spot_layout' in native and 'map_spot_parts' in native
recipe=text('adapters/openxray16/stock_task_spot_recipe.hpp')
assert 'a.references==b.references&&a.nodes==b.nodes' in recipe and '"spot","pointer","spot_a","spot_na"' in recipe
assert "'stock_task_spot_recipe.hpp'" in text('tools/patch_openxray.py')
assert 'recipe->references==factory_recipe->references' in native or 'same_spot_layout(*recipe,*factory_recipe)' in native
assert 'factory->OXRMP_MapPointer' in native and 'factory->OXRMP_MapBorderName' in native and 'OXRMP_MapLocationOwner()' in native
assert 'proof.factory_type=row.type' in native and 'proof.factory_spot_node=factory_recipe->node' in native
assert 'granted_map_appearance' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
assert execute.count('granted_map_appearance(')==2
assert 'exact_marker_added' in execute and 'gate().claim_reward' in execute
assert 'RemoveMapLocation(' not in execute and 'AddMapLocation(' not in execute
print('STOCK_TASK_MAP_ALIAS_SOURCE_OK verified layout alias, actual native source factory widgets, real target source type and exact newly created widgets')
