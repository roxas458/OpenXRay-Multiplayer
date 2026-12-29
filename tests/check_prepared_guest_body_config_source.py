"""Pin the local actor-body capsule to the actual stock reads and formulas.

This is a source audit, not a native body test. The portable test exercises
strict value parsing and the owner agent compiles the consumer against stock.
"""
from pathlib import Path
import argparse
import subprocess

PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def stock(f):return (a.engine/"src"/f).read_text(encoding="utf-8-sig")
    def local(f):return (Path(__file__).resolve().parents[1]/"adapters/openxray16"/f).read_text(encoding='utf-8-sig')
    actor=stock("xrGame/Actor.cpp");movement=stock("xrGame/PHMovementControl.cpp");character=stock("xrPhysics/PHSimpleCharacter.cpp")
    actor_box=actor[actor.index("void set_box("):actor.index("void CActor::Load(")]
    for value in ('"ph_box"','"_center"','"_size"','vBOX_size.y += cammera_into_collision_shift / 2.f','bb.set(vBOX_center, vBOX_center)','bb.grow(vBOX_size)','mc.SetBox(box_num, bb)'):
        assert value in actor_box,value
    for n in (2,1,0):assert f'set_box(section, *character_physics_support()->movement(), {n});' in actor
    for key in ('ph_mass','ph_crash_speed_min','ph_crash_speed_max','stalker_restrictor_radius','stalker_small_restrictor_radius','medium_monster_restrictor_radius','air_control_param','jump_speed'):
        assert f'"{key}"' in actor,key
    assert '"actor_restrictor"' in movement and '"ph_collision_damage_factor", fCollisionDamageFactor' in movement
    assert 'fCollisionDamageFactor = 1.f;' in movement
    assert 'm_restrictor_radius = 0.1f;' in stock("xrPhysics/PHActorCharacter.h")
    assert 'm_radius = std::min(sizes[0], sizes[2]) / 2.f;' in character
    assert 'm_cyl_hight = sizes[1] - 2.f * m_radius;' in character
    assert 'float cammera_into_collision_shift = 0.05f;' in stock("xrGame/ActorCameras.cpp")
    assert 'GMLib.GetMaterialIdx(pSettings->r_string(section, "material"))' in stock("xrGame/material_manager.cpp")
    assert 'GMLib.GetMaterialIdx("default")' in stock("xrGame/material_manager.cpp")
    native=local("prepared_guest_body_config_native.hpp")
    for key in ('pSettings','CLSID_OBJECT_ACTOR','r_clsid("actor","class")','r_fvector3("actor",centers[n])','r_fvector3("actor",sizes[n])','r_float("actor",key)','cammera_into_collision_shift','half.y+=shift/2.f','box.grow(half)','GMLib.GetMaterialIt(parsed->material_name.c_str())','GMLib.GetMaterialIt("default")','GMLib.GetLibraryCrc32()','current_local('):
        assert key in native,key
    # The read-only native capture must not call stock body or gameplay paths.
    for forbidden in ('CreateCharacter(', 'net_Spawn(', 'CActor::Load(', 'physics_world()->', 'GEnv.Render->', 'Server->', 'Level().'):
        assert forbidden not in native,forbidden
    print("actual pinned stock actor config/box/material sources match read-only local capsule; no native body/gameplay call")

if __name__=="__main__":main()
