#!/usr/bin/env python3
"""Read-only proof of two genuine CoP party-assembly agreement topics."""
from pathlib import Path
import argparse,hashlib,re,xml.etree.ElementTree as ET,zipfile
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1]
r=lambda n:(root/n).read_text()
native=r('adapters/openxray16/stock_party_recruitment_native.hpp')
rules=r('adapters/openxray16/stock_party_recruitment_rules.hpp');binding=r('adapters/openxray16/stock_faction_dialogue_binding_native.hpp')
graph=r('adapters/openxray16/stock_dialogue_graph.hpp');meta=r('adapters/openxray16/typed_stock_metadata.hpp');typed=r('adapters/openxray16/typed_stock_native.inc')
e=args.engine/'src/xrGame'
for x in ['mounted_slice(manager,29239,29522)','mounted_slice(manager,29568,29775)','inputs[0],17223,17336','local quest_disabled_phrases;return function','std::strcmp(up,"quest_disabled_phrases")',
 'disabled(vm,ordinary,out->npc,out->topic)','disabled(vm,quest,out->npc,out->topic)','resolve(vm,fn,"disabled_phrases")',
 'lua_rawequal(vm,ordinary,quest)','!lua_isnil(vm,-1)&&!lua_isboolean(vm,-1)','binding::exact_id','raw_member(vm,stock,"action_disable_phrase")','detail::actual(canonical,*npc,topic_id)']:
 assert x in native,x
assert 'lua_pcall(vm,' not in native and 'luaL_loadbuffer(vm,' not in native
assert 'return !disabled&&!quest_disabled' in rules and 'phrase.empty()' in rules
for x in ['raw(vm,members,"id")','is_luabind_function','method_slot=native_id?27:4','exact_id(','instance->get_instance']:
 assert x in binding,x
assert '.def("id", &CScriptGameObject::ID)' in (e/'script_game_object_script2.cpp').read_text()
# Actual pinned stock source: exactly one topic helper load, one topic
# predicate and no topic helper Action call anywhere in xrGame. It is not
# licensed to suppress actual phrase actions (still evaluated normally).
all_cpp='\n'.join(f.read_text(errors='replace') for f in e.rglob('*.cpp'))
sites=re.findall(r'm_ScriptDialogHelper\b[^;]*;',all_cpp)
assert len(sites)==2 and any('.Load(pXML, dialog_node);' in x for x in sites) and any('.Precondition(pSpeaker1, pSpeaker2, m_DialogId.c_str(), "", "");' in x for x in sites)
assert 'last_phrase->GetScriptHelper()->Action' in (e/'PhraseDialog.cpp').read_text()
for x in ['topic_action','recruitment_topic_shape','g.topic_action!=(g.id==rp::monolith?rp::inert_action','n->action.empty()','jup_b218_monolith_agreed','jup_b218_stalker_agreed','jup_a10_vano_give_task_end']:
 assert x in graph,x
assert 'topic_actions=sequence(xml,node,"action")' in meta and 'g.conditions,"",g.topic_action)' in meta
assert 'stock_party_recruitment::review' in typed and 'topic_shape,s->managed?contact_match->object:nullptr,frame.graph.id' in typed
assert 'an agreement is not a hire' in r('tests/stock_dialogue_graph.cpp')
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  dm=archive.read('scripts/dialog_manager.script');dialogs=archive.read('scripts/dialogs.script')
  assert len(dm)==32981 and hashlib.sha1(dm).hexdigest()=='b297d921b84dad02d5a7d6cddaafbf85fd5231bd'
  pin=re.search(r'manager\{"dialog_manager.script",32981,UINT64_C\(0xae36158fbdc1c9de\),\s*\{\{([^}]+)',native)
  assert pin and bytes(int(n,16) for n in re.findall(r'0x[0-9a-f]+',pin[1]))==hashlib.sha1(dm).digest()
  assert dm[:29239].endswith(b'function precondition_is_phrase_disabled(fs,ss,dn,ppi,pi)')
  assert dm[:29568].endswith(b'function action_disable_phrase(fs,ss,dn,pi)')
  assert re.search(rb'if\(pi==""\) then\s*pi = dn',dm[29239:29522])
  assert b'disabled_phrases[npc:id()][pi]' in dm[29239:29522] and b'quest_disabled_phrases[npc:id()][pi]' in dm[29239:29522]
  assert b'local quest_disabled_phrases = {}' in dm[:29239]
  assert dialogs[:17223].endswith(b'function who_is_npc(first_speaker, second_speaker)')
  assert b'db.actor:id() == npc:id()' in dialogs[17223:17336]
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  root=ET.fromstring(archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
  for id,agreement,terminal_ids,action in [
    ('jup_a10_stalker_vano_pripyat_group','jup_b218_stalker_agreed',['1'],None),
    ('jup_b4_monolith_squad_leader_pripyat_group','jup_b218_monolith_agreed',['2','3'],'dialog_manager.action_disable_phrase')]:
   d=root.find(f'dialog[@id="{id}"]');nodes={n.attrib['id']:n for n in d.findall('phrase_list/phrase')}
   assert d.findtext('precondition')=='dialog_manager.precondition_is_phrase_disabled' and d.findtext('action')==action
   assert d.findtext('has_info')=='jup_b218_pripyat_group_gathering'
   assert [n.text for n in d.findall('dont_has_info')]==[agreement,'jup_b218_gather_squad_complete']
   assert [n.text for n in nodes['0'].findall('next')]==[str(n) for n in range(1,len(nodes))]
   assert all(n.findtext('action') is None for n in nodes.values())
   assert [n.attrib['id'] for n in nodes.values() if n.findtext('give_info')]==terminal_ids or set(n.attrib['id'] for n in nodes.values() if n.findtext('give_info'))==set(terminal_ids)
   assert all(nodes[n].findtext('give_info')==agreement and not nodes[n].findall('next') for n in terminal_ids)
   if id.endswith('vano_pripyat_group'):
    assert nodes['1'].findtext('has_info')=='jup_a10_vano_give_task_end' and nodes['2'].findtext('dont_has_info')=='jup_a10_vano_give_task_end'
   else:
    assert nodes['1'].findtext('dont_has_info')=='jup_b4_monolith_squad_on_base'
    for n,f in [('2','freedom'),('3','duty')]:
     assert [x.text for x in nodes[n].findall('has_info')]==[f'jup_b4_monolith_squad_in_{f}','jup_b4_monolith_squad_on_base']
  profiles=archive.read('configs/gameplay/character_desc_jupiter.xml').decode('cp1251')
  for specific,faction,topic in [
   ('jup_a10_stalker_vano','stalker','jup_a10_stalker_vano_pripyat_group'),
   ('jup_b4_monolith_squad_leader_duty_skin','dolg','jup_b4_monolith_squad_leader_pripyat_group'),
   ('jup_b4_monolith_squad_leader_duty_mon_skin','dolg','jup_b4_monolith_squad_leader_pripyat_group'),
   ('jup_b4_monolith_squad_leader_freedom_skin','freedom','jup_b4_monolith_squad_leader_pripyat_group'),
   ('jup_b4_monolith_squad_leader_freedom_mon_skin','freedom','jup_b4_monolith_squad_leader_pripyat_group')]:
   row=re.search(r'<specific_character id="'+specific+r'"[^>]*>(.*?)</specific_character>',profiles,re.S)
   assert row and f'<community>{faction}</community>' in row[1] and f'<actor_dialog>{topic}</actor_dialog>' in row[1]
print('PASS: original Vano and Monolith agreement topics, exact temporary disabled state and inert stock topic action (source only)')
