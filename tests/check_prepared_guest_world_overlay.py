"""Actual stock quiescent world role source audit, not a solver/body playtest."""
from pathlib import Path
import argparse,subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture"),required=True)
    a=p.parse_args();root=a.engine/"src"
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(f):return (root/f).read_text(encoding="utf-8-sig")
    world=read("xrPhysics/PHWorld.cpp");head=read("xrPhysics/PHWorld.h")
    char=read("xrPhysics/PHSimpleCharacter.cpp");objects=read("xrEngine/xr_object_list.h");cmake=read("xrGame/CMakeLists.txt")
    if a.mode=="default":
        assert all("PreparedOnly()" not in text and "oxrmp_prepared_only" not in text and "OXRMP_EmptyRegistration" not in text and "prepared_guest_world_native.inc" not in text for text in (world,head,char,objects,cmake))
        print("ordinary stock world/callback/character/ObjectList paths unchanged")
        return
    assert "CreateCore(mt, os, lo, false);" in world and "CreateCore(false, os, lo, true);" in world
    if 'native_host_body_world.inc' in world:
        assert "if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; oxrmp_frame_mt = mt; oxrmp_frame_thread = std::this_thread::get_id(); }" in world
        assert "if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; oxrmp_frame_mt = false; oxrmp_frame_thread = {}; }" in world
    elif 'native_guest_motion_world.inc' in world:
        assert "if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; oxrmp_frame_mt = mt; }" in world
        assert "if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; oxrmp_frame_mt = false; }" in world
    else:
        assert "if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; }" in world
        assert "if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; }" in world
    assert world.index("oxrmp_prepared_only = prepared;")<world.index("LoadParams();")<world.index("Mesh.Create(0, phWorld);")
    assert "R_ASSERT(ph_world && !ph_world->PreparedOnly());" in world
    assert "R_ASSERT(!ph_world || !ph_world->PreparedOnly());" in char
    for signature in ("void CPHWorld::Step()","void CPHWorld::FrameStep(dReal step)","void CPHWorld::StepTouch()","void CPHWorld::Freeze()","void CPHWorld::AddObject(CPHObject* object)","void CPHWorld::AddCall(CPHCondition* c,CPHAction* a)"):
        start=world.index(signature);expected="R_ASSERT(!PreparedOnly());"
        if signature=="void CPHWorld::AddObject(CPHObject* object)" and "oxrmp_prepared_body_native.inc" in world:
            expected="R_ASSERT(!PreparedOnly() || PreparedBodyAdding(object));"
        assert expected in world[start:start+200],signature
    assert 'bool OXRMP_EmptyRegistration() const noexcept' in objects
    if 'OXRMPNetRow map_NETID' in objects:
        assert 'if (OXRMP_HasHostParticipantRow()) return false;' in objects and 'for (const auto& row : map_NETID)' in objects
    else:
        assert 'for (const auto* row : map_NETID)' in objects
    assert 'OXRMP_PREPARED_GUEST_WORLD=1' in cmake and 'prepared_guest_world_native.inc' in world
    # xrGame is configured before the upstream xrPhysics target exists.
    assert 'target_include_directories(xrPhysics' not in cmake
    assert 'target_include_directories(xrPhysics PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../../../adapters/openxray16")' in read("xrPhysics/CMakeLists.txt")
    native=(Path(__file__).resolve().parents[1]/"adapters/openxray16/prepared_guest_world_native.inc").read_text(encoding='utf-8-sig')
    # Quiescent world ownership includes actual scene's two spatial indices
    # and underlying custom ODE globals, not just xrPhysics scalar mirrors.
    for expected in ("SpatialSpace.Stats.ObjectCount", "SpatialSpacePhysic.Stats.ObjectCount",
                     "dWorldOXRMPGetStaticSettings", "dWorldOXRMPSetStaticSettings", "ode.gravity[3]",
                     "ode.erp", "ode.cfm", "ode.iterations", "dWorldGetAutoEnableDepthSF1", "dWorldSetAutoEnableDepthSF1"):
        assert expected in native, "missing exact inverse/preflight: "+expected
    print("full-kit-only actual quiescent stock solver role, native callback/body guards and exact empty ObjectList proof")
if __name__=="__main__":main()
