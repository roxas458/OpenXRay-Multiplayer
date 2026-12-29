#!/usr/bin/env python3
"""Source/asset acceptance of the spoken Pripyat questions graph, no engine build."""
import argparse, itertools, re, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--private-input',type=Path);args=ap.parse_args()
root=Path(__file__).resolve().parents[1];src=root/'adapters/openxray16';rules=(src/'stock_kovalsky_dialogue_rules.hpp').read_text()
topic='pri_a17_military_base_commander_actor_questions_dialog';heli='pri_a17_kovalski_know_about_heli'
route={n:re.findall(r'"(\d+)"',children) for n,children in re.findall(r'\{"(\d+)",\{([^{}]*)\}\}',rules)}
assert len(route)==41 and topic in rules and heli in rules
graph=(src/'stock_dialogue_graph.hpp').read_text();native=(src/'typed_stock_native.inc').read_text()
metadata=(src/'typed_stock_metadata.hpp').read_text()
assert 'const auto* inquiry=stock_quest_inquiry::find(dialog)' in metadata
assert 'count>(inquiry?inquiry->nodes:stock_kovalsky::node_limit(dialog))' in metadata
# Only the four exact original inquiry IDs obtain their own graph bound;
# the separate 41-node Kovalsky policy must remain unchanged.
assert 'if(stock_quest_inquiry::find(g.id))return inquiry_roles(g)' in graph
assert 'g.nodes.size()>stock_kovalsky::node_limit(g.id)' in graph
assert 'pri_a17_military_base_commander_actor_questions_dialog' not in (src/'stock_quest_inquiry.hpp').read_text()

assert all(x in graph for x in ('!kovalsky_shape(g)','g.id==stock_kovalsky::topic&&parity.at(n.id)==guest','if(f.graph.id==stock_kovalsky::topic)return kovalsky_viable','pass<memo.size()','return memo.at(id);','effect->second.kind!=tq::Kind::story'))
assert all(x in native for x in ('graph->id==stock_kovalsky::topic','std::strcmp(Level().name().c_str(),"pripyat")','stock_kovalsky::profile','CPhraseDialog actual;actual.Load(name);','heli->second','derive_info(frame.graph.id,n.id'))
assert all(x in (root/'tests/stock_dialogue_graph.cpp').read_text() for x in ('s.resume(colonel,after,*answer->resume,now)','s.choose(colonel,once,"1411",now)','CHECK(id.id!="14")'))
# Expected alternating speakers must hold even when a backedge is traversed.
sides={'0':True};todo=['0']
while todo:
    n=todo.pop()
    for x in route[n]:
        assert x in route
        if x not in sides:sides[x]=not sides[n];todo.append(x)
        else:assert sides[x]!=sides[n]
assert len(sides)==41 and sides['1411']
for present,out,dead,guide in itertools.product((False,True),repeat=4):
    live=set(route)
    for vertex,allow in [('14',not present),('11121',out and dead),('11122',not out),('11123',out and not dead),('12111',not guide),('12112',guide)]:
        if not allow:live.remove(vertex)
    reachable=set()
    for _ in route:
        for actor,edges in route.items():
            if not sides[actor] or actor not in live or (present and actor=='1411'):continue
            allowed=[x for x in edges if x in live]
            if not edges:reachable.add(actor);continue
            assert len(allowed)==1
            if reachable.intersection(route[allowed[0]]):reachable.add(actor)
    assert '0' in reachable and ('1411' in reachable)==(not present) and ('14' in live)==(not present)
    assert {x for x in route['1'] if x in reachable}==set(route['1'])-({'14'} if present else set())
# Validate the actual data rather than vendoring commercial game XML.
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        tree=ET.fromstring(archive.read('configs/gameplay/dialogs_pripyat.xml').decode('cp1251'))
        q=tree.find(f'dialog[@id="{topic}"]');assert q is not None
        assert [(x.tag,x.text) for x in q if x.tag!='phrase_list']==[('dont_has_info','pri_a17_colonel_question_unavailable'),('dont_has_info','pri_b305_fifth_cam_end')]
        nodes=q.findall('phrase_list/phrase')
        assert len(nodes)==len(route) and {n.get('id'):[x.text for x in n.findall('next')] for n in nodes}==route
        extras={
            '1411':[('give_info',heli)],'14':[('dont_has_info',heli)],'11121':[('precondition','dialogs_pripyat.pri_a17_sokolov_is_not_at_base')],
            '12111':[('dont_has_info','jup_b43_stalker_assistant_met')],'12112':[('has_info','jup_b43_stalker_assistant_met')],
            '11122':[('dont_has_info','pri_a15_sokolov_out')],'11123':[('dont_has_info','pas_b400_sokolov_dead'),('has_info','pri_a15_sokolov_out')]}
        for n in nodes:
            assert n.findtext('text')==topic+'_'+n.get('id') and [(x.tag,x.text) for x in n if x.tag not in ('text','next')]==extras.get(n.get('id'),[])
        source=archive.read('configs/gameplay/character_desc_pripyat.xml').decode('cp1251')
        profile=ET.fromstring(re.search(r'<specific_character id="pri_a17_military_colonel_kovalski"[^>]*>.*?</specific_character>',source,re.S)[0])
        assert profile.findtext('community')=='army' and topic in [x.text for x in profile.findall('actor_dialog')]
print('PASS: original Kovalsky questions, bounded return loops, one shared helicopter report and 16 original branch combinations (source only).')
