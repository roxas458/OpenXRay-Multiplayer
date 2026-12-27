#!/usr/bin/env python3
"""Read-only source/provenance checks for the original Monolith leader questions."""
from pathlib import Path
import argparse,zipfile,hashlib,xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
r=lambda n:(ROOT/n).read_text()
g=r('adapters/openxray16/stock_story_life_rules.hpp');n=r('adapters/openxray16/stock_story_life_native.hpp');a=r('adapters/openxray16/stock_alife_info_binding_native.hpp');t=r('adapters/openxray16/typed_stock_native.inc')
for want in ['monolith_leader_is_alive','monolith_leader_dead_or_hired','monolith_leader_dead_or_dolg','monolith_leader_dead_or_freedom','*f?1u:(*d?2u:0u)','rule.mode!=Mode::alive','rule.mode==Mode::dead_or_dolg&&selected==1']:
 assert want in g,want
for want in ['stock_alife_condition::loaded(vm,source)','mounted_slice(*spec.file,spec.begin,spec.end)','return function(actor,npc,p)','same_module(vm,callback,"xr_conditions")',
             'code_is(vm,alive_fn,expected.alive,0,"xr_conditions")','lookup_bound(vm,lua_gettop(vm),out->current)','resolve(vm,alive_fn,"get_story_object_id")',
             'story_obj_registry','original::exact_instance(vm,lua_gettop(vm),registry_class,"story_objects_registry")','"id_by_story_id"','"story_id_by_id"',
             'matches!=(out->native?1u:0u)','out->name==entity->name_replace()','out->current->objects().object(*out->native,true)',
             'dynamic_cast<CSE_ALifeHumanStalker*>(entity)','native_method(vm,userdata,"cse_abstract","clsid")',
             'native_method(vm,userdata,"cse_alife_creature_abstract","alive")','stalker->script_clsid()', 'out->alive=stalker->g_Alive()',
             'current->objects().object(*proof.native,true)!=proof.stalker','proof.stalker->g_Alive()!=proof.alive']:
 assert want in n,want
for want in ['raw(vm,members,"object")','raw(vm,globals,"alife")','lua_rawseti(vm,root,16)','lua_rawseti(vm,root,17)','rooted(vm,lua_gettop(vm),17)','lookup_bound(lua_State* vm']:
 assert want in a,want
assert 'stock_story_life_condition::review(GEnv.ScriptEngine->lua(),callback' in t
assert 'OnReceiveInfo(' not in n and 'SetTaskState(' not in n and 'lua_pcall(vm,' not in n
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  ds=archive.read('scripts/dialogs.script');assert hashlib.sha1(ds).hexdigest()=='6d88b415b936a04da95673a49562db77667031e5'
  for name,begin,end in [('monolith_leader_is_alive',26209,26748),('monolith_leader_dead_or_hired',26821,27445),('monolith_leader_dead_or_dolg',27517,28064),('monolith_leader_dead_or_freedom',28139,28689)]:
   signature=('function '+name+'(first_speaker, second_speaker)').encode();assert ds[begin-len(signature):begin]==signature and ds[begin:end].endswith(b'end')
  xr=archive.read('scripts/xr_conditions.script');assert hashlib.sha1(xr).hexdigest()=='eb7df1c98da9b7e3f8766f66f99afd17e4e1a745'
  assert b'IsStalker' in xr[11242:11595] and b'alife():object' in xr[11242:11595]
  helper=archive.read('scripts/_g.script');assert b'id_by_story_id' in helper[21338:21424] and b'stalker_classes' in helper[10455:10542]
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  count=0
  for file in archive.namelist():
   if not file.startswith('configs/gameplay/dialogs') or not file.endswith('.xml'):continue
   root=ET.fromstring(archive.read(file).decode('cp1251'))
   count+=sum(1 for n in root.findall('.//precondition') if (n.text or '').strip().startswith('dialogs.monolith_leader_'))
  assert count==10
print('PASS: original story leader branch and actual native A-Life life observation (source only)')
