#!/usr/bin/env python3
"""Read-only coverage inventory of a locally supplied original CoP configs.zip.

Counts source shapes, not supported quests or successful gameplay. Never extracts
or publishes retail dialogue text, scripts, IDs, quest data, or asset contents.
"""
from __future__ import annotations
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET
import zipfile

REGIONS = ("shared", "zaton", "jupiter", "pripyat")
TASK_PATH = {r: "configs/misc/" + ("task_manager" if r == "shared" else "tm_" + r) + ".ltx" for r in REGIONS}
DIALOG_PATH = {r: "configs/gameplay/dialogs" + ("" if r == "shared" else "_" + r) + ".xml" for r in REGIONS}
MAX_FILE = 2 * 1024 * 1024
FLAG = re.compile(r"(?<![A-Za-z0-9_])[+-]([A-Za-z_][A-Za-z0-9_]*)")
CALL = re.compile(r"(?<![A-Za-z0-9_])[=!](?:[ \t]*)([A-Za-z_][A-Za-z0-9_]*)")
PLAIN = {"dialog", "phrase_list", "phrase", "text", "next", "is_final",
         "has_info", "dont_has_info", "give_info", "disable_info"}
READ = {"precondition", "script_text"}
EFFECT = {"action", "init_func"}

def task_sections(data: bytes) -> dict[str, dict[str, str]]:
    result: dict[str, dict[str, str]] = {}
    current = None
    for raw in data.decode("cp1251").splitlines():
        line = raw.split(";", 1)[0].strip()
        if not line or line.startswith("#include"):
            continue
        heading = re.fullmatch(r"\[([^\]]+)\](?:\s*:[^\r\n]+)?", line)
        if heading:
            name = heading[1]
            if name in result: raise ValueError("duplicate task section")
            current = result[name] = {}
            continue
        if current is None or "=" not in line:
            raise ValueError("unrecognized task source row")
        key, val = (s.strip() for s in line.split("=", 1))
        if not key or key in current: raise ValueError("duplicate or empty task property")
        current[key] = val
    return result

def task_details(fields: dict[str, str]) -> dict:
    flags, scripts = set(), set()
    for name, val in fields.items():
        flags.update(FLAG.findall(val))
        if name.startswith(("condlist_", "on_")):
            scripts.update(CALL.findall(val))
    return {"flags": flags, "script_predicates": scripts,
            "dynamic_presentation": any(k.endswith("_functor") for k in fields),
            "reward": any(k.startswith("reward_") for k in fields),
            "lifecycle": any(k.startswith("on_") for k in fields),
            "storyline": fields.get("storyline", "").lower() in {"true", "1", "yes", "on"}}

def dialogue_details(node: ET.Element) -> dict:
    tags = {n.tag for n in node.iter()}
    give = {(n.text or "").strip() for n in node.iter("give_info")} - {""}
    disable = {(n.text or "").strip() for n in node.iter("disable_info")} - {""}
    phrases = node.findall("phrase_list/phrase")
    ids = {p.get("id") for p in phrases}
    # Many original topics have script callbacks. Never count them as the
    # metadata-only lane just because a particular reply has one info flag.
    if tags & EFFECT: category = "scripted_effect"
    elif tags & READ: category = "scripted_read"
    elif tags - PLAIN: category = "other"
    elif give or disable: category = "xml_flag_only"
    else: category = "xml_read_only"
    closed = bool(phrases) and None not in ids and len(ids) == len(phrases)
    closed = closed and all((n.text or "").strip() in ids for p in phrases for n in p.findall("next"))
    # Verify a deterministic reachable acyclic graph and consistent
    # speaker alternation, not just a collection of named phrases.
    edges = {p.get("id"): [(n.text or "").strip() for n in p.findall("next")] for p in phrases}
    nodes = {p.get("id"): p for p in phrases}
    colors, parity = {}, {}
    def walk(k, depth):
        if k not in nodes or colors.get(k)==1 or (k in parity and parity[k]!=depth%2):
            return False
        parity[k]=depth%2
        if colors.get(k)==2: return True
        colors[k]=1
        if not all(walk(child,depth+1) for child in edges[k]): return False
        colors[k]=2
        return True
    # CoP graphs are bounded before recursion. A large unknown graph is not
    # a candidate for this deliberately narrow source-only lane.
    acyclic = closed and len(nodes)<=256 and "0" in nodes and walk("0",0) and len(colors)==len(nodes)
    pure_positive = category == "xml_flag_only" and closed and bool(give) and not disable
    pure_positive = pure_positive and all(len(p.findall("give_info")) <= 1 for p in phrases)
    gives_on_graph = [k for k,p in nodes.items() if p.findall("give_info")]
    # Terminal positive flag or one exact closing reply. Native stock
    # conditions, ownership and InfoPortion witnesses are not inferred.
    guarded_shape = pure_positive and acyclic and all(
        not edges[k] or (len(edges[k])==1 and not edges[edges[k][0]] and
        not nodes[edges[k][0]].findall("give_info") and parity[k]==0)
        for k in gives_on_graph)
    return {"category": category, "give": give, "disable": disable,
            "graph_closed": closed, "pure_positive_shape": pure_positive,
            "acyclic_positive_terminal_shape": guarded_shape}

def read_entry(archive: zipfile.ZipFile, name: str, allow_empty: bool=False) -> bytes:
    if archive.namelist().count(name) != 1: raise ValueError("missing or duplicate original file: " + name)
    info = archive.getinfo(name)
    if (not allow_empty and info.file_size < 1) or info.file_size > MAX_FILE: raise ValueError("oversized original metadata file")
    return archive.read(info)

def grant_references(data: bytes):
    # These are config-authored XR effect calls, not arbitrary Lua source.
    # Work in bytes so the original codepage cannot change ASCII action IDs.
    text = b"\n".join(line.split(b";",1)[0] for line in data.splitlines())
    calls = len(re.findall(rb"\b(?:give_task|give_task_to_actor)\s*\(", text))
    literal = {m.decode("ascii") for m in re.findall(
        rb"\b(?:give_task|give_task_to_actor)\s*\(\s*([A-Za-z0-9_]+)\s*\)", text)}
    return calls, literal

def summarize(archive: zipfile.ZipFile) -> dict:
    task_rows, dialogs = {}, {}
    for region in REGIONS:
        task_rows[region] = {k: task_details(v) for k,v in task_sections(read_entry(archive,TASK_PATH[region])).items()}
        xml = read_entry(archive, DIALOG_PATH[region])
        # These stock files use a flat game_dialogs root; never expand
        # custom DTDs/entities supplied by a modified archive.
        if b"<!DOCTYPE" in xml.upper() or b"<!ENTITY" in xml.upper(): raise ValueError("XML DTD forbidden")
        tree = ET.fromstring(xml)
        if tree.tag != "game_dialogs": raise ValueError("unexpected dialogue metadata root")
        rows = tree.findall("dialog")
        if any(not x.get("id") for x in rows) or len({x.get("id") for x in rows}) != len(rows):
            raise ValueError("duplicate or missing dialogue identifier")
        dialogs[region] = [dialogue_details(x) for x in rows]
    all_tasks = [d for region in REGIONS for d in task_rows[region].values()]
    all_dialogs = [d for region in REGIONS for d in dialogs[region]]
    def aggregate(ts, ds):
        pure = set().union(*(d["give"] for d in ds if d["pure_positive_shape"]))
        categories = Counter(d["category"] for d in ds)
        return {
            "task_sections": len(ts),
            "task_sections_with_storyline": sum(t["storyline"] for t in ts),
            "task_sections_with_script_predicates": sum(bool(t["script_predicates"]) for t in ts),
            "task_sections_with_reward_fields": sum(t["reward"] for t in ts),
            "task_sections_with_lifecycle_callbacks": sum(t["lifecycle"] for t in ts),
            "task_sections_with_dynamic_presentation": sum(t["dynamic_presentation"] for t in ts),
            "dialogue_definitions": len(ds),
            "dialogue_categories": dict(sorted(categories.items())),
            "positive_single_flag_graph_shapes": sum(d["pure_positive_shape"] for d in ds),
            "acyclic_positive_terminal_graph_shapes": sum(d["acyclic_positive_terminal_shape"] for d in ds),
            "tasks_referencing_positive_graph_flags": sum(bool(t["flags"] & pure) for t in ts),
            "dialogues_with_unresolved_or_duplicate_graph_nodes": sum(not d["graph_closed"] for d in ds),
        }
    grants=0; grant_files=0; grant_targets=set()
    for name in archive.namelist():
        if not (name.startswith(("configs/scripts/","configs/misc/")) and name.endswith(".ltx")): continue
        count, literal = grant_references(read_entry(archive,name,allow_empty=True))
        if count:
            grant_files+=1; grants+=count; grant_targets.update(literal)
    task_names = set().union(*(set(task_rows[r]) for r in REGIONS))
    return {"scope": "original_local_CoP_metadata_not_runtime_coverage",
            "authored_task_grants": {"files":grant_files,"calls":grants,"distinct_literal_targets":len(grant_targets),
                "targets_with_task_section":len(grant_targets&task_names)},
            "total": aggregate(all_tasks, all_dialogs),
            "regions": {r: aggregate(list(task_rows[r].values()), dialogs[r]) for r in REGIONS}}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--configs", type=Path, required=True, help="Local original configs.zip, not a download")
    args = parser.parse_args()
    with zipfile.ZipFile(args.configs) as archive:
        print(json.dumps(summarize(archive), indent=2, ensure_ascii=True))

if __name__ == "__main__":
    main()
