#!/usr/bin/env python3
"""Read-only proof of the fixed local source command's pinned registration and VFS anchors."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'engines/openxray16'
sys.path.insert(0, str(ROOT / 'tools'))

from patch_checkpoints import checkpoint_edits

console = ENGINE / 'src/xrGame/console_commands.cpp'
patched = checkpoint_edits(ENGINE)[console]
assert b'manual_cross_load_requested(saved_game)' in patched
assert (ROOT / 'tools/patch_surge_source.py').is_file(), 'missing pinned local-only surge export registration'
from patch_surge_source import console_source
composed = console_source(patched)
assert composed.count(b'#include "surge_source_export_native.hpp"') == 1
assert composed.count(b'CMD1(CCC_OXRMPExportSurgeSource, "oxrmp_export_surge_source");') == 1
assert composed.count(b'manual_cross_load_requested(saved_game)') == 1
assert composed.count(b'manual_cross_load_dispatched(oxrmp_cross_request)') == 1
patch = (ROOT / 'tools/patch_openxray.py').read_text()
assert 'checkpoint_files[surge_console]=surge_source.console_source(checkpoint_files[surge_console])' in patch

native = (ROOT / 'adapters/openxray16/surge_source_export_native.hpp').read_text()
# Exactly these two mounted stock resources, no arbitrary filename or Lua execution.
assert native.count('"surge_manager.script"') == 2
assert 'std::array<Resource,2> resources' in native
assert native.count('"misc\\\\surge_manager.ltx"') == 1
assert native.count('"surge_manager.ltx"') == 1
assert '"$game_scripts$"' in native and '"$game_config$"' in native
assert native.count('FS.r_open(') == 1 and 'FS.r_close(stream)' in native
assert 'FS.GetFileDesc(' in native and 'size_real>max_bytes' in native
assert 'stream->length()!=expected' in native
assert 'FS.update_path(output,"$app_data_root$","oxrmp-surge-source",false)' in native
assert 'g_pGameLevel||GEnv.isDedicatedServer||!CallOfPripyatMode' in native
assert 'if(args&&*args)' in native and 'void Save(IWriter*) override {}' in native
assert 'flBuildCopy' in native
assert 'FS.w_open' not in native and 'lua_' not in native
assert native.index('read_resource(resource)') < native.index('create_directory(directory)')
assert 'if(!fs::create_directory(directory))' in native
assert 'CREATE_NEW' in native and 'O_EXCL' in native
assert 'verify_exact(' in native
assert 'fs::remove_all' not in native

locator = (ENGINE / 'src/xrCore/LocatorAPI.cpp').read_text()
assert 'file_from_archive(R, fname, *desc);' in locator
assert 'IReader* CLocatorAPI::r_open(pcstr path, pcstr _fname)' in locator
assert 'void CLocatorAPI::r_close(IReader*& fs)' in locator
fsgame = (ENGINE / 'res/fsgame.ltx').read_text()
for alias in ('$game_data$', '$game_scripts$', '$game_config$', '$app_data_root$', '$arch_dir_resources$', '$arch_dir_patches$'):
    assert alias in fsgame
compress = (ENGINE / 'src/utils/xrCompress/main.cpp').read_text()
assert 'C.ProcessTargetFolder();' in compress and 'C.ProcessLTX(ini);' in compress
assert '-unpack' not in compress
print('fixed local surge source export: pinned VFS, existing save hooks, exact names and cold console only')
