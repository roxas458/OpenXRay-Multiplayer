"""Checked direct-single native owner fixture isolation. No stock transport or admission."""
def edits(engine, staged):
    root=engine/"src/xrGame"
    out={}
    ns="oxrmp::native_guest_lifecycle::"
    def change(path, old, new, count=1):
        p=root/path
        data=out.get(p,staged.get(p))
        if data is None:data=p.read_bytes()
        nl=b"\r\n" if b"\r\n" in data else b"\n"
        old,new=(v.encode().replace(b"\n",nl) for v in (old,new))
        if data.count(old)!=count:raise SystemExit("Unexpected native guest host runtime context: "+path+" "+str(old[:90]))
        out[p]=data.replace(old,new,count)
    key="class xrServer : public IPureServer\n{"
    change("xrServer.h",key,"namespace oxrmp::native_guest { class Registry; }\n"+key+"\n    friend class oxrmp::native_guest::Registry;")
    # Keep raw internal ID lookups/container sizes available to Registry and
    # lifecycle checks. Ordinary stock iteration hides exact candidate pointers.
    key="    virtual IServerGameState* GetGameState() override { return game; }"
    change("xrServer.h",key,key+"""
    template<class Action> void ForEachClientDo(Action& action)
    {
        auto filtered=[this,&action](IClient* c){if (!oxrmp::native_guest_lifecycle::engine_staged_client(this,c)) action(c);};
        IPureServer::ForEachClientDo(filtered);
    }
    template<class Action> void ForEachClientDoSender(Action& action)
    {
        auto filtered=[this,&action](IClient* c){if (!oxrmp::native_guest_lifecycle::engine_staged_client(this,c)) action(c);};
        IPureServer::ForEachClientDoSender(filtered);
    }
    template<class Predicate> IClient* FindClient(const Predicate& predicate)
    {
        auto filtered=[this,p=predicate](IClient* c) mutable {return c&&!oxrmp::native_guest_lifecycle::engine_staged_client(this,c)&&p(c);};
        return IPureServer::FindClient(filtered);
    }
    IClient* GetClientByID(ClientID id)
    {
        auto* c=IPureServer::GetClientByID(id);
        return oxrmp::native_guest_lifecycle::engine_staged_client(this,c)?nullptr:c;
    }
    u32 oxrmp_visible_clients()
    {
        if (!oxrmp::native_guest_lifecycle::engine_has_staged_clients(this)) return GetClientsCount();
        u32 count=0;auto increment=[&](IClient*){++count;};ForEachClientDo(increment);return count;
    }
""".rstrip())
    # Direct SP's SendTo_LL delivers any ID to the local game. While an exact
    # staged candidate exists, only the actual host may use that stock channel.
    for sig, ident, result in (
        ('u32 xrServer::OnDelayedMessage(NET_Packet& P, ClientID sender) // Non-Zero means broadcasting with "flags" as returned','sender','return 0;'),
        ('u32 xrServer::OnMessage(NET_Packet& P, ClientID sender) // Non-Zero means broadcasting with "flags" as returned','sender','return 0;'),
        ('void xrServer::SendTo_LL(ClientID ID, void* data, u32 size, u32 dwFlags, u32 dwTimeout)','ID','return;')):
        key=sig+"\n{"
        change("xrServer.cpp",key,key+f"\n    if (psNET_direct_connect && {ns}engine_has_staged_clients(this) && (!SV_Client || SV_Client->ID != {ident})) {result}")
    change("xrServer.h","    u32 GetEntitiesNum() { return entities.size(); };",f"    u32 GetEntitiesNum() {{ u32 n=0; for (const auto& entry:entities) if (!{ns}engine_exclude_connect(this,entry.first,entry.second)) ++n; return n; }}")
    change("xrServer.cpp","    for (u32 C = 0; I != E; ++I, ++C)\n    {\n        if (C == Num)",
           f"    for (u32 C = 0; I != E; ++I)\n    {{\n        if ({ns}engine_exclude_connect(this,I->first,I->second)) continue;\n        if (C++ == Num)")
    for path,sig,client in (("xrServer.cpp","void xrServer::client_Destroy(IClient* C)","C"),
                            ("xrServer_CL_disconnect.cpp","void xrServer::OnCL_Disconnected(IClient* CL)","CL")):
        key=sig+"\n{"
        change(path,key,key+f"\n    {ns}engine_require_not_candidate(this,{client});")
    # Protect queued stock connection callbacks too: AttachNewClient would
    # otherwise replace the actual direct-single SV_Client with a dormant one.
    for path,sig,client in (
        ("xrServer_Connect.cpp","void xrServer::AttachNewClient(IClient* CL)","CL"),
        ("xrServer_Connect.cpp","void xrServer::RequestClientDigest(IClient* CL)","CL"),
        ("xrServer_CL_connect.cpp","void xrServer::SendConnectionData(IClient* _CL)","_CL"),
        ("xrServer_CL_connect.cpp","void xrServer::Perform_connect_spawn(CSE_Abstract* E, xrClientData* CL, NET_Packet& P)","static_cast<IClient*>(CL)"),
        ("xrServer_CL_connect.cpp","void xrServer::Check_GameSpy_CDKey_Success(IClient* CL)","CL"),
        ("xrServer_CL_connect.cpp","bool xrServer::NeedToCheckClient_BuildVersion(IClient* CL)","CL"),
        ("xrServer_CL_connect.cpp","void xrServer::OnBuildVersionRespond(IClient* CL, NET_Packet& P)","CL"),
        ("xrServer_CL_connect.cpp","void xrServer::Check_BuildVersion_Success(IClient* CL)","CL")):
        key=sig+"\n{"
        change(path,key,key+f"\n    {ns}engine_require_not_candidate(this,{client});")
    # Out-of-band native ownership callbacks must never consume dormant rows
    # directly; ordinary host objects, including internal broadcasts, are unchanged.
    for path,sig,entities in (
        ("xrServer_sls_clear.cpp","void xrServer::Perform_destroy(CSE_Abstract* object, u32 mode)",("object",)),
        ("xrServer_perform_transfer.cpp","void xrServer::Perform_transfer(\n    NET_Packet& PR, NET_Packet& PT, CSE_Abstract* what, CSE_Abstract* from, CSE_Abstract* to)",("what","from","to")),
        ("xrServer_perform_transfer.cpp","void xrServer::Perform_reject(CSE_Abstract* what, CSE_Abstract* from, int delta)",("what","from"))):
        key=sig+"\n{"
        change(path,key,key+"".join(f"\n    if ({e}) {ns}engine_require_no_staged_entity(this,{e}->ID,{e});" for e in entities))
    # Dormant candidate never participates in stock gameplay owner lookup,
    # player list, stock event callbacks, stock update/save or parent linkage.
    change("game_sv_base.cpp","return C == NULL ? NULL : C->ps->getName();",f"return !C || {ns}engine_staged_client(m_server,static_cast<IClient*>(C)) || !C->ps ? NULL : C->ps->getName();")
    change("game_sv_base.cpp",'return xrCData == NULL ? "unknown" : xrCData->ps->getName();',f'return !xrCData || {ns}engine_staged_client(m_server,static_cast<IClient*>(xrCData)) || !xrCData->ps ? "unknown" : xrCData->ps->getName();')
    change("game_sv_base.cpp","return m_server->GetClientsCount();","return m_server->oxrmp_visible_clients();")
    change("game_sv_base.cpp","    if (0 == C)\n        return 0xffff;",f"    if (0 == C || {ns}engine_staged_client(m_server,static_cast<IClient*>(C)))\n        return 0xffff;")
    change("game_sv_base.cpp","CSE_Abstract* game_sv_GameState::get_entity_from_eid(u16 id) { return m_server->ID_to_entity(id); }",
           f"CSE_Abstract* game_sv_GameState::get_entity_from_eid(u16 id) {{ auto* e=m_server->ID_to_entity(id); return {ns}engine_exclude_connect(m_server,id,e)?nullptr:e; }}")
    key="game_PlayerState* game_sv_GameState::get_id(ClientID id)\n{\n    xrClientData* C = (xrClientData*)m_server->ID_to_client(id);\n    if (0 == C)"
    change("game_sv_base.cpp",key,key[:-1]+f" || {ns}engine_staged_client(m_server,static_cast<IClient*>(C)))")
    key="xr_vector<u16>* game_sv_GameState::get_children(ClientID id)\n{\n    xrClientData* C = (xrClientData*)m_server->ID_to_client(id);\n    if (0 == C)"
    change("game_sv_base.cpp",key,key[:-1]+f" || {ns}engine_staged_client(m_server,static_cast<IClient*>(C)))")
    key="void game_sv_GameState::OnEvent(NET_Packet& tNetPacket, u16 type, u32 time, ClientID sender)\n{"
    change("game_sv_base.cpp",key,key+f"\n    if ({ns}engine_staged_client(m_server,static_cast<IClient*>(m_server->ID_to_client(sender)))) return;")
    change("game_sv_base.cpp","        OnPlayerConnect(ID);",f"        if ({ns}engine_staged_client(m_server,static_cast<IClient*>(m_server->ID_to_client(ID)))) break;\n        OnPlayerConnect(ID);")
    change("game_sv_base.cpp","        OnPlayerDisconnect(ID, PlayerName, GameID);",f"        if ({ns}engine_staged_client(m_server,static_cast<IClient*>(m_server->ID_to_client(ID))) || {ns}engine_exclude_connect(m_server,GameID,m_server->ID_to_entity(GameID))) break;\n        OnPlayerDisconnect(ID, PlayerName, GameID);")
    key="        u16 id_src = tNetPacket.r_u16();\n        CSE_Abstract* e_src = get_entity_from_eid(id_src);"
    change("game_sv_base.cpp",key,f"        u16 id_src = tNetPacket.r_u16();\n        if ({ns}engine_exclude_connect(m_server,id_src,m_server->ID_to_entity(id_src)) || {ns}engine_exclude_connect(m_server,id_dest,m_server->ID_to_entity(id_dest))) break;\n        CSE_Abstract* e_src = get_entity_from_eid(id_src);")
    key="    CSE_Abstract* receiver = game->get_entity_from_eid(destination);"
    change("xrServer_process_event.cpp",key,f"    if ({ns}engine_exclude_connect(this,destination,ID_to_entity(destination))) return;\n"+key)
    # Delayed native event identities can coincide with a newly reserved
    # dormant ID. Refuse exact tracked row references before mutations/asserts,
    # including internal direct calls that do not pass through Process_event.
    key="        u16 id_src;\n        P.r_u16(id_src);"
    change("xrServer_process_event.cpp",key,key+f"\n        if ({ns}engine_exclude_connect(this,id_src,ID_to_entity(id_src))) break;",2)
    for name,result in (("reject","return false;"),("activate","return;")):
        sig=f"{'bool' if name=='reject' else 'void'} xrServer::Process_event_{name}(\n    NET_Packet& P, const ClientID sender, const u32 time, const u16 id_parent, const u16 id_entity, bool send_message)\n{{"
        change(f"xrServer_process_event_{name}.cpp",sig,sig+f"\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(ID_to_client(sender))) || {ns}engine_exclude_connect(this,id_parent,ID_to_entity(id_parent)) || {ns}engine_exclude_connect(this,id_entity,ID_to_entity(id_entity))) {result}")
    key="void xrServer::Process_event_ownership(NET_Packet& P, ClientID sender, u32 time, u16 ID, BOOL bForced)\n{"
    change("xrServer_process_event_ownership.cpp",key,key+f"\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(ID_to_client(sender)))) return;")
    key="    u16 id_parent = ID, id_entity;\n    P.r_u16(id_entity);"
    change("xrServer_process_event_ownership.cpp",key,key+f"\n    if ({ns}engine_exclude_connect(this,id_parent,ID_to_entity(id_parent)) || {ns}engine_exclude_connect(this,id_entity,ID_to_entity(id_entity))) return;")
    key="void xrServer::Process_event_destroy(NET_Packet& P, ClientID sender, u32 time, u16 ID, NET_Packet* pEPack)\n{"
    change("xrServer_process_event_destroy.cpp",key,key+f"\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(ID_to_client(sender))) || {ns}engine_exclude_connect(this,ID,ID_to_entity(ID))) return;")
    # A nested child list pointing into a dormant row is an invariant failure;
    # returning from the recursive delete would otherwise leave its loop stuck.
    key="        while (!e_dest->children.empty())"
    change("xrServer_process_event_destroy.cpp",key,f"        for (u16 child : e_dest->children) {ns}engine_require_no_staged_entity(this,child,ID_to_entity(child));\n"+key)
    for name in ("Process_update","Process_save"):
        key=f"void xrServer::{name}(NET_Packet& P, ClientID sender)\n{{"
        change("xrServer_process_update.cpp",key,key+f"\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(ID_to_client(sender)))) return;")
    key="void xrServer::Process_event(NET_Packet& P, ClientID sender)\n{"
    change("xrServer_process_event.cpp",key,key+f"\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(ID_to_client(sender)))) return;")
    key="        CSE_Abstract* E = ID_to_entity(ID);\n\n        if (E)"
    change("xrServer_process_update.cpp",key,f"        CSE_Abstract* E = ID_to_entity(ID);\n\n        if (E && !{ns}engine_exclude_connect(this, ID, E))",2)
    key="    xrClientData* CL = ID_to_client(sender);\n    CSE_Abstract* E = tpExistedEntity;"
    change("xrServer_process_spawn.cpp",key,f"    xrClientData* CL = ID_to_client(sender);\n    if ({ns}engine_staged_client(this,static_cast<IClient*>(CL)) || (tpExistedEntity && {ns}engine_exclude_connect(this,tpExistedEntity->ID,tpExistedEntity))) return nullptr;\n    CSE_Abstract* E = tpExistedEntity;")
    # Newly allocated objects also reject explicit staged IDs before stock
    # OnPreCreate; an ALife caller's borrowed existing entity is never deleted.
    key="        E->Spawn_Read(P);"
    change("xrServer_process_spawn.cpp",key,key+f"\n        if (E->ID != u16(-1) && {ns}engine_exclude_connect(this,E->ID,ID_to_entity(E->ID))) {{ F_entity_Destroy(E); return nullptr; }}")
    key="    CSE_Abstract* e_parent = 0;"
    change("xrServer_process_spawn.cpp",key,f"    if (E->ID != u16(-1) && {ns}engine_exclude_connect(this,E->ID,ID_to_entity(E->ID))) {{ if (!tpExistedEntity) F_entity_Destroy(E); return nullptr; }}\n"+key)
    key="        e_parent = ID_to_entity(E->ID_Parent);\n        if (!e_parent)"
    change("xrServer_process_spawn.cpp",key,f"        e_parent = ID_to_entity(E->ID_Parent);\n        if (e_parent && {ns}engine_exclude_connect(this,E->ID_Parent,e_parent)) {{ if (!tpExistedEntity) F_entity_Destroy(E); return nullptr; }}\n        if (!e_parent)")
    # Actual client stock take is asynchronous relative to direct local
    # server custody. Guard only the retained original NPC handoff ID right
    # before stock H_SetParent/Inventory::Take (including callbacks).
    stalker="ai/stalker/ai_stalker_events.cpp"
    change(stalker,'#include "ai_stalker.h"','#include "ai_stalker.h"\n#include "ground_loot_hooks.hpp"')
    change(stalker,"            on_after_take(_O);","            on_after_take(_O);\n            if (type == GE_TRADE_BUY) oxrmp::stock_plant_custody::bought(*this, *_O);")
    key="        if (inventory().CanTakeItem(smart_cast<CInventoryItem*>(_O)))"
    change(stalker,key,"""        const auto handoff = oxrmp::ground_native::npc_handoff_client_take(*this, id, _O, type);
        using HandoffDecision = oxrmp::managed_supply::npc_handoff::TakeDecision;
        if (handoff == HandoffDecision::fault) break;
        if (handoff != HandoffDecision::reject && inventory().CanTakeItem(smart_cast<CInventoryItem*>(_O)))""")
    # Vanilla's rejected take has never been in local inventory. Only our
    # exact verified server-detach receipt suppresses the nonexistent local
    # DropItem call, which otherwise asserts m_pInventory != nullptr.
    key="        bool just_before_destroy = !P.r_eof() && P.r_u8();"
    change(stalker,key,"        if (oxrmp::ground_native::npc_handoff_skip_unlinked_reject(*this, id, O, type)) break;\n"+key)
    return out
