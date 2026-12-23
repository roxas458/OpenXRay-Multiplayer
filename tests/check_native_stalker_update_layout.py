"""Audit the pinned active stalker update contracts, without sending an importer any bytes."""
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from patch_remote_stalker_tick import patch_stalker

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def code(s):
    return re.sub(r"\s+", " ", re.sub(r"//[^\n]*|/\*.*?\*/", "", s, flags=re.S))


def body(source, name):
    offset = source.index(name)
    start = source.index("{", offset)
    depth = 1
    for i in range(start + 1, len(source)):
        depth += (source[i] == "{") - (source[i] == "}")
        if depth == 0:
            return source[start+1:i]
    raise ValueError(f"unclosed stock method: {name}")


def check(engine):
    game = "src/xrGame/ai/stalker/ai_stalker.cpp"
    monster = "src/xrGame/CustomMonster.cpp"
    cse = "src/xrServerEntities/xrServer_Objects_ALife_Monsters.cpp"

    def pinned(file, name):
        s = subprocess.check_output(["git", "-C", str(engine), "show", f"{PIN}:{file}"]).decode("utf-8-sig")
        a, b = [body(code(text), name) for text in (s, (engine/file).read_text(encoding="utf-8-sig"))]
        if a != b:
            # Only the exact narrow audited planner/brain fences may differ.
            # Nothing grants a compatible writer/reader or a safe scene import.
            if file != game or name not in ("void CAI_Stalker::UpdateCL(", "void CAI_Stalker::shedule_Update(") or (
                    body(code(patch_stalker(s.encode()).decode()), name) != b):
                raise ValueError(f"local {name} has changed; re-audit before certifying the format")
        return a

    def before(s, earlier, later):
        if earlier not in s or later not in s or s.index(earlier) >= s.index(later):
            raise ValueError(f"required pinned method behavior changed: {earlier!r} before {later!r}")

    def fields(s, symbol):
        return re.findall(r"\b" + symbol + r"\.(\w+)\s*\(([^()]*(?:\(\))?[^()]*)\)", s)

    write = pinned(game, "void CAI_Stalker::net_Export(")
    receive = pinned(game, "void CAI_Stalker::net_Import(")
    cwrite = pinned(cse, "void CSE_ALifeCreatureAbstract::UPDATE_Write(")
    trader = pinned(cse, "void CSE_ALifeTraderAbstract::UPDATE_Write(")
    if fields(write, "P")[:2] != [("w_float", "GetfHealth()"), ("w_u32", "N.dwTimeStamp")]:
        raise ValueError("unexpected local game-object writer prefix")
    if fields(cwrite, "tNetPacket")[:2] != [("w_float", "fHealth"), ("w_u32", "timestamp")] or trader.strip():
        raise ValueError("unexpected CSE writer prefix")
    if fields(receive, "P")[:3] != [("r_float", ""), ("r_u32", ""), ("r_float", "health")]:
        raise ValueError("unexpected remote importer prefix")
    before(receive, "set_money(", "SetfHealth(")
    before(receive, "SetfHealth(", "NET.push_back(")
    before(receive, "NET.push_back(", "setEnabled(")
    tick = pinned(game, "void CAI_Stalker::shedule_Update(")
    before(tick, "animation().play_delayed_callbacks()", "if (Remote())")
    before(tick, "memory().update(dt)", "if (Remote())")
    stalker_frame = pinned(game, "void CAI_Stalker::UpdateCL(")
    before(stalker_frame, "update_object_handler()", "inherited::UpdateCL()")
    before(stalker_frame, "inherited::UpdateCL()", "in_UpdateCL()")
    frame = pinned(monster, "void CCustomMonster::UpdateCL(")
    before(frame, "CScriptEntity::process_sound_callbacks()", "NET_Last.lerp(")
    before(frame, "NET_Last.lerp(", "XFORM().translate_over(NET_Last.p_pos)")
    print("PINNED_STALKER_UPDATE_CONTRACT: stock writers differ from import; scene update not isolated", flush=True)


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    check(parser.parse_args().engine.resolve())
