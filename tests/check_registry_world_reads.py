"""Registry dialogue witness contract. Optional private original corpus; no retail content is copied."""
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET
import zipfile

root = Path(__file__).resolve().parents[1]
src = root / 'adapters/openxray16'
def source(name):
    return (src / name).read_text(encoding='utf-8')
g = source('stock_dialogue_graph.hpp')
native = source('typed_stock_native.inc')
world = source('stock_registry_world_reads.hpp')
topic = g.split('inline bool registry_source_topic(',1)[1].split('using InfoFlags=',1)[0]
frame = g.split('inline bool registry_source_frame(',1)[1].split('// Only an actor-initiated',1)[0]
assert 'registry_condition_name(g,phrase,callback)' in topic and 'pure_closing_replies(g,n)' in topic
assert 'if(shared_world_condition_name(callback)||actor_wallet_condition_name(callback))' in g
for needle in ('reviewed_rows==f.reviewed.size()', 'row->second.size()!=callbacks.size()', 'conditions("",f.graph.conditions)',
               'conditions(n.id,n.conditions)', '*have&&*lacks&&*pass', 'stock_registry_world::matches', 'tq::registry_source_effect(d)'):
    assert needle in frame, needle
for needle in ('stock_level_condition::review(', 'stock_surge_condition::review(', 'stock_alife_condition::review(',
               'stock_story_life_condition::review(', 'sd::same(*v->registry_frame,fresh->frame)'):
    assert needle in native, needle
assert 'stock_alife_condition::evaluate' in world and 'stock_story_life_condition::decide' in world
assert "'stock_registry_world_reads.hpp'" in (root/'tools/patch_openxray.py').read_text()
if '--private-input' in sys.argv:
    data = Path(sys.argv[sys.argv.index('--private-input')+1])
    world_names = set(re.findall(r'"((?:dialogs|dialogs_[a-z]+)\.[a-z_0-9]+)"',
                         source('stock_alife_condition_rules.hpp')+source('stock_story_life_rules.hpp')))
    world_names.update(f'dialogs.{neg}level_{name}' for neg in ('','not_') for name in ('zaton','jupiter','pripyat'))
    world_names.update(('dialogs.is_surge_running','dialogs.is_surge_not_running'))
    candidates = {}
    with zipfile.ZipFile(data/'configs.zip') as archive:
        for region in ('','_zaton','_jupiter','_pripyat'):
            raw = archive.read(f'configs/gameplay/dialogs{region}.xml').decode('cp1251')
            raw = re.sub(r'<!--.*?-->','',raw,flags=re.S)
            for fragment in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw,re.S):
                xml = ET.fromstring(fragment)
                pre = [e.text for e in xml.iter('precondition')]
                if not pre or not all(c in world_names for c in pre): continue
                if any(next(xml.iter(tag),None) is not None for tag in ('init_func','script_text','action','disable_info','goodwill','is_final')): continue
                nodes = xml.findall('phrase_list/phrase')
                if not nodes or len(nodes)>24 or any(not n.findtext('text') or len(n.findall('give_info'))>1 for n in nodes): continue
                if any(n.findall('give_info') for n in nodes): candidates[xml.get('id')] = pre
    assert candidates.get('jup_b6_scientist_nuclear_physicist_jupiter_products')==['dialogs_jupiter.jup_b47_actor_can_take_task']
    assert candidates.get('pri_a15_sokolov_about_journey')==['dialogs.level_pripyat']
    assert len(candidates)==10,candidates.keys()
    print(f'{len(candidates)} structural dialogue candidates with canonical world predicates, not played quests')
print('REGISTRY_WORLD_READS_SOURCE_OK')
