#!/usr/bin/env python3
"""Add OXRMP Release static libraries to the pinned MSBuild project."""
import argparse
import pathlib
import xml.etree.ElementTree as ET
import subprocess
import xml.sax.saxutils as xml
from native_guest_fixture_build import DEFINES, PHYSICS_DEFINES, check_source_markers, fixture_source_markers
import native_host_resources_fixture_build as contact_kit
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
MARKER=r'  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />'
NS={"m":"http://schemas.microsoft.com/developer/msbuild/2003"}

def adapter_include_roots(root=ROOT):
    # Shared actual MSBuild include-root contract used by composed source
    # audit as well as native Windows project generation.
    return [root/p for p in ("adapters/openxray16","core/include","net/include")]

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
      <AdditionalDependencies>{xml.escape(';'.join(map(str,libs)))};ws2_32.lib;winmm.lib;bcrypt.lib;advapi32.lib;iphlpapi.lib;%(AdditionalDependencies)</AdditionalDependencies>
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
    cache=(build/"CMakeCache.txt").read_text(encoding='utf-8-sig')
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

def check_contact_source_markers(engine):
    """The Windows host-contact compile kit exactly mirrors the Linux source macro matrix."""
    game=(engine/"src/xrGame/CMakeLists.txt").read_text(encoding="utf-8-sig")
    physics=(engine/"src/xrPhysics/CMakeLists.txt").read_text(encoding="utf-8-sig")
    contact_kit.require_defines(game,"xrGame",contact_kit.GAME_DEFINES+(contact_kit.BODY_DEFINE,contact_kit.CONTACT_DEFINE))
    contact_kit.require_defines(game,"oxrmp_net",("OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1",))
    contact_kit.require_defines(physics,"xrPhysics",contact_kit.PHYSICS_DEFINES+(contact_kit.CONTACT_DEFINE,))

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Validate clean project XML and import marker only')
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--matched-native-host-contact-development',action='store_true',help='Compile-only full matched 12-option development source; not a playable package')
    mode.add_argument('--matched-native-guest-fixture',action='store_true',help='Local full matched source development build; requires all seven explicit source flags')
    args=parser.parse_args()
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip()!=PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    contact=args.matched_native_host_contact_development
    fixture=contact or args.matched_native_guest_fixture
    if contact:check_contact_source_markers(ENGINE)
    elif args.matched_native_guest_fixture:check_source_markers(ENGINE)
    elif fixture_source_markers(ENGINE):raise SystemExit("Ordinary MSBuild overlay cannot link prepared native fixture sources")
    if not args.check and 'runtime_impl.hpp' not in (ENGINE/"src/xrGame/Level.cpp").read_text(encoding="utf-8"):
        raise SystemExit("Apply patch_openxray.py first")
    project=ENGINE/"src/xrGame/xrGame.vcxproj"
    text=clean_project(project)
    physics=ENGINE/"src/xrPhysics/xrPhysics.vcxproj"
    phytext=clean_project(physics) if fixture else None
    core_xml=ET.parse(ENGINE/"src/xrCore/xrCore.vcxproj").getroot()
    source=core_xml.findall(".//m:ClCompile",NS)
    if sum(node.get("Include")==r"Compression\rt_compressor.cpp" for node in source)!=1 or not any(
        "lzo.lib" in (node.text or "").split(";") for node in core_xml.findall(".//m:AdditionalDependencies",NS)):
        raise SystemExit("Unexpected pinned xrCore archive codec project")
    if args.check:
        print('Pinned MSBuild project XML and import marker validated; no files modified.')
        return
    build=ROOT/("build-win-native-host-contact" if contact else "build-win-native-guest-fixture" if fixture else "build-win")
    if fixture:fixture_archive(build)
    else:
        cache=build/"CMakeCache.txt"
        if cache.is_file() and "OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE:BOOL=ON" in cache.read_text(encoding='utf-8-sig').splitlines():
            raise SystemExit("Ordinary MSBuild overlay cannot link the fixture-only transport archive")
        net=build/"oxrmp_net.vcxproj"
        if net.is_file() and "OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1" in net.read_text(encoding="utf-8-sig"):
            raise SystemExit("Ordinary MSBuild overlay cannot link a fixture-defined transport")
    libs=build/"lib"
    names=["oxrmp_net.lib","oxrmp_core.lib","enet.lib"]
    if not all((libs/n).is_file() for n in names):
        raise SystemExit("Build OXRMP Release static libraries in "+str(libs)+" first")
    inc=adapter_include_roots()
    game_defines=contact_kit.GAME_DEFINES+(contact_kit.BODY_DEFINE,contact_kit.CONTACT_DEFINE) if contact else DEFINES if fixture else ()
    physics_defines=contact_kit.PHYSICS_DEFINES+(contact_kit.CONTACT_DEFINE,) if contact else PHYSICS_DEFINES
    updated=fragment(text,inc,[libs/n for n in names],game_defines,fixture)
    # The world overlay includes a project-local header in xrPhysics.cpp too;
    # all stock modules are rebuilt together, not just the xrGame DLL.
    phyupdated=fragment(phytext,inc[:1],defines=physics_defines,fixture=True) if phytext is not None else None
    project.write_text(updated,encoding="utf-8")
    if phyupdated is not None:physics.write_text(phyupdated,encoding="utf-8")
    print("Release x64 MSBuild matched contact compile-only kit applied" if contact else "Release x64 MSBuild matched development fixture applied" if fixture else "Release x64 MSBuild overlay applied")
if __name__=="__main__":
    main()
