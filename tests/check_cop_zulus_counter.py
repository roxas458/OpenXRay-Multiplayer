#!/usr/bin/env python3
"""Read-only proof of the real stock Zulus party count and final authored reply."""
from pathlib import Path
import argparse,hashlib,re,xml.etree.ElementTree as ET,zipfile
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1]
r=lambda n:(root/n).read_text()
native=r('adapters/openxray16/stock_zulus_counter_native.hpp')
rules=r('adapters/openxray16/stock_zulus_counter_rules.hpp');graph=r('adapters/openxray16/stock_dialogue_graph.hpp');typed=r('adapters/openxray16/typed_stock_native.inc')
for x in ['source::mounted_slice(source::inputs[1],rule.begin,rule.end)','source::inputs[0],17223,17336','source::inputs[0],15394,15507',
 'mounted_slice(conditions,15214,15346)','mounted_slice(logic,46021,46333)','counter_equal','pstor_retrieve','binding::exact_id',
 'lua_rawgeti(vm,storage,0)','raw_member(vm,row,"pstor")','lua_isnil(vm,-1)','counter.data()','v>3||std::floor(v)!=v',
 'stock_zulus_count:','detail::actual(canonical,*npc)']:
 assert x in native,x
assert 'lua_pcall(vm,' not in native and 'luaL_loadbuffer(vm,' not in native and 'lua_rawset' not in native
for x in ['jup_b218_squad_members_count','jup_b15_zulus_group_fighters','count>3','jup_b15_zulus_go_to_pripyat']:
 assert x in rules,x
for x in ['count_closing_replies','finish_terminal','before.reviewed!=fresh.reviewed','next.terminal','!next.successors.empty()','reply->id!=next.reply','result.resume=Continuation{token,selected->id,reply->id,selected->id,{}, {selected->info},false,true}']:
 assert x in graph,x
assert 'stock_zulus_counter::review' in typed
commit=typed.index('const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);')
assert commit<typed.index('visit.finish_terminal(inspected->frame',commit)
assert 'reply->npc_reply.empty()' in r('tests/stock_dialogue_graph.cpp')
if args.private_input:
 with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
  j=archive.read('scripts/dialogs_jupiter.script');logic=archive.read('scripts/xr_logic.script');cond=archive.read('scripts/xr_conditions.script')
  for name,data,begin,end,sha in [('conditions',cond,15214,15346,'eb7df1c98da9b7e3f8766f66f99afd17e4e1a745'),('logic',logic,46021,46333,'f527796a762a0b8ad857609e2a143c5aa139881b')]:
   assert hashlib.sha1(data).hexdigest()==sha
   pin=re.search(name+r'\{"[^"]+",\d+,UINT64_C\(0x[0-9a-f]+\),\s*\{\{([^}]+)',native)
   assert pin and bytes(int(n,16) for n in re.findall(r'0x[0-9a-f]+',pin[1]))==hashlib.sha1(data).digest()
  assert b'xr_logic.pstor_retrieve(actor, p[1], 0)' in cond[15214:15346]
  assert b'db.storage[npc_id].pstor[varname]' in logic[46021:46333] and b'return defval' in logic[46021:46333]
  for name,begin,end,expected,invert in re.findall(r'\{"dialogs_jupiter\.(jup_b218_counter_\w+)",(\d+),(\d+),(\d+),(true|false)',rules):
   begin,end=int(begin),int(end)
   assert j[:begin].endswith(('function '+name+'(first_speaker, second_speaker)').encode())
   assert b'dialogs.who_is_npc' in j[begin:end] and b'dialogs.who_is_actor' in j[begin:end]
   assert ('return '+('not ' if invert=='true' else '')+'xr_conditions.counter_equal(actor, npc, {"jup_b218_squad_members_count",'+expected+'})').encode() in j[begin:end]
 with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
  j=ET.fromstring(archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
  d=j.find('dialog[@id="jup_b15_zulus_group_fighters"]');nodes={n.attrib['id']:n for n in d.findall('phrase_list/phrase')}
  assert d.findtext('has_info')=='jup_b218_pripyat_group_gathering' and [n.text for n in d.findall('dont_has_info')]==['jup_b15_zulus_group_fighters_told','jup_b218_gather_squad_complete']
  assert nodes['0'].findtext('give_info')=='jup_b15_zulus_group_fighters_told' and [x.text for x in nodes['0'].findall('next')]==['1','2']
  assert nodes['1'].findtext('precondition')=='dialogs_jupiter.jup_b218_counter_not_3' and nodes['2'].findtext('precondition')=='dialogs_jupiter.jup_b218_counter_equal_3'
  assert all(not nodes[i].findall('next') and not nodes[i].findall('action') for i in ['1','2'])
  l=archive.read('configs/scripts/jupiter/jup_b15_logic.ltx')
  assert b'=set_counter(jup_b218_squad_members_count:0)' in l and l.count(b'=inc_counter(jup_b218_squad_members_count)')==4
print('PASS: actual original canonical saved squad count and post-commit Zulus response; no travel action (source only)')
