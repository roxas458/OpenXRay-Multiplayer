"""Check actual patched source order on the exact pinned engine checkout.
Run after default overlay (mode default) or explicit lifecycle fixture overlay.
No code compilation, gameplay, network or saved-game access.
"""
from pathlib import Path
import argparse
import subprocess

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
FILES = ("Level.cpp", "Level_network.cpp", "GamePersistent.cpp", "xrServer.h", "xrServer.cpp",
         "xrServer_sls_clear.cpp", "xrServer_Disconnect.cpp", "xrServer_CL_disconnect.cpp",
         "xrServer_CL_connect.cpp", "alife_simulator_base.cpp", "game_sv_single.cpp",
         "alife_update_manager.cpp", "alife_storage_manager.cpp")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine", type=Path, required=True)
    p.add_argument("--mode", choices=("default", "fixture"), required=True)
    a = p.parse_args()
    root = a.engine / "src/xrGame"
    if subprocess.check_output(["git", "-C", str(a.engine), "rev-parse", "HEAD"], text=True).strip() != PIN:
        raise SystemExit("Wrong stock revision")
    macro = "target_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)"
    cmake = (root / "CMakeLists.txt").read_text(encoding='utf-8-sig')
    sources = {f: (root / f).read_text(encoding="utf-8-sig") for f in FILES}
    if a.mode == "default":
        assert macro not in cmake and "target_compile_definitions(oxrmp_net PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)" not in cmake
        assert all("native_guest_lifecycle::engine_" not in text for text in sources.values())
        print("NATIVE_GUEST_LIFECYCLE_OVERLAY_DEFAULT_OK no lifecycle fixture hooks or activation")
        return
    assert cmake.count(macro) == 1 and cmake.count("target_compile_definitions(oxrmp_net PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)") == 1
    assert sources["xrServer.cpp"].count("Gate& fixture_engine_gate() { static Gate instance; return instance; }") == 1
    ns = "oxrmp::native_guest_lifecycle::"

    def order(file, signature, *needles):
        text = sources[file]
        start = text.index(signature)
        last = start
        for needle in needles:
            index = text.index(needle, last)
            if needle.startswith(ns + "engine_"):
                assert index - start < 600, (file, signature, needle, "hook not directly at entry")
            last = index + len(needle)

    order("Level.cpp", "CLevel::~CLevel()", ns + "engine_require", "oxrmp::static_surface::stop(this)", "runtime::shutdown(this, true)")
    order("Level_network.cpp", "void CLevel::net_Stop()", ns + "engine_before", "runtime::shutdown(this, true)", "bReady = false", "remove_objects()")
    order("Level_network.cpp", "void CLevel::remove_objects()", ns + "engine_require", "Server->SLS_Clear()")
    order("GamePersistent.cpp", "    if (E == eQuickLoad)\n    {", ns + "engine_before", "party_rollback::authorize", "Level().remove_objects()", "game->restart_simulator(saved_name)")
    order("xrServer.cpp", "xrServer::~xrServer()", ns + "engine_require", "client_Destroy(tmp_client)")
    order("xrServer.cpp", "void xrServer::client_Destroy", ns + "engine_require", "FindAndEraseClient")
    order("xrServer.cpp", "void xrServer::entity_Destroy", ns + "engine_require_no_staged_entity", "entities.erase(P->ID)")
    order("xrServer.h", "IC void clear_ids()", ns + "engine_require", "m_tID_Generator = id_generator_type()")
    order("xrServer_sls_clear.cpp", "void xrServer::SLS_Clear()", ns + "engine_require", "while (!entities.empty())")
    order("xrServer_Disconnect.cpp", "void xrServer::Disconnect()", ns + "engine_require", "IPureServer::Disconnect()", "SLS_Clear()")
    order("xrServer_CL_disconnect.cpp", "void xrServer::OnCL_Disconnected", ns + "engine_require", "game->AddDelayedEvent", "entities.begin()")
    order("xrServer_CL_connect.cpp", "void xrServer::Perform_connect_spawn", ns + "engine_exclude_connect", "conn_spawned_ids.push_back", "E->Spawn_Write")
    order("xrServer_CL_connect.cpp", "void xrServer::SendConnectionData", ns + "engine_exclude_connect", "net_Processed = FALSE", ns + "engine_exclude_connect", "Perform_connect_spawn(I->second, CL, P)")
    order("xrServer_CL_connect.cpp", "void xrServer::OnCL_Connected", ns + "engine_require_not_candidate(this, static_cast<IClient*>(CL))", "CL->net_Accepted = TRUE")
    order("alife_simulator_base.cpp", "void CALifeSimulatorBase::unload()", ns + "engine_require", "xr_delete(m_objects)")
    order("game_sv_single.cpp", "void game_sv_Single::restart_simulator", ns + "engine_require", "delete_data(m_alife_simulator)", "server().clear_ids()")
    order("alife_update_manager.cpp", "bool CALifeUpdateManager::change_level", "party_rollback::native_write_blocked()", ns + "engine_before", "m_changing_level", "begin_native_route")
    order("alife_update_manager.cpp", "void CALifeUpdateManager::new_game", ns + "engine_require", "unload()")
    order("alife_storage_manager.cpp", "bool CALifeStorageManager::oxrmp_checkpoint", "party_rollback::native_write_blocked()", ns + "engine_before", "prepare_objects_for_save()")
    order("alife_storage_manager.cpp", "bool CALifeStorageManager::oxrmp_write", "party_rollback::native_write_blocked()", ns + "engine_before", "gameSaveExtension")
    order("alife_storage_manager.cpp", "void CALifeStorageManager::save(NET_Packet&", "party_rollback::native_write_blocked()", ns + "engine_before", "prepare_objects_for_save()")
    order("alife_storage_manager.cpp", "bool CALifeStorageManager::load(LPCSTR", ns + "engine_require", "FS.r_open", "unload()")
    print("NATIVE_GUEST_LIFECYCLE_OVERLAY_FIXTURE_OK 22 exact stock boundary/export checks; no Registry attached")


if __name__ == "__main__":
    main()
