"""Opt-in selective host native actor row. No generic player admission."""
from patch_prepared_guest_actor import replace

def insert(data, sig, code):
    start=sig+'\n{'
    return replace(data,start,start+'\n    '+code,'host participant native boundary '+sig)

def object_header(data):
    data=replace(data,'#define __XR_OBJECT_LIST_H__','#define __XR_OBJECT_LIST_H__\n#include <array>\n#include <atomic>\n#include <cstdint>\n#include <cstdlib>\n#include <mutex>\n#include <thread>','matched selective host list ABI')
    # A pointer and its protected tag are one atomic observation. An ID
    # fence alone can disappear after a concurrent reader fetched its old
    # private pointer. Keep ordinary lookup lock-free and never untag it.
    data=replace(data,'    IGameObject* map_NETID[0xffff];','''    struct OXRMPNetRow
    {
        std::atomic<std::uintptr_t> word{0};
        static constexpr std::uintptr_t protected_bit=1;
        static std::uintptr_t bits(const IGameObject* p) noexcept { return p?reinterpret_cast<std::uintptr_t>(p):0; }
        static IGameObject* pointer(std::uintptr_t n) noexcept
        { return n?reinterpret_cast<IGameObject*>(n):nullptr; }
        // Internal stock-map proof (including the old prepared-guest
        // full-map census) sees the exact pointer without the private tag.
        operator IGameObject*() const noexcept { return pointer(word.load()&~protected_bit); }
        IGameObject* public_value() const noexcept
        {
            const auto v=word.load();return (v&protected_bit)?nullptr:pointer(v);
        }
        bool protected_value() const noexcept { return (word.load()&protected_bit)!=0; }
        bool attach(IGameObject* object) noexcept
        {
            const auto n=bits(object);if(!n||(n&protected_bit))return false;
            std::uintptr_t empty=0;return word.compare_exchange_strong(empty,n|protected_bit);
        }
        bool exact(const IGameObject* object) const noexcept
        {
            const auto n=bits(object);return n&&!(n&protected_bit)&&word.load()==(n|protected_bit);
        }
        bool detach(IGameObject* object) noexcept
        {
            const auto n=bits(object);if(!n||(n&protected_bit))return false;
            auto expected=n|protected_bit;return word.compare_exchange_strong(expected,0);
        }
        // Stock registration/retirement must never overwrite a protected
        // slot even during its staged owner-thread bookkeeping.
        void operator=(IGameObject* object) noexcept
        {
            const auto n=bits(object);if(n&protected_bit)std::abort();
            auto old=word.load();
            do { if(old&protected_bit)std::abort(); }
            while(!word.compare_exchange_weak(old,n));
        }
    };
    static_assert(std::atomic<std::uintptr_t>::is_always_lock_free,"matched native pointer map");
    static_assert(sizeof(OXRMPNetRow)==sizeof(IGameObject*)&&alignof(OXRMPNetRow)==alignof(IGameObject*),"matched map row layout");
    OXRMPNetRow map_NETID[0xffff];''','atomic tagged native host map')
    data=replace(data,'    u32 statsFrame;', '''    u32 statsFrame;
    // At most three independent protected CActor map-only rows. Insertion
    // and removal are serialized on a single native owner thread; queries
    // and stock ordinary ID lookup do not acquire this writer mutex.
    struct OXRMPHostRow {
        std::atomic<u16> id{u16(-1)};
        std::atomic<IGameObject*> ptr{nullptr};
    };
    std::array<OXRMPHostRow,3> oxrmp_host_participants;
    std::mutex oxrmp_host_row_mutex;
    std::thread::id oxrmp_host_row_thread{};
    bool OXRMP_ProtectsHostParticipant(const IGameObject*) const noexcept;''','host participant bank')
    data=replace(data,'    void net_Register(IGameObject* O);','''    bool OXRMP_IsHostParticipantID(u16 id) const noexcept {
        if(id==u16(-1))return false;
        if(map_NETID[id].protected_value())return true;
        for(const auto& row:oxrmp_host_participants)if(row.id.load()==id)return true;
        return false;
    }
    bool OXRMP_HasHostParticipantRow() const noexcept {
        for(const auto& row:oxrmp_host_participants)
            if(row.id.load()!=u16(-1)||row.ptr.load())return true;
        return false;
    }
    bool OXRMP_CanRegisterHostParticipantID(u16);
    bool OXRMP_HostParticipantsMatch(const IGameObject* const*,u32);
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
    if b'for (const auto* row : map_NETID)' in data:
        data=replace(data,'        for (const auto* row : map_NETID) if (row) return false;',
            '        if (OXRMP_HasHostParticipantRow()) return false;\n        for (const auto& row : map_NETID) if (row) return false;','matched prepared empty-map proof includes all protected rows')
    return replace(data,'        return (map_NETID[ID]);','        auto* const found=map_NETID[ID].public_value();\n        return OXRMP_IsHostParticipantID(ID)?nullptr:found;','atomic private pointer never escapes ordinary lookup')

def object_list(data):
    guest=' || OXRMP_HasPreparedGuestRow()' if b'OXRMP_RegisterPreparedGuest' in data else ''
    data=replace(data,'    ZeroMemory(map_NETID, 0xffff * sizeof(IGameObject*));',
        '    // The matched atomic map initializes each word to zero.','do not byte-clear atomics')
    if guest:
        for sig in ('bool CObjectList::OXRMP_RegisterPreparedGuest(IGameObject* object)',
                    'bool CObjectList::OXRMP_UnregisterPreparedGuest(IGameObject* object) noexcept'):
            data=insert(data,sig,'std::lock_guard<std::mutex> lock(oxrmp_host_row_mutex);')
    new='''static_assert(alignof(IGameObject)>=2,"native protected pointer tag requires aligned objects");
bool CObjectList::OXRMP_ProtectsHostParticipant(const IGameObject* object) const noexcept
{
    if(!object)return false;
    if(OXRMP_IsHostParticipantID(object->ID()))return true;
    for(const auto& row:oxrmp_host_participants)if(row.ptr.load()==object)return true;
    return false;
}
static bool oxrmp_host_row_dormant(const IGameObject* object)
{
    return object && !object->getReady() && !object->getDestroy() && !object->getEnabled() && !object->getVisible() &&
        !const_cast<IGameObject*>(object)->processing_enabled() && !object->H_Parent();
}
// Pre-allocation readback on the same writer thread. Never return the
// private native map pointer, even for an already occupied protected ID.
bool CObjectList::OXRMP_CanRegisterHostParticipantID(u16 id)
{
    if(!id||id==u16(-1))return false;
    std::lock_guard<std::mutex> lock(oxrmp_host_row_mutex);
    const auto caller=std::this_thread::get_id();
    if((oxrmp_host_row_thread!=std::thread::id{}&&oxrmp_host_row_thread!=caller) ||
       OXRMP_IsHostParticipantID(id)'''+guest+''' || map_NETID[id])return false;
    for(const auto& row:oxrmp_host_participants)if(row.id.load()==u16(-1)&&!row.ptr.load())return true;
    return false;
}
bool CObjectList::OXRMP_HostParticipantsMatch(const IGameObject* const* expected,u32 count)
{
    if(count>oxrmp_host_participants.size()||(count&&!expected))return false;
    std::lock_guard<std::mutex> lock(oxrmp_host_row_mutex);
    const auto caller=std::this_thread::get_id();
    if((oxrmp_host_row_thread!=std::thread::id{}&&oxrmp_host_row_thread!=caller)'''+guest+''')return false;
    for(u32 n=0;n<count;++n){
        if(!expected[n]||!OXRMP_ExactHostParticipant(expected[n]))return false;
        for(u32 i=0;i<n;++i)if(expected[i]==expected[n]||expected[i]->ID()==expected[n]->ID())return false;
    }
    u32 actual=0;
    for(const auto& row:oxrmp_host_participants){
        const auto id=row.id.load();const auto* ptr=row.ptr.load();
        if(id==u16(-1)&&!ptr)continue;
        if(!ptr||!id||id==u16(-1))return false;
        bool found=false;for(u32 n=0;n<count;++n)if(expected[n]==ptr&&expected[n]->ID()==id)found=true;
        if(!found)return false;
        ++actual;
    }
    // Exact registration census includes every tagged map word, not just
    // the marker bank. This full pass is allocation-time only; public
    // ordinary lookup remains constant-time and never returns a tag.
    for(u32 id=0;id<0xffff;++id)if(map_NETID[id].protected_value()){
        bool found=false;for(u32 n=0;n<count;++n)if(expected[n]->ID()==id)found=true;
        if(!found)return false;
    }
    return actual==count;
}
bool CObjectList::OXRMP_RegisterHostParticipant(IGameObject* object)
{
    if (!object || !object->ID() || object->ID()==u16(-1) || !oxrmp_host_row_dormant(object)) return false;
    std::lock_guard<std::mutex> lock(oxrmp_host_row_mutex);
    const auto caller=std::this_thread::get_id();
    if ((oxrmp_host_row_thread!=std::thread::id{}&&oxrmp_host_row_thread!=caller) ||
        OXRMP_ProtectsHostParticipant(object)'''+guest+''' || map_NETID[object->ID()]) return false;
    OXRMPHostRow* available=nullptr;
    for(auto& row:oxrmp_host_participants) {
        if(row.id.load()==object->ID()||row.ptr.load()==object)return false;
        if(!available&&row.id.load()==u16(-1)&&!row.ptr.load())available=&row;
    }
    if(!available)return false;
    const auto id=object->ID();
    available->id.store(id);
    if(!map_NETID[id].attach(object)){available->id.store(u16(-1));return false;}
    available->ptr.store(object);
    if (OXRMP_ExactHostParticipant(object)){oxrmp_host_row_thread=caller;return true;}
    if(!map_NETID[id].detach(object))std::abort();
    available->ptr.store(nullptr);
    available->id.store(u16(-1));
    return false;
}
bool CObjectList::OXRMP_ExactHostParticipant(const IGameObject* object) const noexcept
{
    if(!object||!object->ID()||object->ID()==u16(-1)||!oxrmp_host_row_dormant(object))return false;
    const auto id=object->ID();
    unsigned matching=0;
    for(const auto& row:oxrmp_host_participants){
        const auto rid=row.id.load();const auto ptr=row.ptr.load();
        if(rid!=id&&ptr!=object)continue;
        if(rid!=id||ptr!=object)return false;
        ++matching;
    }
    if(matching!=1||!map_NETID[id].exact(object))return false;
    auto absent=[object](const auto& queue){return std::find(queue.begin(),queue.end(),object)==queue.end();};
    if (!absent(objects_active)||!absent(objects_sleeping)||!absent(destroy_queue)||!absent(m_primary_crows)) return false;
    for (const auto& queue:m_secondary_crows) if (!absent(queue)) return false;
    return true;
}
bool CObjectList::OXRMP_UnregisterHostParticipant(IGameObject* object) noexcept
{
    std::lock_guard<std::mutex> lock(oxrmp_host_row_mutex);
    if(oxrmp_host_row_thread!=std::this_thread::get_id()||!OXRMP_ExactHostParticipant(object))return false;
    const auto id=object->ID();
    for(auto& row:oxrmp_host_participants)if(row.ptr.load()==object&&row.id.load()==id){
        if(!map_NETID[id].detach(object))return false;
        row.ptr.store(nullptr);row.id.store(u16(-1));
        if(!OXRMP_HasHostParticipantRow())oxrmp_host_row_thread={};
        return !OXRMP_IsHostParticipantID(id)&&!OXRMP_ProtectsHostParticipant(object)&&!map_NETID[id];
    }
    return false;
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
        '\nclass CInventoryOwner;\nnamespace oxrmp::native_guest { class HostParticipant; }\nnamespace oxrmp::managed_supply { class LocalPM; template<class> class LocalStock; class LocalEcho; class LocalJacket; }','narrow inventory owner declaration')
    out[path]=replace(data,'    friend class CInventoryOwner;',
        '    friend class CInventoryOwner;\n    friend class oxrmp::native_guest::HostParticipant;\n    friend class oxrmp::managed_supply::LocalPM;\n    template<class> friend class oxrmp::managed_supply::LocalStock;\n    friend class oxrmp::managed_supply::LocalEcho;\n    friend class oxrmp::managed_supply::LocalJacket;','exact fresh private inventory backlink')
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
