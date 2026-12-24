#!/usr/bin/env python3
"""Pinned native host resource role contexts and quarantine ordering."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
flags=['--prepared-guest-actor','--native-guest-lifecycle-fixture','--prepared-guest-game-context','--prepared-guest-physics','--native-guest-runtime-fixture','--prepared-guest-world','--prepared-guest-body','--native-guest-host-participant-fixture','--native-guest-host-resources-fixture']
bad=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check','--native-guest-host-resources-fixture'],text=True,capture_output=True)
assert bad.returncode!=0 and 'requires matched host participant fixture' in bad.stderr
for extra in ([],['--persistent-guest-frontend']):
    p=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check',*flags,*extra],text=True,capture_output=True)
    assert p.returncode==0,p.stderr
source=(root/'adapters/openxray16/native_host_resources.inc').read_text()
for marker in ('prepare_host_single','configure_prepared_body','host_resource_dormant','model_Create','GetDefaultVisualOutfit','CCF_Skeleton','OXRMP_PrepareHostOwned','CAI_ObjectLocation','cross.vertex','OXRMP_host_resource_world_exact'):
    assert marker in source, marker
for forbidden in ('->net_Spawn(','.net_Spawn(', 'CreateCharacter(', 'spatial_register(', 'setReady(true)', 'g_actor=', 'SetControlEntity(', 'setLocal(true)', 'physics_world()->Step('):
    assert forbidden not in source,forbidden
close=source.split('bool HostParticipant::close_resources()',1)[1]
assert close.index('SetCForm(nullptr)')<close.index('model_Delete(')
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert 'prepare_resources' in registry
owner=(root/'adapters/openxray16/native_host_participant.inc').read_text()
assert 'close_resources()' in owner and 'resource_busy_' in owner
attach=owner.split('bool HostParticipant::attach()',1)[1].split('bool HostParticipant::linked()',1)[0]
assert attach.index('OXRMP_RegisterHostParticipant')<attach.index('actor_life_.emplace()')
close_actor=owner.split('bool HostParticipant::close()',1)[1]
assert close_actor.index('OXRMP_UnregisterHostParticipant')<close_actor.index('delete actor_')<close_actor.index('actor_life_->retire()')
assert source.index('r.complete=true')<source.index('controller_life_.emplace()')
assert '#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)' in owner and '#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)' in source  # separate explicit actual body option
print('HOST_NATIVE_RESOURCES_SOURCE_OK')
