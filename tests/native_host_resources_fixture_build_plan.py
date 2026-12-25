#!/usr/bin/env python3
"""Exact separate local build plan: fail closed on unknown roles/receipts."""
from pathlib import Path
import sys,subprocess
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
import native_host_resources_fixture_build as fixture

def fails(f):
    try:f()
    except SystemExit:return
    raise AssertionError('unsafe unverified fixture was accepted')

def declarations(target,defs):return '\n'.join(f'target_compile_definitions({target} PRIVATE {d})' for d in defs)
text=declarations('xrGame',fixture.GAME_DEFINES)
fixture.require_defines(text,'xrGame',fixture.GAME_DEFINES)
for bad in (text+'\ntarget_compile_definitions(xrGame PRIVATE OXRMP_NATIVE_GUEST_ACTUAL_GAMEPLAY=1)',
            declarations('xrGame',fixture.GAME_DEFINES[:-1]),text+'\n'+text):
    fails(lambda:fixture.require_defines(bad,'xrGame',fixture.GAME_DEFINES))
assert set(fixture.base.FLAGS)<set(fixture.FLAGS)
assert fixture.BODY_FLAG not in fixture.FLAGS and fixture.BODY_DEFINE not in fixture.GAME_DEFINES
fixture.require_receipts(fixture.BODY_TARGET,fixture.BODY_RECEIPT+'\n'+fixture.BODY_IMPACT_RECEIPT)
fails(lambda:fixture.require_receipts(fixture.BODY_TARGET,fixture.BODY_RECEIPT))
fails(lambda:fixture.require_receipts(fixture.BODY_TARGET,'native body passed'))
assert '--native-guest-host-resources-fixture' not in fixture.base.FLAGS
assert fixture.CONTACT_FLAG not in fixture.FLAGS
fixture.require_receipts(fixture.CONTACT_TARGET,fixture.CONTACT_RECEIPT)
assert all(t in fixture.RECEIPTS for t in fixture.CONTACT_EXTRA_TARGETS)
fails(lambda:fixture.require_receipts(fixture.CONTACT_TARGET,fixture.BODY_RECEIPT))
fails(lambda:fixture.require_receipts(fixture.CONTACT_TARGET,'native primary contact passed'))
p=subprocess.run([sys.executable,str(root/'tools/native_host_resources_fixture_build.py'),'source-check','--host-primary-contact-development'],capture_output=True,text=True)
assert p.returncode!=0 and 'requires --host-body-development' in p.stderr

for target,receipt in fixture.RECEIPTS.items():
    lines=(receipt,) if isinstance(receipt,str) else receipt
    fixture.require_receipts(target,'\n'.join(lines))
    for i in range(len(lines)):
        fails(lambda:fixture.require_receipts(target,'\n'.join(lines[:i]+lines[i+1:])))
p=subprocess.run([sys.executable,str(root/'tools/native_host_resources_fixture_build.py'),'linux-build'],capture_output=True,text=True)
assert p.returncode!=0 and 'requires --development-only' in p.stderr
print('NATIVE_HOST_RESOURCES_BUILD_PLAN_OK')
