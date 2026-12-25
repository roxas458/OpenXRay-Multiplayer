#!/usr/bin/env python3
"""Pinned ODE state is owned by its DLL; never link private dxWorld static data from xrPhysics."""
from pathlib import Path
import subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from patch_prepared_guest_world import edits
engine=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'engines/openxray16'
# Composer reads several pinned sources; use actual git worktree stock files, not a fake DLL.
paths=('src/xrPhysics/IPHWorld.h','src/xrEngine/xr_object_list.h','src/xrPhysics/PHCommander.h','src/xrPhysics/BlockAllocator.h','src/xrPhysics/PHWorld.h','src/xrPhysics/PHWorld.cpp','src/xrPhysics/PHSimpleCharacter.cpp','src/xrPhysics/CMakeLists.txt','Externals/ode/include/ode/objects.h','Externals/ode/ode/src/ode.cpp','Externals/ode/config/msvcdefs.def')
with tempfile.TemporaryDirectory() as td:
    tmp=Path(td)
    for path in paths:
        f=tmp/path;f.parent.mkdir(parents=True,exist_ok=True)
        f.write_bytes(subprocess.check_output(['git','-C',str(engine),'show','HEAD:'+path]))
    out=edits(tmp)
    def source(name):
        assert tmp/name in out,name+' missing from composed DLL patch'
        return out[tmp/name].decode('utf-8-sig')
    h=source('Externals/ode/include/ode/objects.h');impl=source('Externals/ode/ode/src/ode.cpp');exports=source('Externals/ode/config/msvcdefs.def');world=source('src/xrPhysics/PHWorld.cpp')
    for fn in ('dWorldOXRMPGetStaticSettings','dWorldOXRMPSetStaticSettings'):
        assert 'ODE_API void '+fn in h,fn
        assert 'void '+fn in impl,fn
        assert fn in exports.splitlines(),fn+' not explicitly exported on MSVC'
    assert 'dxWorld::' not in world
    adapter=(ROOT/'adapters/openxray16/prepared_guest_world_native.inc').read_text(encoding='utf-8-sig')
    fixture=(ROOT/'tests/native_prepared_guest_world.cpp').read_text(encoding='utf-8-sig')
    for s in (adapter,fixture):
        assert 'dxWorld::' not in s
        assert 'dWorldOXRMPGetStaticSettings' in s and 'dWorldOXRMPSetStaticSettings' in s
    assert 'i<4' in impl and 'dxWorld::qs.num_iterations' in impl
print('WINDOWS_ODE_STATIC_STATE_OK exact ODE DLL API and four gravity components (source-only)')
