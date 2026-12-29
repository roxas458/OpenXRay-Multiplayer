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
assert "if(flag_closing_rule(before.graph.id)||!before.registry_source.empty())" in graph
assert "expected_info[member->info]=true" in graph and "fresh.info_reads!=expected_info" in graph
# The inquiry branch loads only its four exact graph IDs and exits before
# the generic conditional-story path. Verify the *same* original contact
# gate still precedes the native stock load for the conditional topic.
inquiry=native.split("if(const auto* inquiry=stock_quest_inquiry::find(name.c_str()))",1)[1].split('if(name=="dm_universal_dialog"',1)[0]
assert 'contact_match->simulation' in inquiry and 'sd::inquiry_roles(*graph)' in inquiry
assert 'continue; // never generic-execute any original inquiry action' in inquiry
generic=native.split('if(contact_match->simulation&&!sd::simulation_skadovsk_topic(*graph))continue;',1)[1]
assert generic.index("sd::flag_closing_rule(graph->id)") < generic.index("CPhraseDialog actual;actual.Load(name)")
assert generic.index("sd::flag_closing_contact(*rule,Level().name().c_str(),profile.c_str(),faction.c_str())") < generic.index("CPhraseDialog actual;actual.Load(name)")
assert "sd::flag_closing_contact(*rule,Level().name().c_str(),profile.c_str(),faction.c_str())" in native, "conditional topic must be bound to the exact original level/profile/community"
owner=graph.split("inline bool flag_closing_contact(",1)[1].split("\n}",1)[0]
assert 'r.level==level' in owner and 'community=="stalker"' in owner and 'flag_closing_profile(r,profile)' in owner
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
cases.update({
    "zat_b7_stalkers_victims_actor_start_dialog": ("zat_b7_stalker_victim_1", "", "zat_b7_stalkers_victims_know_about_raid",
      ["zat_b7_raider_plan"], ["zat_b7_stalkers_victims_know_about_raid","zat_b7_stalkers_raiders_attack_started"], "zat_b7_actor_with_bandits", False),
    "zat_b7_stalker_squad_leader_come_with_me": ("zat_b7_stalker_victim_1", "", "zat_b7_stalker_squad_leader_come_with_me",
      ["jup_b218_pripyat_group_gathering"], ["jup_b218_gather_squad_complete","zat_b7_stalker_squad_leader_come_with_me"], "jup_b218_soldier_agreed", False),
    "zat_a2_stalker_barmen_about_sci_guards": ("zat_a2_stalker_barmen", "", "zat_a2_stalker_barmen_about_sci_guards",
      ["jup_b47_bunker_guards_started"], ["zat_a2_stalker_barmen_about_sci_guards","jup_b47_bunker_guards_done"], "zat_b5_stalker_leader_dead", False),
})
rules=graph.split("flag_closing_rules{{",1)[1].split("}};",1)[0]
rows=re.findall(r'\{([^{}]+)\}',rules)
assert len(rows)==len(cases)
for topic,(profile,alt,give,have,lacks,branch,positive_first) in cases.items():
    level="zaton" if topic.startswith("zat_") else "jupiter"
    others=[x for x in lacks if x!=give]
    expected=[level,topic,profile,alt,give,*have]+([] if len(have)==2 else [""])+[others[0],branch]
    matches=[row for row in rows if re.findall(r'"([^"]*)"',row)==expected]
    assert len(matches)==1, topic
    assert re.findall(r'\b(true|false)\b',matches[0])==[str(positive_first).lower(),str(lacks[0]!=give).lower()]
    for key in [topic,profile,give,*have,*lacks,branch]:
        assert key in graph, key
if args.private_input:
    with zipfile.ZipFile(args.private_input / "configs.zip") as z:
        warning_flag = cases["zat_b7_stalkers_victims_actor_start_dialog"][2]
        infos = ET.fromstring(z.read("configs/gameplay/info_zaton.xml").decode("cp1251"))
        assert len(infos.findall(f"info_portion[@id='{warning_flag}']")) == 1
        for logic in ("zat_b7_stalker_victim","zat_b7_sr_stalkers_raiders_attack"):
            assert "+"+warning_flag in z.read(f"configs/scripts/zaton/{logic}.ltx").decode("cp1251")
        for topic,(profile,alt,give,have,lacks,branch,positive_first) in cases.items():
            level="zaton" if topic.startswith("zat_") else "jupiter"
            xml=ET.fromstring(z.read(f"configs/gameplay/dialogs_{level}.xml").decode("cp1251"))
            profiles=z.read(f"configs/gameplay/character_desc_{level}.xml").decode("cp1251")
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
print("PASS: nine original Jupiter/Zaton flags with exact original complementary NPC closes (source only).")
