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
 'reward_shape(vm,lua_gettop(vm),rule)','plain(vm,lua_gettop(vm),0)','positive(vm,lua_gettop(vm),"infop_check",1,rule.flag)',
 'shape.helper,"dialogs"','stock_actor_wallet_condition::binding::exact_binding','exact->GetTaskState()','root.m_ReceiveTime!=received',
 'prior->second!=row.game_task','stock_task_party::Scope::current()','amount!=due','!detail::callsite()','Phase::earned;return 1',
 'current.phase==Phase::waiting&&state==eTaskStateFail','phase(claim()->plan)==eTaskStateCompleted','guest_story::same_owner_scope(claim()->plan.owner,owner)',
 'load>claim()->plan.load&&campaign==claim()->plan.owner.member.campaign()']:
 assert wanted in n,wanted
assert 'SetMoney(' not in n and 'SetTaskState(' not in n and 'OnReceiveInfo(' not in n
assert 'def("oxrmp_task_money_due"' in patch
for text in ['zat_b5_barmen_reward','zat_b106_hunt_himera','zat_b5_task_end','zat_b106_one_hit','jup_b220_trapper_zaton_chimera_hunted_told']:
 assert text in a,text
for text in ['rule.completion_list','rule.completion_flag','rule.absent_flag','rule.absent_money','row_at(vm,list,2,1','row_at(vm,list,2,2','current.plan.earned_money=due','live->earned_money!=expected.earned_money']:
 assert text in n,text
assert 'plan.earned_money,false,false' in t

order=['auto dynamic_selected=stock_dynamic_reward::select','dynamic_claim=stock_dynamic_reward::prepare','stock_dynamic_reward::arm']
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
  zaton=archive.read('configs/misc/tm_zaton.ltx').decode('cp1251')
  b5=re.split(r'^\[',zaton.split('[zat_b5_barmen_reward]',1)[1],maxsplit=1,flags=re.M)[0]
  b106=re.split(r'^\[',zaton.split('[zat_b106_hunt_himera]',1)[1],maxsplit=1,flags=re.M)[0]
  assert 'reward_money = 3500' in b5 and '{+zat_b5_barmen_give_revard} complete %+zat_b5_task_end%' in b5 and 'reward_item' not in b5
  assert 'reward_money = {-zat_b106_one_hit} 2000, 3000' in b106 and 'condlist_3 = {+jup_b220_trapper_zaton_chimera_hunted_told} complete' in b106 and 'reward_item' not in b106
  jupiter=archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')
  assert 'jup_b220_trapper_zaton_chimera_hunted_told' in jupiter and 'jup_b220_trapper_zaton_chimera_hunted' in jupiter

print('PASS: exact native stock dynamic reward origin, root completion, once-only actual member settlement and checkpoint fence (source only)')


# Source-backed literal cash lane. The original shared effects are checked
# from the installed LTX and live Lua shape, but still dispatched only by
# CRandomTask.task_complete / CGeneralTask.give_reward.
source_header=r('adapters/openxray16/stock_task_reward_source.hpp')
for token in ['recipe(std::string_view file','rows.count("reward_item")','rows["storyline"]!="false"','effect_list(s,shared_call,4)',
              '"inc_faction_goodwill_to_actor"','"give_treasure"','"inc_counter"','row.second.find("}complete")']:
 assert token in source_header,token
for token in ['current_recipe(const Rule& rule)','mounted_current(dep.alias,dep.path,dep.pin)','source_callbacks(*parsed)',
              'sole_completion(vm','actual_task_ini(vm,active,task,rule,recipe)','recipe.done_effects','recipe.world_effects',
              'g_actor->get_money()!=p.story_money','g_actor->get_money()==claim()->plan.story_money']:
 assert token in n,token
assert 'stock_task_reward_source.hpp' in patch and 'if((!registry_cash_group&&((registry_effect&&!tq::registry_pure_effect(d))||' in t
assert 'stock_dynamic_reward::prepare(selected,*view,*s,proof)' in t
assert 'bool extra_reward_flag=dynamic_selected.ambiguous;' in t
if args.private_input:
 import xml.etree.ElementTree as ET
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  rows=re.findall(r'\{"(\w+)","(\w+)","(\w+)","(\d+)",\d+,0,\{\},RewardWorld::source_shared,\{\},\{\},0,([678])\}',a)
  assert len(rows)==5
  simple=0
  for task,level,flag,money,dep in rows:
   path='configs/misc/tm_'+{'6':'zaton','7':'jupiter','8':'pripyat'}[dep]+'.ltx'
   text=archive.read(path).decode('cp1251')
   section=re.split(r'^ *\[',text.split('['+task+']',1)[1],maxsplit=1,flags=re.M)[0]
   cfg={key.strip():re.sub(r'\s+','',value.partition(';')[0]) for key,value in re.findall(r'^\s*([^=\s]+)\s*=(.*)$',section,re.M)}
   assert cfg['storyline']=='false' and cfg['reward_money']==money and 'reward_item' not in cfg
   prefix='{+'+flag+'}complete'
   assert cfg['condlist_0'].startswith(prefix)
   done=cfg['condlist_0'][len(prefix):]
   complete=cfg.get('on_complete','')
   assert all(not effect or effect.startswith('%') and effect.endswith('%') for effect in (done,complete))
   effects=done[1:-1]+complete[1:-1]
   while effects:
    m=re.match(r'(\+[A-Za-z0-9_]+|=(?:inc_faction_goodwill_to_actor|give_treasure|inc_counter|set_squad_goodwill)\([A-Za-z0-9_:]+\))',effects)
    assert m,task
    effects=effects[len(m[0]):]
   paths=[p for p in archive.namelist() if '/gameplay/dialogs' in p and p.endswith('.xml')]
   eligible=False
   for xml in paths:
    try: tree=ET.fromstring(archive.read(xml))
    except (ET.ParseError,LookupError):continue
    for phrase in tree.iter('phrase'):
     if [node.text for node in phrase.findall('give_info')]==[flag] and not phrase.findall('action') and not phrase.findall('disable_info'):
      eligible=True
   simple+=int(eligible)
  assert simple>=1
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  for name,sha in [('xr_effects.script','ac7e43d9d290e4cd3c7af131eb66b0f8f9a9aa63'),
                   ('game_relations.script','7f2f91c5ebb85694e341597a8f8582a8d9e3b3c6'),
                   ('treasure_manager.script','c3330d34f6fc9e4d15b107c8ba00d436aae84d4c')]:
   assert hashlib.sha1(archive.read('scripts/'+name)).hexdigest()==sha
 print('PRIVATE_COP_CASH_SOURCE_OK',len(rows),'additional authored cash-root candidates;',simple,'pure single-flag dialogue path(s)')
print('PASS: private authored shared effects + sole completion + live merged task ini + exactly once personal cash')
