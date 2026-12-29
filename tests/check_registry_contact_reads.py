"""Existing exact stock contact predicates must be admitted by the registered campaign route."""
from pathlib import Path
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
g=text('stock_dialogue_graph.hpp');native=text('typed_stock_native.inc')
lane=g.split('inline bool registry_condition_name(',1)[1].split('using InfoFlags=',1)[0]
for evidence in ('campaign_custody_shape(g)', 'recruitment_topic_shape(g)', 'stock_party_recruitment::allowed(callback,g.id,phrase)',
                 'sokolov_evacuation_shape(g)', 'stock_campaign_custody::find(callback,g.id,phrase)','!allowed(n.id,n.conditions)'):
    assert evidence in lane,evidence
reads=g.split('struct RegistryContactReads {',1)[1].split('inline bool registry_source_frame(',1)[0]
for evidence in ('f.bags.guest.wallet_settlement','tq::verified_supply_bag','tq::verified_money_at_least',
                 'f.bags.host.items.begin()', 'stock_registry_world::object_id(raw)','id==f.scope.npc||id==f.scope.actor',
                 'prior.first->second!=native', 'stock_party_recruitment::available', 'original_sokolov_evacuation_note:',
                 'std::to_string(f.scope.npc)','stock_campaign_custody::find(callback,f.graph.id,phrase)'):
    assert evidence in reads,evidence
assert 'contact.matches(f,id,callbacks[i],read)' in g
assert 'stock_campaign_custody::find(callback,stock_topic,stock_phrase)' in native
assert 'r.callback==callback&&r.topic==topic&&r.node==phrase' in text('stock_campaign_custody_rules.hpp')
for provider in ('stock_campaign_custody::review', 'stock_party_recruitment::review','stock_sokolov_note::absent','stock_actor_wallet_condition::review'):
    assert provider in native
assert 'sd::same(*v->registry_frame,fresh->frame)' in native
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    expected={
        'zat_b57_barmen_about_bloodsucker_lair_dialog':{'dialogs_zaton.actor_has_gas','dialogs_zaton.actor_has_not_gas'},
        'zat_b3_tech_buddies_apologies_both':{'dialogs_zaton.zat_b44_actor_has_not_pda_global'},
        'zat_b3_stalker_mechanic_ufo_memory_repair':{'dialogs_jupiter.jup_b10_actor_has_ufo_memory'},
        'zat_b3_stalker_mechanic_b207_about_dealer_pda':{'dialogs_jupiter.if_actor_has_jup_b9_blackbox'},
        'jup_a6_stalker_medik_jup_b217_pda_sell':{'dialogs_jupiter.jup_b207_actor_has_dealers_pda'},
        'jup_a6_stalker_barmen_jup_b217_pda_sell':{'dialogs_jupiter.jup_b207_actor_has_dealers_pda'},
        'jup_b217_stalker_tech_jup_b207_pda_sell':{'dialogs_jupiter.jup_b207_actor_has_dealers_pda'},
        'jup_a6_stalker_barmen_about_halfartefact_jup_b1':{'dialogs_jupiter.if_actor_has_jup_b1_art'},
        'zat_a2_stalker_barmen_b30_about_halfart_jup_b1':{'dialogs_jupiter.if_actor_has_jup_b1_art'},
        'jup_b6_scientist_tech_b33_about_snags_container':{'dialogs_zaton.zat_b33_aractor_has_habar'},
        'jup_b217_stalker_tech_b33_open_package_dialog':{'dialogs_zaton.zat_b33_aractor_has_habar'},
        'pri_a15_sokolov_evacuation_point' :{'dialogs_jupiter.pri_a15_sokolov_actor_has_not_note'},
        'jup_a10_stalker_vano_pripyat_group':{'dialog_manager.precondition_is_phrase_disabled'},
        'jup_b4_monolith_squad_leader_pripyat_group':{'dialog_manager.precondition_is_phrase_disabled'},
    }
    found={}
    with zipfile.ZipFile(data/'configs.zip') as ar:
        for region in ('zaton','jupiter','pripyat'):
            raw=ar.read(f'configs/gameplay/dialogs_{region}.xml').decode('cp1251')
            raw=re.sub(r'<!--.*?-->','',raw,flags=re.S)
            for fragment in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw,re.S):
                xml=ET.fromstring(fragment);identity=xml.get('id')
                if identity not in expected:continue
                assert identity not in found
                assert {n.text for n in xml.iter('precondition')}==expected[identity]
                assert next(xml.iter('give_info'),None) is not None
                assert not any(n.findall('action') for n in xml.findall('phrase_list/phrase'))
                actions=xml.findall('action')
                if identity=='jup_b4_monolith_squad_leader_pripyat_group':
                    assert [a.text for a in actions]==['dialog_manager.action_disable_phrase']
                else: assert not actions
                found[identity]=True
        assert set(found)==set(expected)
    print(f'{len(found)} exact private stock contact topics reconnected to source-derived native dialogue; not campaign playtest')
print('REGISTRY_CONTACT_READS_SOURCE_OK original custody, recruitment, no-note and finite personal wallet conditions')
