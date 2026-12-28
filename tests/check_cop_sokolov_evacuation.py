#!/usr/bin/env python3
"""Source and optional owner-supplied vanilla asset verification. Does not launch anything."""
from pathlib import Path
import argparse, re, hashlib, zipfile, xml.etree.ElementTree as ET
p=argparse.ArgumentParser();p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);a=p.parse_args()
root=Path(__file__).resolve().parents[1]
src=lambda n:(root/'adapters/openxray16'/n).read_text()
n=src('stock_sokolov_note_native.hpp');registration=src('stock_actor_wallet_binding_native.hpp')
graph=src('stock_dialogue_graph.hpp');typed=src('typed_stock_native.inc')
e=a.engine/'src/xrGame'
assert '.def("object", (CScriptGameObject * (CScriptGameObject::*)(LPCSTR))(&CScriptGameObject::GetObjectByName))' in (e/'script_game_object_script2.cpp').read_text()
name=(e/'script_game_object3.cpp').read_text().split('CScriptGameObject::GetObjectByName(',1)[1].split('CScriptGameObject::GetObjectByIndex(',1)[0]
assert 'inventory().GetItemFromInventory(caObjectName)' in name
assert 'const TIItemContainer& l_list = m_all;' in (e/'Inventory.cpp').read_text().split('CInventory::GetItemFromInventory(',1)[1].split('CInventory::CanTakeItem',1)[0]
assert all(x in registration for x in ('raw(vm,members,"object")','lua_rawseti(vm,root,16)','lua_rawseti(vm,root,25)','inline bool exact_object','raw(vm,fields,method_name)'))
assert all(x in n for x in ('orig::resolve(vm,neg,pos)','orig::resolve(vm,fn,"db")','binding::exact_object','inv.GetItemFromInventory(section)!=exact','obj.H_Parent()!=&actor','if(exact)return {}','return exact==nullptr','"pri_a15_sokolov"','"army"'))
assert 'sokolov_evacuation_shape(g)' in graph and 'stock_sokolov_note::absent(' in typed
assert 'stock_topic!=stock_sokolov_note::topic||!stock_phrase.empty()||!canonical_contact' in typed
assert 'TransferItem' not in n and 'lua_pcall(vm,' not in n and 'luaL_loadbuffer(vm,' not in n
if a.private_input:
    with zipfile.ZipFile(a.private_input/'scripts.zip') as archive:
        s=archive.read('scripts/dialogs_jupiter.script')
        assert hashlib.sha1(s).hexdigest()=='96652d1af7afe62a96464b9d287c6459995905f9'
        for name,begin,end,term in [('pri_a15_sokolov_actor_has_note',47628,47690,b'db.actor:object("jup_b205_sokolov_note") ~= nil'),
                                    ('pri_a15_sokolov_actor_has_not_note',47768,47848,b'not pri_a15_sokolov_actor_has_note(first_speaker, second_speaker)')]:
            assert s[:begin].endswith(('function '+name+'(first_speaker, second_speaker)').encode()) and s[begin:end].strip()==b'return '+term+b'\r\nend'
    with zipfile.ZipFile(a.private_input/'configs.zip') as archive:
        load=lambda path:ET.fromstring(archive.read('configs/gameplay/'+path).decode('cp1251'))
        id='pri_a15_sokolov_evacuation_point';dlg=load('dialogs_pripyat.xml').find(f'dialog[@id="{id}"]')
        assert dlg.findtext('precondition')=='dialogs_jupiter.pri_a15_sokolov_actor_has_not_note'
        assert dlg.findtext('has_info')=='pri_a15_sokolov_jupiter_told' and [r.text for r in dlg.findall('dont_has_info')]==[id+'_told','pri_a15_sokolov_evacuation_note_told']
        nodes={r.attrib['id']:r for r in dlg.findall('phrase_list/phrase')};assert set(nodes)=={'0','1'}
        assert [x.tag for x in nodes['0']]==['text','give_info','next'] and nodes['0'].findtext('give_info')==id+'_told' and nodes['0'].findtext('next')=='1' and [x.tag for x in nodes['1']]==['text']
        # The retail profile document has unrelated nonstandard engine XML;
        # parse the one actual authored profile, not a sanitized full copy.
        text=archive.read('configs/gameplay/character_desc_pripyat.xml').decode('cp1251')
        found=re.findall(r'<specific_character id="pri_a15_sokolov"[^>]*>.*?</specific_character>',text,re.S)
        assert len(found)==1
        profile=ET.fromstring(found[0])
        assert profile.findtext('community')=='army' and id in [r.text for r in profile.findall('actor_dialog')]
print('PASS: original Sokolov evacuation-point question is independent of ordinary guest supplies; no item or reward fabricated (source only).')
