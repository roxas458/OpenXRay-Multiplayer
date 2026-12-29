#!/usr/bin/env python3
"""Source-only exact mounted NPC introduction identity, terminal and transaction checks."""
import argparse, re, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--private-input',type=Path);a=ap.parse_args()
root=Path(__file__).resolve().parents[1];src=root/'adapters/openxray16';graph=(src/'stock_dialogue_graph.hpp').read_text();native=(src/'typed_stock_native.inc').read_text()
chunk=graph.split('inline constexpr IntroRule intro_rules[]=',1)[1].split('};',1)[0]
rules=re.findall(r'\{"([^"]+)","([^"]+)","([^"]+)","([^"]+)","([^"]+)","([^"]+)",(\d+),(\d+),script_dialogue::Person::(\w+)\}',chunk)
assert len(rules)==8 and len({r[0] for r in rules})==6 and len({r[5] for r in rules})==8
assert 'virtual shared_str GetStartDialog()' in (a.engine/'src/xrGame/AI_PhraseDialogManager.h').read_text()
assert 'intro_shape(g)&&bool(roles(g))' in graph and '!tq::registry_pure_effect(effect->second)' in graph
assert 'first' not in graph.split('inline const Node* intro_terminal',1)[1].split('inline std::set<std::string> intro_eligible',1)[0]
assert 'if(next)return nullptr;' in graph and 'if(f.graph.generic_npc_opening)return false;' in graph
start=native.split('const auto start_dialog=',1)[1].split('const auto start=start_dialog()',1)[0]
assert all(x in start for x in ('matched->GetStartDialog()','rule->profile!=profile.c_str()','rule->faction!=group.c_str()','rule->level!=Level().name().c_str()', 'registry_xml_installed', 'metadata::loaded_graph(loaded,*graph)', 'sd::intro_terminal(*graph,sd::intro_eligible(*graph,*known))','known->count(terminal->info)'))
assert native.index('const auto start=start_dialog()')<native.index('const auto simple_opening=')
assert 'intro_start&&n.id!=intro_phrase' in native and 'paid_flags->count(terminal->info)' in native
commit=native.split('if(!automatic)automatic=sd::automatic_intro(inspected->frame);',1)[1].split('candidates.push_back',1)[0]
assert all(x in commit for x in ('original_request->live','Verb::begin','inspected->roots.find(automatic->phrase)','terminal.registry_frame=&inspected->frame','gate().publish','gate().take','execute(&terminal','HasInfo(automatic->give_info.c_str())','inspect_graph(ticket,witness,read_actor,nullptr,&candidates)'))
assert commit.index('terminal.registry_frame=&inspected->frame')<commit.index('gate().publish')<commit.index('execute(&terminal')
assert 'sd::automatic_intro(inspected->frame)||sd::automatic_evacuation(inspected->frame)' in commit
if a.private_input:
    with zipfile.ZipFile(a.private_input/'configs.zip') as archive:
        # The private files are never copied. Infer each actual stock topology,
        # test the unique original initial branch and authored later states.
        for topic,profile,level,faction,phrase,flag,n,region,person in rules:
            dialogs=ET.fromstring(archive.read(f'configs/gameplay/dialogs_{level}.xml').decode('cp1251'))
            node=dialogs.find(f'dialog[@id="{topic}"]');assert node is not None
            assert [x.tag for x in node]==['phrase_list'] and len(node.findall('phrase_list/phrase'))==int(n)
            profiles=archive.read(f'configs/gameplay/character_desc_{level}.xml').decode('cp1251')
            matches=re.findall(r'<specific_character\b[^>]*id="'+re.escape(profile)+r'"[^>]*>.*?</specific_character>',profiles,re.S)
            assert len(matches)==1
            npc=ET.fromstring(matches[0])
            assert npc.findtext('community')==faction and npc.findtext('start_dialog')==topic
            rows={x.get('id'):x for x in node.findall('phrase_list/phrase')}
            authorized={r[4]:r[5] for r in rules if r[0]==topic}
            for id,row in rows.items():
                assert set(x.tag for x in row)<= {'text','has_info','dont_has_info','give_info','next'}
                assert [v.text for v in row.findall('give_info')]==([authorized[id]] if id in authorized else [])
                if id in authorized:assert row.findtext('text')==topic+'_'+id and not row.findall('next')
            # Enumerate the complete original Boolean flag space, not hand-
            # picked fabricated predicates. Only a unique NPC terminal can
            # be admitted. Every original effect has at least one such state.
            allflags=sorted({x.text for row in rows.values() for x in row if x.tag in ('has_info','dont_has_info')})
            assert len(allflags)<20
            seen=set()
            for mask in range(1<<len(allflags)):
                known={f for bit,f in enumerate(allflags) if mask>>bit&1}
                def eligible(row):return all(v.text in known for v in row.findall('has_info')) and all(v.text not in known for v in row.findall('dont_has_info'))
                id='0'
                for hops in range(len(rows)):
                    row=rows[id]
                    if not eligible(row):break
                    if row.findtext('text'):
                        if id in authorized and authorized[id] not in known:seen.add(id)
                        break
                    nexts=[v.text for v in row.findall('next') if eligible(rows[v.text])]
                    if len(nexts)!=1:break
                    id=nexts[0]
            assert phrase in seen,(topic,phrase,seen)
            for lev in ('zaton','jupiter','pripyat'):
                task=archive.read(f'configs/misc/tm_{lev}.ltx').decode('cp1251')
                assert not any('complete' in line and ('+'+flag) in line for line in task.splitlines()),(topic,flag)
print('PASS: six original NPC starter graphs, eight authored pure introductory effects, exact live source and no synthetic terminal (source only).')
