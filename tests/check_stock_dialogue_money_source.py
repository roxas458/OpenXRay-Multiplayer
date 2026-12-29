#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(name):return (root/name).read_text(encoding="utf-8-sig")
rules=read("adapters/openxray16/stock_dialogue_money_rules.hpp")
review=read("adapters/openxray16/stock_dialogue_money_native.hpp")
model=read("adapters/openxray16/typed_stock_quest.hpp")
graph=read("adapters/openxray16/stock_dialogue_graph.hpp")
native=read("adapters/openxray16/typed_stock_native.inc")
wire=read("core/include/oxrmp/native_guest_dialogue.hpp")
ui=read("adapters/openxray16/managed_dialogue_display.hpp")
assert rules.count('{"dialogs_')==33
assert 'rule->amount' in review and 'rule->reversed' in review and 'stock_script_shape::detail::matches(scratch.vm,*actual,body)' in review
assert 'mounted_slice(inputs[rule.file==0?2:rule.file==1?1:3],rule.begin,rule.end)' in review
for target in ['relocate_money_from_actor','relocate_money_to_actor','who_is_npc','money_quest_update','relocate_money']:
    assert target in review
assert 'stats_pin' in review and 'news_pin' in review and 'expected.stats_captures' in review
assert 'environment(vm,wrapper,name)' in review and 'environment(vm,helper,"dialogs")' in review
assert 'lua_pcall(scratch.vm' in review and 'lua_pcall(vm,' not in review and 'luaL_loadbuffer(vm,' not in review
assert 'stock_actor_wallet_condition::binding::exact_binding' in review
assert 'original_money_helper' in model and 'rule->amount==r.amount&&rule->payment==r.to_contact&&!r.from_contact' in model
assert 'story_money_helper(b.definition)&&!inflight_->progress_confirmed' in model
assert '*d.reward->stock_member_first!=parity->at(id)' in graph and 'if(native_money)ok=!info_effect(n)&&n.action.empty()' in graph
assert 'remote_bag_read&&remote_wallet_read' in native and 'stock_dialogue_money::review' in native
assert 'relocation?std::optional<bool>(roles->at(n.id)):std::nullopt' in native
commit=native[native.index('Status execute(Inspection*'):native.index('bool journal_unchanged(')]
assert 'story_money_helper(d)' in commit and 'sealed_helper_flags=*flags' in commit
assert commit.index('sealed_helper_flags=*flags')<commit.index('gate().claim_reward(receipt')<commit.index('personal_currency::native::managed_observed_wallet_reward')
assert 'relocation_current()' in commit and 'story_roots_unchanged(d,*after,*story)' in commit
assert 'sealed_helper_flags?*sealed_helper_flags!=*flags' in commit
assert 'std::optional<WalletDelta> wallet' in wire and 'o.wallet&&((o.status!=Status::committed&&o.status!=Status::spoken)' in wire
assert 'money_staged_npc_close' in graph and 'money_close_effect(before.graph,*giving,effect->second)' in graph
assert 'npc_wallet_close' in native and 'exact,wallet}' in native
assert 'start(r.value.wallet?4:2,r.ack)' in wire and 'if(r.n!=5)return {}' in wire
assert 'WalletDelta>{{reward->amount,reward->to_contact}}' in native
assert 'panel.view()->wallet' in ui and 'money.amount' in ui
print('STOCK_DIALOGUE_MONEY_SOURCE_OK original fixed relocation family, exact offered member/NPC row, canonical once-only flag delta before personal wallet receipt')
