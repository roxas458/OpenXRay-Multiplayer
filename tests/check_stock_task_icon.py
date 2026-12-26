#!/usr/bin/env python3
"""Pinned original task icon is harmless exact presentation, not an unknown task effect."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])

def text(name): return (root/name).read_text()
def ordered(source,*keys):
    p=[source.index(key) for key in keys];assert p==sorted(p),keys

stock=(engine/'src/xrGame/GameTask.cpp').read_text()
ordered(stock,'objective.m_icon_texture_name = gameTaskXml.Read','xr_stricmp(objective.m_icon_texture_name.c_str(), "ui\\\\ui_icons_task")','CUITextureMaster::GetTextureRect','objective.m_icon_rect.rb.sub','CUITextureMaster::GetTextureFileName','objective.m_icon_rect.x1 = gameTaskXml.ReadAttribFlt')
registry=(engine/'src/xrUICore/XML/UITextureMaster.cpp').read_text()
lookup=registry[registry.index('bool CUITextureMaster::FindItem('):registry.index('bool CUITextureMaster::ItemExist(')]
assert 'm_textures.find' in lookup and 'outValue = it->second' in lookup
model=text('adapters/openxray16/typed_stock_quest.hpp')
assert 'struct TaskIcon' in model, 'pure native task icon currently blocks all original choices'
assert 'std::optional<TaskIcon> icon' in model and 'd.icon&&!valid(*d.icon)' in model
assert 'a.completion,a.icon' in model and 'b.completion,b.icon' in model
md=text('adapters/openxray16/typed_stock_metadata.hpp')
assert 'CUITextureMaster::FindItem(shared_str(source),entry)' in md
assert 'entry.rect.x2-entry.rect.x1' in md and 'entry.rect.y2-entry.rect.y1' in md
assert 'std::strtod' in md and 'std::isfinite' in md and 'xml.ReadAttribFlt' in md
assert 'xml.GetNodesNum(objective,"icon")>1' in md
assert '"function_call_fail","article"}' in md  # encyclopedia and scripts still excluded
assert 'location_count!=story_count||location_count>1' in md  # map pairs use separate verified owner proof
assert 'loaded_icon(task,x.icon)' in md
native=text('adapters/openxray16/typed_stock_native.inc')
assert 'd.icon=tx->icon' in native
assert 'before_xml->icon==d.icon' in native and 'current_xml->icon==d.icon' in native and 'tx->icon==d.icon' in native
ordered(native[native.index('Status execute('):],'before_xml->icon==d.icon','EffectWindow effect','story->TransferInfo')
ordered(native[native.index('Status execute('):],'current_xml->icon==d.icon','metadata::loaded_task(*v->root,*current_xml,d.map)','SetTaskState(v->root,terminal,ROOT_TASK_OBJECTIVE)','tx->icon==d.icon','metadata::loaded_task(*task,*tx,actual_map,settled)','gate().finish')
print('STOCK_TASK_ICON_SOURCE_OK actual stock atlas/loaded registry and exact task icon rectangle/source in owner snapshot; no map/article/script widening')
