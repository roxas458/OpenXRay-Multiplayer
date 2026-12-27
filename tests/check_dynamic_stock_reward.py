#!/usr/bin/env python3
"""Read-only source checks; optional owner-provided originals remain private."""
from pathlib import Path
import argparse,zipfile,hashlib,re
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
a=r('adapters/openxray16/stock_task_party_script.hpp');n=r('adapters/openxray16/stock_dynamic_reward_native.hpp');t=r('adapters/openxray16/typed_stock_native.inc');rb=r('adapters/openxray16/party_rollback_runtime.inc');patch=r('tools/patch_openxray.py')
for wanted in ['reward_begin=9034,reward_end=9088','reward_query_line=268','out.insert(reward_end,reward_suffix)','out.insert(reward_begin,reward_prefix)',
 'level.oxrmp_task_money_due(self.t,self.id,tonumber(money),items==nil)','if oxrmp_payout==0 then']:
 assert wanted in a,wanted
for wanted in ['mounted_current("$game_scripts$","task_objects.script"','orig::code(vm,fn,0)','lua_cpcall(vm,inspect,&out)',
 'orig::exact_instance(vm,active,manager_class,"CRandomTask")','orig::member(vm,active,"task_info")','orig::exact_instance(vm,task,task_class,"CGeneralTask")',
 'instance->get_instance(luabind::detail::registered_class<CGameTask>::id).first!=out->root','shape.reward,"task_objects"',
 'exact_row(vm,lua_gettop(vm),"3000",0,0)','plain(vm,lua_gettop(vm),0)','positive(vm,lua_gettop(vm),"infop_check",1,rule.flag)',
 'shape.helper,"dialogs"','stock_actor_wallet_condition::binding::exact_binding','exact->GetTaskState()','root.m_ReceiveTime!=received',
 'prior->second!=row.game_task','stock_task_party::Scope::current()','amount!=p.rule->money','!detail::callsite()','Phase::earned;return 1',
 'current.phase==Phase::waiting&&state==eTaskStateFail','phase(claim()->plan)==eTaskStateCompleted','guest_story::same_owner_scope(claim()->plan.owner,owner)',
 'load>claim()->plan.load&&campaign==claim()->plan.owner.member.campaign()']:
 assert wanted in n,wanted
assert 'SetMoney(' not in n and 'SetTaskState(' not in n and 'OnReceiveInfo(' not in n
assert 'def("oxrmp_task_money_due"' in patch
order=['const auto dynamic_selected=stock_dynamic_reward::select','dynamic_claim=stock_dynamic_reward::prepare','stock_dynamic_reward::arm']
assert [t.index(v) for v in order]==sorted(t.index(v) for v in order)
assert 'if(dynamic_reward_pending())return false' in t
start=t.index('if(const auto* earned=stock_dynamic_reward::earned');end=t.index('if(dynamic_reward_pending())return false',start);lane=t[start:end]
for wanted in ['managed_observed_wallet_available','EffectWindow effect','managed_observed_wallet_reward','*after==expected','host_after==story_before','stock_dynamic_reward::finish(plan,*scope)']:
 assert wanted in lane,wanted
assert 'if(typed_stock_quest::native::dynamic_reward_pending())return true' in rb
assert 'personal_currency::native::checkpoint_blocked()||typed_stock_quest::native::dynamic_reward_faulted()' in rb
assert 'if(ok&&actual)typed_stock_quest::native::dynamic_reward_verified_load' in rb
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  src=archive.read('scripts/task_objects.script')
  assert hashlib.sha1(src).hexdigest()=='a58d9b40de8c0d6dbcd71a359557671df1554b3b'
  fallback=a.split('fallback=R"LUA(',1)[1].split(')LUA";',1)[0].encode()
  prefix=a.split('reward_prefix=R"LUA(',1)[1].split(')LUA";',1)[0].encode()
  adapted=src[:8276]+fallback+src[8276:9034]+prefix+src[9034:9088]+b'\t\tend\n'+src[9088:]
  assert b'level.oxrmp_task_money_due' in adapted.splitlines()[267]
  assert b'relocate_money' in src[9034:9088]
  assert b'give_reward' in archive.read('scripts/task_manager.script').splitlines()[60]
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  for file,key,flag in [('tm_zaton.ltx','zat_b14_learn_about_strange_occurrence','zat_b14_give_item_linker'),('tm_zaton.ltx','zat_b14_learn_about_strange_occurrence_by_stalkers','zat_b14_give_item_linker'),('tm_jupiter.ltx','jup_b6_employ_stalkers','jup_b6_employed_stalker_reward_taken')]:
   source=archive.read('configs/misc/'+file).decode('cp1251');part=re.split(r'^\[',source.split('['+key+']',1)[1],maxsplit=1,flags=re.M)[0]
   assert re.search(r'condlist_0\s*=\s*\{\+'+flag+r'\}\s+complete',part) and 'reward_money = 3000' in part and 'reward_item' not in part
print('PASS: exact native stock dynamic reward origin, root completion, once-only actual member settlement and checkpoint fence (source only)')
