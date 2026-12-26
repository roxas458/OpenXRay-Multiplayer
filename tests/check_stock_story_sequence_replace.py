#!/usr/bin/env python3
"""Original bounded give-list then one disable: exact native facts, no script."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)
stock=(e/'src/xrGame/PhraseScript.cpp').read_text()
transfer=stock[stock.index('void CDialogScriptHelper::TransferInfo('):stock.index('pcstr CDialogScriptHelper::GetScriptText(')]
ordered(transfer,'for (const auto& info_id : m_GiveInfo)','Actor()->TransferInfo(info_id, true)','for (const auto& info_id : m_DisableInfo)','Actor()->TransferInfo(info_id, false)')
schema=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'std::find(give->begin(),give->end(),disable->front())!=give->end()' in schema
assert 'expected_give.insert(expected_give.end(),more_info.begin(),more_info.end())' in schema
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert 'gifts.count(n.disable)' in graph
assert '!n->disable.empty()&&d.kind!=tq::Kind::story_replace' in graph
assert 'd.replacement->flag!=n->disable' in graph and 'd.story_additions[i].flag!=n->more_info[i]' in graph
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'group=sequence||compound||(replace&&!d.story_additions.empty())' in model
assert 'addition.flag==d.replacement->flag' in model
assert 'addition.source.data==d.replacement->source.data' in model
assert 'after.size()!=before.size()+d.story_additions.size()' in model
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_story_sequence('):native.index('std::optional<Definition> derive(')]
ordered(derive,'const bool compound','if(compound&&!disable.empty())','disable.empty()&&!compound&&!root&&next->kind==Kind::grant','first->story_additions.push_back','Kind::story_sequence','if(!disable.empty())','derive_info(dialogue,phrase,disable','Kind::story_disable','first->kind=Kind::story_replace','first->replacement=StoryRemoval','compatible(*first,view)')
assert 'first->siblings!=removed->siblings' in derive
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
assert 'before_pair_info->size()+1+d.story_additions.size()>8192' in execute
effect=execute[execute.index('EffectWindow effect'):]
pair=effect[effect.index('if(d.kind==Kind::story_replace){'):effect.index('}else if(d.kind==Kind::story_disable){')]
ordered(pair,'story->OnReceiveInfo(d.give_info.c_str())','metadata::exact_info_append','for(const auto& addition:d.story_additions)','current_story_source(addition.flag)','story->OnReceiveInfo(addition.flag.c_str())','metadata::exact_info_append','story_roots_unchanged','story_markers()==before_story_markers','current_story_removal(d)==d.replacement','expected_removed_info=metadata::remove_info_row','story->OnDisableInfo(d.replacement->flag.c_str())')
assert 'story->TransferInfo(' not in pair
ordered(execute,'gate().prepare_progress','EffectWindow effect','story->OnDisableInfo(d.replacement->flag.c_str())','canonical_info_rows(*story)==expected_removed_info','gate().confirm_progress','gate().finish')
assert 'd.story_additions.empty()||current_story_additions(d)' in execute
print('STOCK_STORY_SEQUENCE_REPLACE_SOURCE_OK original ordered additions then one stock removal, exact full native receipts')
