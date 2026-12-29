"""Explicit full-kit deny-only native Game/actor registration role. No raw gameplay packets."""
from patch_prepared_guest_actor import replace
from patch_coop_background import edits as background_edits

def guard(data, signature, result="return;", predicate="OXRMP_PreparedGuestFrontend()"):
    old=signature+"\n{"
    return replace(data,old,old+"\n    if ("+predicate+") "+result,"persistent frontend stock boundary: "+signature)

def edits(root, prior, level, net):
    out={};engine=root/"src/xrEngine";game=root/"src/xrGame";physics=root/"src/xrPhysics"
    def source(path):
        return prior[path] if path in prior else path.read_bytes()
    path=engine/"xr_object_list.h"
    data=replace(source(path),"    u32 statsFrame;", """    u32 statsFrame;
    // Exact private NETID-only guest row. Never present in stock active,
    // sleeping, crow or destroy list. Full matched xrEngine ABI only.
    IGameObject* oxrmp_prepared_guest{};
    u16 oxrmp_prepared_guest_id{0xffff};""","native list role owner")
    data=replace(data,"    bool OXRMP_EmptyRegistration() const noexcept\n    {", """    bool OXRMP_HasPreparedGuestRow() const noexcept { return oxrmp_prepared_guest != nullptr; }
    bool OXRMP_RegisterPreparedGuest(IGameObject*);
    bool OXRMP_ExactPreparedGuest(const IGameObject*) const noexcept;
    bool OXRMP_UnregisterPreparedGuest(IGameObject*) noexcept;
    bool OXRMP_EmptyRegistration() const noexcept
    {
        if (oxrmp_prepared_guest || oxrmp_prepared_guest_id!=u16(-1)) return false;""","exact private registration and inverse")
    data=replace(data,"        if (ID == u16(-1))\n            return (0);", "        if (ID == u16(-1) || (oxrmp_prepared_guest && ID==oxrmp_prepared_guest_id))\n            return (0);", "hide protected native row from generic stock ID lookup; exact owner still sees true map row")
    out[path]=data
    path=engine/"xr_object_list.cpp";data=source(path)
    data=replace(data,"CObjectList::~CObjectList()\n{","CObjectList::~CObjectList()\n{\n    R_ASSERT(!oxrmp_prepared_guest && oxrmp_prepared_guest_id==u16(-1));","owner must explicitly erase private row before stock destruction")
    data=replace(data,"void CObjectList::net_Register(IGameObject* O)\n{","""bool CObjectList::OXRMP_RegisterPreparedGuest(IGameObject* object)
{
    if (!object || !OXRMP_EmptyRegistration() || !object->ID() || object->ID()==u16(-1) ||
        object->getReady() || object->getDestroy() || object->processing_enabled() || object->H_Parent()) return false;
    const auto id=object->ID();
    map_NETID[id]=object;oxrmp_prepared_guest=object;oxrmp_prepared_guest_id=id;
    if (OXRMP_ExactPreparedGuest(object)) return true;
    map_NETID[id]=nullptr;oxrmp_prepared_guest=nullptr;oxrmp_prepared_guest_id=u16(-1);return false;
}
bool CObjectList::OXRMP_ExactPreparedGuest(const IGameObject* object) const noexcept
{
    if (!object || object!=oxrmp_prepared_guest || !oxrmp_prepared_guest_id || oxrmp_prepared_guest_id==u16(-1) ||
        object->ID()!=oxrmp_prepared_guest_id || map_NETID[oxrmp_prepared_guest_id]!=object ||
        !objects_active.empty() || !objects_sleeping.empty() || !destroy_queue.empty() || !m_primary_crows.empty()) return false;
    for (const auto& queue:m_secondary_crows) if (!queue.empty()) return false;
    for (auto id=0u;id<0xffffu;++id) if (map_NETID[id]!=(id==oxrmp_prepared_guest_id?object:nullptr)) return false;
    return !object->getReady() && !object->getDestroy() && !const_cast<IGameObject*>(object)->processing_enabled() && !object->H_Parent();
}
bool CObjectList::OXRMP_UnregisterPreparedGuest(IGameObject* object) noexcept
{
    if (!OXRMP_ExactPreparedGuest(object)) return false;
    map_NETID[oxrmp_prepared_guest_id]=nullptr;oxrmp_prepared_guest=nullptr;oxrmp_prepared_guest_id=u16(-1);
    return OXRMP_EmptyRegistration();
}
void CObjectList::net_Register(IGameObject* O)
{""","actual checked stock NETID map insertion and same-pointer removal, no stock lifecycle")
    for signature in ("void CObjectList::net_Register(IGameObject* O)","void CObjectList::net_Unregister(IGameObject* O)",
        "void CObjectList::o_activate(IGameObject* O)","void CObjectList::o_sleep(IGameObject* O)","void CObjectList::o_crow(IGameObject* O)",
        "void CObjectList::register_object_to_destroy(IGameObject* object_to_destroy)","void CObjectList::Update(bool bForce)",
        "void CObjectList::Load()","void CObjectList::Unload()","IGameObject* CObjectList::Create(pcstr name)","void CObjectList::Destroy(IGameObject* game_obj)"):
        data=replace(data,signature+"\n{",signature+"\n{\n    R_ASSERT(!oxrmp_prepared_guest);","no generic stock mutation of native guest list: "+signature)
    data=guard(data,"void CObjectList::net_Import(NET_Packet* Packet)",predicate="oxrmp_prepared_guest")
    data=guard(data,"u32 CObjectList::net_Export(NET_Packet* _Packet, u32 start, u32 max_object_size)","return o_count();","oxrmp_prepared_guest")
    out[path]=data
    path=engine/"IGame_Level.cpp";data=source(path)
    for signature in ("void IGame_Level::SetEntity(IGameObject* O)","void IGame_Level::SetViewEntity(IGameObject* O)"):
        data=replace(data,signature+"\n{",signature+"\n{\n    if (Objects.OXRMP_HasPreparedGuestRow()) { R_ASSERT(!O && !pCurrentEntity && !pCurrentViewEntity); return; }","no stock view/actor callback for registered guest row")
    out[path]=data
    path=game/"Level.h";data=source(path)
    data=replace(data,"    void SetControlEntity(IGameObject* O) { pCurrentControlEntity = O; }", "    void SetControlEntity(IGameObject* O) { if (OXRMP_PreparedGuestFrontend()) { R_ASSERT(!O && !pCurrentControlEntity); return; } pCurrentControlEntity = O; }","no generic stock control during explicit frontend")
    data=replace(data,"    bool OXRMP_PreparedGuestFrontend() const noexcept;", """    bool OXRMP_PreparedGuestFrontend() const noexcept;
    bool OXRMP_SetPreparedLevelName(pcstr name);""","actual verified local static map name")
    out[path]=data
    level=replace(level,'#include "prepared_guest_task_role.inc"','#include "prepared_guest_task_role.inc"\n#include "persistent_guest_frontend.hpp"\n#include "oxrmp/cop_campaign_maps.hpp"',"restrictive queue role before stock level manager")
    level=replace(level,"    const auto oxrmp_task_role=oxrmp::guest_task::detail::Scope::consume();", """    auto oxrmp_task_role=oxrmp::guest_task::detail::Scope::consume();
    const auto oxrmp_frontend=oxrmp::guest_frontend::claim_level(this);
    if (oxrmp_frontend==oxrmp::guest_frontend::Claim::refused ||
        (oxrmp_frontend==oxrmp::guest_frontend::Claim::restricted && oxrmp_task_role!=oxrmp::guest_task::Decision::stock)) std::abort();
    if (oxrmp_frontend==oxrmp::guest_frontend::Claim::restricted) oxrmp_task_role=oxrmp::guest_task::Decision::prepared_frontend;""","consume exact deny-only pending route, no implicit native admission")
    # Keep ordinary static/normal CLevel construction unchanged. For explicit
    # frontend only suppress the stock global first-person weapon HUD (not
    # CHUDManager itself, which is already the actual inert tagged instance).
    level=replace(level,"    g_player_hud = xr_new<player_hud>();\n    g_player_hud->load_default();","""    if (!OXRMP_PreparedGuestFrontend()) {
        g_player_hud = xr_new<player_hud>();
        g_player_hud->load_default();
    } else R_ASSERT(!g_player_hud);""","no singleton stock weapon HUD on prepared frontend")
    level=replace(level,"    oxrmp::static_surface::destroyed(this);","""    oxrmp::static_surface::destroyed(this);
    if (OXRMP_PreparedGuestFrontend())
        R_ASSERT(!game && !physics_world() && Objects.OXRMP_EmptyRegistration() && !g_actor &&
            !CurrentEntity() && !CurrentControlEntity() && !CurrentViewEntity());""","exact native owner must retire before ordinary Level destructor")
    level=replace(level,"shared_str CLevel::name() const { return map_data.m_name; }","""bool CLevel::OXRMP_SetPreparedLevelName(pcstr name)
{
    // Called after independent local Ticket/CFORM and mounted world proof,
    // never from a stock packet. Do not mark native network map sync loaded.
    if (!OXRMP_PreparedGuestFrontend() || !pLevel || !name || game || Server || bReady ||
        !oxrmp::cop_campaign_maps::has_name(name) ||
        (map_data.m_name.c_str() && *map_data.m_name.c_str() && xr_strcmp(map_data.m_name.c_str(),name))) return false;
    map_data.m_name=name;
    return true;
}
shared_str CLevel::name() const { return map_data.m_name; }""","actual loaded native Level name, not a network admission flag")
    for sig in ("void CLevel::cl_Process_Event(u16 dest, u16 type, NET_Packet& P)","void CLevel::ProcessGameEvents()"):
        level=guard(level,sig)
    for sig in ("void CLevel::remove_objects()","void CLevel::ClientSend()","void CLevel::ClientSave()",
        "void CLevel::Send(NET_Packet& P, u32 dwFlags, u32 dwTimeout)","void CLevel::net_Update()"):
        net=guard(net,sig)
    net=guard(net,"u32 CLevel::Objects_net_Save(NET_Packet* _Packet, u32 start, u32 max_object_size)","return 0;")
    path=game/"Level_network_messages.cpp";data=source(path)
    data=guard(data,"void CLevel::ClientReceive()")
    data=replace(data,"void CLevel::OnMessage(void* data, u32 size) { IPureClient::OnMessage(data, size); };",
                 "void CLevel::OnMessage(void* data, u32 size) { if (!OXRMP_PreparedGuestFrontend()) IPureClient::OnMessage(data, size); };","no raw native ingress")
    out[path]=data
    path=game/"Level_network_spawn.cpp";data=source(path)
    for sig in ("void CLevel::cl_Process_Spawn(NET_Packet& P)","void CLevel::g_cl_Spawn(LPCSTR name, u8 rp, u16 flags, Fvector pos)",
        "void CLevel::g_sv_Spawn(CSE_Abstract* E)","void CLevel::ProcessGameSpawns()"):
        data=guard(data,sig)
    out[path]=data
    path=game/"Level_start.cpp";out[path]=guard(source(path),"void CLevel::InitializeClientGame(NET_Packet& P)")
    path=game/"Level_network_start_client.cpp";out[path]=guard(source(path),"void CLevel::ClientSendProfileData()")
    path=game/"Level_SLS_Save.cpp";out[path]=guard(source(path),"void CLevel::net_Save(LPCSTR name) // Game Save")
    path=game/"Level_SLS_Load.cpp";out[path]=guard(source(path),"void CLevel::net_Load(LPCSTR name) // Game Load")
    path=physics/"CMakeLists.txt";out[path]=source(path)+b'\ntarget_compile_definitions(xrPhysics PRIVATE OXRMP_PERSISTENT_GUEST_FRONTEND=1)\n'
    focus=background_edits(root,{**prior,**out})
    if set(focus).intersection(out):raise SystemExit("Unexpected native cooperative focus source overlap")
    out.update(focus)
    return out,level,net
