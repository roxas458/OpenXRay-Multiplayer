"""Static audit of the optional three-row native object map (no compilation)."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
sys.path.insert(0,str(r/'tools'))
import patch_host_participant as patch
def read(n):return(r/n).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:
        at=s.find(t,i);assert at>=0,t
        i=at+len(t)
head=(engine/'src/xrEngine/xr_object_list.h').read_bytes()
cpp=(engine/'src/xrEngine/xr_object_list.cpp').read_bytes()
h=patch.object_header(head).decode(encoding='utf-8-sig')
c=patch.object_list(cpp).decode(encoding='utf-8-sig')
ordered(h,'std::atomic<std::uintptr_t> word{0}','protected_bit=1','operator IGameObject*() const noexcept',
        'pointer(word.load()&~protected_bit)','IGameObject* public_value()','const auto v=word.load()',
        '(v&protected_bit)?nullptr:pointer(v)','bool attach','compare_exchange_strong(empty,n|protected_bit)',
        'bool exact','word.load()==(n|protected_bit)','bool detach','compare_exchange_strong(expected,0)',
        'void operator=(IGameObject* object)','old&protected_bit','compare_exchange_weak(old,n)',
        'is_always_lock_free','sizeof(OXRMPNetRow)==sizeof(IGameObject*)','alignof(OXRMPNetRow)==alignof(IGameObject*)',
        'std::array<OXRMPHostRow,3>','std::mutex oxrmp_host_row_mutex',
        'OXRMP_IsHostParticipantID(u16 id)','map_NETID[id].protected_value()',
        'OXRMP_HasHostParticipantRow()','row.id.load()!=u16(-1)||row.ptr.load()')
lookup=h.split('IGameObject* net_Find(u16 ID) const',1)[1].split('void o_crow',1)[0]
ordered(lookup,'OXRMP_IsHostParticipantID(ID)','map_NETID[ID].public_value()','OXRMP_IsHostParticipantID(ID)?nullptr:found')
assert 'return (map_NETID[ID])' not in lookup and 'ZeroMemory(map_NETID' not in c
assert 'static_assert(alignof(IGameObject)>=2' in c
ordered(c,'bool CObjectList::OXRMP_RegisterHostParticipant','std::lock_guard<std::mutex> lock',
        'oxrmp_host_row_thread!=caller','OXRMP_ProtectsHostParticipant(object)',
        'row.id.load()==object->ID()||row.ptr.load()==object','row.id.load()==u16(-1)&&!row.ptr.load()',
        'available->id.store(id)','map_NETID[id].attach(object)','available->ptr.store(object)',
        'OXRMP_ExactHostParticipant(object)','map_NETID[id].detach(object)','available->id.store(u16(-1))')
exact=c.split('bool CObjectList::OXRMP_ExactHostParticipant',1)[1].split('bool CObjectList::OXRMP_UnregisterHostParticipant',1)[0]
ordered(exact,'rid!=id&&ptr!=object','rid!=id||ptr!=object','++matching','matching!=1||!map_NETID[id].exact(object)',
        'absent(objects_active)','absent(objects_sleeping)','absent(destroy_queue)','absent(m_primary_crows)','m_secondary_crows')
unregister=c.split('bool CObjectList::OXRMP_UnregisterHostParticipant',1)[1].split('void CObjectList::net_Register',1)[0]
ordered(unregister,'lock(oxrmp_host_row_mutex)','oxrmp_host_row_thread!=std::this_thread::get_id()',
        '!OXRMP_ExactHostParticipant(object)','row.ptr.load()==object&&row.id.load()==id','map_NETID[id].detach(object)',
        'row.ptr.store(nullptr);row.id.store(u16(-1))','if(!OXRMP_HasHostParticipantRow())oxrmp_host_row_thread={}',
        '!OXRMP_IsHostParticipantID(id)&&!OXRMP_ProtectsHostParticipant(object)&&!map_NETID[id]')
for token in ('map_NETID[O->ID()] = O;','map_NETID[O->ID()] = NULL;'):
    assert token in c
assert 'map_NETID[0xffff]' in h
# The original pinned map only has stock ordinary writes and lookup.
# None of those bypassed the wrapper, and the composed prepared frontend
# empty-map census now sees ALL internal tagged rows instead of using a
# range-loop that deduces the old raw pointer element type.
world=read('tools/patch_prepared_guest_world.py')
front=read('tools/patch_persistent_guest_frontend.py')
assert 'for (const auto* row : map_NETID) if (row) return false;' in world
assert 'map_NETID[id]!=(id==oxrmp_prepared_guest_id?object:nullptr)' in front
patch_source=read('tools/patch_host_participant.py')
assert 'for (const auto& row : map_NETID) if (row) return false;' in patch_source
assert "if guest:" in patch_source and "OXRMP_UnregisterPreparedGuest" in patch_source
# The higher-level actual native actor admission stays single-active.
owner=read('adapters/openxray16/native_host_participant.inc')
assert 'level->Objects.OXRMP_HasHostParticipantRow()' not in owner
assert 'OXRMP_CanRegisterHostParticipantID' in owner and 'OXRMP_HostParticipantsMatch' in owner
assert 'owner_bank().claim(this,owner_source())' in owner
registry=read('adapters/openxray16/native_guest_registry.hpp')
assert 'managed_hooks_&&allow_managed' in registry
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
fixture=read('tests/native_host_participant_row.cpp')
ordered(fixture,'list.OXRMP_RegisterHostParticipant(&participant)','list.OXRMP_RegisterHostParticipant(&second)&&list.OXRMP_RegisterHostParticipant(&third)',
    '!list.OXRMP_RegisterHostParticipant(&fourth)','std::thread foreign','!second.imports&&!third.imports',
    'list.OXRMP_UnregisterHostParticipant(&second)','list.OXRMP_RegisterHostParticipant(&fourth)','std::thread reader','list.net_Find(24)||list.net_Find(0)!=&story',
    'list.OXRMP_UnregisterHostParticipant(&participant)&&list.OXRMP_RegisterHostParticipant(&participant)','reader.join()','roundtrip&&!leak.load()')
print('NATIVE_HOST_ROW_BANK_SOURCE_OK three exact atomic protected map rows, old ordinary/guest checks retained, no actor admission')
