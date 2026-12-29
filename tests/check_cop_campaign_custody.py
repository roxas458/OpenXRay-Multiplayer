#!/usr/bin/env python3
"""Read-only actor0 custody rules for Beard and Kardan, source and optional private stock XML."""
import argparse, re, zipfile, hashlib, xml.etree.ElementTree as ET
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--private-input',type=Path);args=ap.parse_args()
root=Path(__file__).resolve().parents[1];src=root/'adapters/openxray16'
rules=(src/'stock_campaign_custody_rules.hpp').read_text();native=(src/'stock_campaign_custody_native.hpp').read_text();typed=(src/'typed_stock_native.inc').read_text()
assert all(x in native for x in ('mounted_slice(file,r.begin,r.end)','orig::resolve(vm,fn,r.delegate.data())','binding::exact_object','inv.GetItemFromInventory(section.data())!=exact','obj.H_Parent()!=&actor','if(exact)return {}'))
assert 'r.profile==profile.c_str()' in native and 'TransferItem' not in native and 'GiveInfoPortion' not in native
assert 'stock_campaign_custody::find(callback,stock_topic,stock_phrase)' in typed
assert 'if(!canonical_contact||!g_actor||!stock_story_queue_idle(*g_actor))return {}' in typed
assert 'stock_campaign_custody::topic(frame.graph.id))predicate_contact=contact_match->object' in typed
g=(src/'stock_dialogue_graph.hpp').read_text();assert '!campaign_custody_shape(g)' in g and '!campaign_custody_frame(f)' in g and 'present->shape!=absent->shape' in g
# The original callback is reused by different NPCs. Never resolve a repeated
# function name without the exact mounted dialogue and actual phrase.
assert 'find(callback,f.graph.id,phrase)' in g and 'find(callback,g.id,phrase)' in g
leads=[
    ('jupiter','jup_a6_stalker_medik_jup_b217_pda_sell','jup_a6_stalker_medik','stalker','jup_b207_actor_has_dealers_pda','jup_b207_medic_to_owl','1',[],[]),
    ('jupiter','jup_a6_stalker_barmen_jup_b217_pda_sell','jup_a6_stalker_barmen','stalker','jup_b207_actor_has_dealers_pda','jup_b207_barmen_to_freedom','1',[],[]),
    ('jupiter','jup_b217_stalker_tech_jup_b207_pda_sell','jup_b217_stalker_tech','stalker','jup_b207_actor_has_dealers_pda','jup_b207_nitro_to_duty','1',[],[]),
    ('jupiter','jup_a6_stalker_barmen_about_halfartefact_jup_b1','jup_a6_stalker_barmen','stalker','if_actor_has_jup_b1_art','jup_a6_stalker_barmen_about_halfartefact_jup_b1_asked','1',[],[]),
    ('zaton','zat_a2_stalker_barmen_b30_about_halfart_jup_b1','zat_a2_stalker_barmen','stalker','if_actor_has_jup_b1_art','zat_a2_stalker_barmen_b30_about_halfart_jup_b1_dialog_done','0',[],[]),
    ('jupiter','jup_b6_scientist_tech_b33_about_snags_container','jup_b6_scientist_tech','ecolog','zat_b33_aractor_has_habar','jup_b6_scientist_tech_b33_about_snags_container','1',[],[]),
    ('jupiter','jup_b217_stalker_tech_b33_open_package_dialog','jup_b217_stalker_tech','stalker','zat_b33_aractor_has_habar','jup_b217_stalker_tech_b33_open_package_dialog','0',['zat_b33_find_package'],['zat_b33_package_returned']),
    ('zaton','zat_a2_stalker_barmen_oasis_art_sell','zat_a2_stalker_barmen','stalker','if_actor_has_jup_b16_oasis_artifact','zat_a2_stalker_barmen_oasis_art_sell','1',[],[]),
    ('jupiter','jup_a6_barmen_oasis_art_sell','jup_a6_stalker_barmen','stalker','if_actor_has_jup_b16_oasis_artifact','jup_a6_barmen_oasis_art_sell','1',[],[]),
    ('zaton','zat_a2_linker_b14_quest_strange_item','zat_a2_stalker_barmen','stalker','actor_has_artefact','zat_a2_linker_b14_quest_strange_item_told','0',['zat_b14_take_item'],['zat_b14_quest_sell_artefact','zat_b14_recon_place']),
    ('jupiter','jup_a6_stalker_barmen_about_halfartefact_zat_b14','jup_a6_stalker_barmen','stalker','actor_has_artefact','jup_a6_stalker_barmen_about_halfartefact_zat_b14_asked','1',[],[]),
]
for level,topic,profile,faction,callback,grant,speaker,required,absent in leads:
    assert topic in rules and grant in rules and callback in rules
expected={
    'actor_has_gas':(2,53707,53759,'zat_b57_gas'),
    'actor_has_not_gas':(2,53820,53883,'actor_has_gas'),
    'jup_b10_actor_has_ufo_memory':(1,46907,46966,'jup_b10_ufo_memory'),
    'if_actor_has_jup_b9_blackbox':(1,34461,34517,'jup_b9_blackbox'),
    'zat_b44_actor_has_not_pda_global':(2,49975,50086,'zat_b39_joker_pda'),
    'jup_b47_actor_has_hauss_rifle_docs':(1,45375,45440,'zat_a23_gauss_rifle_docs'),
    'jup_b207_actor_has_dealers_pda':(1,21316,21381,'device_pda_zat_b5_dealer'),
    'if_actor_has_jup_b1_art':(1,23121,23182,'jup_b1_half_artifact'),
    'zat_b33_aractor_has_habar':(2,16474,16537,'zat_b33_safe_container'),
    'if_actor_has_jup_b16_oasis_artifact':(1,13096,13156,'af_oasis_heart'),
    'actor_has_artefact':(2,8803,8869,'af_quest_b14_twisted'),
    'if_actor_has_gauss_rifle':(2,44680,44745,'pri_a17_gauss_rifle')}
for name,(f,begin,end,term) in expected.items():assert re.search(r'\.'+name+r'".*?,'+str(f)+','+str(begin)+','+str(end)+',',rules)
# The original first-speaker read is adapted only for protected shared
# quest items. Every real native item/canonical owner witness is checked.
assert 'if(r.shared_speaker)' in native and 'binding::exact_object' in native and 'detail::protected_story_item(rule,actor,*exact)' in native
assert all(x in native for x in ('item.IsQuestItem()', 'entity->ID_Parent!=0', 'stock->base()!=entity', 'sim.objects().object(entity->ID,true)!=dynamic', 'copies!=1||parents!=1', 'trace::observe_registered_pair', 'zat_b3_tech_drunk_control.ltx'))
assert 'give_info_portion' not in native.split('inline bool protected_story_item',1)[1].split('inline bool actual',1)[0]
engine_source=(args.engine/'src/xrGame/script_game_object3.cpp').read_text(encoding='utf-8-sig',errors='replace')
method=engine_source.split('CScriptGameObject* CScriptGameObject::GetObjectByName',1)[1].split('CScriptGameObject* CScriptGameObject::GetObjectByIndex',1)[0]
assert 'inventory().GetItemFromInventory(caObjectName)' in method
assert 'virtual const CSE_Abstract* base() const = 0;' in (args.engine/'src/xrServerEntities/xrServer_Objects_ALife_Items.h').read_text()
assert 'BOOL IsQuestItem() const' in (args.engine/'src/xrGame/inventory_item.h').read_text()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
        files={1:archive.read('scripts/dialogs_jupiter.script'),2:archive.read('scripts/dialogs_zaton.script')}
        assert hashlib.sha1(files[1]).hexdigest()=='96652d1af7afe62a96464b9d287c6459995905f9'
        assert hashlib.sha1(files[2]).hexdigest()=='04ff0e31d42ea2cd2086bd2b2304c07ed67baef6'
        for name,(f,begin,end,term) in expected.items():
            raw=files[f];leaf=raw[begin:end];assert raw[:begin].endswith(('function '+name+'(first_speaker, second_speaker)').encode()) and term.encode() in leaf and leaf.endswith(b'end')
            assert len(leaf)<=512 and b'transfer_item' not in leaf and b':give_info_portion' not in leaf
            if name in ('if_actor_has_jup_b16_oasis_artifact','actor_has_artefact','if_actor_has_gauss_rifle'):
                assert leaf.strip()==('return first_speaker:object("'+term+'") ~= nil\r\nend').encode()
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        tree=ET.fromstring(archive.read('configs/gameplay/dialogs_zaton.xml').decode('cp1251'))
        profile=archive.read('configs/gameplay/character_desc_zaton.xml').decode('cp1251')
        topics={
            'zat_b3_stalker_mechanic_ufo_memory_repair':('jup_b10_actor_has_ufo_memory','zat_b3_stalker_mechanic_ufo_memory_repair'),
            'zat_b3_stalker_mechanic_b207_about_dealer_pda':('if_actor_has_jup_b9_blackbox','jup_b207_about_dealers_pda_kardan'),
            'zat_b3_tech_buddies_apologies_both':('zat_b44_actor_has_not_pda_global','zat_b44_tech_buddies_started')}
        owner=ET.fromstring(re.search(r'<specific_character id="zat_a2_stalker_mechanic"[^>]*>.*?</specific_character>',profile,re.S)[0])
        assert owner.findtext('community')=='stalker'
        for name,(callback,grant) in topics.items():
            assert name in [x.text for x in owner.findall('actor_dialog')]
            t=tree.find(f'dialog[@id="{name}"]');nodes={q.get('id'):q for q in t.findall('phrase_list/phrase')}
            assert t.findtext('precondition').endswith('.'+callback) and len(nodes)==2
            assert nodes['0'].findtext('next')=='1' and [x.tag for x in nodes['0']]==['text','next']
            assert nodes['1'].findtext('give_info')==grant and [x.tag for x in nodes['1']]==['text','give_info']
        t=tree.find('dialog[@id="zat_b57_barmen_about_bloodsucker_lair_dialog"]')
        nodes={q.get('id'):q for q in t.findall('phrase_list/phrase')}
        assert len(nodes)==6 and [x.text for x in nodes['1'].findall('next')]==['13','11','12']
        assert nodes['11'].findtext('precondition')=='dialogs_zaton.actor_has_not_gas'
        assert nodes['13'].findtext('precondition')=='dialogs_zaton.actor_has_gas' and nodes['13'].findtext('next')=='131'
        flags=[x.text for x in nodes['11'].findall('give_info')]
        assert flags==['zat_b57_barmen_about_bloodsucker_lair_dialog_done','zat_b57_den_of_the_bloodsucker_search_gas_give']
        assert [x.text for x in nodes['131'].findall('give_info')]==list(reversed(flags))
        assert flags[1].encode() in archive.read('configs/misc/tm_zaton.ltx')
        assert b'give_task(zat_b44_tech_buddies)' in archive.read('configs/scripts/zaton/zat_b44_logic.ltx')
        profile_jup=archive.read('configs/gameplay/character_desc_jupiter.xml').decode('cp1251')
        scientist=ET.fromstring(re.search(r'<specific_character id="jup_b6_scientist_nuclear_physicist"[^>]*>.*?</specific_character>',profile_jup,re.S)[0])
        assert scientist.findtext('community')=='ecolog'
        gauss='jup_b6_scientist_nuclear_physicist_gauss_rifle_docs'
        assert gauss in [x.text for x in scientist.findall('actor_dialog')]
        tree_jup=ET.fromstring(archive.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
        t=tree_jup.find(f'dialog[@id="{gauss}"]')
        assert t.findtext('precondition')=='dialogs_jupiter.jup_b47_actor_has_hauss_rifle_docs'
        assert t.findtext('dont_has_info')=='jup_b47_gauss_rifle_docs_readed'
        reply=t.find('phrase_list/phrase[@id="1"]')
        assert reply.findtext('give_info')=='jup_b47_gauss_rifle_docs_readed' and reply.findtext('action')=='dialogs_jupiter.jup_b47_gauss_rifle_revard'
        for level,topic,profile,faction,callback,grant,speaker,required,absent in leads:
            raw=archive.read('configs/gameplay/character_desc_'+level+'.xml').decode('cp1251')
            owner=ET.fromstring(re.search(r'<specific_character id="'+profile+r'"[^>]*>.*?</specific_character>',raw,re.S)[0])
            assert owner.findtext('community')==faction and topic in [x.text for x in owner.findall('actor_dialog')]
            source=ET.fromstring(archive.read('configs/gameplay/dialogs_'+level+'.xml').decode('cp1251'))
            real=source.find('dialog[@id="'+topic+'"]')
            assert real.findtext('precondition').endswith('.'+callback)
            assert [v.text for v in real.findall('has_info')]==required
            assert [v.text for v in real.findall('dont_has_info')]==absent+[grant]
            nodes={v.get('id'):v for v in real.findall('phrase_list/phrase')}
            assert set(nodes)=={'0','1'} and nodes['0'].findtext('next')=='1' and not nodes['1'].findall('next')
            for id,node in nodes.items():
                assert node.findtext('text')==topic+'_'+id and not node.findall('action')
                assert [v.text for v in node.findall('give_info')]==([grant] if id==speaker else [])
        cardan=tree.find('dialog[@id="zat_b3_stalker_tech_produce_62_show"]')
        assert cardan.findtext('precondition')=='dialogs_zaton.if_actor_has_gauss_rifle' and cardan.findtext('dont_has_info')=='zat_b3_tech_see_produce_62'
        rows={r.get('id'):r for r in cardan.findall('phrase_list/phrase')}
        assert set(rows)=={'0','1','2'} and rows['0'].findtext('next')=='1' and rows['1'].findtext('next')=='2'
        assert rows['2'].findtext('give_info')=='zat_b3_tech_see_produce_62' and rows['2'].findtext('action')=='dialogs.break_dialog' and rows['2'].findtext('is_final')=='1'
        for path,sha,section in [('configs/misc/artefacts.ltx','22a256fff72e02e535092e249e3098bde97b5f14','af_oasis_heart'),('configs/misc/artefacts.ltx','22a256fff72e02e535092e249e3098bde97b5f14','af_quest_b14_twisted'),('configs/weapons/w_gauss.ltx','493d18de925ae235bcce8623f8668592ad56d889','pri_a17_gauss_rifle')]:
            data=archive.read(path);assert hashlib.sha1(data).hexdigest()==sha
            name='product62' if path.endswith('w_gauss.ltx') else 'quest_artefacts'
            pin=re.search(r'\b'+name+r'\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',native); assert pin
            assert int(pin[1])==len(data) and bytes(int(c,16) for c in pin[2].split(','))==hashlib.sha1(data).digest()
            stamp=0xcbf29ce484222325
            for b in data:stamp=((stamp^b)*1099511628211)&0xffffffffffffffff
            assert stamp==int(pin[3],16)
            row=re.search(rb'(?m)^\['+section.encode()+rb'\].*?(?=^\[|\Z)',data,re.S|re.M);assert row
            assert re.search(rb'quest_item\s*=\s*true',row[0])
        mechanic=archive.read('configs/scripts/zaton/zat_a2_stalker_mechanic.ltx');control=archive.read('configs/scripts/zaton/zat_b3_tech_drunk_control.ltx')
        assert hashlib.sha1(mechanic).hexdigest()=='a46374ac627de49eba6f28978a8c7993c0b401b0' and hashlib.sha1(control).hexdigest()=='b6cd8b52a4a69f4ebfe77dd1a4641e55242ed53b'
        assert b'{+zat_b3_tech_see_produce_62 -zat_b3_tech_has_awaken' in mechanic and b'7200' in control and b'+zat_b3_tech_has_awaken' in control
        print('PRIVATE_COP_CUSTODY_LEADS_OK',len(leads)+1,'exact source speaker/section/flag routes, Cardan original shock/sleep transition')
print('PASS: exact stock actor-zero custody, contextual predicates, and original flag routes (source only).')
