"""Private structural oracle for exact original source ordered story changes."""
from pathlib import Path
import collections
import re
import sys
import zipfile
import xml.etree.ElementTree as ET

root=Path(__file__).resolve().parents[1]
src=root/'adapters/openxray16'
def read(name):return (src/name).read_text(encoding='utf-8')
g=read('stock_dialogue_graph.hpp')
q=read('typed_stock_quest.hpp')
n=read('typed_stock_native.inc')
p=read('stock_registry_xml_pins.hpp')
assert 'return registry_source_effect(d);' in q
assert 'registry_source_effect(d)' in g and 'd.kind!=kind' in g
assert 'd.story_additions[i].flag!=n.more_info[i]' in g
assert 'if(effect==f.effects.end())continue;' in g.split('inline bool registry_source_frame(',1)[1].split('// A genuine final',1)[0]
assert 'registry_effect&&!registry_pure_effect(d)&&!registry_effect_current()' in n
assert 'registry_expected_info=expected_sequence_info' in n and 'registry_expected_info=expected_removed_info' in n
assert "paid_predicate_flags(source,'-')" in p
assert '!positive_paid(addition.flag)' in n and 'paid_flags->count(d->replacement->flag)' in n
assert 'matched=matched&&append(addition.flag)' in n and 'matched&&expected==*actual' in n
assert 'stock_task_grant::arm_guest_removal(claim,removed->first,removed->second)' in n
assert 'if(paid)return false;paid=flag' in n and 'registry_cash_group' in n and 'candidate.rule&&dynamic_selected.rule' in n
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    world=set(re.findall(r'"((?:dialogs|dialogs_[a-z]+)\.[a-z_0-9]+)"',read('stock_alife_condition_rules.hpp')+read('stock_story_life_rules.hpp')))
    world.update(f'dialogs.{neg}level_{name}' for neg in ('','not_') for name in ('zaton','jupiter','pripyat'))
    world.update(('dialogs.is_surge_running','dialogs.is_surge_not_running'))
    counts=collections.Counter();paid=set();paid_groups=0
    with zipfile.ZipFile(data/'configs.zip') as ar:
        for loc in ('zaton','jupiter','pripyat'):
            raw=ar.read(f'configs/misc/tm_{loc}.ltx').decode('cp1251')
            for section in re.split(r'^\[',raw,flags=re.M)[1:]:
                lines=[line.split(';',1)[0].strip() for line in section.splitlines()]
                if not any(re.match(r'^reward_\w+\s*=\s*\S',line) for line in lines):continue
                for line in lines:
                    if line.startswith('condlist_') and 'complete' in line:
                        for predicate in re.findall(r'\{([^}]*)\}',line):
                            paid.update(re.findall(r'[+-]([A-Za-z0-9_.:\-]+)',predicate))
        for region in ('','_zaton','_jupiter','_pripyat'):
            raw=ar.read(f'configs/gameplay/dialogs{region}.xml').decode('cp1251')
            raw=re.sub(r'<!--.*?-->','',raw,flags=re.S)
            for fragment in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw,re.S):
                xml=ET.fromstring(fragment)
                if any(next(xml.iter(t),None) is not None for t in ('init_func','script_text','action','goodwill','is_final')) or any(c.text not in world for c in xml.iter('precondition')):continue
                nodes=xml.findall('phrase_list/phrase')
                if not nodes or len(nodes)>24 or any(not e.findtext('text') or len(e.findall('give_info'))>8 or len(e.findall('disable_info'))>1 for e in nodes):continue
                byid={p.get("id"):p for p in nodes}
                if len(byid)!=len(nodes):continue
                seen={};active=set();kinds=set();written=set()
                def visit(key,member):
                    if key not in byid or key in active or (key in seen and seen[key]!=member):return False
                    if key in seen:return True
                    seen[key]=member
                    node=byid[key]
                    gifts=node.findall('give_info');disable=node.findall('disable_info');edges=node.findall('next')
                    if len(gifts)>1 or disable:kinds.add(('replace' if gifts else 'disable') if disable else 'sequence')
                    written.update(e.text for e in gifts+disable)
                    if (gifts or disable) and edges:
                        if not member:return False
                        for edge in edges:
                            other=byid.get(edge.text)
                            if other is None or any(other.find(i) is not None for i in ('next','has_info','dont_has_info','precondition','give_info','disable_info','action','is_final')):return False
                    active.add(key);ok=all(visit(edge.text,not member) for edge in edges);active.remove(key)
                    return ok
                if not visit('0',True) or len(seen)!=len(nodes) or not kinds:continue
                counts.update(kinds);counts['topics']+=1
                paid_groups+=bool(written&paid)
    assert counts['topics']>=20 and counts['sequence']>=15 and counts['replace']>=4,counts
    print(f"Private XML: {counts['topics']} additional terminal group topic shapes; {counts['sequence']} have ordered give lists, {counts['replace']} have a real replacement, {paid_groups} intersect paid predicates")
print('REGISTRY_GROUP_CAMPAIGN_SOURCE_OK exact original order, removal and unchanged root receipt; no runtime claim')
