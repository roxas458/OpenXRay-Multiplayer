"""Check actual default/full prepared physics overlay without building game."""
from pathlib import Path
import argparse,subprocess,re
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture"),required=True)
    a=p.parse_args();root=a.engine/"src"
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(f):return (root/f).read_text(encoding="utf-8-sig")
    movement=read("xrGame/PHMovementControl.cpp")
    support=read("xrGame/CharacterPhysicsSupport.cpp")
    sound=read("xrGame/PHSoundPlayer.cpp")
    alive=read("xrGame/entity_alive.cpp")
    cmake=read("xrGame/CMakeLists.txt")
    if a.mode=="default":
        assert all("oxrmp_prepared" not in text and "AllocatePreparedSingleActorCharacter" not in text for text in (movement,support,sound,alive,cmake))
        print("ordinary stock movement/material/sound contexts unchanged")
        return
    start=movement.index("void CPHMovementControl::AllocatePreparedSingleActorCharacter()")
    stop=movement.index("bool CPHMovementControl::prepared_dormant_single",start)
    dormant=re.sub(r"//[^\n]*", "", movement[start:stop])
    assert "create_actor_character(true)" in dormant and "m_character->SetMas(fMass)" in dormant
    assert "m_character->SetPosition(" not in dormant and "IsGameTypeSingle()" not in dormant and "CreateCharacter()" not in dormant
    assert "m_character = create_actor_character(IsGameTypeSingle());" in movement
    assert "m_character->SetPosition(vPosition);" in movement
    assert "AllocatePreparedSingleActorCharacter();" in support
    assert "if (GEnv.Sound || m_sound._get()) m_sound.stop();" in sound
    assert "CEntityAlive::CEntityAlive(bool detached_preparation)" in alive
    assert "CEntityAlive::prepare_detached_material" in alive
    assert "OXRMP_PREPARED_GUEST_PHYSICS=1" in cmake
    print("full-kit-only actual dormant character allocation without world/pose, material/sound paths, prior actor hooks retained")
if __name__=="__main__":main()
