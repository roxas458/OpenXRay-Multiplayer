#!/usr/bin/env python3
"""Source-only checks of local fixed-candidate sleep diagnostics, not sleep execution."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "engines/openxray16"
sys.path.insert(0, str(ROOT / "tools"))

from patch_checkpoints import checkpoint_edits
from patch_surge_source import console_source

console = ENGINE / "src/xrGame/console_commands.cpp"
composed = console_source(checkpoint_edits(ENGINE)[console])
assert composed.count(b'#include "sleep_source_export_native.hpp"') == 1
assert composed.count(b'CMD1(CCC_OXRMPExportSleepSource, "oxrmp_export_sleep_source");') == 1
assert composed.count(b'CMD1(CCC_OXRMPExportSurgeSource, "oxrmp_export_surge_source");') == 1
assert composed.count(b'manual_cross_load_requested(saved_game)') == 1

native = (ROOT / "adapters/openxray16/sleep_source_export_native.hpp").read_text()
assert "std::array<Resource,12> candidates" in native
assert native.count('{"$game_scripts$"') == 6
assert native.count('{"$game_config$"') == 6
assert '"xr_effects.script"' in native and '"game_tutorials.xml"' in native
assert "read_resource(candidate)" in native
assert "max_total-total" in native
assert "if(contents.empty())" in native
assert native.index("if(contents.empty())") < native.index("fs::create_directory(directory)")
assert "write_new(destination,bytes)||!verify_exact(destination,bytes)" in native
assert 'FS.update_path(output,"$app_data_root$","oxrmp-sleep-source",false)' in native
assert "g_pGameLevel||GEnv.isDedicatedServer||!CallOfPripyatMode" in native
assert "flNeedRescan" in native and "flBuildCopy" in native
assert "if(args&&*args)" in native and "void Save(IWriter*) override {}" in native
assert "FS.w_open" not in native and "lua_" not in native
assert "file_list_open" not in native and "fs::remove" not in native
assert "candidates only, not a confirmed sleep routine" in native
# The pinned native actor sleeping translation unit does not contain a sleep
# routine. Do not equate the generic script clock advance with sleeping.
stock = (ENGINE / "src/xrGame/Actor_Sleep.cpp").read_text().strip()
assert stock == '#include "StdAfx.h"'
# The pinned compatibility resources *do* ship the actual sleep UI.
# Its original callback owns the time jump and side effects; no assertion
# that the local diagnostic executes that callback or synchronizes sleep.
sleep_ui = (ENGINE / "res/gamedata/scripts/ui_sleep_dialog.script").read_text()
assert "function dream_callback()" in sleep_ui and "function dream_callback2()" in sleep_ui
assert "level.change_game_time(0,hours,0)" in sleep_ui
assert "db.actor.power = 1" in sleep_ui and "time_forwarded = true" in sleep_ui
kit = (ROOT / "tools/stage-native-host-contact-local.ps1").read_text()
assert "gamedata -ltx openxray_plus.ltx" in kit

print("sleep diagnostic: cold local VFS fixed candidates, bounded and read back; no stock sleep execution asserted")
