"""Audit optional exact private native frontend row and stock ingress boundary."""
from pathlib import Path
import argparse,subprocess
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--engine",type=Path,required=True)
    parser.add_argument("--mode",choices=("default","fixture"),required=True);a=parser.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    def read(name):return (a.engine/"src"/name).read_text(encoding="utf-8-sig")
    objects=read("xrEngine/xr_object_list.cpp");header=read("xrEngine/xr_object_list.h")
    level=read("xrGame/Level.cpp");network=read("xrGame/Level_network.cpp")
    if a.mode=="default":
        assert "OXRMP_RegisterPreparedGuest" not in objects and "oxrmp_prepared_guest_id" not in header and "guest_frontend::claim_level" not in level
        print("ordinary stock Level/NETID paths unchanged by persistent frontend")
        return
    assert level.index("guest_frontend::claim_level(this)")<level.index("xr_new<CGameTaskManager>")
    assert "OXRMP_SetPreparedLevelName" in level and "if (OXRMP_PreparedGuestFrontend())\n        R_ASSERT(!game && !physics_world()" in level
    assert "map_NETID[id]=object;oxrmp_prepared_guest=object;" in objects
    assert "map_NETID[oxrmp_prepared_guest_id]=nullptr;oxrmp_prepared_guest=nullptr" in objects
    assert "objects_active.empty() || !objects_sleeping.empty()" in objects
    lookup=header[header.index("ICF IGameObject* net_Find(u16 ID) const"):]
    guard="if (ID == u16(-1) || "
    if "OXRMP_IsHostParticipantID(u16 id)" in header:
        guard+="OXRMP_IsHostParticipantID(ID) || "
    guard+="(oxrmp_prepared_guest && ID==oxrmp_prepared_guest_id))"
    assert lookup.index(guard)<lookup.index("return (0);")<lookup.index("map_NETID[ID]")
    for name in ("void CObjectList::net_Register","void CObjectList::net_Unregister","void CObjectList::Update","void CObjectList::Unload","void CObjectList::o_crow"):
        pos=objects.index(name);assert "R_ASSERT(!oxrmp_prepared_guest);" in objects[pos:pos+180],name
    for name in ("void CLevel::net_Update","void CLevel::Send(","void CLevel::ClientSend()","void CLevel::ClientSave()"):
        pos=network.index(name);assert "if (OXRMP_PreparedGuestFrontend()) return;" in network[pos:pos+200],name
    messages=read("xrGame/Level_network_messages.cpp");spawn=read("xrGame/Level_network_spawn.cpp")
    assert "if (!OXRMP_PreparedGuestFrontend()) IPureClient::OnMessage" in messages
    for name in ("void CLevel::cl_Process_Spawn","void CLevel::ProcessGameSpawns"):
        pos=spawn.index(name);assert "if (OXRMP_PreparedGuestFrontend()) return;" in spawn[pos:pos+160],name
    viewer=(Path(__file__).resolve().parents[1]/"adapters/openxray16/static_surface_native.inc").read_text(encoding='utf-8-sig')
    render=viewer[viewer.index("    void OnRender()override{"):viewer.index("    void clear()noexcept{",viewer.index("    void OnRender()override{"))]
    assert "if(persistent_mode_&&persistent_.active()){\n                scene_.draw_npc_name(font);" in render
    assert render.index("scene_.draw_npc_name(font)")<render.rindex("UI().RenderFont()")
    print("optional actual restrictive native Level, protected private NETID row and denied stock ingress/mutation/export")
if __name__=="__main__":main()
