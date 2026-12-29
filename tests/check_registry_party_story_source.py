"""Original registered contact reports and recruitment after actual host receipt."""
from pathlib import Path
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
g=text('stock_dialogue_graph.hpp');native=text('typed_stock_native.inc')
z=text('stock_zulus_counter_native.hpp');f=text('stock_faction_dialogue_native.hpp')
assert 'g.id==stock_zulus_counter::topic&&count_closing_replies(g,*entry)' in g
assert 'stock_faction_dialogue::allows(*rule,g.id,phrase,true)' in g
for proof in ('stock_zulus_count:"+expected_npc+":"','zulus_count&&*zulus_count!=count',
              'stock_relation:"+callback+":npc="+expected_npc+":canonical="',
              'held.first->second!=value','stock_faction_dialogue::evaluate(*rule,value)==read.passed'):
    assert proof in g,proof
assert 'registry_reactive_member(g,n)||verified_closing_replies(g,n)' in g
assert 'before.registry_source!=fresh.registry_source' in g
assert '!before.registry_source.empty()&&!registry_staged_effect(before,effect->second)' in g
assert 'before.reviewed!=fresh.reviewed' in g
assert 'flag_closing_rule(before.graph.id)||!before.registry_source.empty()' in g
assert '++next_; // this accepted terminal presentation' in g
assert 'const bool source_terminal=source_giver&&step->resume->terminal' in native
assert 'step->resume->terminal&&!source_terminal' in native
assert 'step->npc_reply.empty()&&!member_terminal&&!source_reactive&&!source_terminal' in native
assert native.index('const auto outcome=execute(&terminal,ticket,witness,*receipt,exclusive,read_actor);')<native.index('visit.finish_terminal(inspected->frame')
assert 'g_actor==&actor&&actor.ID()==0' in z and 'std::string_view(Level().name().c_str())=="jupiter"' in z
assert 'g_actor!=&actor||actor.ID()!=0' in f and 'std::string_view(Level().name().c_str())!="jupiter"' in f
fixture=(root/'tests/stock_dialogue_graph.cpp').read_text(encoding='utf-8')
assert 'CHECK(!joined.finish_terminal(named,same,*speech->resume))' in fixture
assert 'CHECK(!named.finish_terminal(registry,registry_after,*named_choice->resume))' in fixture
assert 'mixed_relation.reviewed["3"][0].shape' in fixture
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    block=g.split('flag_closing_rules{{',1)[1].split('}};',1)[0]
    rows=[]
    for row in re.findall(r'\{([^{}]+)\}',block):
        fields=re.findall(r'"([^"]*)"',row)
        polarity=re.findall(r'\b(true|false)\b',row)
        assert len(fields)==9 and len(polarity)==2
        rows.append((fields[0],fields[1],fields[4],fields[8],polarity[0]))
    assert len(rows)==9,rows
    with zipfile.ZipFile(data/'configs.zip') as ar:
        regions={}
        for loc in ('zaton','jupiter'):
            xml=ET.fromstring(ar.read(f'configs/gameplay/dialogs_{loc}.xml').decode('cp1251'))
            regions[loc]={topic.get('id'):topic for topic in xml.findall('dialog')}
        for loc,topic,flag,branch,positive in rows:
            dialog=regions[loc][topic];nodes={node.get('id'):node for node in dialog.findall('phrase_list/phrase')}
            assert set(nodes)=={'0','1','2'} and nodes['0'].findtext('give_info')==flag
            assert [v.text for v in nodes['0'].findall('next')]==['1','2']
            assert nodes['1'].findtext('has_info' if positive=='true' else 'dont_has_info')==branch
            assert nodes['2'].findtext('dont_has_info' if positive=='true' else 'has_info')==branch
            assert all(not nodes[id].findall('action') and not nodes[id].findall('give_info') and not nodes[id].findall('next') for id in ('1','2'))
        zulus=regions['jupiter']['jup_b15_zulus_group_fighters']
        assert len(zulus.findall('phrase_list/phrase'))==3
        assert {n.text for n in zulus.iter('precondition')}=={'dialogs_jupiter.jup_b218_counter_not_3','dialogs_jupiter.jup_b218_counter_equal_3'}
        for side in ('duty','freedom'):
            graph=regions['jupiter'][f'jup_a6_{side}_leader_b4_monolith_squad_dialog']
            conditions=list(graph.iter('precondition'));assert len(conditions)==4
            assert not list(graph.iter('action')) # no arbitrary Lua mutation
        print('Private stock: 9 conditional reports + 1 exact Zulus count + 2 original faction recruitment graphs, not travel or runtime acceptance')
print('REGISTRY_PARTY_STORY_SOURCE_OK same canonical flags/count/relation after accepted original receipt, no speculative terminal reply')
