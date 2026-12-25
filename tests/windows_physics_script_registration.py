#!/usr/bin/env python3
"""CPHWorld registration must be emitted once by xrPhysics, not xrGame.

The matched body contact patch includes PHWorld.h transitively from xrGame.
MSVC #25 then emitted the original inline static registration in the wrong DLL
and referenced its private, unexported script_register. Preserve the same
registration and dependency list in the owning stock script TU instead.
"""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import patch_host_body as host
engine = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'engines/openxray16'
# Verify helper on the actual pinned stock file (not patched test strings).
header = engine / 'src/xrPhysics/PHWorld.h'
script = engine / 'src/xrPhysics/PHWorldScript.cpp'
h, cpp = host.physics_script_registration(header.read_bytes(), script.read_bytes())
h, cpp = h.decode('utf-8-sig'), cpp.decode('utf-8-sig')
assert 'DECLARE_SCRIPT_REGISTER_FUNCTION()' not in h
assert 'static void script_register(lua_State* luaState);' in h
assert 'static const xray::script_export::node m_script_export_node;' in h
assert 'inline static const xray::script_export::node' not in h
assert 'return &m_script_export_node;' in h
assert cpp.count('CPHWorld::m_script_export_node') == 1
assert cpp.count('void CPHWorld::script_register(lua_State* luaState)') == 1
assert '&CPHWorld::script_register' in cpp and 'get_dependencies<>' in cpp
assert cpp.index('CPHWorld::m_script_export_node') < cpp.index('void CPHWorld::script_register')
# The private CPHWorld native method still contains the original Lua exports.
assert 'class_<CPHWorld>("physics_world")' in cpp and 'def("physics_world"' in cpp
print('WINDOWS_PHYSICS_SCRIPT_REGISTRATION_OK exact stock script registration owner')
