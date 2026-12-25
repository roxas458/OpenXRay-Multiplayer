#!/usr/bin/env python3
"""Separate persistent-frontend + native host resources matched Linux development kit.
No retail game launch, installation, distributable kit, or gameplay Ready.
"""
import argparse
import pathlib
import platform
import re
import subprocess
import sys
import native_guest_fixture_build as base

ROOT=base.ROOT
ENGINE=base.ENGINE
FLAGS=base.FLAGS+('--persistent-guest-frontend','--native-guest-host-participant-fixture','--native-guest-host-resources-fixture')
GAME_DEFINES=base.DEFINES+('OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1')
PHYSICS_DEFINES=base.PHYSICS_DEFINES+('OXRMP_PERSISTENT_GUEST_FRONTEND=1',)
TARGETS=base.TARGETS+('oxrmp_check_host_participant_row',)
RECEIPTS={**base.NATIVE_OUTPUT_REQUIRED,
    'oxrmp_check_prepared_guest_actor':'native detached CActor: actual camera+condition construction, no registration, stale/failed proof, genuine teardown; not scene admission',
    'oxrmp_check_prepared_guest_game':'native dormant Game: actual stock single-type, offline local player invalid IDs, exact full clock and no scheduler/profile/world callbacks',
    'oxrmp_check_prepared_guest_task_manager':'NATIVE_PREPARED_GUEST_TASK_MANAGER_OK actual inert stock managers, no task store, global story selection intact',
    'oxrmp_check_prepared_guest_physics':'native dormant physics: real single actor controller/material/step/empty sound resources, no body/world, exact unchanged condition/camera and Game lifetime',
    'oxrmp_check_prepared_guest_world': (base.NATIVE_OUTPUT_REQUIRED['oxrmp_check_prepared_guest_world'],
        'native persistent quarantined CActor/NETID/empty inventory + actual crouch/air/stand capsule and eye, zero solver tick',
        'native host resource world proof refused absent and actual quiescent guest world'),
    'oxrmp_check_host_participant_row': ('native exact selective host map ownership and teardown; no gameplay Ready',)}
PORTABLE_TARGETS=base.PORTABLE_TARGETS+('oxrmp_persistent_guest_frontend_gate',)
PORTABLE_TESTS=base.PORTABLE_TESTS+('persistent_guest_frontend_gate','host_native_participant_source','host_native_resources_source')
BODY_FLAG='--native-guest-host-body-fixture'
BODY_DEFINE='OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1'
BODY_TARGET='oxrmp_check_host_body_solver'
CONTACT_FLAG='--native-guest-host-contact-fixture'
CONTACT_DEFINE='OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1'
CONTACT_TARGET='oxrmp_check_host_primary_contact'
CONTACT_EXTRA_TARGETS=('oxrmp_check_managed_recovery','oxrmp_check_typed_stock_metadata','oxrmp_check_managed_stock_supplies')
RECEIPTS.update({
    'oxrmp_check_managed_recovery':('NATIVE_MANAGED_RECOVERY_OK living host, checked stock RTC/IReader/lineage, controlled guest terminal edge; no retail restart',
        'NATIVE_REJOIN_EXPORT_OK fresh RTC/stock byte publication, one-shot writer, separate durable returning group'),
    'oxrmp_check_typed_stock_metadata':'TYPED_STOCK_METADATA_NATIVE_OK actual XML parser, stock loaded CPhrase/CInfoPortion/CGameTask; no live owner or stock commit',
    'oxrmp_check_managed_stock_supplies':'NATIVE_MANAGED_SUPPLIES_OK real CActor/CInventory and local+CSE typed units, retained money and exact inverse',
})
CONTACT_RECEIPT='native primary actor0 contact: real two stock native bodies, actual standing/crouch/low caps, denied ceiling expansion, ODE joints and no crossing or generic dynamic callback/damage, exact inverse; production model-less arm denied, no gameplay Ready'
BODY_RECEIPT='native cold ordinary host solver: real protected CActor stock ODE body, registered Device frame advanced and actual solver moved native foot, exact inverse; production model-less gate denied, no gameplay Ready'
BODY_IMPACT_RECEIPT='native static strike: actual private stock CActor HP 1.0 -> 0.2495 -> 0.0000, no actor0 or generic Die'

def target_defines(text,target):
    groups=re.findall(r'target_compile_definitions\s*\(\s*'+re.escape(target)+r'\b([^)]*)\)',text)
    return [flag for group in groups for flag in re.findall(r'\b(OXRMP_[A-Z_]+=1)\b',group)]

def require_defines(text,target,expected):
    if sorted(target_defines(text,target))!=sorted(expected):
        raise SystemExit('Incorrect exact native host resources macros: '+target)

def require_receipts(target,output):
    expected=(CONTACT_RECEIPT,) if target==CONTACT_TARGET else (BODY_RECEIPT,BODY_IMPACT_RECEIPT) if target==BODY_TARGET else RECEIPTS.get(target,())
    if isinstance(expected,str):expected=(expected,)
    if any(line not in output for line in expected):raise SystemExit('Missing exact native fixture receipt for '+target)

def extra_flags(body,contact):
    if contact and not body:raise SystemExit('Primary contact requires exact native host body fixture')
    return ((BODY_FLAG,) if body else ())+((CONTACT_FLAG,) if contact else ())

def audit(body=False,contact=False):
    extra_flags(body,contact)
    game=(ENGINE/'src/xrGame/CMakeLists.txt').read_text(encoding='utf-8-sig')
    physics=(ENGINE/'src/xrPhysics/CMakeLists.txt').read_text(encoding='utf-8-sig')
    require_defines(game,'xrGame',GAME_DEFINES+((BODY_DEFINE,) if body else ())+((CONTACT_DEFINE,) if contact else ()));require_defines(game,'oxrmp_net',('OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1',))
    require_defines(physics,'xrPhysics',PHYSICS_DEFINES+((CONTACT_DEFINE,) if contact else ()))
    # Check actual protected source, not a stamp claiming a role was built.
    for path,need in (('src/xrEngine/xr_object_list.h',('OXRMP_IsHostParticipantID(ID)','OXRMP_ExactPreparedGuest')),
        ('src/xrEngine/xr_collide_form.cpp',('OXRMP_PrepareHostOwned','BuildTopLevel();BuildState();')),
        ('src/xrPhysics/PHWorld.cpp',('OXRMP_host_resource_world_exact',)),
        ('src/xrGame/Actor.cpp',('#include "native_host_participant.inc"',))):
        text=(ENGINE/path).read_text(encoding='utf-8-sig')
        if any(token not in text for token in need):raise SystemExit('Missing exact resource source: '+path)
    if body:
        for path,need in (('src/xrPhysics/PHWorld.cpp',('native_host_body_world.inc','oxrmp_frame_mt = mt','oxrmp_frame_thread = std::this_thread::get_id()')),('src/xrPhysics/Physics.cpp',('HostBootstrapPairDenied(obj1,obj2)',)),('src/xrGame/Level_network_start_client.cpp',('OXRMP_HOST_NATIVE_PARTICIPANT_BODY_FIXTURE','oxrmp_host_body_frame'))):
            text=(ENGINE/path).read_text(encoding='utf-8-sig')
            if any(token not in text for token in need):raise SystemExit('Missing exact host body source: '+path)
    if contact:base.run(sys.executable,ROOT/'tests/check_host_primary_contact.py','--engine',ENGINE,'--mode','fixture')
    for name in base.AUDITS+('check_persistent_guest_frontend_overlay.py',):
        base.run(sys.executable,ROOT/'tests'/name,'--engine',ENGINE,'--mode','fixture')
    for name in base.PINNED_AUDITS+('native_actor_visual_admission_audit.py',):
        base.run(sys.executable,ROOT/'tests'/name,'--engine',ENGINE)

def source_check(body=False,contact=False):
    flags=extra_flags(body,contact)
    base.run(sys.executable,ROOT/'tests/host_native_resources_source.py')
    if body:base.run(sys.executable,ROOT/'tests/host_native_body_source.py')
    base.run(sys.executable,ROOT/'tools/patch_openxray.py','--check',*FLAGS,*flags)

def linux_build(jobs,body=False,contact=False):
    flags=extra_flags(body,contact)
    if not sys.platform.startswith('linux') or platform.machine() not in ('x86_64','amd64'):
        raise SystemExit('Current full matched native host resources source helper is Linux x86_64 only')
    variant='contact' if contact else 'body' if body else 'resources'
    build=ROOT/f'build-native-host-{variant}-fixture';portable=ROOT/f'build-native-host-{variant}-portable'
    output=ENGINE/'bin/x86_64/Debug'
    if build.exists() or portable.exists() or output.exists():raise SystemExit('Fresh disposable source clone required')
    if subprocess.check_output(['git','-C',str(ROOT),'status','--porcelain','--untracked-files=no'],text=True).strip():
        raise SystemExit('Tracked OXRMP source must match exact commit before patching')
    source_check(body,contact)
    base.run('cmake','-S',ROOT,'-B',portable,'-G','Ninja','-DCMAKE_BUILD_TYPE=Debug','-DOXRMP_ENET=OFF','-DOXRMP_TESTS=ON','-DOXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=OFF')
    base.run('cmake','--build',portable,'--parallel',jobs,'--target',*PORTABLE_TARGETS)
    base.run('ctest','--test-dir',portable,'--output-on-failure','-R','^('+'|'.join(PORTABLE_TESTS+(('host_native_body_source',) if body else ()))+')$')
    base.run(sys.executable,ROOT/'tools/patch_openxray.py',*FLAGS,*flags)
    audit(body,contact)
    base.run('cmake','-S',ENGINE,'-B',build,'-G','Ninja','-DCMAKE_BUILD_TYPE=Debug','-DBUILD_SHARED_LIBS=ON','-DXRAY_USE_LUAJIT=ON','-DXRAY_USE_ASAN=OFF','-DXRAY_ENABLE_TRACY=OFF')
    base.run('cmake','--build',build,'--parallel',jobs,'--target','xr_3da')
    for target in TARGETS+((BODY_TARGET,) if body else ())+((CONTACT_TARGET,)+CONTACT_EXTRA_TARGETS if contact else ()):
        args=['cmake','--build',str(build),'--parallel',str(jobs),'--target',target]
        if target not in RECEIPTS and target not in (BODY_TARGET,CONTACT_TARGET):base.run(*args);continue
        result=subprocess.run(args,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace')
        print(result.stdout,end='',flush=True);result.check_returncode();require_receipts(target,result.stdout)
    for file in ('xr_3da','xrGame.so','xrCore.so','xrEngine.so','xrRender_GL.so','xrPhysics.so'):
        if not (output/file).is_file():raise SystemExit('Incomplete matched native engine: '+file)
    print('Full matched local native resource target checks passed:',output)
    print('No stock gameplay Ready, retail launch, install, package, or Windows support proven.')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode',choices=('source-check','source-audit','linux-build'))
    parser.add_argument('--jobs',type=int,choices=(1,2),default=1)
    parser.add_argument('--development-only',action='store_true')
    parser.add_argument('--host-body-development',action='store_true',help='Also require exact actual ordinary host body and solver cold test')
    parser.add_argument('--host-primary-contact-development',action='store_true',help='Require actual stock actor0/contact-only solver and native receipt')
    args=parser.parse_args()
    if args.host_primary_contact_development and not args.host_body_development:parser.error('--host-primary-contact-development requires --host-body-development')
    if args.mode=='source-check':source_check(args.host_body_development,args.host_primary_contact_development)
    elif args.mode=='source-audit':audit(args.host_body_development,args.host_primary_contact_development)
    elif not args.development_only:parser.error('linux-build requires --development-only and a fresh disposable source clone')
    else:linux_build(args.jobs,args.host_body_development,args.host_primary_contact_development)
if __name__=='__main__':main()
