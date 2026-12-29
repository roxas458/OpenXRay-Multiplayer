"""One exact finite named script-registry debit and original reactive speech."""
from pathlib import Path
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
q=text('typed_stock_quest.hpp');g=text('stock_dialogue_graph.hpp');n=text('typed_stock_native.inc');cash=text('personal_currency_native.inc')
assert 'inline bool registry_cash_payment(' in q and 'd.dialogue!="jup_a10_stalker_vano_outfit_money_yes"' in q
assert 'd.phrase!="11"||d.give_info!="jup_a10_stalker_vano_get_money"' in q
assert 'rule&&rule->payment&&rule->amount==d.reward->amount' in q
assert 's.script==script_dialogue::Person::vano&&s.story==UINT32_MAX' in q
assert 'f.scope.script!=script_dialogue::Person::vano' in g and 'n.conditions==Strings{"dialogs_jupiter.jup_a10_actor_has_outfit_money"}' in g
assert 'registry_reactive_member(before.graph,*selected)!=reply' in g
assert 'source_warm&&step->resume->reactive' in n
provider=n.split('bool registered_wallet_contact(',1)[1].split('bool poisoned()',1)[0]
for evidence in ('expected.script==script_dialogue::Person::vano','paid_guide&&!stock_route_autosave::paid_wallet_contact(s,*live->object)','!script_read_window(s)',
                 'contact(member,expected.context,s,true)','live->simulation','same_scope(exact,expected)'):
    assert evidence in provider,evidence
assert 'if(contact.story==INVALID_STORY_ID)' in cash and 'registered_wallet_contact(s,contact,member)' in cash
assert 'contact.script!=script_dialogue::Person::none||sim.story_objects().object(stalker->m_story_id,true)!=stalker' in cash
assert 'managed_npc_source(exact,contact,*member->actor)' in cash
assert 'managed_npc_source(exact,contact,*audited->actor)' in cash
assert 'BalanceFields::prepare_pair' in cash and 'audited_npc->stamp==npc_after&&fields->after()' in cash
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text(encoding='utf-8')
assert 'wallets->guest.money==1000&&wallets->counterparty->money==5100' in fixture
assert '!joined.resume(registry,corrupt_hot,*root_step->resume,now)' in fixture
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as ar:
        profile=ar.read('configs/gameplay/character_desc_jupiter.xml').decode('cp1251')
        vano=re.search(r'<specific_character id="jup_a10_stalker_vano"[^>]*>.*?</specific_character>',profile,re.S)[0]
        vano=re.sub(r'<!--.*?-->','',vano,flags=re.S)
        assert re.findall(r'<community>([^<]+)</community>',vano)==['stalker']
        money=re.findall(r'<money\b[^>]*/>',vano);assert len(money)==1
        assert 'infinitive="0"' in money[0] and 'min="10000"' in money[0]
        graph=ET.fromstring(ar.read('configs/gameplay/dialogs_jupiter.xml').decode('cp1251'))
        t=graph.find('dialog[@id="jup_a10_stalker_vano_outfit_money_yes"]')
        nodes={v.get('id'):v for v in t.findall('phrase_list/phrase')}
        assert len(nodes)==9
        told=nodes['0'].findtext('give_info')
        assert [x.text for x in nodes['0'].findall('next')]==['1','2']
        assert nodes['1'].findtext('give_info')==told==nodes['1'].findtext('dont_has_info')==nodes['2'].findtext('has_info')
        assert [x.text for x in nodes['1'].findall('next')]==[x.text for x in nodes['2'].findall('next')]==['11','12','13']
        assert nodes['11'].findtext('action')=='dialogs_jupiter.jup_a10_actor_give_outfit_money'
        assert nodes['11'].findtext('precondition')=='dialogs_jupiter.jup_a10_actor_has_outfit_money'
        assert nodes['11'].findtext('give_info')=='jup_a10_stalker_vano_get_money'
    print('Private original source: named finite wallet, single cold/warm root and original exact payment branch verified')
print('REGISTRY_VANO_PAYMENT_SOURCE_OK exact Vano owner + conserved wallets, no arbitrary registered contact transfer')
