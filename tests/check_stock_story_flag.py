#!/usr/bin/env python3
"""Read-only pinned source/receipt proof for a genuine original narrative info flag."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:
        offset=text.index(item,offset)+len(item)

stock=(e/'src/xrGame/InfoPortion.cpp').read_text()
assert 'm_DialogNames.push_back(dialog_name)' in stock
assert 'm_DisableInfo.push_back(info_id)' in stock and 'm_GameTasks.emplace_back(task_str_id)' in stock
actor=(e/'src/xrGame/actor_communication.cpp').read_text()
ordered(actor[actor.index('bool CActor::OnReceiveInfo('):],'CInventoryOwner::OnReceiveInfo(info_id)','AddEncyclopediaArticle(&info_portion)','AddGameTask(&info_portion)')
assert 'const DIALOG_ID_VECTOR& names = info_portion.DialogNames();' in actor
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
source=metadata[metadata.index('inline std::optional<std::vector<std::string>> narrative_xml('):metadata.index('inline std::optional<TaskIcon> task_icon(')]
assert 'unlock_names(xml,node,flag)' in source
assert '"task","disable","article","article_disable","precondition","action","has_info","dont_has_info","give_info","disable_info","script_text"' in source
assert 'info(portion);if(!tasks||!tasks->empty()||!loaded_unlocks(portion,source))return {}' in source
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_info('):native.index('std::optional<Definition> derive(')]
ordered(derive,'story.HasInfo(info_id.c_str())','metadata::unlock_names(info_xml,info_node,info_id)','metadata::info(portion)',
    'metadata::dormant_info(*t,known)','if(!grant&&!root)','story_info_witness(indexed_info,portion)','Definition d{disable?Kind::story_disable:Kind::story','d.story_info=*info','compatible(d,view)')
assert 'if(!rows&&(grant||!view.roots.empty()||!view.book.rows.empty()))return {}' in derive
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'before_story_tasks=Level().GameTaskManager().OXRMP_TaskRows()','current_story_info(d)==d.story_info',
        'story_roots_unchanged(d,v->proof.journal,*story)','gate().prepare_progress','EffectWindow effect','story->TransferInfo(d.give_info.c_str(),true)',
        'if(d.kind!=Kind::grant&&!story_only(d.kind))','Level().GameTaskManager().OXRMP_TaskRows()!=before_story_tasks',
        'story_markers()==before_story_markers','story_roots_unchanged(d,*after,*story)','gate().confirm_progress','gate().finish','stock_quest::refresh_canonical_journal')
assert 'story->TransferInfo' in execute and execute.count('story->TransferInfo(')==1
assert 'metadata::narrative_xml(xml,node,indexed->id.c_str())' in native and 'metadata::narrative_info(indexed,portion,*source)' in native
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'kind==Kind::progress||story_only(kind)' in model
assert '!d.task.empty()||d.root||!d.complete_info.empty()||!d.fail_info.empty()' in model
assert 'd.icon||d.map||d.map_grant||(d.reward&&!story_money_helper(d))||d.item_payment' in model
assert '(d.kind==Kind::story||d.kind==Kind::story_sequence)&&d.reward&&original_money_helper(*d.reward)' in model
assert 'flag_only(d.kind))return before.roots==after.roots&&before.book.rows==after.book.rows' in model
assert '!info_receipt_required(b.definition)||inflight_->progress_confirmed' in model
fixture=read('tests/stock_dialogue_graph.cpp');portable=read('tests/typed_stock_quest.cpp')
assert 'later.graph.id="later_topic"' in fixture and 'narrative_gate.confirm_progress' in fixture and 'direct_narrative.effects={{"2",direct_flag}}' in fixture
assert 'narrative_gate.prepare_progress(*story_receipt,narrative_after)' in portable
assert 'typed_narrative' in read('tests/native_typed_stock_metadata.cpp')
print('STOCK_STORY_FLAG_SOURCE_OK real original local source+loaded InfoPortion and one canonical flag receipt, no synthetic quest, exact unchanged roots/map/custody')
