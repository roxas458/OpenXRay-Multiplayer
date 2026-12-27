"""Opt-in full-engine fixture hooks, no live staged registry installation.
Checked against the pinned source/other OXRMP overlays. Non-vetoable stock
teardown checks fail fast in the fixture; no shipping overlay uses this flag.
"""


def edits(engine, staged):
    root = engine / "src/xrGame"
    out = {}
    ns = "oxrmp::native_guest_lifecycle::"

    def change(path, old, new):
        file = root / path
        data = out.get(file, staged.get(file))
        if data is None:
            data = file.read_bytes()
        nl = b"\r\n" if b"\r\n" in data else b"\n"
        old, new = old.encode().replace(b"\n", nl), new.encode().replace(b"\n", nl)
        if data.count(old) != 1:
            raise SystemExit("Unexpected native guest lifecycle source context: " + path + " " + repr(old[:90]))
        out[file] = data.replace(old, new, 1)

    def include(path, anchor):
        change(path, anchor, anchor + '\n#include "native_guest_lifecycle.hpp"')

    def require(path, sig, target, boundary):
        key = sig + "\n{"
        change(path, key, key + f"\n    {ns}engine_require({ns}Target::{target}, {ns}Boundary::{boundary});")

    def veto(path, sig, target, boundary, failure):
        key = sig + "\n{"
        # Save/travel may be re-entered during exact typed stock money/item
        # effects. Veto BEFORE the owner-retiring fixture boundary, and before
        # any actual stock writer/transition executes.
        guard = f"\n    if (oxrmp::party_rollback::native_write_blocked()) {failure}" if boundary in ("save","travel") else ""
        if sig == "void CALifeStorageManager::save(NET_Packet& net_packet)":
            guard = "\n    if (!oxrmp::party_rollback::prepare_remote_host_save(net_packet)) return;" \
                    "\n    struct OXRMPRemoteSaveEnd { ~OXRMPRemoteSaveEnd(){ oxrmp::party_rollback::finish_remote_host_save(); } } oxrmp_remote_save_end;" + guard
        change(path, key, key + guard + f"\n    if (!{ns}engine_before({ns}Target::{target}, {ns}Boundary::{boundary}))"
                              f'\n    {{\n        Msg("! OXRMP fixture: staged native guest retirement refused {boundary}");'
                              f"\n        {failure}\n    }}")

    # The owning Level can be destroyed without net_Stop, and an ordinary
    # same-level QuickLoad/demo can remove objects without that stop hook.
    include("Level.cpp", '#include "runtime_api.hpp"')
    require("Level.cpp", "CLevel::~CLevel()", "level(this)", "level_destroy")
    include("Level_network.cpp", '#include "runtime_api.hpp"')
    veto("Level_network.cpp", "void CLevel::net_Stop()", "level(this)", "level_stop", "return;")
    require("Level_network.cpp", "void CLevel::remove_objects()", "level(this)", "level_remove")
    include("GamePersistent.cpp", '#include "party_rollback_hooks.hpp"')
    key = "    if (E == eQuickLoad)\n    {"
    change("GamePersistent.cpp", key, key + "\n        if (oxrmp::party_rollback::manual_remote_cross_event(reinterpret_cast<const char*>(P1),P2))" \
           "\n        { pstr handled=reinterpret_cast<pstr>(P1); xr_free(handled); return; }" + "\n        if (!oxrmp::party_rollback::manual_remote_load_event(reinterpret_cast<const char*>(P1),P2))" \
           "\n        { pstr rejected=reinterpret_cast<pstr>(P1); xr_free(rejected); return; }" + f"\n        if (g_pGameLevel && !{ns}engine_before({ns}Target::level(&Level()), {ns}Boundary::quickload))"
           '\n        {\n            Msg("! OXRMP fixture: staged native guest retirement refused QuickLoad");'
           "\n            pstr rejected=reinterpret_cast<pstr>(P1); xr_free(rejected); return;\n        }")

    # A stock server clear/free must never delete a row behind the prepared
    # owner's unique_ptr. These are non-vetoable fixture assertions, preceded
    # by the owner-side save/travel/level stop/QuickLoad opportunities.
    include("xrServer.h", '#include "xrServer_updates_compressor.h"')
    change("xrServer.h", "    IC void clear_ids() { m_tID_Generator = id_generator_type(); }",
           "    IC void clear_ids() { " + f"{ns}engine_require({ns}Target::server(this), {ns}Boundary::id_reset); " +
           "m_tID_Generator = id_generator_type(); }")
    # One real engine-module gate, not separate inline statics in callers or DLLs.
    change("xrServer.cpp", "xrServer::~xrServer()\n{",
           "namespace oxrmp::native_guest_lifecycle { Gate& fixture_engine_gate() { static Gate instance; return instance; } }\n\nxrServer::~xrServer()\n{")
    require("xrServer.cpp", "xrServer::~xrServer()", "server(this)", "server_destroy")
    require("xrServer.cpp", "void xrServer::client_Destroy(IClient* C)", "server(this)", "client_destroy")
    # Do NOT retire from this exact stock destructor callback: callers still
    # possess its entity pointer. Staged rows must be detached first.
    key = "void xrServer::entity_Destroy(CSE_Abstract*& P)\n{"
    change("xrServer.cpp", key, key + f"\n    if (P) {ns}engine_require_no_staged_entity(this, P->ID, P);")
    require("xrServer_sls_clear.cpp", "void xrServer::SLS_Clear()", "server(this)", "server_clear")
    require("xrServer_Disconnect.cpp", "void xrServer::Disconnect()", "server(this)", "server_disconnect")
    require("xrServer_CL_disconnect.cpp", "void xrServer::OnCL_Disconnected(IClient* CL)", "server(this)", "client_disconnect")

    # Ordinary stock connection export walks *every* entity and ignores
    # net_Ready. Skip the exact pre-admission entity at both the traversal
    # and recursive parent path, never identify by ID alone.
    key = "void xrServer::Perform_connect_spawn(CSE_Abstract* E, xrClientData* CL, NET_Packet& P)\n{"
    change("xrServer_CL_connect.cpp", key, key + f"\n    if (E && {ns}engine_exclude_connect(this, E->ID, E)) return;")
    change("xrServer_CL_connect.cpp", "        I->second->net_Processed = FALSE;",
           f"        if (!{ns}engine_exclude_connect(this, I->first, I->second)) I->second->net_Processed = FALSE;")
    change("xrServer_CL_connect.cpp", "        Perform_connect_spawn(I->second, CL, P);",
           f"        if (!{ns}engine_exclude_connect(this, I->first, I->second)) Perform_connect_spawn(I->second, CL, P);")
    # A tracked pre-admission owner is not a stock network client. Do not
    # allow the ordinary OnCL_Connected path to accept or transfer that owner.
    key = "    xrClientData* CL = (xrClientData*)_CL;\n    CL->net_Accepted = TRUE;"
    change("xrServer_CL_connect.cpp", key, "    xrClientData* CL = (xrClientData*)_CL;\n" +
           f"    {ns}engine_require_not_candidate(this, static_cast<IClient*>(CL));\n    CL->net_Accepted = TRUE;")

    # ALife's graph/story pointers are destroyed before its ordinary unload
    # callback. The typed base-server address is a separate scope alias.
    include("alife_simulator_base.cpp", '#include "alife_simulator_base.h"')
    require("alife_simulator_base.cpp", "void CALifeSimulatorBase::unload()", "server_base(m_server)", "alife_unload")
    include("game_sv_single.cpp", '#include "game_sv_single.h"')
    require("game_sv_single.cpp", "void game_sv_Single::restart_simulator(LPCSTR saved_game_name)", "server(&server())", "alife_restart")
    include("alife_update_manager.cpp", '#include "alife_update_manager.h"')
    change("alife_update_manager.cpp", '#include "alife_update_manager.h"', '#include "alife_update_manager.h"\n#include "party_rollback_hooks.hpp"')
    veto("alife_update_manager.cpp", "bool CALifeUpdateManager::change_level(NET_Packet& net_packet)",
         "server_base(m_server)", "travel", "return false;")
    require("alife_update_manager.cpp", "void CALifeUpdateManager::new_game(LPCSTR save_name)", "server_base(m_server)", "native_load")
    include("alife_storage_manager.cpp", '#include "alife_storage_manager.h"')
    veto("alife_storage_manager.cpp", "bool CALifeStorageManager::oxrmp_checkpoint(LPCSTR slot,bool prepare)",
         "server_base(m_server)", "save", "return false;")
    veto("alife_storage_manager.cpp", "bool CALifeStorageManager::oxrmp_write(LPCSTR save_name_no_check, bool update_name, bool verify, bool exclusive)",
         "server_base(m_server)", "save", "return false;")
    veto("alife_storage_manager.cpp", "void CALifeStorageManager::save(NET_Packet& net_packet)",
         "server_base(m_server)", "save", "return;")
    # Stock load(false) may fall back to new_game, so a failed staged owner
    # unwind cannot return false to that path; fixture stops before destruction.
    require("alife_storage_manager.cpp", "bool CALifeStorageManager::load(LPCSTR save_name_no_check)", "server_base(m_server)", "native_load")
    change("alife_storage_manager.cpp", "bool CALifeStorageManager::load(LPCSTR save_name_no_check)\n{", "bool CALifeStorageManager::load(LPCSTR save_name_no_check)\n{\n    if (!oxrmp::party_rollback::manual_remote_load_native_allowed()) return false;")
    return out
