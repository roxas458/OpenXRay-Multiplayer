#!/usr/bin/env python3
"""Pinned native stock modifier load, owner and scope source-only regression."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrEngine/Environment_misc.cpp').read_text()
level=(engine/'src/xrEngine/IGame_Level.cpp').read_text()
lerp=(engine/'src/xrEngine/Environment.cpp').read_text()
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
assert 'g_pGamePersistent->Environment().mods_load();' in level
assert 'fs->r_fvector3(position);' in stock and 'version >= 0x0016' in stock
assert 'for (auto& mit : Modifiers)' in lerp and 'EM.sum(mit, view)' in lerp
assert 'guest_level_modifiers::Owner level_modifiers_;' in viewer, 'managed Viewers still omit original level.env_mod'
owner=(root/'adapters/openxray16/guest_level_modifiers.hpp').read_text()
parser=(root/'core/include/oxrmp/level_env_modifiers.hpp').read_text()
assert 'FS.exist(path,"$level$","level.env_mod")' in owner and 'FS.r_open(path)' in owner
assert owner.index('FS.GetFileDesc(path)') < owner.index('FS.r_open(path)')
assert 'entry->size_real>level_env_modifiers::max_bytes' in owner
assert 'file->length()!=expected' in owner
assert 'level_env_modifiers::scan(' in owner and '.load(&payload,layout->version)' in owner
assert 'rows.swap(env.Modifiers)' in owner and 'rows.swap(env.Modifiers)' in owner[owner.index('~Scope'):]
assert 'load_level_specific_ambients' not in owner
assert 'if(persistent_mode_&&!level_modifiers_.capture())Msg(' in viewer
assert 'LEVEL MODIFIERS UNAVAILABLE' in viewer
assert viewer.index('!verified(level_,source_)') < viewer.index('!level_modifiers_.capture()') < viewer.index('GEnv.Render->DeferredLoad(FALSE)')
assert viewer.index('guest_level_modifiers::Scope modifiers(') < viewer.index('atmosphere_.frame(')
assert 'version!=0x15&&version!=0x16' in parser and 'size!=expected' in parser and 'id!=next' in parser
assert 'max_bytes' in parser and 'max_rows' in parser and 'std::isfinite' in parser
assert 'guest_level_modifiers.hpp' in (root/'tools/patch_openxray.py').read_text()
print('GUEST_LEVEL_MODIFIERS_SOURCE_OK: bounded installed stock chunks + exact one-frame inverse')
