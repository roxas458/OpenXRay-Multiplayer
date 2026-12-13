#!/usr/bin/env python3
"""Opt-in local source integration; never rewrite upstream history."""
import pathlib
import subprocess
import sys
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip() != PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if subprocess.check_output(["git","-C",str(ENGINE),"status","--porcelain"],text=True).strip():
        raise SystemExit("OpenXRay working tree must be clean")
    level=ENGINE/"src/xrGame/Level.cpp"
    cmake=ENGINE/"src/xrGame/CMakeLists.txt"
    data=level.read_bytes()
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    edits=[
        (b'#include "pch_script.h"',b'#include "pch_script.h"'+nl+b'#include "oxrmp_native_bridge.hpp"'+nl+b'#include "xrEngine/CameraBase.h"'),
        (b"inherited::OnFrame();",b"inherited::OnFrame();"+nl+b'''    if (!GEnv.isDedicatedServer && bReady)
    {
        auto* actor = smart_cast<CActor*>(CurrentEntity());
        if (actor && actor->cam_Active())
        {
            const auto pos = actor->Position();
            const auto dir = actor->cam_Active()->Direction();
            const float p[] = {pos.x, pos.y, pos.z};
            const float d[] = {dir.x, dir.y, dir.z};
            oxrmp::native::tick([](const char* s) { Msg("%s", s); }, name().c_str(), p, d);
        }
        else
            oxrmp::native::stop();
    }'''.replace(b"\n",nl)),
        (b"CLevel::~CLevel()"+nl+b"{",b"CLevel::~CLevel()"+nl+b"{"+nl+b"    oxrmp::native::stop();"),
    ]
    for old,new in edits:
        if data.count(old)!=1: raise SystemExit("Unexpected Level.cpp context")
        data=data.replace(old,new,1)
    cm=cmake.read_bytes()
    append=b"""
# OXRMP experimental integration (local overlay)
set(OXRMP_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../..")
set(OXRMP_ENET ON CACHE BOOL "" FORCE)
set(OXRMP_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${OXRMP_ROOT}" "${CMAKE_BINARY_DIR}/oxrmp")
target_sources(xrGame PRIVATE "${OXRMP_ROOT}/adapters/openxray16/bridge.cpp")
target_include_directories(xrGame PRIVATE "${OXRMP_ROOT}/adapters/openxray16")
target_link_libraries(xrGame PRIVATE oxrmp_net)
"""
    # xrGame is at engines/openxray16/src/xrGame; four parents reach project root.
    if not (ROOT/"third_party/enet/CMakeLists.txt").exists(): raise SystemExit("Initialize ENet first")
    # Use a unique include name to avoid colliding with an engine header.
    level.write_bytes(data)
    cmake.write_bytes(cm+append)
    print("Local overlay applied; build with upstream CMake instructions.")
if __name__=="__main__":
    main()
