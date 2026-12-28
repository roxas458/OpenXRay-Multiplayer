#!/usr/bin/env python3
"""Check bounded original plot flags with complementary native NPC answers."""
import argparse
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile

ap = argparse.ArgumentParser()
ap.add_argument("--private-input", type=Path)
args = ap.parse_args()
root = Path(__file__).resolve().parents[1]
graph = (root / "adapters/openxray16/stock_dialogue_graph.hpp").read_text()
native = (root / "adapters/openxray16/typed_stock_native.inc").read_text()
assert "inline bool flag_closing_replies(" in graph, "stock task dialogue rejects original flag-dependent terminal NPC branches"
assert "inline bool flag_closing_frame(" in graph
shape = graph.split("inline bool flag_closing_replies(", 1)[1].split("\n}", 1)[0]
for guard in ('g.nodes.size()!=3', '!g.caption.empty()', 'g.priority', '!g.conditions.empty()',
              '!g.topic_action.empty()', 'g.have!=have', 'g.lacks!=lacks', 'n.id!="0"',
              'n.info!=r->give', 'n.next!=std::vector<std::string>{"1","2"}',
              'reply->text!=g.id+"_"+id', 'info_effect(*reply)', '!reply->action.empty()',
              '!reply->next.empty()', '!reply->conditions.empty()', 'reply->finalizer',
              'reply->have!=', 'reply->lacks!='):
    assert guard in shape, guard
assert "count_closing_replies(g,n)||flag_closing_replies(g,n)" in graph
assert "!flag_closing_frame(f)" in graph
for guard in ("!f.scope.managed", "f.resumed_gives", "f.info_reads.size()", "f.eligible!=",
              "effect->second.kind==tq::Kind::story", "stageable(effect->second)"):
    assert guard in graph.split("inline bool flag_closing_frame(", 1)[1].split("\n}", 1)[0], guard
assert "if(flag_closing_rule(before.graph.id))" in graph
assert "expected_info[member->info]=true" in graph and "fresh.info_reads!=expected_info" in graph
assert native.index("sd::flag_closing_rule(graph->id)") < native.index("CPhraseDialog actual;actual.Load(name)")
assert "sd::flag_closing_profile(*rule,profile.c_str())" in native
assert "execute(&terminal,ticket,witness,*receipt,exclusive,read_actor)" in native
cases = {
    "jup_a6_stalker_barmen_pripyat_group": ("jup_a6_stalker_barmen", "", "jup_a6_stalker_barmen_pripyat_group_told",
      ["jup_b218_pripyat_group_gathering"], ["jup_a6_stalker_barmen_pripyat_group_told","jup_b218_gather_squad_complete"], "jup_a6_freedom_leader_pripyat_group_known", True),
    "jup_a6_stalker_medik_pripyat_group": ("jup_a6_stalker_medik", "", "jup_a6_stalker_medik_pripyat_group_told",
      ["jup_b218_pripyat_group_gathering"], ["jup_a6_stalker_medik_pripyat_group_told","jup_b218_gather_squad_complete"], "jup_b218_stalker_agreed", False),
    "jup_b217_stalker_tech_about_sci_guards": ("jup_b217_stalker_tech", "", "jup_b217_stalker_tech_about_sci_guards",
      ["jup_b47_bunker_guards_started"], ["jup_b217_stalker_tech_about_sci_guards","jup_b47_bunker_guards_done"], "jup_a6_duty_work_with_sci", False),
    "jup_b217_stalker_tech_about_sci_helpers": ("jup_b217_stalker_tech", "", "jup_b217_stalker_tech_about_sci_helpers",
      ["jup_b6_employ_stalker"], ["jup_b217_stalker_tech_about_sci_helpers","jup_b6_employed_stalker"], "jup_a6_duty_work_with_sci", False),
    "jup_a10_stalker_vano_about_stolen_items": ("jup_a10_stalker_vano", "", "jup_a10_stalker_vano_about_stolen_items",
      ["jup_b202_actor_items_stolen"], ["jup_a10_stalker_vano_about_stolen_items","jup_b202_actor_find_snag"], "jup_a10_vano_give_task_end", False),
    "jup_a12_stalker_prisoner_come_with_me": ("jup_a12_stalker_prisoner", "jup_b6_stalker_prisoner", "jup_a12_stalker_prisoner_come_with_me",
      ["jup_a12_stalkers_on_base","jup_b218_pripyat_group_gathering"], ["jup_b218_gather_squad_complete","jup_a12_stalker_prisoner_come_with_me"], "jup_b6_prisoner_employed", False),
}
for topic,(profile,alt,give,have,lacks,branch,positive_first) in cases.items():
    for key in [topic,profile,give,*have,*lacks,branch]:
        assert key in graph, key
if args.private_input:
    with zipfile.ZipFile(args.private_input / "configs.zip") as z:
        xml = ET.fromstring(z.read("configs/gameplay/dialogs_jupiter.xml").decode("cp1251"))
        profiles = z.read("configs/gameplay/character_desc_jupiter.xml").decode("cp1251")
        for topic,(profile,alt,give,have,lacks,branch,positive_first) in cases.items():
            shape = xml.find(f"dialog[@id='{topic}']")
            assert shape.attrib == {"id":topic}
            assert {x.tag for x in shape} == {"phrase_list","has_info","dont_has_info"}
            assert [x.text for x in shape.findall("has_info")] == have
            assert [x.text for x in shape.findall("dont_has_info")] == lacks
            nodes = {p.get("id"):p for p in shape.findall("phrase_list/phrase")}
            assert set(nodes) == {"0","1","2"}
            assert [e.text for e in nodes["0"].findall("next")] == ["1","2"]
            assert [e.text for e in nodes["0"].findall("give_info")] == [give]
            assert [x.tag for x in nodes["0"]] == ["text","give_info","next","next"]
            for id,node in nodes.items():
                assert node.findtext("text") == f"{topic}_{id}"
                if id == "0": continue
                tag = "has_info" if (id=="1")==positive_first else "dont_has_info"
                assert [x.tag for x in node] == ["text",tag] and node.findtext(tag)==branch
            attached = {re.search('id="([^"]+)"',p).group(1) for p in
                        re.findall(r'<specific_character [\s\S]*?</specific_character>',profiles)
                        if f"<actor_dialog>{topic}</actor_dialog>" in p and "<community>stalker</community>" in p}
            assert attached==({profile,alt} if alt else {profile})
print("PASS: six real Jupiter flags with exact original complementary NPC closes (source only).")
