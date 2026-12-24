"""Audit exact pinned optional body registration order, not a gameplay test."""
from pathlib import Path
import argparse,subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--engine",type=Path,required=True);p.add_argument("--mode",choices=("default","fixture"),required=True);a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(name):return (a.engine/"src"/name).read_text(encoding="utf-8-sig")
    simple=read("xrPhysics/PHSimpleCharacter.cpp");actor=read("xrPhysics/PHActorCharacter.cpp")
    world=read("xrPhysics/PHWorld.cpp");head=read("xrPhysics/PHWorld.h")
    movement=read("xrGame/PHMovementControl.cpp")
    if a.mode=="default":
        assert "CreatePreparedBody" not in actor and "PreparedBodyAdding" not in world
        assert "oxrmp_prepared_body_native.inc" not in world and "OXRMP_PREPARED_GUEST_BODY" not in read("xrGame/CMakeLists.txt")
        print("default native character path unmodified by body fixture")
        return
    assert "CreateCore(sizes, false);" in simple and "if (!deferred) { CPHObject::activate(); spatial_register(); }" in simple
    astart=actor.index("bool CPHActorCharacter::CreatePreparedBody")
    acore=actor[astart:actor.index("void CPHActorCharacter::ValidateWalkOn",astart)]
    if 'native_host_body_world.inc' in world:
        assert 'const bool host=ph_world&&ph_world->HostBodyAdding(this);' in acore
        assert '(ph_world->PreparedBodyAdding(this)||host)' in acore
        assert '(ph_world->PreparedBodyAdding(this)||ph_world->HostBodyAdding(this))' in simple
        ordered=("CreateCore(sizes, true);","CreateRestrictors(sizes, host);","if(host) SetStaticContactCallBack(nullptr);","SetMaterial(params.material);","SetPosition(params.foot);","PreparedBodyGeoms(params)","CPHObject::activate();","spatial_register();")
    else:
        ordered=("CreateCore(sizes, true);","CreateRestrictors(sizes, false);","SetMaterial(params.material);","SetPosition(params.foot);","PreparedBodyGeoms(params)","CPHObject::activate();","spatial_register();")
    assert [acore.index(k) for k in ordered]==sorted(acore.index(k) for k in ordered)
    assert 'PreparedBodyAdding(object)' in world and 'PreparedBodyRemoving(*i)' in world
    assert 'oxrmp_prepared_body_native.inc' in world and 'PreparedBodyExact' in head
    for signature in ("void CPHWorld::Step()","void CPHWorld::FrameStep(dReal step)","void CPHWorld::StepTouch()","void CPHWorld::Freeze()","void CPHWorld::AddCall(CPHCondition* c,CPHAction* a)"):
        assert "R_ASSERT(!PreparedOnly());" in world[world.index(signature):world.index(signature)+200],signature
    assert 'vPosition.set(foot);' in movement
    assert 'OXRMP_PREPARED_GUEST_BODY=1' in read("xrGame/CMakeLists.txt")
    print("optional actual stock body create-before-register and exact one-body removal, solver guards intact")
if __name__=="__main__":main()
