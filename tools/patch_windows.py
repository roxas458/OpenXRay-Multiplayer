#!/usr/bin/env python3
"""Add OXRMP Release static libraries to the pinned MSBuild project."""
import pathlib
import subprocess
import xml.sax.saxutils as xml
ROOT = pathlib.Path(__file__).resolve().parents[1]
ENGINE = ROOT / "engines" / "openxray16"
PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    if subprocess.check_output(["git","-C",str(ENGINE),"rev-parse","HEAD"],text=True).strip()!=PIN:
        raise SystemExit("Unexpected OpenXRay revision")
    if 'oxrmp_visual_proxy.hpp' not in (ENGINE/"src/xrGame/Level.cpp").read_text(encoding="utf-8"):
        raise SystemExit("Apply patch_openxray.py first")
    project=ENGINE/"src/xrGame/xrGame.vcxproj"
    text=project.read_text(encoding="utf-8-sig")
    marker=r'  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />'
    if text.count(marker)!=1 or "OXRMP native integration" in text:
        raise SystemExit("Unexpected MSBuild project context")
    libs=ROOT/"build-win"/"lib"
    names=["oxrmp_net.lib","oxrmp_core.lib","enet.lib"]
    if not all((libs/n).is_file() for n in names):
        raise SystemExit("Build OXRMP Release static libraries in build-win/lib first")
    inc=xml.escape(";".join(str(ROOT/p) for p in ("adapters/openxray16","core/include")))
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
    project.write_text(text.replace(marker,fragment+marker),encoding="utf-8")
    print("Release x64 MSBuild overlay applied")
if __name__=="__main__":
    main()
