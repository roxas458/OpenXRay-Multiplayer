#!/usr/bin/env python3
"""Source-only regression: preflight failures cannot escape the in-game menu."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
flow=(r/"adapters/openxray16/dropin_menu_flow.hpp").read_text()
files=(r/"adapters/openxray16/dropin_menu_probe.hpp").read_text()
assert "void finish(Result r) noexcept" in flow and "try{client_.stop();}catch(...)" in flow
assert "catch(...){finish(Result::offline);}" in flow
assert "catch(...){finish(result_==Result::checking_file?Result::bad_package:Result::offline);}" in flow
assert "catch(...){return 0;}" in files and "catch(...){return false;}" in files
fixture=(r/"tests/dropin_menu_flow.cpp").read_text()
assert "throw_begin" in fixture and "throw_poll" in fixture and "throw_verified" in fixture
print("DROPIN_MENU_FAILURE_CONTAINMENT_SOURCE_OK source setup and verifier failures withdraw the exact menu attempt")
