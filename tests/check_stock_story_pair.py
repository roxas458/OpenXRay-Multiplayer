#!/usr/bin/env python3
"""Pinned native delivery of an original ordered give/disable narrative pair."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)

phrase=(e/'src/xrGame/PhraseScript.cpp').read_text()
transfer=phrase[phrase.index('void CDialogScriptHelper::TransferInfo('):phrase.index('pcstr CDialogScriptHelper::GetScriptText(')]
ordered(transfer,'m_GiveInfo','Actor()->TransferInfo(info_id, true)','m_DisableInfo','Actor()->TransferInfo(info_id, false)')
inventory=(e/'src/xrGame/inventory_owner_info.cpp').read_text()
receive=inventory[inventory.index('bool CInventoryOwner::OnReceiveInfo('):inventory.index('void CInventoryOwner::OnDisableInfo(')]
assert 'known_info.emplace_back(info_id, Level().GetGameTime())' in receive
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'Kind::story_replace' in model and 'd.replacement->flag' in model
assert 'before.count(d.replacement->flag)' in model and 'after.count(d.replacement->flag)' in model
assert 'after.size()!=before.size()+d.story_additions.size()' in model
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_story_pair('):native.index('std::optional<Definition> derive(')]
ordered(derive,'auto first=derive_info(','first->kind!=Kind::story','const auto second=derive_info(','second->kind!=Kind::story_disable','first->kind=Kind::story_replace','compatible(')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
effect=execute[execute.index('EffectWindow effect'):]
pair=effect[effect.index('if(d.kind==Kind::story_replace){'):effect.index('}else if(d.kind==Kind::story_disable){')]
ordered(pair,'stock_story_queue_idle(*story)','story->OnReceiveInfo(d.give_info.c_str())','metadata::exact_info_append','metadata::remove_info_row','story->OnDisableInfo(d.replacement->flag.c_str())')
assert 'story->TransferInfo(' not in pair
ordered(execute,'gate().prepare_progress','EffectWindow effect','story->OnReceiveInfo(d.give_info.c_str())','story->OnDisableInfo(d.replacement->flag.c_str())','canonical_info_rows(*story)==expected_removed_info','gate().confirm_progress','gate().finish')
assert 'story_roots_unchanged(d,*after,*story)' in execute
assert 'current_story_removal(d)==d.replacement' in execute
schema=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'exact_info_append' in schema and 'std::equal(before.begin(),before.end(),after.begin())' in schema
assert 'after.back().second>=earliest&&after.back().second<=latest' in schema
assert 'n.info,n.action,n.disable,n.more_info,n.more_actions)' in schema
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert 'd.kind==tq::Kind::story_replace' in graph and 'd.replacement->flag!=n->disable' in graph
assert 'replacement_receipt' in read('tests/typed_stock_quest.cpp')
assert 'mixed_pair' in read('tests/stock_dialogue_graph.cpp')
assert 'exact_info_append' in read('tests/native_typed_stock_metadata.cpp')
print('STOCK_STORY_PAIR_SOURCE_OK stock give-before-disable, two pure indexed/symbolic original sources, no inverse echo, exact ordered info record exchange, unchanged task/marker/custody')
