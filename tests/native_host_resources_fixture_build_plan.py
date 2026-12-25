#!/usr/bin/env python3
"""Exact separate local build plan: fail closed on unknown roles/receipts."""
from pathlib import Path
import os,sys,subprocess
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
# MSBuild contact kit must use all and only the matched source options;
# neither a seven-flag archive nor a contact macro on xrGame alone suffices.
import tempfile, xml.etree.ElementTree as ET
import patch_windows as windows
with tempfile.TemporaryDirectory(prefix="host-contact-msbuild-plan-") as temp:
    engine=Path(temp);game=engine/'src/xrGame';physics=engine/'src/xrPhysics'
    game.mkdir(parents=True);physics.mkdir(parents=True)
    gd=fixture.GAME_DEFINES+(fixture.BODY_DEFINE,fixture.CONTACT_DEFINE)
    pd=fixture.PHYSICS_DEFINES+(fixture.CONTACT_DEFINE,)
    cg=game/'CMakeLists.txt';cp=physics/'CMakeLists.txt'
    cg.write_text(declarations('xrGame',gd)+'\n'+declarations('oxrmp_net',('OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1',)))
    cp.write_text(declarations('xrPhysics',pd))
    windows.check_contact_source_markers(engine)
    cp.write_text(declarations('xrPhysics',pd[:-1]))
    fails(lambda:windows.check_contact_source_markers(engine))
    cp.write_text(declarations('xrPhysics',pd))
    prior=cg.read_text();cg.write_text(prior+'\n'+declarations('xrGame',('OXRMP_NATIVE_GUEST_ACTUAL_GAMEPLAY=1',)))
    fails(lambda:windows.check_contact_source_markers(engine));cg.write_text(prior)
    for defs in (gd,pd):
        fragment=windows.fragment(f'<Project xmlns="{windows.NS["m"]}">\n{windows.MARKER}\n</Project>',[engine/'adapter path'],defines=defs,fixture=True)
        project=ET.fromstring(fragment);node=project.findall('.//m:ItemDefinitionGroup',windows.NS)[-1]
        assert node.get('Condition')=="'$(Configuration)|$(Platform)'=='Release|x64'"
        assert node.find('m:ClCompile/m:PreprocessorDefinitions',windows.NS).text.split(';')==list(defs)+['%(PreprocessorDefinitions)']
script=(root/'tools/build-native-host-contact.ps1').read_text()
assert '-DevelopmentOnly' in script and 'build-win-native-host-contact' in script
assert '--matched-native-host-contact-development' in script and 'OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=ON' in script
assert all(flag in script for flag in fixture.FLAGS+(fixture.BODY_FLAG,fixture.CONTACT_FLAG))
assert 'stage-overlay.ps1' not in script and 'prepare-playtest.ps1' not in script and 'NATIVE-GUEST-FIXTURE.json' not in script
# The pinned git-show audit must decode source bytes independent of locale.
# Linux C/ascii reproduces the Windows legacy-codepage failure; Python's
# automatic locale coercion and UTF-8 mode must be off for the check.
engine=root/'engines/openxray16'
if (engine/'src/xrGame/Actor.cpp').is_file():
    env=dict(os.environ,LC_ALL='C',PYTHONCOERCECLOCALE='0',PYTHONUTF8='0')
    checked=subprocess.run([sys.executable,str(root/'tests/native_actor_visual_admission_audit.py'),'--engine',str(engine)],env=env,capture_output=True,encoding='utf-8')
    assert checked.returncode==0,checked.stderr
    assert 'NATIVE_ACTOR_VISUAL_ADMISSION_BLOCKED' in checked.stdout
print('NATIVE_HOST_RESOURCES_BUILD_PLAN_OK')
