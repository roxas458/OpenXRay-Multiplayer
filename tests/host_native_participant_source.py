#!/usr/bin/env python3
"""Pinned optional native host row contracts; no game run or synthetic Ready."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
engine=root/'engines/openxray16'
flags=['--prepared-guest-actor','--native-guest-lifecycle-fixture','--prepared-guest-game-context','--prepared-guest-physics','--native-guest-runtime-fixture','--prepared-guest-world','--prepared-guest-body','--native-guest-host-participant-fixture']
ordinary=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check'],text=True,capture_output=True)
assert ordinary.returncode==0,ordinary.stderr
bad=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check','--native-guest-host-participant-fixture'],text=True,capture_output=True)
assert bad.returncode!=0 and 'requires matched runtime and body flags' in bad.stderr
for opt in ([],['--persistent-guest-frontend']):
    p=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check',*flags,*opt],text=True,capture_output=True)
    assert p.returncode==0,p.stderr
# The actual source materialization is checked against the pinned source by
# the patch tool, including combined optional guest frontend contexts.
sys.path.insert(0,str(root/'tools'))
import patch_host_participant as patch
src=engine/'src/xrEngine/xr_object_list.cpp'
hdr=engine/'src/xrEngine/xr_object_list.h'
list_cpp=patch.object_list(src.read_bytes()).decode()
list_h=patch.object_header(hdr.read_bytes()).decode()
assert 'OXRMP_IsHostParticipantID(ID)' in list_h
assert 'map_NETID[id].attach(object)' in list_cpp
assert 'map_NETID[id].detach(object)' in list_cpp
for sig in ('net_Register','net_Unregister','o_activate','o_sleep','SingleUpdate','o_crow','o_remove','register_object_to_destroy','Destroy'):
    body=list_cpp.split('CObjectList::'+sig+'(',1)[1].split('}',1)[0]
    assert 'OXRMP_ProtectsHostParticipant' in body,sig
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
erase=registry.split('bool erase(Row&',1)[1].split('bool attempt_frame(',1)[0]
assert erase.index('participant->close()')<erase.index('r.mark.retire()')<erase.index('server_.entities.erase')
refresh=registry.split('bool refresh_prepared(',1)[1].split('bool close_managed(',1)[0]
assert refresh.index('row->actor->apply(*seed)')<refresh.index('sync_participant')<refresh.index('endpoint_.publish_guest_actor')
impl=(root/'adapters/openxray16/native_host_participant.inc').read_text()
assert 'new CActor(true)' in impl and 'a.CEntity::_construct()' in impl
assert 'a.inventory().m_pOwner=' in impl and 'a.inventory().GetOwner()' in impl
assert 'OXRMP_RegisterHostParticipant' in impl and 'OXRMP_UnregisterHostParticipant' in impl
# Neither the fixture nor the stock row grants gameplay, stock owner symbols,
# generic spawn or admission. A new stage must explicitly replace these guards.
for disallowed in ('->net_Spawn(','.net_Spawn(', 'g_actor=', 'SetEntity(', 'SetControlEntity(', 'bReady=true','setReady(true)','guest_story::native::claim('):
    assert disallowed not in impl,disallowed
print('HOST_NATIVE_PARTICIPANT_SOURCE_OK')
