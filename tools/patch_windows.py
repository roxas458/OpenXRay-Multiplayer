#!/usr/bin/env python3
"""Add OXRMP Release static libraries to the pinned MSBuild project."""
import argparse
import pathlib
import xml.etree.ElementTree as ET
import subprocess
import xml.sax.saxutils as xml
from native_guest_fixture_build import DEFINES, PHYSICS_DEFINES, check_source_markers, fixture_source_markers
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
MARKER=r'  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />'
NS={"m":"http://schemas.microsoft.com/developer/msbuild/2003"}

def clean_project(project):
    text=project.read_text(encoding="utf-8-sig")
    if text.count(MARKER)!=1 or "OXRMP native integration" in text:
        raise SystemExit("Unexpected MSBuild project context: "+str(project))
    ET.fromstring(text)
    return text

def fragment(text,includes,libs=(),defines=(),fixture=False):
    marker="matched native development fixture" if fixture else "ordinary local overlay"
    inc=xml.escape(";".join(map(str,includes)))
    pre=f"      <PreprocessorDefinitions>{';'.join(defines)};%(PreprocessorDefinitions)</PreprocessorDefinitions>\n" if defines else ""
    link=f'''    <Link>
      <AdditionalDependencies>{xml.escape(';'.join(map(str,libs)))};ws2_32.lib;winmm.lib;%(AdditionalDependencies)</AdditionalDependencies>
    </Link>
''' if libs else ""
    block=f'''  <!-- OXRMP native integration: Release x64 only ({marker}) -->
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <ClCompile>
      <AdditionalIncludeDirectories>{inc};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
{pre}    </ClCompile>
{link}  </ItemDefinitionGroup>
'''
    result=text.replace(MARKER,block+MARKER)
    ET.fromstring(result)
    return result

def fixture_archive(build):
    cache=(build/"CMakeCache.txt").read_text()
    for entry in ("OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE:BOOL=ON","OXRMP_ENET:BOOL=ON",
                  "OXRMP_TESTS:BOOL=OFF","CMAKE_GENERATOR_PLATFORM:INTERNAL=x64"):
        if entry not in cache.splitlines():
            raise SystemExit("Wrong native fixture CMake archive configuration: "+entry)
    # Verify the generated MSBuild net target itself carries the bridge flag,
    # not just the human-facing configuration cache or a default .lib.
    project=build/"oxrmp_net.vcxproj"
    text=project.read_text(encoding="utf-8-sig")
    document=ET.fromstring(text)
    release=[node for node in document.findall(".//m:ItemDefinitionGroup",NS)
             if "Release|x64" in (node.get("Condition") or "")]
    if not any("OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1" in (defs.text or "").split(";")
               for node in release for defs in node.findall(".//m:ClCompile/m:PreprocessorDefinitions",NS)):
        raise SystemExit("Missing Release x64 fixture bridge compile definition in the native net project")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Validate clean project XML and import marker only')
    parser.add_argument('--matched-native-guest-fixture',action='store_true',help='Local full matched source development build; requires all seven explicit source flags')
    args=parser.parse_args()
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip()!=PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if args.matched_native_guest_fixture:check_source_markers(ENGINE)
    elif fixture_source_markers(ENGINE):raise SystemExit("Ordinary MSBuild overlay cannot link prepared native fixture sources")
    if not args.check and 'runtime_impl.hpp' not in (ENGINE/"src/xrGame/Level.cpp").read_text(encoding="utf-8"):
        raise SystemExit("Apply patch_openxray.py first")
    project=ENGINE/"src/xrGame/xrGame.vcxproj"
    text=clean_project(project)
    physics=ENGINE/"src/xrPhysics/xrPhysics.vcxproj"
    phytext=clean_project(physics) if args.matched_native_guest_fixture else None
    core_xml=ET.parse(ENGINE/"src/xrCore/xrCore.vcxproj").getroot()
    source=core_xml.findall(".//m:ClCompile",NS)
    if sum(node.get("Include")==r"Compression\rt_compressor.cpp" for node in source)!=1 or not any(
        "lzo.lib" in (node.text or "").split(";") for node in core_xml.findall(".//m:AdditionalDependencies",NS)):
        raise SystemExit("Unexpected pinned xrCore archive codec project")
    if args.check:
        print('Pinned MSBuild project XML and import marker validated; no files modified.')
        return
    build=ROOT/("build-win-native-guest-fixture" if args.matched_native_guest_fixture else "build-win")
    if args.matched_native_guest_fixture:fixture_archive(build)
    else:
        cache=build/"CMakeCache.txt"
        if cache.is_file() and "OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE:BOOL=ON" in cache.read_text().splitlines():
            raise SystemExit("Ordinary MSBuild overlay cannot link the fixture-only transport archive")
        net=build/"oxrmp_net.vcxproj"
        if net.is_file() and "OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1" in net.read_text(encoding="utf-8-sig"):
            raise SystemExit("Ordinary MSBuild overlay cannot link a fixture-defined transport")
    libs=build/"lib"
    names=["oxrmp_net.lib","oxrmp_core.lib","enet.lib"]
    if not all((libs/n).is_file() for n in names):
        raise SystemExit("Build OXRMP Release static libraries in "+str(libs)+" first")
    inc=[ROOT/p for p in ("adapters/openxray16","core/include","net/include")]
    updated=fragment(text,inc,[libs/n for n in names],DEFINES if args.matched_native_guest_fixture else (),args.matched_native_guest_fixture)
    # The world overlay includes a project-local header in xrPhysics.cpp too;
    # all stock modules are rebuilt together, not just the xrGame DLL.
    phyupdated=fragment(phytext,inc[:1],defines=PHYSICS_DEFINES,fixture=True) if phytext is not None else None
    project.write_text(updated,encoding="utf-8")
    if phyupdated is not None:physics.write_text(phyupdated,encoding="utf-8")
    print("Release x64 MSBuild matched development fixture applied" if args.matched_native_guest_fixture else "Release x64 MSBuild overlay applied")
if __name__=="__main__":
    main()
