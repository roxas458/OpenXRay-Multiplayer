"""Static regression and private-corpus oracle for host-derived vanilla XML quest choices."""
from pathlib import Path
import hashlib, re, sys, zipfile, xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
p=read('adapters/openxray16/stock_registry_xml_pins.hpp')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
q=read('adapters/openxray16/typed_stock_quest.hpp')
a=read('adapters/openxray16/typed_stock_native.inc')
m=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'inline bool registry_source_topic(const Graph& g)' in g
assert 'inline bool registry_source_frame(const Frame& f)' in g
assert 'registry_pure_effect' in q and 'registry_effect_allowed' in q
assert 'registry_xml_installed(xml.m_xml_file_name)' in a
assert 'd.story_info->unlocks.empty()' in q and 'tq::registry_source_effect(*d)' in a
assert 'sd::same(*v->registry_frame,fresh->frame)' in a
assert 'current_story_source(d.give_info)==d.story_info' in a
assert 'registry_identity' in a
assert 'step->quest&&(!tq::registry_effect_allowed(bound.script,*step->quest)' in a
assert 'story->OnReceiveInfo(d.give_info.c_str());' in a
assert 'metadata::exact_info_append(*before_passive_info,*now_info,d.give_info,primary_time,primary_end)' in a
assert 'registry_paid_completion_flags()' in a and 'paid_flags->count(d->give_info)' in a
assert 'stock_dynamic_reward::detail::mounted_current(dep.alias,dep.path,dep.pin)' in a
assert 'paid_completion_flags(std::string_view source)' in p
assert 'gate().finish(receipt,fresh,*after' in a and 'stock_quest::refresh_canonical_journal()' in a
assert 'generic_npc_opening' in g and 'bool generic_npc_opening=false' in m
# Original actor-only closing choices must not require a fictitious NPC line.
terminal=g.split('inline bool registry_terminal_member_effect(',1)[1].split('// Only an actor-initiated',1)[0]
for token in ('registry_source_frame(f)', 'tq::registry_source_effect(effect)', 'speakers->at(node->id)',
              'f.eligible.count(node->id)', 'node->next.empty()', 'node->label==selected', 'tq::same_visit_definition'):
    assert token in terminal, token
assert 'sd::registry_terminal_member_effect(inspected->frame,*step->quest,step->selected)' in a
assert '(step->npc_reply.empty()&&!member_terminal&&!source_reactive&&!source_terminal)' in a
group=q.split('inline bool registry_source_effect(',1)[1].split('inline bool registry_effect_allowed',1)[0]
assert 'd.story_only' not in group and 'story_only(d.kind)' in group
assert 'd.replacement->source.unlocks.empty()' in group and 'addition.source.unlocks.empty()' in group
assert 'd.story_additions[i].flag!=n.more_info[i]' in g and 'd.replacement->flag!=n.disable' in g
assert 'registry_effect&&!registry_pure_effect(d)&&!registry_effect_current()' in a
assert 'registry_expected_info=expected_sequence_info' in a and 'registry_expected_info=expected_removed_info' in a
assert '!positive_paid(addition.flag)' in a and 'paid_flags->count(d->replacement->flag)' in a
assert 'stock_registry_xml::paid_removal_flags(*text)' in a
assert "paid_predicate_flags(source,'-')" in p
# Incomplete sibling effects remain actual original graph mutations;
# only independently proved reachable choices can open/commit.
frame=g.split('inline bool registry_source_frame(',1)[1].split('// A genuine final',1)[0]
assert 'if(effect==f.effects.end())continue;' in frame and 'expected_effects==f.effects.size()' in frame
viable=g.split('static bool viable(',1)[1].split('std::optional<Offer> choices(',1)[0]
assert 'if(n.next.empty())ok=!info_effect(n)||f.effects.count(n.id);' in viable
assert '(!info_effect(*npc)||f.effects.count(npc->id))' in viable
assert 'if(reply&&!equivalent_npc_reply(*reply,*n))return nullptr;' in g
assert 'n&&viable(f,*n,memo)' in g
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as archive:
        rows=re.findall(r'\{"gameplay\\\\(dialogs(?:_\w+)?\.xml)",\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}\}',p)
        assert len(rows)==4
        eligible=0
        actor_terminal=0;single_terminal=0
        paid_flags=set()
        for level in ('zaton','jupiter','pripyat'):
            source=archive.read(f'configs/misc/tm_{level}.ltx').decode('cp1251')
            for section in re.split(r'^\[',source,flags=re.M)[1:]:
                lines=[line.split(';',1)[0].strip() for line in section.splitlines()]
                if not any(re.match(r'^reward_\w+\s*=\s*\S',line) for line in lines):continue
                for line in lines:
                    if line.startswith('condlist_') and 'complete' in line:
                        for predicate in re.findall(r'\{([^}]*)\}',line):
                            paid_flags.update(re.findall(r'\+([A-Za-z0-9_.:\-]+)',predicate))
        assert 'zat_b22_barmen_gave_reward' in paid_flags
        assert 'zat_b38_disappearance_stalkers_find_cop_near_port_krans_give' not in paid_flags
        print(f'Private vanilla LTX oracle: {len(paid_flags)} stock positive paid-completion predicates fenced')
        for fname,size,sha,fnv in rows:
            raw=archive.read('configs/gameplay/'+fname)
            stamp=14695981039346656037
            for b in raw: stamp=((stamp^b)*1099511628211) & ((1<<64)-1)
            assert int(size)==len(raw) and int(fnv,16)==stamp
            assert bytes(int(x,16) for x in sha.split(','))==hashlib.sha1(raw).digest()
            # A structural denominator only, not a claim that the native
            # catalogue, greeting, predicates and task proof will admit each.
            for xml in re.findall(r'<dialog\b[^>]*>.*?</dialog>',raw.decode('cp1251'),re.S):
                if any('<'+tag in xml for tag in ('init_func','script_text','action','precondition','disable_info','goodwill','is_final')):continue
                try: t=ET.fromstring(xml)
                except ET.ParseError: continue
                nodes=t.findall('phrase_list/phrase')
                if not nodes or any(not n.findtext('text') or len(n.findall('give_info'))>1 for n in nodes):continue
                if len({n.get('id') for n in nodes})!=len(nodes): continue
                if not any(n.findall('give_info') for n in nodes):continue
                eligible+=1
                # Only a structural upper bound: source ID parity, unique
                # mapped graph and at least one original terminal member flag.
                if len(nodes)>24:continue
                by_id={node.get('id'):node for node in nodes}
                pending=[('0',True)];visited={};found=False;invalid=False
                while pending:
                    key,member=pending.pop()
                    if key not in by_id or (key in visited and visited[key]!=member):
                        invalid=True;break
                    if key in visited:continue
                    visited[key]=member
                    node=by_id[key]
                    if member and node.find('give_info') is not None and not node.findall('next'):found=True
                    pending.extend((edge.text,not member) for edge in node.findall('next'))
                if found and not invalid and len(visited)==len(nodes):
                    actor_terminal+=1
                    if len(nodes)==1:single_terminal+=1
        assert eligible>30,eligible
        assert actor_terminal>=10 and single_terminal>=1,(actor_terminal,single_terminal)
        print(f'Private vanilla XML oracle: {actor_terminal} terminal member-flag candidates including {single_terminal} single-phrase topics')
        print(f'Private vanilla XML oracle: {eligible} positive spoken flag-only structural candidates (upper bound, not runtime acceptance)')
print('GENERIC_REGISTRY_CAMPAIGN_SOURCE_OK: pinned actual XML, exact owner/ordinal/frame and stock pure-info receipt')
