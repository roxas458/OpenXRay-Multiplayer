#!/usr/bin/env python3
"""Verify the actual final-stage native stock evacuation dialogue gates."""
import argparse, re, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--private-input',type=Path);a=ap.parse_args()
root=Path(__file__).resolve().parents[1];src=root/'adapters/openxray16';graph=(src/'stock_dialogue_graph.hpp').read_text();native=(src/'typed_stock_native.inc').read_text()
assert all(x in graph for x in ('g.id!=stock_pripyat_start::evacuation','npc&&npc->id=="11"','silent->second.label!=f.graph.get("11")->label','dummy("1011",{},{},{},p::ready)','close->finalizer'))
assert 'automatic_evacuation' in graph
assert 'original_request->request().verb!=native_guest_dialogue::Verb::begin' in native and 'auto_receipt=gate().take' in native
assert all(x in native for x in ('bool evacuation_greeting_complete=false','metadata::loaded_graph(actual,*graph)','evacuation_ready&&!evacuation_greeting_complete','n.id!="1011"','source_caption=speaker->text','effect_label,n.text,source_caption'))
if a.private_input:
    with zipfile.ZipFile(a.private_input/'configs.zip') as archive:
        tree=ET.fromstring(archive.read('configs/gameplay/dialogs_pripyat.xml').decode('cp1251'))
        t='pri_a17_military_colonel_kovalski_evacuation_start';rd='pri_a17_military_colonel_kovalski_evacuation_ready'
        q=tree.find(f'dialog[@id="{t}"]');nodes={n.get('id'):n for n in q.findall('phrase_list/phrase')}
        assert len(nodes)==11 and all(not nodes[v].findtext('text') for v in ('0','1','2','101','1011'))
        edges={'0':['1','2'],'1':['11','12'],'2':['21'],'21':[],'12':[],'11':['111','101'],'111':['1111'],'1111':['11111'],'11111':[],'101':['1011'],'1011':[]}
        assert {k:[x.text for x in n.findall('next')] for k,n in nodes.items()}==edges
        for k,n in nodes.items():
            text=n.findtext('text')
            assert not text if k in ('0','1','2','101','1011') else text==t+'_'+k
        instruction='pri_a28_colonel_instructions_sound_end';ready='pri_a28_update_task_tell_kovalski_when_ready';supply='pri_a28_supply_done'
        assert nodes['1'].findtext('has_info')==instruction and nodes['2'].findtext('dont_has_info')==instruction
        assert nodes['11'].findtext('dont_has_info')==ready and nodes['12'].findtext('has_info')==ready
        assert nodes['101'].findtext('has_info')==supply and nodes['111'].findtext('dont_has_info')==supply
        assert nodes['1011'].findtext('give_info')==nodes['11111'].findtext('give_info')==ready
        assert nodes['11111'].findtext('action')=='dialogs.break_dialog' and nodes['11111'].findtext('is_final')=='1'
        r=tree.find(f'dialog[@id="{rd}"]');assert r.findtext('has_info')==ready and r.findtext('dont_has_info')=='pri_a28_update_task_cover_strelok_dialog'
        last=r.find('phrase_list/phrase[@id="11"]');assert last.findtext('give_info')=='pri_a28_update_task_cover_strelok_dialog' and last.findtext('action')=='dialogs.break_dialog'
        logic=archive.read('configs/scripts/pripyat/pri_a28_kovalskiy.ltx')
        assert ('{+'+instruction+'} '+t).encode() in logic
        assert b'{+pri_a28_update_task_cover_strelok_dialog} walker@a28_pos_for_orders' in logic
        assert ready.encode() in archive.read('configs/misc/tm_pripyat.ltx')
        profile=archive.read('configs/gameplay/character_desc_pripyat.xml')
        assert ('<actor_dialog>'+rd+'</actor_dialog>').encode() in profile
print('PASS: original final evacuation dummy routing and genuine ready/cover flags, no forced cutscene (source only).')

# The automatic path is now held to the same exact original source Gate as
# a selected quest choice; it cannot bypass execute()'s live source recheck.
automatic=native.split('if(const auto* automatic=sd::automatic_evacuation(inspected->frame))',1)[1]
assert automatic.index('sd::registry_source_frame(inspected->frame)')<automatic.index('terminal.registry_frame=&inspected->frame')<automatic.index('gate().publish')<automatic.index('execute(&terminal')
