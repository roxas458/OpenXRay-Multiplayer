"""Private structural oracle + source witnesses for original registry terminal close."""
from pathlib import Path
import collections
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
g=text('stock_dialogue_graph.hpp');native=text('typed_stock_native.inc');quest=text('typed_stock_quest.hpp')
topic=g.split('inline bool registry_source_topic(',1)[1].split('using InfoFlags=',1)[0]
assert 'const bool original_close=n.next.empty()&&n.action=="dialogs.break_dialog"' in topic
assert '(!n.action.empty()&&!original_close&&!original_credit&&!shared_handoff)' in topic
assert 'const bool shared_handoff=handin&&shared_turnin_shape(g)' in topic
assert 'handin->blackbox()?handin->accepts_terminal(n.id):n.id=="0"' in topic
frame=g.split('inline bool registry_source_frame(',1)[1].split('// Only exact already-displayed',1)[0]
for evidence in ('expected_closes==f.passive_closes.size()', 'passive->second!=parity->at(n.id)',
                 'bool(d.close_member_first)!=original_close', '*d.close_member_first!=parity->at(n.id)'):
    assert evidence in frame,evidence
assert '(d.close_member_first&&d.kind==Kind::story_disable)' in quest
assert 'if(close_pair)continue;' in native
pinned=native.split('Status execute_passive_close(',1)[1].split('Status execute(Inspection*',1)[0]
for evidence in ('registry_task_sources_installed()', 'registry_xml_installed(original.registry_source)',
                 'sd::same(original,fresh->frame)', 'target->script,target->registry_identity',
                 'live->registry_identity!=target->registry_identity', 'stock_close_pair',
                 'same_scope(exact,original.scope)', 'canonical_info_rows(*story)==info',
                 'story_markers()==markers'):
    assert evidence in pinned,evidence
assert 'step->passive_close&&!source_close' in native
assert 'const auto after_first=close_owners();' in native
assert 'c->object,s.actor,s.native_owner,visit_identity(s),c->script,c->registry_identity' in native
assert 'tq::registry_source_effect(member_close.effects.at("0"))' in (root/'tests/stock_dialogue_graph.cpp').read_text()
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    world=set(re.findall(r'"((?:dialogs|dialogs_[a-z]+)\.[a-z_0-9]+)"',
                       text('stock_alife_condition_rules.hpp')+text('stock_story_life_rules.hpp')))
    world.update(f'dialogs.{neg}level_{name}' for neg in ('','not_') for name in ('zaton','jupiter','pripyat'))
    world.update(('dialogs.is_surge_running','dialogs.is_surge_not_running'))
    counts=collections.Counter()
    with zipfile.ZipFile(data/'configs.zip') as ar:
        for loc in ('','_zaton','_jupiter','_pripyat'):
            raw=re.sub(r'<!--.*?-->','',ar.read(f'configs/gameplay/dialogs{loc}.xml').decode('cp1251'),flags=re.S)
            for fragment in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw,re.S):
                xml=ET.fromstring(fragment)
                if any(next(xml.iter(t),None) is not None for t in ('init_func','script_text','goodwill')) or xml.findall('action') or any(c.text not in world for c in xml.iter('precondition')):continue
                nodes=xml.findall('phrase_list/phrase')
                if not nodes or len(nodes)>24 or any(not e.findtext('text') or len(e.findall('give_info'))>8 or len(e.findall('disable_info'))>1 for e in nodes):continue
                byid={p.get("id"):p for p in nodes}
                if len(byid)!=len(nodes):continue
                seen={};active=set();kinds=set()
                def visit(key,member):
                    if key not in byid or key in active or (key in seen and seen[key]!=member):return False
                    if key in seen:return True
                    seen[key]=member;n=byid[key]
                    gifts=n.findall('give_info');disable=n.findall('disable_info');edges=n.findall('next')
                    action=n.findall('action');close=[a.text for a in action]==['dialogs.break_dialog'] and not edges
                    if (action and not close) or (n.find('is_final') is not None and not close):return False
                    if close:
                        if disable and not gifts:return False
                        kinds.add('member' if member else 'npc')
                        kinds.add('info' if gifts else 'passive')
                    if (gifts or disable) and edges:
                        if member:
                            opts=[byid.get(e.text) for e in edges]
                            if any(o is None or any(o.find(i) is not None for i in ('has_info','dont_has_info','precondition','give_info','disable_info','action','is_final')) for o in opts):return False
                            if len({tuple(e.text for e in o.findall('next')) for o in opts})!=1 or (opts[0].findall('next') and disable):return False
                        elif disable or not gifts or n.findall('precondition'):return False
                    active.add(key);ok=all(visit(e.text,not member) for e in edges);active.remove(key);return ok
                if visit('0',True) and len(seen)==len(nodes) and kinds:
                    counts.update(kinds);counts['topics']+=1
    assert counts['topics']>=20 and counts['info']>=10 and counts['passive']>=1,counts
    print(f"Private stock: {counts['topics']} terminal-close structural topic candidates ({counts['info']} carry an original give, {counts['passive']} passive exits, overlapping), not gameplay acceptance")
print('REGISTRY_CLOSE_CAMPAIGN_SOURCE_OK original terminal helper, mounted graph, exact two live owners and ordered postconditions')
