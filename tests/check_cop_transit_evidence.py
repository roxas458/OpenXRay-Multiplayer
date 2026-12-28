"""Optional local check of the user's unpacked CoP configs (never copied).
Run with a private configs.zip, not needed by the mod, build, or public CI.
"""
import argparse
import re
from zipfile import ZipFile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("configs", help="private CoP configs.zip containing configs/...")
args = parser.parse_args()

def sections(source):
    table, current = {}, None
    for line in source.splitlines():
        line = line.partition(";")[0].strip()
        match = re.fullmatch(r"\[([^]]+)\](?::.*)?", line)
        if match:
            current = table.setdefault(match[1], {})
        elif current is not None and "=" in line:
            key, value = line.split("=", 1)
            current[key.strip()] = value.strip()
    return table

with ZipFile(args.configs) as archive:
    def source(name):
        members = [i for i in archive.infolist() if i.filename == "configs/" + name]
        assert len(members) == 1 and 0 < members[0].file_size <= 1024 * 1024, name
        return sections(archive.read(members[0]).decode("cp1251"))
    levels = source("game_levels.ltx")
    for number, name, weather in ((158, "jupiter_underground", "indoor_ambient"),
                                  (150, "labx8", "indoor")):
        row = levels["level" + str(number)]
        assert (row["name"], row["id"], row["weathers"]) == (name, str(number), weather)
    zulus = source("scripts/jupiter/jup_b219_sr_control.ltx")
    # Check stock destination source and the actual cutscene handoff; no
    # script is executed and no synthetic flags or destination are produced.
    phases = [(name, value) for name, row in zulus.items() for value in row.values()]
    assert any("sr_cutscene@start" in value and "jup_b219_zulus_on_pos" in value
               for _, value in phases)
    assert any("teleport_actor(jup_b219_actor_levelchanger_walk:jup_b219_actor_levelchanger_look)" in value
               and "enable_ui" in value for _, value in phases)
    task = source("misc/tm_pripyat.ltx")["pri_a19_lab_x8_investigation"]
    assert "!actor_on_level(labx8)" in task["target"] and "=actor_on_level(labx8)" in task["target"]
    assert "!actor_on_level(labx8)" in task["condlist_0"] and "+lx8_doc_1" in task["condlist_0"]
print("COP_TRANSIT_LOCAL_EVIDENCE_OK mounted-level config names, Zulus stock script handoff and original X8 quest conditions; no gameplay run")
