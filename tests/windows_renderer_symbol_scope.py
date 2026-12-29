#!/usr/bin/env python3
"""Verify the shared renderer flags are declared in their own renderer namespace.

MSVC's unity link cannot resolve unqualified block-scope extern declarations
as the namespace members defined in r2.cpp. Check actual composed pinned source,
not a substitute symbol or a fabricated successful MSVC link.
"""
from pathlib import Path
import subprocess, sys, tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from patch_spectator_render import renderer_edits

engine=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'engines/openxray16'
paths=['src/Layers/xrRender_R2/'+n for n in ('r2.cpp','r2.h','r2_R_calculate.cpp','r2_R_render.cpp')]+['src/Layers/xrRender/DetailManager.h','src/Layers/xrRender/DetailManager.cpp','src/Layers/xrRender/r__dsgraph_render.cpp']
with tempfile.TemporaryDirectory() as td:
    tmp=Path(td)
    for path in paths:
        f=tmp/path;f.parent.mkdir(parents=True,exist_ok=True)
        f.write_bytes(subprocess.check_output(['git','-C',str(engine),'show','HEAD:'+path]))
    out=renderer_edits(tmp)
    assert {p.relative_to(tmp).as_posix() for p in out} == set(paths)
    hud=out[tmp/'src/Layers/xrRender/r__dsgraph_render.cpp']
    assert hud.count(b'RImplementation.OXRMP_ConsumeDetachedHud(')==1
    files={p.name:v.decode('utf-8-sig') for p,v in out.items()}
    h=files['r2.h'];end=h.index('} // namespace xray::render::RENDER_NAMESPACE',h.index('extern CRender RImplementation;'))
    scope=h[h.index('extern CRender RImplementation;'):end]
    for flag in ('oxrmp_spectator_sync','oxrmp_spectator_camera_allowed'):
        assert ('extern bool '+flag+';') in scope,flag+' missing from owning namespace header'
        assert files['r2.cpp'].count('bool '+flag+' =')==1
        for f in ('r2_R_calculate.cpp','r2_R_render.cpp'):
            assert 'extern bool oxrmp_spectator_' not in files[f],f+' has a block-scope external'
    assert 'if (!oxrmp_spectator_sync) TaskScheduler->Wait(*ProcessHOMTask);' in files['r2_R_calculate.cpp']
print('WINDOWS_RENDERER_NAMESPACE_OK actual stock renderer shared declarations (not an MSVC run)')
