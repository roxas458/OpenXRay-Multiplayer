"""Exact optional stock contact-only source composition, not a retail test."""
from pathlib import Path
import argparse
import subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--engine",type=Path,required=True);p.add_argument("--mode",choices=("default","fixture"),required=True);a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(name):return (a.engine/"src"/name).read_text(encoding="utf-8-sig")
    world=read("xrPhysics/PHWorld.cpp");physics=read("xrPhysics/Physics.cpp");simple=read("xrPhysics/PHSimpleCharacter.cpp")
    if a.mode=="default":
        assert "HostPrimaryPairAllowed" not in physics and "native_host_primary_contact_world.inc" not in world
        return
    assert "native_host_primary_contact_world.inc" in world, "actual primary pair owner missing"
    # The physics target is created after xrGame in the pinned CMake tree.
    marker="target_compile_definitions(xrPhysics PRIVATE OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1)"
    assert marker in read("xrPhysics/CMakeLists.txt") and marker not in read("xrGame/CMakeLists.txt")
    assert "oxrmp_step_colliding=obj" in world and "EndStepContact" in world
    assert "HostPrimaryPairAllowed(obj1,obj2,o1,o2)" in physics
    assert "if (!managed_pair &&" in physics and "RecordHostPrimaryJoint" in physics and "EndHostPrimaryContact" in physics
    assert simple.count("if(!suppress_pair_damage)")==3 and "IsHostPrimaryContact(this,c)" in simple
    path=Path(__file__).resolve().parents[1]/"adapters"/"openxray16"
    native=(path/"native_host_primary_contact_world.inc").read_text()
    stance=native[native.index("bool CPHWorld::TryHostPrimaryStance"):native.index("bool oxrmp_try_host_primary_stance")]
    assert "ReadHostPrimaryPair(story_body,story_owner,contact)" in stance and "body_clearance(geometry,foot,envelope)" in stance
    assert stance.index("q_box(nearby")<stance.index("apply(resized)")<stance.index("apply(old)")
    assert "->SetPosition(" not in stance and "->Step(" not in stance and "->Freeze(" not in stance
    print("actual scoped primary actor0 contact-only route and collision-checked same-foot stance, ordinary pairs unchanged")
if __name__=="__main__":main()
