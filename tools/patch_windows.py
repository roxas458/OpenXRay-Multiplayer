#!/usr/bin/env python3
"""Add OXRMP Release static libraries to the pinned MSBuild project."""
import argparse
import pathlib
import xml.etree.ElementTree as ET
import subprocess
import xml.sax.saxutils as xml
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Validate clean project XML and import marker only')
    args=parser.parse_args()
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip()!=PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if not args.check and 'runtime_impl.hpp' not in (ENGINE/"src/xrGame/Level.cpp").read_text(encoding="utf-8"):
        raise SystemExit("Apply patch_openxray.py first")
    project=ENGINE/"src/xrGame/xrGame.vcxproj"
    text=project.read_text(encoding="utf-8-sig")
    marker=r'  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />'
    if text.count(marker)!=1 or "OXRMP native integration" in text:
        raise SystemExit("Unexpected MSBuild project context")
    ET.fromstring(text)
    # This optional export is built by the existing xrCore project. The overlay's
    # xrGame must remain loadable with the original xrCore and need no extra .lib.
    core_xml=ET.parse(ENGINE/"src/xrCore/xrCore.vcxproj").getroot()
    ns={"m":"http://schemas.microsoft.com/developer/msbuild/2003"}
    source=core_xml.findall(".//m:ClCompile",ns)
    if sum(node.get("Include")==r"Compression\rt_compressor.cpp" for node in source)!=1 or not any(
        "lzo.lib" in (node.text or "").split(";") for node in core_xml.findall(".//m:AdditionalDependencies",ns)):
        raise SystemExit("Unexpected pinned xrCore archive codec project")
    if args.check:
        print('Pinned MSBuild project XML and import marker validated; no files modified.')
        return
    libs=ROOT/"build-win"/"lib"
    names=["oxrmp_net.lib","oxrmp_core.lib","enet.lib"]
    if not all((libs/n).is_file() for n in names):
        raise SystemExit("Build OXRMP Release static libraries in build-win/lib first")
    inc=xml.escape(";".join(str(ROOT/p) for p in ("adapters/openxray16","core/include","net/include")))
    lib=xml.escape(";".join(str(libs/n) for n in names))
    fragment=f'''  <!-- OXRMP native integration: Release x64 only -->
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <ClCompile>
      <AdditionalIncludeDirectories>{inc};%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
    </ClCompile>
    <Link>
      <AdditionalDependencies>{lib};ws2_32.lib;winmm.lib;%(AdditionalDependencies)</AdditionalDependencies>
    </Link>
  </ItemDefinitionGroup>
'''
    updated=text.replace(marker,fragment+marker)
    ET.fromstring(updated)
    project.write_text(updated,encoding="utf-8")
    print("Release x64 MSBuild overlay applied")
if __name__=="__main__":
    main()
