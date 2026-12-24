"""Check stock preparation source contexts on the pinned engine tree.
The ordinary patch must not add the full-kit-only Game/scheduler constructor path.
"""
from pathlib import Path
import argparse
import subprocess
import sys

PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture"),required=True)
    a=p.parse_args()
    root=a.engine/"src"
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(f): return (root/f).read_text(encoding="utf-8-sig")
    scheduler=read("xrEngine/ISheduled.cpp")
    scheduler_header=read("xrEngine/ISheduled.h")
    run=read("xrEngine/xrSheduler.cpp")
    base=read("xrGame/game_base.cpp")
    account=read("xrGame/player_account.cpp")
    client=read("xrGame/game_cl_base.cpp")
    single=read("xrGame/game_cl_single.cpp")
    cmake=read("xrGame/CMakeLists.txt")
    if a.mode=="default":
        assert all("oxrmp_prepared_game" not in text for text in (scheduler,scheduler_header,run,base,account,client,single,cmake))
        assert "prepared_guest_game_context.inc" not in single
        print("ordinary stock Game/scheduler unchanged")
        return
    # Stock constructor retains profile loading/scheduler, stock destructor
    # retains original branch outside the explicit detached role.
    def section(text,start,end): return text[text.index(start):text.index(end,text.index(start))]
    ordinary=section(client,"game_cl_GameState::game_cl_GameState()","game_cl_GameState::game_cl_GameState(const oxrmp::guest_game::Seed&")
    assert "createPlayerState(NULL)" in ordinary and "shedule_register();" in ordinary and "new<WeaponUsageStatistic>" in ordinary
    prepared=section(client,"game_cl_GameState::game_cl_GameState(const oxrmp::guest_game::Seed&","game_cl_GameState::~game_cl_GameState()")
    assert "ScheduledBase(true)" in prepared and "local_player(xr_new<game_PlayerState>(seed))" in prepared
    assert all(v not in prepared for v in ("createPlayerState(NULL)","shedule_register()","set_type_name(","new<WeaponUsageStatistic>"))
    assert "if (!shedule.oxrmp_prepared_game) shedule_unregister();" in client
    assert scheduler.index("if (shedule.oxrmp_prepared_game) return;")<scheduler.index("Engine.Sheduler.Unregister(this);")
    assert "oxrmp_prepared_game : 1" in scheduler_header
    assert "oxrmp_prepared_game" not in run
    assert "R_ASSERT(!shedule.oxrmp_prepared_game);" in scheduler
    assert "game_GameState::game_GameState(const oxrmp::guest_game::Seed& seed)" in base
    assert "game_PlayerState::game_PlayerState(const oxrmp::guest_game::Seed& seed)" in base
    detached_account=section(account,"player_account::player_account(const oxrmp::guest_game::Seed&)","void player_account::load_account()")
    assert "m_profile_id(0)" in detached_account and "m_online_account(false)" in detached_account
    assert "game_cl_Single::game_cl_Single(const oxrmp::guest_game::Seed&" in single
    assert "#include \"prepared_guest_game_context.inc\"" in single
    assert "OXRMP_PREPARED_GUEST_GAME_CONTEXT=1" in cmake
    print("full-kit-only stock Game and scheduler ctor/dtor role contexts present; no Game install")

if __name__=="__main__": main()
