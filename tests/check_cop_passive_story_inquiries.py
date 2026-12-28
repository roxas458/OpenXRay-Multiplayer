#!/usr/bin/env python3
"""Check bounded original quest conversations; optional private XML is never copied."""
import argparse
from pathlib import Path
import xml.etree.ElementTree as ET
import zipfile

ap = argparse.ArgumentParser()
ap.add_argument("--private-input", type=Path)
args = ap.parse_args()
root = Path(__file__).resolve().parents[1]
graph = (root / "adapters/openxray16/stock_dialogue_graph.hpp").read_text()
native = (root / "adapters/openxray16/typed_stock_native.inc").read_text()
assert "inline bool passive_story_inquiry(" in graph, "spoken, effect-free quest inquiries have no managed admission"
fn = graph.split("inline bool passive_story_inquiry(",1)[1].split("\n}",1)[0]
for guard in ("!f.scope.managed", "g.have.empty()", "!g.conditions.empty()", "!g.topic_action.empty()",
              "!f.effects.empty()", "!f.passive_closes.empty()", "!f.resumed_gives.empty()",
              "f.info_reads!=expected", "n.text!=g.id", "n.finalizer", "info_effect(n)",
              "!n.action.empty()", "!n.conditions.empty()", "!n.have.empty()", "!n.lacks.empty()",
              "!f.eligible.count(n.id)", "speaker->second&&n.next.size()>1"):
    assert guard in fn, guard
assert native.index("if(unsupported||!sd::valid(frame)") < native.index("sd::passive_story_inquiry(frame,*roles)")
assert native.index("append_passive(passive_hubs)") < native.index("append_passive(story_inquiries)")
assert "(!other_topics&&!topic)" in native
assert "if(!step->quest)return" in native
if args.private_input:
    examples = {
        "jupiter": ("jup_b16_nuclear_physicist_oasis_legend", "jup_a10_vano_back_4",
                    "jup_a10_vano_back_5", "jup_a6_stalker_medik_b4_monolith_squad_dialog",
                    "jup_b217_stalker_tech_b4_monolith_squad_dialog", "jup_b6_scientist_biochemist_aproach",
                    "jup_b6_scientist_medic_aproach"),
        "pripyat": ("pri_a16_colonel_a21_about_sentry_dialog",),
    }
    with zipfile.ZipFile(args.private_input / "configs.zip") as z:
        for level, topics in examples.items():
            xml = ET.fromstring(z.read(f"configs/gameplay/dialogs_{level}.xml").decode("cp1251"))
            for key in topics:
                topic = xml.find(f"dialog[@id='{key}']")
                assert topic is not None and topic.find("has_info") is not None
                assert {child.tag for child in topic} <= {"phrase_list", "has_info", "dont_has_info", "caption"}
                nodes = {p.get("id"): p for p in topic.findall("phrase_list/phrase")}
                seen = {}
                def inspect(node_id, member):
                    if node_id in seen:
                        assert seen[node_id] == member
                        return
                    seen[node_id] = member
                    node = nodes[node_id]
                    assert node.findtext("text") == f"{key}_{node_id}"
                    assert {x.tag for x in node} <= {"text","next"}
                    children = [e.text for e in node.findall("next")]
                    assert not member or len(children) <= 1
                    for n in children:
                        inspect(n, not member)
                inspect("0", True)
                assert set(seen) == set(nodes)
print("PASS: verified story-only inquiry admission, original flags, no effects or quest displacement (source only).")
