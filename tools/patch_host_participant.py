"""Opt-in selective host native actor row. No generic player admission."""
from patch_prepared_guest_actor import replace

def insert(data, sig, code):
    start=sig+'\n{'
    return replace(data,start,start+'\n    '+code,'host participant native boundary '+sig)

def object_header(data):
    data=replace(data,'#define __XR_OBJECT_LIST_H__','#define __XR_OBJECT_LIST_H__\n#include <atomic>\n#include <cstdlib>','matched selective host list ABI')
    data=replace(data,'    u32 statsFrame;', '''    u32 statsFrame;
    // One exact private host CActor map-only row. Stock active/sleeping lists
    // and ordinary IDs are unaffected. Owner-thread insertion/removal only.
    std::atomic<u16> oxrmp_host_participant_id{u16(-1)};
    std::atomic<IGameObject*> oxrmp_host_participant_ptr{nullptr};
    bool OXRMP_ProtectsHostParticipant(const IGameObject*) const noexcept;''','host participant slot')
    data=replace(data,'    void net_Register(IGameObject* O);','''    bool OXRMP_IsHostParticipantID(u16 id) const noexcept {
        return id!=u16(-1) && id==oxrmp_host_participant_id.load(std::memory_order_acquire);
    }
    bool OXRMP_HasHostParticipantRow() const noexcept {
        return oxrmp_host_participant_id.load(std::memory_order_acquire)!=u16(-1) ||
            oxrmp_host_participant_ptr.load(std::memory_order_acquire)!=nullptr;
    }
    bool OXRMP_RegisterHostParticipant(IGameObject*);
    bool OXRMP_ExactHostParticipant(const IGameObject*) const noexcept;
    bool OXRMP_UnregisterHostParticipant(IGameObject*) noexcept;
    bool OXRMP_IsHostParticipant(const IGameObject* object) const noexcept { return OXRMP_ProtectsHostParticipant(object); }
    void net_Register(IGameObject* O);''','private map owner API')
    # Compose with either pristine or explicit prepared frontend ID filtering.
    if b'if (ID == u16(-1))' in data:
        data=replace(data,'        if (ID == u16(-1))','        if (ID == u16(-1) || OXRMP_IsHostParticipantID(ID))','hide private host row')
    else:
        data=replace(data,'        if (ID == u16(-1) || (oxrmp_prepared_guest && ID==oxrmp_prepared_guest_id))',
            '        if (ID == u16(-1) || OXRMP_IsHostParticipantID(ID) || (oxrmp_prepared_guest && ID==oxrmp_prepared_guest_id))','hide both role rows')
    return replace(data,'        return (map_NETID[ID]);','        auto* const found=map_NETID[ID];\n        return OXRMP_IsHostParticipantID(ID)?nullptr:found;','never expose concurrent retiring host row')

def object_list(data):
    guest=' || OXRMP_HasPreparedGuestRow()' if b'OXRMP_RegisterPreparedGuest' in data else ''
    new='''bool CObjectList::OXRMP_ProtectsHostParticipant(const IGameObject* object) const noexcept
{
    return object && (object==oxrmp_host_participant_ptr.load(std::memory_order_acquire) || OXRMP_IsHostParticipantID(object->ID()));
}
static bool oxrmp_host_row_dormant(const IGameObject* object)
{
    return object && !object->getReady() && !object->getDestroy() && !object->getEnabled() && !object->getVisible() &&
        !const_cast<IGameObject*>(object)->processing_enabled() && !object->H_Parent();
}
bool CObjectList::OXRMP_RegisterHostParticipant(IGameObject* object)
{
    if (!object || OXRMP_HasHostParticipantRow()'''+guest+''' || !object->ID() || object->ID()==u16(-1) ||
        map_NETID[object->ID()] || !oxrmp_host_row_dormant(object)) return false;
    const auto id=object->ID();
    oxrmp_host_participant_id.store(id,std::memory_order_release);
    map_NETID[id]=object;
    oxrmp_host_participant_ptr.store(object,std::memory_order_release);
    if (OXRMP_ExactHostParticipant(object)) return true;
    map_NETID[id]=nullptr;
    oxrmp_host_participant_ptr.store(nullptr,std::memory_order_release);
    oxrmp_host_participant_id.store(u16(-1),std::memory_order_release);
    return false;
}
bool CObjectList::OXRMP_ExactHostParticipant(const IGameObject* object) const noexcept
{
    if (!object || object!=oxrmp_host_participant_ptr.load(std::memory_order_acquire)) return false;
    const auto id=oxrmp_host_participant_id.load(std::memory_order_acquire);
    if (!id || id==u16(-1) || object->ID()!=id || map_NETID[id]!=object || !oxrmp_host_row_dormant(object)) return false;
    auto absent=[object](const auto& queue){return std::find(queue.begin(),queue.end(),object)==queue.end();};
    if (!absent(objects_active)||!absent(objects_sleeping)||!absent(destroy_queue)||!absent(m_primary_crows)) return false;
    for (const auto& queue:m_secondary_crows) if (!absent(queue)) return false;
    return true;
}
bool CObjectList::OXRMP_UnregisterHostParticipant(IGameObject* object) noexcept
{
    if (!OXRMP_ExactHostParticipant(object)) return false;
    const auto id=object->ID();
    map_NETID[id]=nullptr;
    oxrmp_host_participant_ptr.store(nullptr,std::memory_order_release);
    oxrmp_host_participant_id.store(u16(-1),std::memory_order_release);
    return !OXRMP_HasHostParticipantRow() && !map_NETID[id];
}
void CObjectList::net_Register(IGameObject* O)
{'''
    data=replace(data,'void CObjectList::net_Register(IGameObject* O)\n{',new,'actual host row + exact inverse')
    for sig,arg in [('net_Register(IGameObject* O)','O'),('net_Unregister(IGameObject* O)','O'),
        ('o_activate(IGameObject* O)','O'),('o_sleep(IGameObject* O)','O'),('SingleUpdate(IGameObject* O)','O'),
        ('o_crow(IGameObject* O)','O'),('o_remove(Objects& v, IGameObject* O)','O'),
        ('register_object_to_destroy(IGameObject* object_to_destroy)','object_to_destroy'),('Destroy(IGameObject* game_obj)','game_obj')]:
        data=insert(data,'void CObjectList::'+sig,'if (OXRMP_ProtectsHostParticipant('+arg+')) std::abort();')
    for sig in ('CObjectList::~CObjectList()','void CObjectList::Load()','void CObjectList::Unload()'):
        data=insert(data,sig,'if (OXRMP_HasHostParticipantRow()) std::abort();')
    return data

def edits(root,prior,level):
    out={};engine=root/'src/xrEngine';game=root/'src/xrGame'
    def source(path): return prior[path] if path in prior else path.read_bytes()
    path=engine/'xr_object_list.h';out[path]=object_header(source(path))
    path=engine/'xr_object_list.cpp';out[path]=object_list(source(path))
    path=engine/'IGame_Level.cpp';data=source(path)
    for method in ('SetEntity','SetViewEntity'):
        data=insert(data,'void IGame_Level::'+method+'(IGameObject* O)','if (Objects.OXRMP_IsHostParticipant(O)) std::abort();')
    out[path]=data
    path=game/'Level.h';data=source(path)
    if b'void SetControlEntity(IGameObject* O) { pCurrentControlEntity = O; }' in data:
        data=replace(data,'void SetControlEntity(IGameObject* O) { pCurrentControlEntity = O; }',
            'void SetControlEntity(IGameObject* O) { if (Objects.OXRMP_IsHostParticipant(O)) std::abort(); pCurrentControlEntity = O; }','no control takeover')
    else:
        data=replace(data,'void SetControlEntity(IGameObject* O) { if (OXRMP_PreparedGuestFrontend())',
            'void SetControlEntity(IGameObject* O) { if (Objects.OXRMP_IsHostParticipant(O)) std::abort(); if (OXRMP_PreparedGuestFrontend())','both role control guards')
    out[path]=data
    level=insert(level,'void CLevel::cl_Process_Event(u16 dest, u16 type, NET_Packet& P)','''if (Objects.OXRMP_IsHostParticipantID(dest)) return;
    if (Objects.OXRMP_HasHostParticipantRow() &&
        (type==GE_OWNERSHIP_TAKE || type==GE_OWNERSHIP_REJECT || type==GE_TRADE_BUY || type==GE_TRADE_SELL))
    {
        if (P.r_elapsed()<sizeof(u16)) return;
        const auto pos=P.r_tell();const auto child=P.r_u16();P.r_seek(pos);
        if (Objects.OXRMP_IsHostParticipantID(child)) return;
    }''')
    level=replace(level,'        u16 id = P.r_u16();\n        P.r_seek(pos);\n        bool ok = true;',
        '        u16 id = P.r_u16();\n        P.r_seek(pos);\n        if (Objects.OXRMP_IsHostParticipantID(id)) return;\n        bool ok = true;','no nested ownership event targeting private row')
    path=game/'Level_network_spawn.cpp';out[path]=insert(source(path),'void CLevel::g_sv_Spawn(CSE_Abstract* E)',
        'if (E && Objects.OXRMP_IsHostParticipantID(E->ID)) { oxrmp::remote_scene::cancel_source(E); return; }')
    path=game/'Actor.h';data=replace(source(path),'namespace oxrmp::guest_actor { class Prepared; class PreparedView; }',
        'namespace oxrmp::guest_actor { class Prepared; class PreparedView; }\nnamespace oxrmp::native_guest { class HostParticipant; }','narrow native owner declaration')
    out[path]=replace(data,'    friend class oxrmp::guest_actor::Prepared;',
        '    friend class oxrmp::guest_actor::Prepared;\n    friend class oxrmp::native_guest::HostParticipant;','private detached constructor, no generic factory')
    path=game/'Inventory.h';data=replace(source(path),'\nclass CInventoryOwner;',
        '\nclass CInventoryOwner;\nnamespace oxrmp::native_guest { class HostParticipant; }\nnamespace oxrmp::managed_supply { class LocalPM; class LocalEcho; class LocalJacket; }','narrow inventory owner declaration')
    out[path]=replace(data,'    friend class CInventoryOwner;',
        '    friend class CInventoryOwner;\n    friend class oxrmp::native_guest::HostParticipant;\n    friend class oxrmp::managed_supply::LocalPM;\n    friend class oxrmp::managed_supply::LocalEcho;\n    friend class oxrmp::managed_supply::LocalJacket;','exact fresh private inventory backlink')
    path=game/'InventoryOwner.h';out[path]=replace(source(path),'class CInventoryOwner : public CAttachmentOwner\n{',
        'namespace oxrmp::native_guest { class HostParticipant; }\nclass CInventoryOwner : public CAttachmentOwner\n{\n    friend class oxrmp::native_guest::HostParticipant;','independent private empty owner state')
    path=game/'alife_registry_wrapper.h'
    out[path]=replace(source(path),'    IC void init(u16 id) { holder_id = id; }',
        '    IC void init(u16 id) { holder_id = id; }\n    bool OXRMP_UnboundRegistry() const noexcept { return holder_id==u16(-1)&&local_registry.empty(); }',
        'read-only proof of the original uninitialized ALife registry wrapper')
    path=game/'alife_registry_wrappers.h'
    out[path]=replace(source(path),'class CInfoPortionWrapper : public CALifeRegistryWrapperObject<CALifeRegistryWrapper<CInfoPortionRegistry>>\n{\n};',
        """class CActor;
namespace oxrmp::native_guest { class HostParticipant; }
class CInfoPortionWrapper : public CALifeRegistryWrapperObject<CALifeRegistryWrapper<CInfoPortionRegistry>>
{
    // Private NativeHostParticipant owner only. Never published into the
    // canonical ALife info registry keyed by transient server ID. Ordinary
    // stock callbacks and registry() behavior remain unchanged.
    friend class oxrmp::native_guest::HostParticipant;
    const CActor* oxrmp_survival_owner{};
    u16 oxrmp_survival_id{u16(-1)};
    KNOWN_INFO_VECTOR oxrmp_survival_infos;
};""",'detached native survival INFO_DATA owner without canonical ALife flags')
    return out,level
