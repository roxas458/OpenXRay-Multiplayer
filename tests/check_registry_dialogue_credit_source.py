"""Original source-registered dialogue credit with real native wallet receipt."""
from pathlib import Path
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
g=text('stock_dialogue_graph.hpp');q=text('typed_stock_quest.hpp');n=text('typed_stock_native.inc')
assert 'inline bool registry_cash_credit(' in q and 'rule&&!rule->payment&&rule->amount==d.reward->amount' in q
assert 'd.reward->from_contact||d.reward->to_contact' in q
assert 'bool(d.reward)!=original_credit' in g and 'd.reward->action!=n.action' in g
assert '*d.reward->stock_member_first!=parity->at(n.id)' in g and 'money_staged_npc_close(g,n)' in g
assert 'registry_cash_payment' in q and 'registry_counterparty' in q
assert 'f.bags.guest.wallet_settlement' in g and 'tq::verified_supply_bag(f.bags.guest)' in g
assert 'if(relocation)continue; // no delayed task payout' in n
assert 'if(source_derived&&!tq::registry_source_effect(*d))continue;' in n
assert 'sd::same(*v->registry_frame,fresh->frame)' in n
assert 'stock_dialogue_money::review(' in n and 'managed_observed_wallet_available(' in n
assert 'gate().confirm_progress(receipt,fresh,*after' in n and 'managed_observed_wallet_reward(' in n
assert n.index('gate().claim_reward(receipt,fresh,*after')<n.index('managed_observed_wallet_reward(')
assert 'stock_money_helper_action' not in n # no arbitrary callback execution
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text(encoding='utf-8')
assert 'tq::registry_cash_credit(*r4->quest)&&sd::registry_staged_effect(live,*r4->quest)' in fixture
assert '!cash_gate.claim_reward(*cash_take' in fixture and '!native_visit.resume(live,r5' in fixture
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    expected={
        'zat_b14_stalker_at_bar_start':{'dialogs_zaton.zat_b14_bar_transfer_money':1},
        'jup_a10_vano_give_duty':{'dialogs_jupiter.jup_a10_vano_give_money':2},
        'jup_b220_trapper_swamp_bloodsuckers_hunted':{'dialogs_jupiter.jup_b211_kill_bludsuckers_reward':2},
        'jup_b6_scientist_nuclear_physicist_gauss_rifle_docs':{'dialogs_jupiter.jup_b47_gauss_rifle_revard':1}}
    complete={}
    rules=text('stock_dialogue_money_rules.hpp')
    with zipfile.ZipFile(data/'configs.zip') as ar:
        for loc in ('_zaton','_jupiter'):
            source=ar.read(f'configs/gameplay/dialogs{loc}.xml').decode('cp1251')
            raw=re.sub(r'<!--.*?-->','',source,flags=re.S)
            for fragment in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw,re.S):
                xml=ET.fromstring(fragment);topic=xml.get('id')
                if topic not in expected:continue
                actions=xml.findall('phrase_list/phrase/action')
                match=expected[topic]
                for callback,count in match.items():
                    assert sum(row.text==callback for row in actions)==count
                    assert re.search(r'\{"'+re.escape(callback)+r'",\d+,\d+,false,',rules)
                    for node in xml.findall('phrase_list/phrase'):
                        if node.findtext('action')==callback:
                            assert node.findall('give_info') and not node.findall('disable_info')
                complete[topic]=sum(match.values())
    assert set(complete)==set(expected)
    print(f'Private stock XML: {sum(complete.values())} exact credit phrases in {len(complete)} original dialogue graphs; not gameplay acceptance')
print('REGISTRY_DIALOGUE_CREDIT_SOURCE_OK exact original positive helper, shared INFO_DATA receipt and separate guest credit proof')
