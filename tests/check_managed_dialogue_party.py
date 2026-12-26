#!/usr/bin/env python3
"""Source fences for independently addressed conversation visits and one shared write gate."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
assert '#include "stock_dialogue_party.hpp"' in native, 'managed dialogue still uses a single host-local Session'
book=(root/'adapters/openxray16/stock_dialogue_party.hpp').read_text()
assert 'bootstrap::max_managed_guests' in book and 'same_lifetime(lease)' in book
assert 'if(!slot.lease->alive()){slot.session.clear();slot.lease.reset();}' in book
assert 'for(auto& slot:slots_)slot.session.clear();' in book
assert 'slot.session.frame()' in book and 'scope.npc' in book
assert native.count('static Gate g;') == 1, 'story mutations must stay globally serialized'
managed=native[native.index('bool conversation_update_managed('):]
assert 'managed_conversations().find(lease' in managed
assert 'managed_conversations().acquire(lease' in managed
assert 'if(handoff())return false;' in managed, 'do not consume another visit during deferred stock effects'
assert 'managed_conversations().cancel(lease)' in managed
assert 'conversation_cancel();' not in managed
begin=native[native.index('static ConversationResult begin_checked('):native.index('static ConversationResult choose_checked(')]
assert 'managed_conversations().occupied(bound,&visit)' in begin
assert 'managed_conversations().bound(visit,bound)' in begin
assert 'managed_conversations().invalidate_after_write();' in native
assert 'stock_quest::Window exclusive(true,handoff()->fence.get())' in native
assert 'handoff()->fence->held()' in native
window=(root/'adapters/openxray16/stock_quest_witness.hpp').read_text()
assert 'if(deferred_!=continuation)return;' in window and 'owner_==&current&&current.clean()&&!deferred_' in window

choose=native[native.index('static ConversationResult choose_checked('):native.index('ConversationResult conversation_begin(')]
ordered=['inspect_graph(', 'visit.choose(', 'gate().publish(', 'gate().take(', 'execute(&terminal']
assert [choose.index(s) for s in ordered]==sorted(choose.index(s) for s in ordered)
assert 'gate().publish' not in book, 'peer visit book must never be its own story transaction gate'
print('MANAGED_DIALOGUE_PARTY_SOURCE_OK exact lease visits; exclusive stock mutations; no cross-guest cancellation')
