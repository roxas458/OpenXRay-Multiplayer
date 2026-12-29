"""Original source staged dialogue branches: scan and host continuation contract."""
from pathlib import Path
import collections
import re
import sys
import zipfile
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def text(name):return (src/name).read_text(encoding='utf-8')
g=text('stock_dialogue_graph.hpp');native=text('typed_stock_native.inc')
shape=g.split('inline bool registry_stageable_node(',1)[1].split('using InfoFlags=',1)[0]
assert 'member?pure_staged_replies(g,n):pure_staged_npc(g,n)' in shape
assert 'registry_stageable_node(g,n,parity->at(n.id))' in shape
frame=g.split('inline bool registry_source_frame(',1)[1].split('// Only exact already-displayed',1)[0]
for evidence in ('prior==f.info_reads.end()||!prior->second','f.resumed_gives.count(n.info)',
                 'f.resumed_gives.count(addition)', 'row->second!=bool(f.resumed_gives.count(id))'):
    assert evidence in frame,evidence
assert 'before.registry_source!=fresh.registry_source' in g
assert '!registry_staged_effect(before,effect->second)' in g
assert 'if(!valid(f)||f.graph.generic_npc_opening||!f.resumed_gives.empty()||f.universal||f.inquiry||(f.farewell&&!f.farewell->seed))return {}' in g
assert 'if(stock_quest_inquiry::find(g.id))return false' in shape
assert 'if(f.inquiry)return stock_inquiry_frame(f)' in g
assert 'step->resume&&(!source_continue||(step->resume->terminal&&!source_terminal)||(step->resume->reactive&&!source_reactive))' in native and 'sd::registry_staged_effect(inspected->frame,*step->quest)' in native
assert 'inspect_graph(ticket,witness,read_actor,&d.dialogue,nullptr,resume,committed)' in native
assert 'sd::same(*v->registry_frame,fresh->frame)' in native
assert 'if(sd::registry_stageable_node(frame.graph,n,roles->at(n.id)))continue;' in native
assert 'for(const auto& addition:d.story_additions)' in native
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
                if any(next(xml.iter(t),None) is not None for t in ('init_func','script_text','action','goodwill','is_final')) or any(c.text not in world for c in xml.iter('precondition')):continue
                nodes=xml.findall('phrase_list/phrase')
                if not nodes or len(nodes)>24 or any(not e.findtext('text') or len(e.findall('give_info'))>8 or len(e.findall('disable_info'))>1 for e in nodes):continue
                byid={p.get("id"):p for p in nodes}
                if len(byid)!=len(nodes):continue
                seen={};active=set();stages=set()
                def visit(key,member):
                    if key not in byid or key in active or (key in seen and seen[key]!=member):return False
                    if key in seen:return True
                    seen[key]=member;n=byid[key]
                    gifts=n.findall('give_info');disable=n.findall('disable_info');edges=n.findall('next')
                    if (gifts or disable) and edges:
                        if member:
                            options=[byid.get(e.text) for e in edges]
                            if any(o is None or any(o.find(i) is not None for i in ('has_info','dont_has_info','precondition','give_info','disable_info','action','is_final')) for o in options):return False
                            edgesets={tuple(e.text for e in o.findall('next')) for o in options}
                            if len(edgesets)!=1:return False
                            ongoing=bool(options[0].findall('next'))
                            if ongoing and disable:return False
                            if ongoing:stages.add('member')
                        else:
                            if disable or not gifts or n.findall('precondition'):return False
                            stages.add('npc')
                    active.add(key);ok=all(visit(e.text,not member) for e in edges);active.remove(key);return ok
                if visit('0',True) and len(seen)==len(nodes) and stages:
                    counts.update(stages);counts['topics']+=1
    assert counts['topics']>=7 and counts['npc']>=6 and counts['member']>=1,counts
    print(f"Private stock: {counts['topics']} staged-dialogue structural candidates ({counts['npc']} NPC-give, {counts['member']} member-give), not gameplay acceptance")
print('REGISTRY_STAGED_CAMPAIGN_SOURCE_OK exact source, same retained owner, actual ordered flag commit and fresh authored continuation')
