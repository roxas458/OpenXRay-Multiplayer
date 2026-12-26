#!/usr/bin/env python3
"""Original pure ordered prefix then exactly one actual native task grant."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(source,*keys):
    p=0
    for k in keys:p=source.index(k,p)+len(k)
phrase=(e/'src/xrGame/PhraseScript.cpp').read_text()
stock=phrase[phrase.index('void CDialogScriptHelper::TransferInfo('):phrase.index('pcstr CDialogScriptHelper::GetScriptText(')]
assert 'for (const auto& info_id : m_GiveInfo)' in stock and 'Actor()->TransferInfo(info_id, true)' in stock
# Actual stock grant through received info, not an injected task or fake journal.
actor=(e/'src/xrGame/actor_communication.cpp').read_text()
add=actor[actor.index('void CActor::AddGameTask('):actor.index('void CActor::AddGameNews(')]
ordered(add,'info_portion->GameTasks()','if (tasks.empty())','GiveGameTaskToActor(taskId, 0)')
receive=actor[actor.index('bool CActor::OnReceiveInfo('):actor.index('void CActor::OnDisableInfo(')]
ordered(receive,'CInventoryOwner::OnReceiveInfo','info_portion.Load(info_id)','AddGameTask(&info_portion)')
manager=(e/'src/xrGame/GametaskManager.cpp').read_text()
constructor=manager[manager.index('CGameTask* CGameTaskManager::GiveGameTaskToActor(const TASK_ID&'):manager.index('CGameTask* CGameTaskManager::GiveGameTaskToActor(CGameTask*')]
ordered(constructor,'bCheckExisting && HasGameTask(id, false)','xr_new<CGameTask>(id)','GiveGameTaskToActor(t, timeToComplete, bCheckExisting, timer_ttl)')
model=read('adapters/openxray16/typed_stock_quest.hpp')
for phrase in ('std::vector<StoryAddition> grant_prefix','!d.grant_prefix.empty()','d.grant_prefix.size()>=story_give_limit','task_signals_have(d.signals,addition.flag)','completion_has(d.complete_info,d.completion,addition.flag)','failure_has(d.fail_info,d.failure,addition.flag)','a.grant_prefix)==std::tie','after.size()!=before.size()+1+d.grant_prefix.size()'):
    assert phrase in model,phrase
assert '(!info_receipt_required(b.definition)||inflight_->progress_confirmed)' in model
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
branch=graph[graph.index('if(!d.grant_prefix.empty())'):graph.index('if(d.kind==tq::Kind::story_sequence')]
for phrase in ('n->info!=d.grant_prefix.front().flag','n->more_info.size()!=d.grant_prefix.size()','n->more_info.back()!=d.give_info','!n->action.empty()','!n->disable.empty()','d.grant_prefix[i].flag!=n->more_info[i-1]'):
    assert phrase in branch,phrase
native=read('adapters/openxray16/typed_stock_native.inc')
derive=native[native.index('std::optional<Definition> derive_story_sequence('):native.index('std::optional<Definition> derive(')]
ordered(derive,'derive_info(','Kind::story','current_story_source(first_flag)','for(const auto& flag:additional)','derive_info(','next->kind==Kind::grant','&flag==&additional.back()','next->grant_prefix.push_back','next->grant_prefix.insert','compatible(*next,view)')
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'before_grant_prefix_info=canonical_info_rows(*story)','gate().prepare_progress','EffectWindow effect','for(const auto& addition:d.grant_prefix)','story->OnReceiveInfo(addition.flag.c_str())','metadata::exact_info_append','story_roots_unchanged(d,*intermediate,*story)','expected_grant_prefix_info','derive_info(d.dialogue','same_definition(*checked,d)','GrantLookup','story->TransferInfo(d.give_info.c_str(),true)','metadata::exact_info_append(*expected_grant_prefix_info','lookup->accepted','active_task_marker','story_roots_unchanged(d,*after,*story,task)','gate().confirm_progress','gate().finish')
assert 'prefix_started' in execute and 'if(d.item_payment||prefix_started)' in execute
roots=native[native.index('bool story_roots_unchanged('):native.index('std::optional<Definition> derive_info(')]
assert 'granted_count==(granted?1u:0u)' in roots and 'flags->completion==d.completion' in roots and 'actual==d.siblings' in roots
for fixture,phrases in [('tests/typed_stock_quest.cpp',('grant_prefix_visit','grant_prefix_receipt','grant_prefix_partial','grant_prefix_bad')),('tests/native_typed_stock_metadata.cpp',('native_grant_prefix','loaded_graph(actual,*native_grant_prefix)'))]:
    source=read(fixture)
    for phrase in phrases:assert phrase in source,phrase
print('STOCK_GRANT_PREFIX_SOURCE_OK pure original ordered prefix unchanged roots, actual last stock task constructor and full exact flag/marker/journal receipt')
