#!/usr/bin/env python3
"""Pin-checked, idempotent native movement overlay. No engine sources are vendored."""
import argparse
import pathlib
import subprocess

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
BLOB = "b4564749543b300a90793721b99286475a86e054"
REL = "src/xrGame/Actor.cpp"
DEFAULT = pathlib.Path(__file__).resolve().parents[1] / "engines/openxray16"

def collision_edits(data):
    """Apply only to the pinned Actor.cpp in memory (newline conventions preserved)."""
    nl = b"\r\n" if b"\r\n" in data else b"\n"
    buf = data.replace(b"\r\n", b"\n")
    header = b'#include "CharacterPhysicsSupport.h"'
    calculate = b"        character_physics_support()->movement()->Calculate(accel, cameras[cam_active]->vDirection, 0, jump, dt, false);"
    copy_pose = b"            character_physics_support()->movement()->GetPosition(Position());"
    start = buf.find(b"void CActor::g_Physics(")
    end = buf.find(b"\nvoid CActor::", start+1)
    if start < 0 or end < 0 or buf.count(header)!=1 or any(buf[start:end].count(x)!=1 for x in (calculate, copy_pose)):
        raise ValueError("Unexpected g_Physics / header anchors")
    hook = b"""        const auto oxrmp_peers = oxrmp::player_collision::current(g_pGameLevel, this);
        auto* const oxrmp_movement = character_physics_support()->movement();
        // Preserve the stock path (including noclip, demos, vehicles, respawns
        // and save teleports). The movement cache is updated on forced transforms.
        const bool oxrmp_watch = oxrmp_peers && Local() && dt > 0.f && !m_holder &&
            Ready() && getEnabled() && !getDestroy() && !Level().IsDemoPlay() &&
            Level().CurrentControlEntity() == this && oxrmp::native::session_ready() &&
            oxrmp_peers->epoch == oxrmp::native::connection_epoch() &&
            oxrmp_movement->CharacterExist() && !oxrmp_movement->bNonInteractiveMode;
        Fvector oxrmp_from = Position();
        if (oxrmp_watch)
            oxrmp_movement->GetPosition(oxrmp_from);
"""
    apply = b"""            if (oxrmp_watch)
            {
                const auto peer = oxrmp::player_collision::constrain(oxrmp_peers,
                    oxrmp::native::connection_epoch(), oxrmp_from, *oxrmp_movement);
                static auto next_report = oxrmp::player_collision::Clock::time_point{};
                const auto now = oxrmp::player_collision::Clock::now();
                if (peer && now >= next_report)
                {
                    Msg("OXRMP: local player movement blocked peer=%llu", static_cast<unsigned long long>(peer));
                    next_report = now + std::chrono::seconds(2);
                }
            }
"""
    area=buf[start:end].replace(calculate,hook+calculate).replace(copy_pose,apply+copy_pose)
    patched=(buf[:start]+area+buf[end:]).replace(header,header+b'\n#include "player_collision.hpp"\n#include "oxrmp_native_bridge.hpp"')
    if patched.count(b"oxrmp::player_collision::constrain(")!=1:
        raise ValueError("Movement hook postcondition failed")
    return patched.replace(b"\n",nl)

def prepare(engine):
    engine = pathlib.Path(engine)
    def git(*args):
        return subprocess.check_output(["git","-C",str(engine),*args])
    if git("rev-parse","HEAD").decode().strip()!=PIN or git("rev-parse","HEAD:"+REL).decode().strip()!=BLOB:
        raise ValueError("Unexpected OpenXRay revision or Actor.cpp blob")
    path=engine/REL
    original=git("show","HEAD:"+REL)
    data=path.read_bytes()
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    original=original.replace(b"\r\n",b"\n").replace(b"\n",nl)
    patched=collision_edits(original)
    if data not in (original,patched):
        raise ValueError("Refusing to overwrite modified Actor.cpp")
    return path,patched

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine",type=pathlib.Path,default=DEFAULT)
    parser.add_argument("--check",action="store_true")
    args=parser.parse_args()
    try:
        path,patched=prepare(args.engine)
        if not args.check and path.read_bytes()!=patched:
            path.write_bytes(patched)
    except (OSError,ValueError,subprocess.CalledProcessError) as e:
        raise SystemExit(str(e)) from e
    print("Pinned CActor movement hook validated" if args.check else "Pinned CActor movement hook applied")
if __name__=="__main__":
    main()
