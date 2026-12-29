"""Check actual pinned stock source isolation for explicit native host fixture.
Development-source validation only, not retail gameplay or actor admission.
"""
from pathlib import Path
import argparse
import subprocess

PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
FILES=("xrServer.h","xrServer.cpp","xrServer_CL_disconnect.cpp","xrServer_CL_connect.cpp",
       "xrServer_Connect.cpp","xrServer_process_event.cpp","xrServer_process_update.cpp","xrServer_process_spawn.cpp",
       "xrServer_process_event_reject.cpp","xrServer_process_event_activate.cpp","xrServer_process_event_ownership.cpp","xrServer_process_event_destroy.cpp",
       "xrServer_sls_clear.cpp","xrServer_perform_transfer.cpp","game_sv_base.cpp")
NS="oxrmp::native_guest_lifecycle::"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture"),required=True)
    a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    root=a.engine/"src/xrGame"
    cmake=(root/"CMakeLists.txt").read_text(encoding='utf-8-sig')
    s={name:(root/name).read_text(encoding="utf-8-sig") for name in FILES}
    macro="target_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1)"
    if a.mode=="default":
        assert macro not in cmake
        assert all("oxrmp_visible_clients" not in text and "engine_has_staged_clients" not in text and
                   "friend class oxrmp::native_guest::Registry" not in text for text in s.values())
        print("NATIVE_GUEST_RUNTIME_OVERLAY_DEFAULT_OK no native host owner or stock filters")
        return
    assert cmake.count(macro)==1 and cmake.count("target_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)")==1
    assert s["xrServer.h"].count("friend class oxrmp::native_guest::Registry")==1
    assert s["xrServer.cpp"].count("Gate& fixture_engine_gate() { static Gate instance; return instance; }")==1
    def order(file,start,*needles):
        text=s[file];pos=text.index(start)
        for needle in needles:
            pos=text.index(needle,pos)+len(needle)
    for name in ("OnMessage","OnDelayedMessage"):
        order("xrServer.cpp","u32 xrServer::"+name+"(",NS+"engine_has_staged_clients(this)","ID_to_client(sender)")
    order("xrServer.cpp","void xrServer::SendTo_LL(",NS+"engine_has_staged_clients(this)","Level().OnMessage(data, size)")
    for file,name,pointer in (("xrServer.cpp","client_Destroy","C"),("xrServer_CL_disconnect.cpp","OnCL_Disconnected","CL")):
        order(file,"void xrServer::"+name+"(",NS+"engine_require_not_candidate(this,"+pointer+")",NS+"engine_require(")
    order("xrServer_CL_connect.cpp","void xrServer::OnCL_Connected",NS+"engine_require_not_candidate","CL->net_Accepted = TRUE")
    order("xrServer_Connect.cpp","void xrServer::AttachNewClient",NS+"engine_require_not_candidate","SV_Client = CL")
    order("xrServer_Connect.cpp","void xrServer::RequestClientDigest",NS+"engine_require_not_candidate","IsGameTypeSingle()")
    order("xrServer_CL_connect.cpp","void xrServer::SendConnectionData",NS+"engine_require_not_candidate","conn_spawned_ids.clear()")
    order("xrServer_CL_connect.cpp","void xrServer::Perform_connect_spawn",NS+"engine_require_not_candidate",NS+"engine_exclude_connect")
    order("xrServer_CL_connect.cpp","void xrServer::OnBuildVersionRespond",NS+"engine_require_not_candidate","P.r_begin(Type)")
    order("xrServer_CL_connect.cpp","void xrServer::Check_BuildVersion_Success",NS+"engine_require_not_candidate","CL->flags.bVerified = TRUE")
    order("xrServer.cpp","void xrServer::entity_Destroy",NS+"engine_require_no_staged_entity","entities.erase(P->ID)")
    order("xrServer_sls_clear.cpp","void xrServer::Perform_destroy",NS+"engine_require_no_staged_entity","entity_Destroy(object)")
    order("xrServer_perform_transfer.cpp","void xrServer::Perform_transfer",NS+"engine_require_no_staged_entity(this,what->ID,what)",
          NS+"engine_require_no_staged_entity(this,from->ID,from)",NS+"engine_require_no_staged_entity(this,to->ID,to)","C.erase(c)")
    order("xrServer_perform_transfer.cpp","void xrServer::Perform_reject",NS+"engine_require_no_staged_entity", "Process_event_reject")
    for name in ("Process_update","Process_save"):
        order("xrServer_process_update.cpp","void xrServer::"+name,NS+"engine_staged_client",NS+"engine_exclude_connect(this, ID, E)","E->net_Ready = TRUE;")
    order("xrServer_process_event.cpp","void xrServer::Process_event",NS+"engine_staged_client",
          NS+"engine_exclude_connect(this,destination,ID_to_entity(destination))","receiver->OnEvent")
    order("xrServer_process_spawn.cpp","CSE_Abstract* xrServer::Process_spawn",NS+"engine_staged_client",NS+"engine_exclude_connect(this,tpExistedEntity->ID,tpExistedEntity)",
          "E->Spawn_Read(P)",NS+"engine_exclude_connect(this,E->ID,ID_to_entity(E->ID))","game->OnPreCreate(E)",NS+"engine_exclude_connect(this,E->ID,ID_to_entity(E->ID))",NS+"engine_exclude_connect(this,E->ID_Parent,e_parent)","PerformIDgen(")
    assert s["xrServer_process_spawn.cpp"].count("if (!tpExistedEntity) F_entity_Destroy(E); return nullptr;")==2
    for name in ("reject","activate","ownership","destroy"):
        order(f"xrServer_process_event_{name}.cpp",f"xrServer::Process_event_{name}",NS+"engine_staged_client",NS+"engine_exclude_connect","game->get_entity_from_eid")
    order("xrServer_process_event_destroy.cpp","void xrServer::Process_event_destroy",NS+"engine_require_no_staged_entity","while (!e_dest->children.empty())")
    assert s["xrServer_process_event.cpp"].count(NS+"engine_exclude_connect(this,id_src,ID_to_entity(id_src))")==2
    order("game_sv_base.cpp","void game_sv_GameState::OnEvent",NS+"engine_staged_client","switch (type)",
          "case GAME_EVENT_ON_HIT",NS+"engine_exclude_connect(m_server,id_src",NS+"engine_exclude_connect(m_server,id_dest","OnHit(id_src, id_dest")
    for name in ("ForEachClientDo","ForEachClientDoSender","FindClient"):
        order("xrServer.h"," "+name+"(",NS+"engine_staged_client", "IPureServer::"+name+"(")
    order("xrServer.h","IClient* GetClientByID(", "IPureServer::GetClientByID", NS+"engine_staged_client")
    order("xrServer.h","u32 GetEntitiesNum()",NS+"engine_exclude_connect")
    order("xrServer.cpp","CSE_Abstract* xrServer::GetEntity",NS+"engine_exclude_connect","return I->second;")
    order("game_sv_base.cpp","u32 game_sv_GameState::get_players_count()","oxrmp_visible_clients")
    for name in ("get_id","get_name_id","get_player_name_id","get_id_2_eid","get_children"):
        order("game_sv_base.cpp","game_sv_GameState::"+name+"(",NS+"engine_staged_client")
    order("game_sv_base.cpp","CSE_Abstract* game_sv_GameState::get_entity_from_eid",NS+"engine_exclude_connect")
    print("NATIVE_GUEST_RUNTIME_OVERLAY_FIXTURE_OK direct-single stock channel, candidate and entity exclusion, lifecycle ordering")
if __name__=="__main__":main()
