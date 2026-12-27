#!/usr/bin/env python3
"""Discrete locomotion must belong to the same captured segment as the pose."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
stream = (root / "core/include/oxrmp/motion_stream.hpp").read_text()
replica = (root / "core/src/replica.cpp").read_text()
assert "bool moving=false" in stream and "Motion motion=Motion::idle" in stream and "Direction direction=Direction::forward" in stream, "MotionPoint does not retain gait per frame"
assert "point.moving=m.pose.moving!=0" in replica
assert "point.motion=m.pose.motion" in replica and "point.direction=m.pose.direction" in replica
assert "s.moving=p->moving" in replica and "s.motion=p->motion" in replica and "s.direction=p->direction" in replica
assert "r.moving=gait.moving" in stream and "r.motion=gait.motion" in stream and "r.direction=gait.direction" in stream
assert "t.to.moving" not in replica
print("Buffered gait source: capture segment and locomotion share a timeline")
