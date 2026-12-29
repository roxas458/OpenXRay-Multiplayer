#!/usr/bin/env python3
"""Source-only native original two-phrase shared quest turn-in contract."""
import argparse
import pathlib
import re
import zipfile
import xml.etree.ElementTree as ET
p=argparse.ArgumentParser()
p.add_argument('--engine',type=pathlib.Path,required=True)
p.add_argument('--configs',type=pathlib.Path)
p.add_argument('--scripts',type=pathlib.Path)
args=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
rules=(a/'stock_shared_turnin_rules.hpp').read_text()
native=(a/'stock_shared_turnin_native.hpp').read_text()
graph=(a/'stock_dialogue_graph.hpp').read_text()
gate=(a/'typed_stock_quest.hpp').read_text()
runtime=(a/'typed_stock_native.inc').read_text()
for snippet in ('root.Action(actor,npc,t.rule->topic,"0")','t.entered=true','parent(*x,true)','x.item_se->ID_Parent','copies==1&&parents==1','exact_active_root(r.task)','same_prototype(leafs[n])','binding::exact_object','original_passive_pda'):
    assert snippet in native,snippet
for snippet in ('shared_turnin_shape','stock_shared_turnin:', 'f.effects.count(rule->terminal())==1'):
    assert snippet in graph,snippet
for snippet in ('begin_shared_handoff','claim_shared_handoff','items.erase(old)','shared_host_item','same_visit_bags(projected,current,scope)','selected.size()!=rule->item_count()'):
    assert snippet in gate,snippet
for snippet in ('original_request->live','stock_shared_turnin::begin','stock_shared_turnin::observe','canonical_info_rows(*g_actor)!=p.shared_before','gate().claim_shared_handoff','gate().shared_handoff_ready','p.terminal.shared_handoff_current={}','shared_turnin_pending()'):
    assert snippet in runtime,snippet
assert 'shared_turnin_pending()' in (a/'party_rollback_runtime.inc').read_text()
assert 'stock_shared_turnin_native.hpp' in (root/'tools/patch_openxray.py').read_text()
game=args.engine/'src/xrGame'
assert re.search(r'void Action\(const CGameObject\* pSpeaker1, const CGameObject\* pSpeaker2, LPCSTR dialog_id, LPCSTR phrase_id\) const;', (game/'PhraseScript.h').read_text())
# Check the actual declaration and injector boundary rather than only
# verifying that the adapter text references a plausible helper name.
phrase=(game/'PhraseScript.h').read_text()
assert re.search(r'void AddAction\(LPCSTR str\);',phrase)
assert 'INFO_VECTOR m_GiveInfo;' in phrase and 'INFO_VECTOR m_DisableInfo;' in phrase
assert re.search(r'const ACTION_NAME_VECTOR& Actions\(\) const',phrase)
api=(root/'tools/patch_typed_stock_metadata.py').read_text()
for accessor,field in (('OXRMP_GiveInfos','m_GiveInfo'),('OXRMP_DisableInfos','m_DisableInfo')):
    assert f'const auto& {accessor}() const noexcept {{ return {field}; }}' in api
assert 'static const SPhraseDialogData* OXRMP_ExistingShared(const shared_str& key)' in api
assert re.search(r'(?<!explicit )shared_str\(pcstr rhs\)',(args.engine/'src/xrCore/xrstring.h').read_text())
assert 'class CActor : public CEntityAlive' in (game/'Actor.h').read_text()
assert 'class CAI_Stalker : public CCustomMonster' in (game/'ai/stalker/ai_stalker.h').read_text()
assert 'class CCustomMonster : public CEntityAlive' in (game/'CustomMonster.h').read_text()
assert 'class CEntityAlive : public CEntity' in (game/'entity_alive.h').read_text()
assert 'class CEntity : public CPhysicsShellHolder' in (game/'Entity.h').read_text()
assert 'class CPhysicsShellHolder : public CGameObject' in (game/'PhysicsShellHolder.h').read_text()
assert '#include <iterator>' in native and 'std::size(leafs)' in native

transfer=(game/'script_game_object_inventory_owner.cpp').read_text()
fn=transfer.split('void CScriptGameObject::TransferItem(',1)[1].split('u32 CScriptGameObject::Money',1)[0]
assert fn.index('GE_TRADE_SELL')<fn.index('GE_TRADE_BUY')
families=[
('zaton','zat_b22_barmen_about_vampire_actor4','dialogs_zaton.zat_b22_actor_has_proof','dialogs_zaton.zat_b22_transfer_proof','zat_b22_medic_pda','zat_b38_disappearance_stalkers',['zat_b22_barmen_gave_reward']),
('jupiter','jup_b6_scientist_biochemist_anomalous_plant','dialogs_jupiter.actor_has_plant','dialogs_jupiter.actor_relocate_plant','jup_b206_plant','jup_b206_anomalous_grove',['jup_b206_anomalous_grove_done','jup_b6_scientist_biochemist_anomalous_plant_done'])]
if args.configs:
    with zipfile.ZipFile(args.configs) as z:
        for loc,topic,cond,act,item,task,gives in families:
            assert all(k in rules for k in (topic,cond,act,item,task,*gives))
            text=z.read('configs/gameplay/dialogs_'+loc+'.xml').decode('cp1251')
            raw=re.search(r'<dialog id="'+topic+r'">.*?</dialog>',text,re.S)
            assert raw
            node=ET.fromstring(raw[0])
            assert node.findtext('precondition')==cond
            phrases=node.findall('phrase_list/phrase')
            assert [v.get('id') for v in phrases]==['0','1']
            assert phrases[0].findtext('action')==act and phrases[0].findtext('next')=='1'
            assert [v.text for v in phrases[1].findall('give_info')]==gives
            assert phrases[0].find('give_info') is None and phrases[1].find('action') is None
            ltx=z.read('configs/misc/tm_'+loc+'.ltx').decode('cp1251')
            section=re.search(r'^\['+task+r'\][^\n]*\n(.*?)(?=^\[|\Z)',ltx,re.M|re.S)
            assert section and gives[0] in section[1]
            if loc=='zaton': assert '10000' in section[1]
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        for loc,topic,cond,act,item,*_ in families:
            text=z.read('scripts/dialogs_'+loc+'.script').decode('cp1251')
            fn=re.search(r'function '+act.split('.')[1]+r'\([^\n]*\n(.*?)\nend',text,re.S)
            assert fn and 'dialogs.relocate_item_section_from_actor' in fn[1] and item in fn[1]
        helper=z.read('scripts/dialogs.script').decode('cp1251')
        fn=helper.rsplit('function relocate_item_section_from_actor(',1)[1].split('function actor_has_item',1)[0]
        assert 'actor:transfer_item(actor:object(section), npc)' in fn
        assert 'news_manager.relocate_item' in fn
# The additional mandatory original Azot story document package.
for token in ('jup_b217_stalker_tech_main_info','jup_a9_conservation_info','jup_a9_power_info','jup_a9_way_info','jup_a9_way_to_pripyat_tech','jup_b217_stalker_tech_minor_info_done'):
    assert token in rules,token
for token in ('extra_actions','more_actions','shared_turnin_shape(g)','rule->bundle()&&n.id=="2"'):
    assert token in graph,token
for token in ('std::vector<Unit> units','stock_quest_pickup::exact_active_root(r.task)','trace::observe_registered_pair','weight+=x->payload->Weight()','for(const auto& unit:t.units)','complete?Result::delivered:Result::pending'):
    assert token in native,token
metadata=(a/'typed_stock_metadata.hpp').read_text()
assert 'expected_actions.insert(expected_actions.end(),more_actions.begin(),more_actions.end())' in metadata
assert 'n.more_actions' in metadata
assert 'for(const auto& unit:source.units)selected.push_back' in runtime
assert 'for(const auto& item:selected)' in gate
if args.configs:
    with zipfile.ZipFile(args.configs) as z:
        topic='jup_b217_stalker_tech_main_info'
        raw=z.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')
        node=ET.fromstring(re.search(r'<dialog id="'+topic+r'">.*?</dialog>',raw,re.S)[0])
        ph={v.get('id'):v for v in node.findall('phrase_list/phrase')}
        assert set(ph)=={'0','1','2','3'}
        assert [x.text for x in ph['0'].findall('action')]==['dialogs_jupiter.actor_relocate_conservation_info','dialogs_jupiter.actor_relocate_power_info','dialogs_jupiter.actor_relocate_way_info']
        assert all(ph[str(i)].findtext('next')==str(i+1) for i in range(3))
        assert [x.text for x in ph['3'].findall('give_info')]==['jup_b217_stalker_tech_main_info_done','jup_a9_tech_way_info','jup_a9_tech_conservation_info','jup_b217_stalker_tech_minor_info_done']
        ltx=z.read('configs/misc/tm_jupiter.ltx').decode('cp1251')
        task=re.search(r'^\[jup_a9_way_to_pripyat_tech\][^\n]*\n(.*?)(?=^\[|\Z)',ltx,re.M|re.S)
        assert task and 'condlist_0 = {+jup_a9_tech_way_info} complete' in task[1]
        assert 'reward_money' not in task[1] and 'reward_item' not in task[1]
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        original=z.read('scripts/dialogs_jupiter.script').decode('cp1251')
        for item,fn in (('conservation','157'),('power','170'),('way','183')):
            body=re.search(r'function actor_relocate_'+item+r'_info\([^\n]*\n(.*?)\nend',original,re.S)
            assert body and 'dialogs.relocate_item_section_from_actor' in body[1] and 'jup_a9_'+item+'_info' in body[1]
# Exact original terminal-action blackbox hand-in. Both authored
# mutually exclusive NPC alternatives execute the same physical helper;
# the stock timer and original later records dialogue retain ownership.
for token in ('jup_b217_stalker_tech_blackbox','jup_b9_blackbox','jup_b9_heli_1_crash','jup_b9_blackbox_decrypting'):
    assert token in rules,token
for token in ('rule->blackbox()','f.eligible.count("1")!=f.eligible.count("2")','handin->blackbox()?handin->accepts_terminal(n.id):n.id=="0"'):
    assert token in graph,token
for token in ('root.OXRMP_GiveInfos().size()!=1','physical.AddAction(root.Actions().front().c_str())',
              'physical.Action(npc,actor,t.rule->topic,terminal.c_str())','jup_b9_logic.ltx','jup_b217_stalker_tech.ltx'):
    assert token in native,token
assert 'shared&&shared->accepts_terminal(n.id)' in runtime and 'shared->blackbox()&&!roles->at(n.id)' in runtime
assert 'rule->blackbox()?proof.definition.phrase.c_str():"0"' in runtime
assert 'rule->accepts_terminal(d.phrase)' in gate and 'jup_b200_tech_materials_started' in gate
if args.configs:
    import hashlib
    with zipfile.ZipFile(args.configs) as z:
        topic='jup_b217_stalker_tech_blackbox'
        raw=z.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251')
        node=ET.fromstring(re.search(r'<dialog id="'+topic+r'">.*?</dialog>',raw,re.S)[0])
        ph={v.get('id'):v for v in node.findall('phrase_list/phrase')}
        assert set(ph)=={'0','1','2','1121'}
        assert not ph['1121'].findtext('text') and len(list(ph['1121']))==1
        assert [x.text for x in ph['0'].findall('next')]==['1','2']
        assert ph['1'].findtext('has_info')=='jup_b200_tech_materials_started'
        assert ph['2'].findtext('dont_has_info')=='jup_b200_tech_materials_started'
        for key in ('1','2'):
            assert ph[key].findtext('action')=='dialogs_jupiter.give_jup_b9_blackbox'
            assert ph[key].findtext('give_info')=='jup_b9_blackbox_decrypting'
        ltx=z.read('configs/misc/tm_jupiter.ltx').decode('cp1251')
        task=re.search(r'^\[jup_b9_heli_1_crash\][^\n]*\n(.*?)(?=^\[|\Z)',ltx,re.M|re.S)
        assert task and 'condlist_0 = {+jup_b9_blackbox_decrypted} complete' in task[1]
        logic=z.read('configs/scripts/jupiter/jup_b9_logic.ltx')
        assert b'on_info = {+jup_b9_blackbox_decrypting} sr_idle@4' in logic
        assert b'on_game_timer = 10800 | sr_idle@5 %+jup_b9_blackbox_decrypted_time%' in logic
        assert b'on_signal = sound_end | sr_idle@6' in logic
        for path,var in (('jup_b9_logic.ltx','logic'),('jup_b217_stalker_tech.ltx','technician')):
            data=z.read('configs/scripts/jupiter/'+path)
            pin=re.search(r'Pin '+var+r'\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)',native)
            assert pin and int(pin[1])==len(data)
            assert bytes(int(x,16) for x in pin[2].split(','))==hashlib.sha1(data).digest()
            digest=14695981039346656037
            for b in data:digest=((digest^b)*1099511628211)&((1<<64)-1)
            assert digest==int(pin[3],16)
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        original=z.read('scripts/dialogs_jupiter.script').decode('cp1251')
        act=re.search(r'function give_jup_b9_blackbox\([^\n]*\n(.*?)\nend',original,re.S)
        assert act and 'dialogs.relocate_item_section_from_actor' in act[1] and 'jup_b9_blackbox' in act[1]
print('STOCK_SHARED_TURNIN_SOURCE_OK original Lua root action, actual NPC custody, once-only signed shared terminal and stock reward')
# The original main-story "Product 62" documents: exactly one physical
# object, the true original actor0-to-Cardan relocation, then both original
# flags in their spoken order. First flag has NO other vanilla consumers;
# defer both until the shared native custody receipt.
for token in ('zat_b3_stalker_tech_produce_62_end','zat_a23_gauss_rifle_docs','pri_a17_task_find_gauss_rifle',
              'zat_b3_actor_give_documents','zat_a23_produce_62_bring_documentation'):
    assert token in rules,token
for token in ('split_handoff_effect(f,n,effect->second)','r->split_flags()','root->info==gives[0]','reply->info==gives[1]','f.effects.count("0")'):
    assert token in graph,token
assert 'split_handoff&&n.id=="0"' in runtime and 'frame.graph.get("0")->info,{n.info}' in runtime
assert 'needs_story_registration()' in native and 'observe_registered_pair' in native
assert 'physical.Action(actor,npc,t.rule->topic,"0")' in native
assert 'rule->split_flags()&&(!d.have.empty()||!d.lacks.empty())' in gate
if args.configs:
    import hashlib
    with zipfile.ZipFile(args.configs) as z:
        topic='zat_b3_stalker_tech_produce_62_end';first='zat_b3_actor_give_documents';last='zat_a23_produce_62_bring_documentation'
        path='configs/gameplay/dialogs_zaton.xml';xml=z.read(path).decode('cp1251')
        node=ET.fromstring(re.search(r'<dialog id="'+topic+r'">.*?</dialog>',xml,re.S)[0])
        ph={v.get('id'):v for v in node.findall('phrase_list/phrase')}
        assert set(ph)=={'0','1'}
        assert node.findtext('precondition')=='dialogs_zaton.if_actor_has_zat_a23_gauss_rifle_docs'
        assert [x.text for x in node.findall('dont_has_info')]==[first] and not node.findall('has_info')
        assert [x.text for x in ph['0'].findall('give_info')]==[first]
        assert [x.text for x in ph['0'].findall('action')]==['dialogs_zaton.give_zat_a23_gauss_rifle_docs']
        assert [x.text for x in ph['0'].findall('next')]==['1']
        assert [x.text for x in ph['1'].findall('give_info')]==[last] and not ph['1'].findall('action') and not ph['1'].findall('next')
        profile=z.read('configs/gameplay/character_desc_zaton.xml').decode('cp1251')
        cardan=ET.fromstring(re.search(r'<specific_character id="zat_a2_stalker_mechanic"[^>]*>.*?</specific_character>',profile,re.S)[0])
        assert cardan.findtext('community')=='stalker' and topic in [x.text for x in cardan.findall('actor_dialog')]
        pda=z.read('configs/misc/quest_items.ltx').decode('cp1251')
        docs=re.search(r'^\[zat_a23_gauss_rifle_docs\]:device_pda[^\n]*\n(.*?)(?=^\[|\Z)',pda,re.M|re.S)
        assert docs
        assert all(re.search(r'\b'+k+r'\s*=\s*'+v+r'\b',docs[1]) for k,v in (('quest_item','true'),('can_trade','false'),('story_id','zat_a23_gauss_rifle_docs')))
        task=z.read('configs/misc/tm_pripyat.ltx').decode('cp1251')
        active=re.search(r'^\[pri_a17_task_find_gauss_rifle\][^\n]*\n(.*?)(?=^\[|\Z)',task,re.M|re.S)
        assert active and 'storyline = true' in active[1] and '+pri_a23_dialog_about_gauss_labx8_end' in active[1]
        logic=z.read('configs/scripts/zaton/zat_b3_quests.ltx')
        assert b'{+zat_a23_produce_62_bring_documentation -zat_a23_stalker_tech_can_make_battery} sr_idle@time_to_learn' in logic
        assert b'on_game_timer = 7200 | sr_idle@task %+zat_a23_stalker_tech_can_make_battery%' in logic
        pin=re.search(r'Pin cardan_logic\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)',native)
        assert pin and int(pin[1])==len(logic) and bytes(int(x,16) for x in pin[2].split(','))==hashlib.sha1(logic).digest()
        digest=14695981039346656037
        for b in logic:digest=((digest^b)*1099511628211)&((1<<64)-1)
        assert digest==int(pin[3],16)
        # No other original config consumes the actor-side duplicate latch.
        # It is safe to postpone just this flag across the physical transfer.
        usage=[(f,z.read(f).count(first.encode())) for f in z.namelist() if f.endswith(('.xml','.ltx')) and first.encode() in z.read(f)]
        assert usage==[(path,2)],usage
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        raw=z.read('scripts/dialogs_zaton.script')
        for name,lo,hi in (('if_actor_has_zat_a23_gauss_rifle_docs',44465,44614),('give_zat_a23_gauss_rifle_docs',44103,44282)):
            leaf=re.search(rb'^function '+name.encode()+rb'\(first_speaker, second_speaker\)(.*?)^end\r\n',raw,re.S|re.M)
            assert leaf and leaf.span()==(lo,hi)
            assert b'zat_a23_gauss_rifle_docs' in leaf[1]
        assert re.search(rb'return first_speaker:object\("zat_a23_gauss_rifle_docs"\) ~= nil',raw[44465:44614])
        assert re.search(rb'dialogs\.relocate_item_section_from_actor\(first_speaker, second_speaker, "zat_a23_gauss_rifle_docs"\)',raw[44103:44282])
        assert all(b'zat_b3_actor_give_documents' not in z.read(f) for f in z.namelist() if f.endswith('.script'))
print('CARDAN_GAUSS_DOCUMENTS_SOURCE_OK original physical quest PDA, one ordered two-flag receipt, original timer remains authoritative')

# Both original Beard artifact hand-in routes, one member-side flag and
# one ordered three-flag NPC response. Exact physical artifact and one of
# the TWO mutually exclusive active native task roots, not an ordinary sale.
sale='zat_a2_linker_b14_quest_sell_artefact'
done='zat_a2_linker_b14_quest_done'
flag='zat_b14_give_item_linker'
for token in (sale,done,flag,'af_quest_b14_twisted','member_receipt()','twisted()',
              'dialogs_zaton.actor_has_artefact','dialogs_zaton.zat_b14_transfer_artefact'):
    assert token in rules,token
for token in ('rule.twisted()','xray::make_clsid("SCRPTART")','dynamic_cast<CArtefact*>(&obj)',
              'dynamic_cast<CSE_ALifeItemArtefact*>(&entity)','managed_artifact_stock::entity_matches(*art,*server)',
              'ground_native::cop_medusa::ordinary(obj.ID(),&obj)','!art->CanBeActivated()',
              'bool(task)==bool(alternate)','zat_b14_learn_about_strange_occurrence_by_stalkers',
              'stock_campaign_custody::detail::quest_artefacts','r.twisted()?"bind_artefact.bind":"bind_physic_object.init"',
              'if(t.rule->split_flags()||t.rule->member_receipt())','physical.Action(actor,npc,t.rule->topic,"0")'):
    assert token in native,token
for token in ('r->member_receipt()?"1":r->terminal()', 'root->info==gives.front()',
              'root->more_info.empty()&&!info_effect(*reply)',
              'handin->member_receipt()&&parity->at(id)&&pure_closing_replies(f.graph,*n)'):
    assert token in graph,token
assert 'rule->twisted()&&(!d.have.empty()||!d.lacks.empty())' in gate
assert 'shared->member_receipt()&&roles->at(n.id)&&sd::pure_closing_replies(frame.graph,n)' in runtime
assert 'const auto selected=stock_dynamic_reward::select(*paid,*view)' in runtime
assert 'personal_currency::native::managed_observed_wallet_available' in runtime
# Direct pinned C++ API and exact stock factory/binder identity.
assert 'IC CPhysicsShellHolder& object() const' in (game/'inventory_item.h').read_text()
assert 'class CArtefact : public CHudItemObject' in (game/'Artefact.h').read_text()
assert 'IC bool CanBeActivated()' in (game/'Artefact.h').read_text()
assert 'class CSE_ALifeItemArtefact : public CSE_ALifeItem' in (args.engine/'src/xrServerEntities/xrServer_Objects_ALife_Items.h').read_text()
assert 'ADD(CElectricBall, CSE_ALifeItemArtefact, make_clsid("SCRPTART"), "artefact_s");' in (args.engine/'src/xrServerEntities/object_factory_register.cpp').read_text()
if args.configs:
    import hashlib
    with zipfile.ZipFile(args.configs) as z:
        dialog=z.read('configs/gameplay/dialogs_zaton.xml').decode('cp1251')
        profile=z.read('configs/gameplay/character_desc_zaton.xml').decode('cp1251')
        beard=ET.fromstring(re.search(r'<specific_character id="zat_a2_stalker_barmen"[^>]*>.*?</specific_character>',profile,re.S)[0])
        assert beard.findtext('community')=='stalker'
        assert {sale,done}<=set(x.text for x in beard.findall('actor_dialog'))
        for topic,member,have,lacks,gives in (
            (sale,True,['zat_a2_linker_b14_quest_strange_item_told'],['zat_b14_quest_sell_artefact'],[flag]),
            (done,False,['zat_b14_take_item','zat_b14_recon_place'],['zat_a2_linker_b14_quest_strange_item_done'],
                [flag,'zat_a2_linker_b14_quest_strange_item_done','zat_a2_linker_b14_quest_strange_item_lost_artefact'])):
            node=ET.fromstring(re.search(r'<dialog id="'+topic+r'">.*?</dialog>',dialog,re.S)[0])
            assert [x.text for x in node.findall('precondition')]==['dialogs_zaton.actor_has_artefact']
            assert [x.text for x in node.findall('has_info')]==have and [x.text for x in node.findall('dont_has_info')]==lacks
            ph={x.get('id'):x for x in node.findall('phrase_list/phrase')}
            assert set(ph)=={'0','1'} and [x.text for x in ph['0'].findall('next')]==['1'] and not ph['1'].findall('next')
            assert [x.text for x in ph['0'].findall('action')]==['dialogs_zaton.zat_b14_transfer_artefact'] and not ph['1'].findall('action')
            assert [x.text for x in ph['0' if member else '1'].findall('give_info')]==gives
            assert not ph['1' if member else '0'].findall('give_info')
            assert all(p.findtext('text')==topic+'_'+i and not p.findall('precondition') for i,p in ph.items())
        artifact=z.read('configs/misc/artefacts.ltx')
        resource=(a/'stock_campaign_custody_native.hpp').read_text()
        pin=re.search(r'Pin quest_artefacts\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)',resource)
        assert pin and int(pin[1])==len(artifact) and bytes(int(x,16) for x in pin[2].split(','))==hashlib.sha1(artifact).digest()
        text=artifact.decode('cp1251')
        special=re.search(r'^\[af_quest_b14_twisted\]:af_base[^\n]*\n(.*?)(?=^\[|\Z)',text,re.M|re.S)
        base=re.search(r'^\[af_base\]:identity_immunities[^\n]*\n(.*?)(?=^\[|\Z)',text,re.M|re.S)
        assert special and base
        assert all(re.search(r'\b'+k+r'\s*=\s*'+v+r'\b',special[1]) for k,v in (('quest_item','true'),('can_trade','false'),('class','SCRPTART')))
        assert re.search(r'\bscript_binding\s*=\s*bind_artefact\.bind\b',base[1])
        task_text=z.read('configs/misc/tm_zaton.ltx').decode('cp1251')
        for task in ('zat_b14_learn_about_strange_occurrence','zat_b14_learn_about_strange_occurrence_by_stalkers'):
            section=re.search(r'^\['+task+r'\][^\n]*\n(.*?)(?=^\[|\Z)',task_text,re.M|re.S)
            assert section and 'condlist_0 = {+'+flag+'} complete' in section[1]
            assert 'reward_money = 3000' in section[1] and 'reward_item' not in section[1]
if args.scripts:
    with zipfile.ZipFile(args.scripts) as z:
        source=z.read('scripts/dialogs_zaton.script')
        for name,lo,hi in (('actor_has_artefact',8745,8871),('zat_b14_transfer_artefact',8441,8743)):
            leaf=re.search(rb'^function '+name.encode()+rb'\(first_speaker, second_speaker\)(.*?)^end\r\n',source,re.S|re.M)
            assert leaf and leaf.span()==(lo,hi)
        assert b'return first_speaker:object("af_quest_b14_twisted") ~= nil' in source[8745:8871]
        assert b'dialogs.relocate_item_section_from_actor(first_speaker, second_speaker, "af_quest_b14_twisted")' in source[8441:8743]
print('BEARD_TWISTED_CUSTODY_SOURCE_OK two original hand-ins, exact scripted artifact and unique active stock paid root')
