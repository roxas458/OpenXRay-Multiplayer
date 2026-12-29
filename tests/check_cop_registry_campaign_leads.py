"""Registry dialogue lead gates. --private-input compares the production admission rules to stock CoP."""
from pathlib import Path
import hashlib, re, sys, zipfile
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
def read(n):
    return (root / n).read_text(encoding="utf-8")
table = read("core/include/oxrmp/script_dialogue_person.hpp")
graph = read("adapters/openxray16/stock_dialogue_graph.hpp")
native = read("adapters/openxray16/typed_stock_native.inc")
fixture = read("tests/stock_dialogue_graph.cpp")
targets = {
    # original task title/description suffix and unmodified marker for each new objective
    "jup_a10_stalker_vano_need_outfit": ("jupiter", "jup_a10_stalker_vano", "jup_b218_stalker_bring_money", "nil"),
    "zat_b22_barmen_about_vampire_actor1": ("zaton", "zat_a2_stalker_barmen", "zat_b38_disappearance_stalkers_find_cop_near_port_krans", "zat_b22_port_krans"),
    "zat_b22_barmen_about_vampire_actor3": ("zaton", "zat_a2_stalker_barmen", "zat_b22_find_proof", "zat_b22_stalker_medic"),
}
rows = {}
def string(x):
    return None if x == "nullptr" else x.strip('"')
for line in table.splitlines():
    m = re.fullmatch(r'\s*\{Person::(beard|vano),"([^"]+)","1",([^{}]+)\},', line)
    if not m or m[2] not in targets:
        continue
    flag, task, required, other_have, other_lack, *before = [string(x) for x in m[3].split(",")]
    have = [x for x in (required, other_have) if x]
    lacks = [x for x in before if x] + [flag] + ([other_lack] if other_lack else [])
    assert m[2] not in rows
    rows[m[2]] = (flag, task, have, lacks)
assert rows.keys() == targets.keys(), (rows.keys(), targets.keys())
assert 'if(rule->before_lack)lacks.emplace_back(rule->before_lack);' in graph
assert 'if(rule->before_lack2)lacks.emplace_back(rule->before_lack2);' in graph
assert graph.index('lacks.emplace_back(rule->flag);') < graph.index('if(rule->other_lack)lacks.emplace_back(rule->other_lack);')
assert 'f.eligible!=std::set<std::string>{"0","1"}' in graph
assert 'reads_all(f.graph.have,true)&&reads_all(f.graph.lacks,false)' in graph
for predicate in ('before_lack', 'before_lack2', 'other_lack'):
    assert f'(!registry_rule->{predicate}||!flags->count(registry_rule->{predicate}))' in native
assert 'flags->count(registry_rule->required)&&!flags->count(registry_rule->flag)' in native
assert '(!registry_rule->other_have||flags->count(registry_rule->other_have))' in native
assert 'result->quest->give_info==rule.flag' in fixture and 'wrong.info_reads.erase(rule.required)' in fixture
assert 'wrong.info_reads[rule.flag]=true' in fixture and 'wrong.effects.at("1").passive_roots->front().id="unrelated"' in fixture
assert 'capability=0x4f435051u' in read("core/include/oxrmp/checkpoint_transfer.hpp")
assert '"OXRMP-REMOTE-MEMBER-OCPQ-v1"' in read("core/src/remote_member_auth.cpp")
if '--private-input' in sys.argv:
    data = Path(sys.argv[sys.argv.index('--private-input') + 1])
    with zipfile.ZipFile(data / 'configs.zip') as archive:
        def load(n):
            return archive.read(n).decode('cp1251')
        for topic, (flag, task, have, lacks) in rows.items():
            level, person, display, marker = targets[topic]
            prof = load(f'configs/gameplay/character_desc_{level}.xml')
            profile = re.search(r'<specific_character\s+id="' + person + r'".*?</specific_character>', prof, re.S)[0]
            assert topic in re.findall(r'<actor_dialog>\s*([^<>\s]+)', profile)
            xml = load(f'configs/gameplay/dialogs_{level}.xml')
            dialog = ET.fromstring(re.search(r'<dialog\s+id="' + topic + r'".*?</dialog>', xml, re.S)[0])
            assert [(x.tag, (x.text or '').strip()) for x in dialog if x.tag != 'phrase_list'] == (
                [('has_info', x) for x in have] + [('dont_has_info', x) for x in lacks])
            nodes = {p.get('id'): p for p in dialog.findall('phrase_list/phrase')}
            assert set(nodes) == {'0', '1'}
            assert [(x.tag, x.text) for x in nodes['0']] == [('text', topic + '_0'), ('next', '1')]
            assert [(x.tag, x.text) for x in nodes['1']] == [('text', topic + '_1'), ('give_info', flag)]
            src = f'configs/misc/tm_{level}.ltx'
            text = load(src)
            sect = re.search(r'(?ms)^\[' + task + r'\][^\n]*\n(.*?)(?=^\[|\Z)', text)[1]
            fields = dict(re.findall(r'(?m)^\s*(\w+)\s*=\s*(.*?)\s*$', sect))
            def authored(key, value):
                matches = re.findall(r'\{\+' + flag + r'\}\s*([^,\s]+)', fields[key])
                assert matches == [value], (topic, key, matches)
            authored('title', display + '_name')
            authored('descr', display + '_text')
            authored('target', marker)
            # Indexed CoP routes must be genuinely empty; the other two IDs
            # use the existing audited stock symbolic mode rather than host
            # code registering synthetic InfoPortions or tasks.
            matches = []
            for name in archive.namelist():
                if name.startswith('configs/gameplay/info') and name.endswith('.xml'):
                    matches.extend(re.findall(r'<info_portion\s+id="' + flag + r'"\s*(?:/>|>.*?</info_portion>)', load(name), re.S))
            if topic.endswith('vampire_actor1'):
                assert len(matches) == 1
                item = ET.fromstring(matches[0])
                assert len(item) == 0 and not (item.text or '').strip()
            else:
                assert not matches
                assert 'if(!symbolic_info_mode())return {};' in native
            # Original source defines a journal stage, not a claim that the quest was won or paid.
            assert all(flag not in val for key, val in fields.items() if key.startswith(('condlist', 'on_')))
            raw = archive.read(src)
            pin = read('adapters/openxray16/stock_task_party_script.hpp').split('misc\\\\tm_' + level + '.ltx",{', 1)[1].split('}},UINT64_C(', 1)[0]
            assert int(pin.split(',')[0]) == len(raw)
            assert bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}', pin)) == hashlib.sha1(raw).digest()
print('COP_REGISTRY_CAMPAIGN_LEADS_SOURCE_OK: three earned stock objectives; no fabricated reward/completion')
