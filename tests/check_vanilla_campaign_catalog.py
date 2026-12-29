"""Source inventory regression. No game, compilation, or retail text output."""
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
import audit_vanilla_campaign as c

tasks=c.task_sections("""
[one]
title = {+ready} ready_name, default_name
condlist_0 = {+ready} complete
[two]
condlist_0 = {=actor_in_zone(zone_a)} complete ; comment
on_complete = %+done%
reward_money = 100
""".encode("cp1251"))
assert len(tasks)==2
assert c.task_details(tasks["one"])["flags"]=={"ready"}
assert not c.task_details(tasks["one"])["script_predicates"]
assert c.task_details(tasks["two"])["script_predicates"]=={"actor_in_zone"}
assert c.task_details(tasks["two"])["flags"]=={"done"}
assert c.task_details(tasks["two"])["reward"] and c.task_details(tasks["two"])["lifecycle"]
dialog=ET.fromstring("""
<dialog id="sample">
<dont_has_info>ready</dont_has_info>
<phrase_list><phrase id="0"><text>name_0</text><next>1</next></phrase>
<phrase id="1"><text>name_1</text><give_info>ready</give_info></phrase></phrase_list>
</dialog>""")
details=c.dialogue_details(dialog)
assert details["category"]=="xml_flag_only" and details["give"]=={"ready"} and details["graph_closed"] and details["acyclic_positive_terminal_shape"]
dialog.find("phrase_list/phrase").append(ET.fromstring("<precondition>script.test</precondition>"))
assert c.dialogue_details(dialog)["category"]=="scripted_read"
dialog.find("phrase_list/phrase").append(ET.fromstring("<action>script.reward</action>"))
assert c.dialogue_details(dialog)["category"]=="scripted_effect"
dialog.find("phrase_list/phrase/next").text="missing"
assert not c.dialogue_details(dialog)["graph_closed"]
try:
    c.task_sections(b"[dup]\nkey=x\nkey=y\n")
    raise AssertionError("duplicate key accepted")
except ValueError: pass
print("VANILLA_CAMPAIGN_CATALOG_SOURCE_OK pure flag/stock callback classification, references and malformed graph")
# Count actual config task-grant occurrences and literal targets; commented
# out requests do not create extra apparent coverage.
calls, literal=c.grant_references(b"on_info = {+ready} %=give_task(quest_one)%\n; %=give_task(ignored)%\non_signal = x %=give_task(quest_two)%")
assert calls==2 and literal=={"quest_one","quest_two"}
