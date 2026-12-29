"""Static host admission and private original Vano debt return oracle; no runtime claim."""
from pathlib import Path
import hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
h=read('core/include/oxrmp/script_dialogue_person.hpp')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
q=read('adapters/openxray16/typed_stock_quest.hpp')
a=read('adapters/openxray16/typed_stock_native.inc')
rows=re.findall(r'\{Person::vano,"(jup_a10_vano_back_\d)","(\d)",vano_debt_flag,vano_debt_task,"([^"]+)","([^"]+)",nullptr\}',h)
assert len(rows)==3 and {row[0] for row in rows}=={'jup_a10_vano_back_1','jup_a10_vano_back_2','jup_a10_vano_back_3'}
assert all(row[1]=='1' and row[2]=='jup_a10_vano_give_task' for row in rows)
assert [row[3] for row in rows]==['jup_a10_bandit_out','jup_a10_bandit_take_money','jup_a10_bandit_take_all_money']
assert 'vano_debt_flag[]="jup_a10_vano_give_task_end"' in h and 'vano_debt_task[]="jup_a10_actor_agree_back_vano_duties"' in h
assert 'const auto effect=f.effects.find(rule->phrase);' in g
assert 'registry_start_node(g,"1",true,{},{},{},{},member_gives?"":rule->flag)' in g
assert 'else if(response!=f.effects.end())result.quest=response->second;' in g
assert 'd.phrase==rule->phrase' in q and 'd.give_info==rule->flag' in q and 'root.id==rule->task' in q
assert '!d.reward&&!d.item_payment&&!d.info_action' in q and 'd.passive_roots&&' in q
assert 'flags->count(registry_rule->required)&&!flags->count(registry_rule->flag)' in a
assert '(!registry_rule->other_have||flags->count(registry_rule->other_have))' in a
assert 'const auto* registry_rule=script_dialogue::commit_rule(v->proof.scope.script,d.dialogue);' in a
assert 'gate().finish(receipt,fresh,*after' in a and 'stock_quest::refresh_canonical_journal()' in a
assert 'metadata::exact_info_append(*before_passive_info,*now_info,d.give_info,primary_time,primary_end)' in a
assert 'contact(*guest,after->context,*scope,registry_effect)' in a
assert 'capability=0x4f435052u' in read('core/include/oxrmp/checkpoint_transfer.hpp')
fixture=read('tests/stock_dialogue_graph.cpp')
assert 'debt.begin_topics({report},now)' in fixture and 'debt.choose(report,offer->token,topic,now)' in fixture
assert 'result->quest->phrase=="1"' in fixture and '!debt.choose(report,offer->token,topic,now)' in fixture
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as z:
        def txt(n):return z.read(n).decode('cp1251')
        source=txt('configs/gameplay/dialogs_jupiter.xml')
        task='jup_a10_actor_agree_back_vano_duties';flag='jup_a10_vano_give_task_end'
        profile=txt('configs/gameplay/character_desc_jupiter.xml')
        profile=re.search(r'<specific_character\s+id="jup_a10_stalker_vano".*?</specific_character>',profile,re.S)[0]
        topics=re.findall(r'<actor_dialog>\s*([^<>\s]+)',profile)
        for topic,phrase,required,outcome in rows:
            assert topic in topics
            graph=ET.fromstring(re.search(r'<dialog\s+id="'+topic+r'".*?</dialog>',source,re.S)[0])
            assert [(x.tag,x.text.strip()) for x in graph if x.tag!='phrase_list']==[('has_info',required),('has_info',outcome),('dont_has_info',flag)]
            phrases={n.get('id'):n for n in graph.findall('.//phrase')}
            assert set(phrases)=={'0','1'}
            assert [(v.tag,v.text) for v in phrases['0'] if v.tag!='text']==[('next','1')]
            assert [(v.tag,v.text) for v in phrases[phrase] if v.tag!='text']==[('give_info',flag)]
        name='configs/misc/tm_jupiter.ltx'
        raw=z.read(name);task_text=txt(name)
        m=re.search(r'(?ms)^\['+task+r'\]\s*\n(.*?)(?=^\[|\Z)',task_text)
        fields=dict(re.findall(r'(?m)^\s*(\w+)\s*=\s*(.*?)\s*$',m.group(1)))
        assert fields['condlist_0']=='{+'+flag+'} complete'
        assert set(fields)=={'icon','prior','storyline','title','descr','target','condlist_0'}
        assert 'jup_a10_stalker_vano' in fields['target']
        pin=read('adapters/openxray16/stock_task_party_script.hpp').split('misc\\\\tm_jupiter.ltx",{',1)[1].split('}},UINT64_C(',1)[0]
        assert int(pin.split(',')[0])==len(raw)
        assert bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}',pin))==hashlib.sha1(raw).digest()
print('COP_REGISTRY_VANO_DEBT_SOURCE_OK: three stock turn-in branches, one original NPC flag, no manual reward or gameplay acceptance')
