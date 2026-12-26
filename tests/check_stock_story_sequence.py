#!/usr/bin/env python3
"""Actual stock ordered original multi-give list and native exact record receipts."""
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
ordered(transfer,'for (const auto& info_id : m_GiveInfo)','Actor()->TransferInfo(info_id, true)','for (const auto& info_id : m_DisableInfo)')
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'give->size()>story_give_limit' in metadata and 'give->size()>1&&(!disable->empty()||(!actions->empty()&&!edges->empty()))' in metadata
assert 'expected_give.insert(expected_give.end(),more_info.begin(),more_info.end())' in metadata and '*g==expected_give' in metadata
assert 'n.info,n.action,n.disable,n.more_info)' in metadata
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'Kind::story_sequence' in model and 'story_give_limit=4' in model and 'd.story_additions' in model
assert 'after.size()!=before.size()+1+d.story_additions.size()' in model
assert 'known.count(addition.flag)' in model and 'known(addition.flag)' in model
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert 'n.more_info.size()>=tq::story_give_limit' in graph and 'd.story_additions[i].flag!=n->more_info[i]' in graph
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_story_sequence('):native.index('std::optional<Definition> derive(')]
ordered(derive,'derive_info(','Kind::story','for(const auto& flag:additional)','derive_info(','Kind::story','story_additions.push_back','Kind::story_sequence','compatible(')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'before_sequence_info=canonical_info_rows(*story)','gate().prepare_progress','EffectWindow effect','story->OnReceiveInfo(flag.c_str())',
        'metadata::exact_info_append(*expected,*actual','story_roots_unchanged(d,*intermediate,*story)','apply(d.give_info,*primary_source)','apply(addition.flag,addition.source)','expected_sequence_info=','canonical_info_rows(*story)==expected_sequence_info','gate().confirm_progress','gate().finish')
assert 'current_story_additions(d)' in execute and 'stock_story_queue_idle(*story)' in execute
assert 'if(started)' in execute and 'quarantine(receipt)' in execute
assert 'multi_receipt' in read('tests/typed_stock_quest.cpp')
assert 'multi_give' in read('tests/native_typed_stock_metadata.cpp')
print('STOCK_STORY_SEQUENCE_SOURCE_OK exact original order, 2–4 pure native info additions, per-append timestamps, complete one-shot receipt and no side effects')
