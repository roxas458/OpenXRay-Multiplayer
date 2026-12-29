#!/usr/bin/env python3
"""Verify actual NPC-first commander mission / Gauss reporting start routes."""
import argparse, re, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--private-input',type=Path);a=ap.parse_args()
root=Path(__file__).resolve().parents[1];src=root/'adapters/openxray16';e=a.engine/'src/xrGame'
native=(src/'typed_stock_native.inc').read_text();graph=(src/'stock_dialogue_graph.hpp').read_text()
assert 'm_pOthersDialogManager->SayPhrase(m_pCurrentDialog, "0")' in (e/'ui/UITalkWnd.cpp').read_text()
assert 'if (m_sStartDialog.c_str())' in (e/'AI_PhraseDialogManager.cpp').read_text()
assert all(x in native for x in ('matched->GetStartDialog()','names->clear();names->emplace_back(start->c_str())','!start||*start!=graph->id','!requires_flag(p::recon_done,true)','start_dialog()!=start'))
assert all(x in graph for x in ('!pripyat_start_shape(g)','!pripyat_start_frame(f)','visit(*root,!stock_pripyat_start::topic(g.id))','stock_pripyat_start::topic(f.graph.id)?choices(f,f.graph.get("0")->next)','expected[giving->info]=true'))
if a.private_input:
    with zipfile.ZipFile(a.private_input/'configs.zip') as archive:
        tree=ET.fromstring(archive.read('configs/gameplay/dialogs_pripyat.xml').decode('cp1251'))
        src=archive.read('configs/scripts/pripyat/pri_a16_kovalski_start.ltx').decode('cp1251')
        mission='pri_a17_military_base_commander_task_dialog';gauss='pri_a17_got_gauss'
        assert '{-pri_a17_military_base_commander_task_dialog_end} '+mission in src
        assert '{+pri_a17_military_recon_squad_ambush_dialog_end -pri_a17_actor_bring_gauss_rifle} '+gauss in src
        m=tree.find(f'dialog[@id="{mission}"]')
        nodes={r.get('id'):r for r in m.findall('phrase_list/phrase')}
        assert len(nodes)==7 and [r.text for r in nodes['111111'].findall('give_info')]==['pri_a17_give_task_get_gauss_rifle','pri_a17_military_base_commander_task_dialog_end']
        for i in range(6):
            name='1'*i if i else '0';r=nodes[name];assert r.findtext('next')=='1'*(i+1) and r.findtext('text')==mission+'_'+name
        g=tree.find(f'dialog[@id="{gauss}"]')
        nodes={r.get('id'):r for r in g.findall('phrase_list/phrase')}
        assert len(nodes)==15 and not nodes['1141'].findtext('text') and [c.tag for c in nodes['1141']]==['text']
        nodes.pop('1141') # original loader's isolated empty row
        routes={'0':['1','2','3','4','5'],'1':['11'],'2':['21'],'3':['31'],'11':['4','5'],'21':['4','5'],'31':['4','5'],
                '4':['41'],'41':['411'],'411':['4111'],'4111':[],'5':['51'],'51':['511'],'511':[]}
        assert {k:[c.text for c in row.findall('next')] for k,row in nodes.items()}==routes
        assert all(nodes[v].findtext('give_info')=='pri_a17_told_about_operation' for v in ('1','2','3'))
        assert nodes['411'].findtext('give_info')=='pri_a17_actor_bring_gauss_rifle'
        assert nodes['511'].findtext('action')=='dialogs.break_dialog'
        assert b'{=actor_has_item(pri_a17_gauss_rifle)} %+pri_a17_actor_has_gauss_rifle%' in archive.read('configs/scripts/pripyat/pri_a17_task.ltx')
        assert b'{+pri_a17_actor_bring_gauss_rifle -pri_a20_squad_attack_cam !npc_talking}' in archive.read('configs/scripts/pripyat/pri_a16_kovalski_start.ltx')
        assert [x.text for x in nodes['4'].findall('has_info')]==['pri_a17_actor_has_gauss_rifle','pri_a17_told_about_operation']
        for has in (False,True):
          for told in (False,True):
           for dead in (False,True):
            for casualty in (False,True):
             flags={'pri_a17_actor_has_gauss_rifle':has,'pri_a17_told_about_operation':told,'pri_a17_recon_squad_dead':dead,'pri_a17_reacon_squad_casualties':casualty}
             live=[k for k in routes['0'] if all(flags[x.text] for x in nodes[k].findall('has_info')) and not any(flags[x.text] for x in nodes[k].findall('dont_has_info'))]
             assert live==(['5'] if not has else ['4'] if told else ['3'] if dead else ['2'] if casualty else ['1'])
print('PASS: real NPC-first military starts, ordered mission grants, Gauss reporting and 16 original conditions (source only).')

# Live named contact must reach the same model the anonymous fixture used.
assert 'const bool pripyat_first=stock_pripyat_start::topic(g.id)' in graph
assert '(!pripyat_first&&has_silent_nodes(g))' in graph
assert 'parity->at("0")!=pripyat_first' in graph
assert 'f.scope.script!=script_dialogue::Person::kovalsky||stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[3]' in graph
assert native.index('const auto start=start_dialog();')<native.index('const auto registry_opening=')
assert '(zulus_resume||start)?std::optional<sd::StaticOpening>' in native
assert '&&!registry_opening&&!hello&&!zulus_resume&&!start)return {}' in native
starter=native.split('const auto start_dialog=',1)[1].split('const auto start=start_dialog()',1)[0]
assert '!s->managed||!script_read_window(*s)' in starter and 'contact_match->script!=script_dialogue::Person::kovalsky||std::strcmp(Level().name().c_str(),"pripyat")' in starter
