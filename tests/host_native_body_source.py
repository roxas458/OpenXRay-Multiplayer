#!/usr/bin/env python3
"""Exact host body activation source and no synthetic solver observation."""
from pathlib import Path
import re,subprocess,sys
root=Path(__file__).resolve().parents[1]
flags=['--prepared-guest-actor','--native-guest-lifecycle-fixture','--prepared-guest-game-context','--prepared-guest-physics','--native-guest-runtime-fixture','--prepared-guest-world','--prepared-guest-body','--native-guest-host-participant-fixture','--native-guest-host-resources-fixture','--native-guest-host-body-fixture']
for extra in ([],['--persistent-guest-frontend']):
 p=subprocess.run([sys.executable,str(root/'tools/patch_openxray.py'),'--check',*flags,*extra],text=True,capture_output=True)
 assert p.returncode==0,p.stderr
world=(root/'adapters/openxray16/native_host_body_world.inc').read_text()
owner=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
patch=(root/'tools/patch_host_body.py').read_text()
for token in ('!oxrmp_frame_mt','HostBodyAdding','CreatePreparedBody','body_clearance','OXRMP_ExactHostParticipant','m_steps_num<=oxrmp_host_body_birth_step','body->Destroy()','HostBootstrapPairDenied'):
 assert token in world or token in patch,token
assert patch.index('HostBootstrapPairDenied(obj1,obj2)')<patch.index('CPHIsland* island1 =',patch.index('HostBootstrapPairDenied(obj1,obj2)'))
assert owner.index('role.alive()')<owner.index('oxrmp_prepare_host_participant_body')<owner.index('active_body_life_.emplace()')
assert 'conditions().LoadCondition("actor")' in owner
assert 'oxrmp_read_host_participant_body' in owner and 'close_body()' in owner
wrapper=world.split('bool CPHWorld::PrepareHostBody(',1)[1].split('bool CPHWorld::PrepareHostBodyCore(',1)[0]
assert '!owner->ObjectCollisionModel()||!owner->ObjectKinematics()' in wrapper and 'return PrepareHostBodyCore' in wrapper
fixture=(root/'tests/native_host_body_solver.cpp').read_text()
assert fixture.index('!oxrmp_prepare_host_participant_body')<fixture.index('world->PrepareHostBodyCore')<fixture.index('Device.seqFrame.Process()')<fixture.index('after.step>birth')
assert 'after.foot.distance_to_sqr(foot)' in fixture and 'a.Position().distance_to_sqr(foot)' in fixture
for forbidden in ('->Step(','.Step(', 'net_Spawn(', 'setReady(true)', 'SetControlEntity(', 'setLocal(true)'):
 assert forbidden not in owner+world,forbidden
assert not re.search(r'\bg_actor\s*=(?!=)',owner+world), 'assignment to the stock story actor'
print('HOST_NATIVE_BODY_SOURCE_OK')
