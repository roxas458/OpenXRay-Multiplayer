#!/usr/bin/env python3
"""Source guard for finite NPC scene transforms and stable angular interpolation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/"core/include/oxrmp/scene_motion.hpp").read_text()
assert "bool finite_pose(const Pose& p)" in s
assert "std::isfinite(p.yaw)" in s and "std::isfinite(p.pitch)" in s
assert "!finite_pose(next)" in s and "!std::isfinite(max_jump)" in s and "max_jump<=0.f" in s
assert "angular_delta" in s and "std::remainder" in s
assert s.index("!finite_pose(next)") < s.index("const bool current=sequence_")
print("NPC scene track rejects invalid transforms before updating, normalizes exact half-turns")
