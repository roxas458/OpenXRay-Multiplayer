#!/usr/bin/env python3
"""Read-only pinned semantics: no fake repeat grant, exact active original turn-in."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offsets=[text.index(x) for x in need]
    assert offsets==sorted(offsets),need
manager=(e/'src/xrGame/GametaskManager.cpp').read_text()
header=(e/'src/xrGame/GametaskManager.h').read_text()
actor=(e/'src/xrGame/actor_communication.cpp').read_text()
binding=(e/'src/xrGame/script_game_object_inventory_owner.cpp').read_text()
assert 'bool bCheckExisting = true' in header and 'GiveGameTaskToActor(taskId, 0)' in actor
assert 'if (bCheckExisting && HasGameTask(id, false))' in manager
assert 'if (/* bCheckExisting &&*/ HasGameTask(t->m_ID, true))' in manager
assert 't->m_ReceiveTime = Level().GetGameTime()' in manager
assert 'GiveGameTaskToActor(t, dt, bCheckExisting, t_timer)' in binding
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'if(d.kind==Kind::grant)return false;' in model
assert 'if(row.key!=*d.root){if(row.phase==QuestPhase::active)return false;continue;}' in model
assert 'if(row.objective||row.phase!=QuestPhase::active)return false;' in model
assert 'row.key.task==hash&&row.key!=*d.root&&!(*old==row)' in model
assert 'matched==((d.kind==Kind::grant||d.kind==Kind::story)?0u:1u)' in model
assert 'it->second!=pair.second' in model
witness=read('adapters/openxray16/stock_quest_witness.hpp')
assert 'if(row.key.occurrence||it==roots.end()||!it->second)return false;' in witness
native=read('adapters/openxray16/typed_stock_native.inc')
family=native[native.index('bool exact_task_family('):native.index('std::optional<Definition> derive_info(')]
assert 'std::string_view(t->m_ID.c_str())!=task' in family and 'entry.task_id!=t->m_ID' in family
assert 'const JournalKey key{task_hash,t->m_ReceiveTime,0}' in family and 'instance->second!=t' in family
assert 'exact_task_family(*rows,view,d.task)' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'story->TransferInfo','Level().GameTaskManager().SetTaskState','exact_task_family(*rows,*after,d.task)',
        'after->roots.find(*d.root)','selected->second!=v->root','row.game_task==v->root','row.game_task->m_ReceiveTime!=d.root->received',
        'gate().claim_reward','gate().finish')
assert 'else if(d.kind==Kind::grant&&rows)for(const auto& row:*rows)' in execute # existing static grant only still unique
fixture=read('tests/typed_stock_quest.cpp')
assert 'past_done{new_key.task,89,0},past_fail{new_key.task,94,0}' in fixture
assert 'repeat_before,repeat_after' in fixture and 'same_tick' in fixture
assert 'repeat_credit&&repeat_credit->amount==500&&!repeated.claim_reward' in fixture
assert 'repeat_reward.journal=repeat_after;CHECK(!repeated.publish' in fixture
print('STOCK_REPEATABLE_TASK_SOURCE_OK same original ID, different actual receive key, preserve terminal history, one exact active-instance reward; static regrant denied')
