#!/usr/bin/env python3
"""Source-only native original Duty/Freedom Monolith recruiting gate checks."""
from pathlib import Path
import argparse,hashlib,re,xml.etree.ElementTree as ET,zipfile
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1]
r=lambda n:(root/n).read_text()
rules=r('adapters/openxray16/stock_faction_dialogue_rules.hpp')
native=r('adapters/openxray16/stock_faction_dialogue_native.hpp');binding=r('adapters/openxray16/stock_faction_dialogue_binding_native.hpp')
graph=r('adapters/openxray16/stock_dialogue_graph.hpp');typed=r('adapters/openxray16/typed_stock_native.inc')
engine=args.engine/'src/xrGame'
for x in ['std::array<Rule,8>','npc_first','id!=topic(r.duty)','Test::not_enemy:return phrase=="1"','jup_a6_duty_leader_b4_monolith_squad_dialog','jup_a6_freedom_leader_b4_monolith_squad_dialog']:
 assert x in rules,x
for x in ['mounted_slice(stock_alife_condition::detail::inputs[1],rule.begin,rule.end)','mounted_slice(relation_pin,2799,2852)','resolve(vm,fn,delegate.data())','code_is(vm,target,*expected.delegate','resolve(vm,fn,"game_relations")','get_npcs_relation','binding::exact_constants','binding::exact_binding','out->contact','npc.tfGetRelationType(&actor)','actor.ID()!=0','OXRMP_SpecificCharacterId','std::string_view(group.c_str())!=community(duty)','Level().Objects.net_Find(npc.ID())!=&npc','detail::observed(canonical,*npc,rule->duty)!=before','if(!before)return {}']:
 assert x in native,x
assert 'lua_pcall(vm,' not in native and 'luaL_loadbuffer(vm,' not in native
for x in ['capture_registered_story_relation','registered_class<CScriptGameObject>::id','instance->get_instance','static_constants','rooted(vm,class_index,1)','rooted(vm,lua_gettop(vm),17)','get_default_table','lua_getupvalue','lua_getfenv']:
 assert x in binding,x
assert 'lua_pcall' not in binding and 'lua_gettable' not in binding
for x in ['staged_faction_npc','stock_faction_dialogue::allows(*rule,g.id,n.id,true)','n.info==stock_faction_dialogue::told(r->duty)','old->second!=live->second','!old->second.front().passed']:
 assert x in graph,x
for x in ['stock_faction_dialogue::review','s->managed&&!roles->at(n.id)?contact_match->object:nullptr','if(!canonical_contact||!g_actor||g_actor->ID()!=0)return {}','managed_member_community','npc->cast_entity_alive()->tfGetRelationType(&a)']:
 assert x in typed,x
assert 'capture_registered_story_relation(luaState)' in r('tools/patch_typed_stock_metadata.py')
assert '.def("relation", &CScriptGameObject::GetRelationType)' in (engine/'script_game_object_script2.cpp').read_text()
assert 'l_tpEntityAlive1->tfGetRelationType(l_tpEntityAlive2)' in (engine/'script_game_object_use.cpp').read_text()
assert 'RELATION_REGISTRY().GetRelationType(static_cast<const CInventoryOwner*>(this), pOtherIO)' in (engine/'ai/stalker/ai_stalker_misc.cpp').read_text()
assert 'pSpeakerGO2, pSpeakerGO1, phrase_dialog->m_DialogId' in (engine/'PhraseDialog.cpp').read_text()
assert 'actual original relation changed after explanation' in r('tests/stock_dialogue_graph.cpp')
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  j=archive.read('scripts/dialogs_jupiter.script');g=archive.read('scripts/game_relations.script')
  assert len(j)==49095 and hashlib.sha1(j).hexdigest()=='96652d1af7afe62a96464b9d287c6459995905f9'
  assert len(g)==10777 and hashlib.sha1(g).hexdigest()=='7f2f91c5ebb85694e341597a8f8582a8d9e3b3c6'
  assert re.fullmatch(rb'\s*return npc1 and npc2 and npc1:relation\(npc2\)\s*end\s*',g[2799:2852])
  assert len(re.findall(r'\{"dialogs_jupiter\.(jup_b4_is_actor_\w+)",(\d+),(\d+),',rules))==8
  for name,begin,end in re.findall(r'\{"dialogs_jupiter\.(jup_b4_is_actor_\w+)",(\d+),(\d+),',rules):
   begin,end=int(begin),int(end)
   assert j[:begin].endswith(('function '+name+'(first_speaker, second_speaker)').encode())
   body=j[begin:end]
   if 'not_enemies' in name: assert ('return not '+name.replace('not_enemies','enemies')+'(first_speaker, second_speaker)').encode() in body
   else:
    value='enemy' if 'enemies' in name else ('friend' if 'friend' in name else 'neutral')
    assert ('return game_relations.get_npcs_relation(first_speaker, second_speaker) == game_object.'+value).encode() in body
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  j=ET.fromstring(archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
  for faction,leaf in [('duty','dolg'),('freedom','freedom')]:
   id=f'jup_a6_{faction}_leader_b4_monolith_squad_dialog'; told=id+'_1_told'
   d=j.find(f'dialog[@id="{id}"]');nodes={n.attrib['id']:n for n in d.findall('phrase_list/phrase')}
   assert nodes['1'].findtext('precondition')==f'dialogs_jupiter.jup_b4_is_actor_not_enemies_to_{leaf}'
   assert nodes['1'].findtext('dont_has_info')==nodes['1'].findtext('give_info')==told
   assert nodes['1'].findtext('next')=='11' and nodes['2'].findtext('has_info')==told
   assert nodes['3'].findtext('precondition')==f'dialogs_jupiter.jup_b4_is_actor_enemies_to_{leaf}'
   neutral,friend=('1111111','1111112') if faction=='duty' else ('11111','11112')
   assert nodes[neutral].findtext('precondition')==f'dialogs_jupiter.jup_b4_is_actor_neutral_to_{leaf}'
   assert nodes[friend].findtext('precondition')==f'dialogs_jupiter.jup_b4_is_actor_friend_to_{leaf}'
   assert nodes[friend].findtext('give_info')==f'jup_b4_{faction}_redy_go_to_monolit_squad'
   assert not nodes[friend].findall('action') and not nodes[friend].findall('next')
   side={};pending=[('0',True)]
   while pending:
    key,member=pending.pop()
    if key in side:assert side[key]==member;continue
    side[key]=member;pending.extend((n.text,not member) for n in nodes[key].findall('next'))
   assert set(side)==set(nodes) and all(not side[x] for x in ['1','3',neutral,friend])
  characters=archive.read('configs/gameplay/character_desc_jupiter.xml').decode('cp1251')
  for faction,group in [('duty','dolg'),('freedom','freedom')]:
   m=re.search(r'<specific_character id="jup_a6_'+faction+r'_leader"[^>]*>(.*?)</specific_character>',characters,re.S)
   assert m and f'<community>{group}</community>' in m[1]
print('PASS: original Jupiter Monolith faction leaders, directional canonical live story relation and once-only authored recruitment choices (source only)')
