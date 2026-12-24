"""Source-only build plan and MSBuild XML validation; no fake binaries/build."""
import pathlib
import tempfile
import subprocess
import sys
import xml.etree.ElementTree as ET
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import native_guest_fixture_build as fixture
import patch_windows as windows

def rejected(fn):
    try:fn()
    except (SystemExit,FileNotFoundError):return
    raise AssertionError("incorrectly accepted fixture precondition")

def main():
    assert len(fixture.FLAGS)==len(fixture.DEFINES)==7
    assert "--prepared-guest-body" in fixture.FLAGS
    assert fixture.PHYSICS_DEFINES==("OXRMP_PREPARED_GUEST_BODY=1",)
    assert "--prepared-guest-world" in fixture.FLAGS
    assert len(fixture.AUDITS)==8 and len(fixture.PINNED_AUDITS)==2 and len(fixture.TARGETS)==6
    assert "oxrmp_check_guest_story_adopt" in fixture.TARGETS
    assert fixture.PORTABLE_TESTS==("prepared_guest_body_config","guest_story_scope_contract")
    assert set(fixture.NATIVE_OUTPUT_REQUIRED)=={"oxrmp_check_prepared_guest_world","oxrmp_check_guest_story_adopt"}
    for target,receipt in fixture.NATIVE_OUTPUT_REQUIRED.items():
        rejected(lambda:fixture.require_native_output(target,"generic build passed; no actual native fixture"))
        fixture.require_native_output(target,receipt)
    windows_build=(ROOT/"tools/build-native-guest-fixture.ps1").read_text()
    assert all(f in windows_build for f in fixture.FLAGS+fixture.DEFINES)
    assert "OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=ON" in windows_build
    for normal in ("stage-overlay.ps1","prepare-playtest.ps1"):
        assert "ordinary overlay/ZIP packaging is forbidden" in (ROOT/"tools"/normal).read_text()
    with tempfile.TemporaryDirectory(prefix="native-guest-plan-") as tmp:
        root=pathlib.Path(tmp)
        game=root/"src/xrGame";physics=root/"src/xrPhysics"
        game.mkdir(parents=True);physics.mkdir(parents=True)
        cm=game/"CMakeLists.txt";cm.write_text("add_library(xrGame)\n")
        assert not fixture.fixture_source_markers(root)
        rejected(lambda:fixture.check_source_markers(root))
        cm.write_text("target_compile_definitions(xrGame PRIVATE "+fixture.DEFINES[0]+")\n")
        assert fixture.fixture_source_markers(root)
        rejected(lambda:fixture.check_source_markers(root))
        cm.write_text("\n".join("target_compile_definitions(xrGame PRIVATE "+d+")" for d in fixture.DEFINES)+
                      "\ntarget_compile_definitions(oxrmp_net PRIVATE OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1)\n")
        rejected(lambda:fixture.check_source_markers(root))
        (physics/"CMakeLists.txt").write_text("# OXRMP full matched quiescent physics fixture\n")
        rejected(lambda:fixture.check_source_markers(root))  # body macro must reach xrPhysics too
        (physics/"CMakeLists.txt").write_text("# OXRMP full matched quiescent physics fixture\n"+
            "\n".join("target_compile_definitions(xrPhysics PRIVATE "+d+")" for d in fixture.PHYSICS_DEFINES))
        rejected(lambda:fixture.check_source_markers(root))  # no story role source found
        (game/"actor_communication.cpp").write_text('#include "guest_story_native.inc"\n')
        fixture.check_source_markers(root)
        original=cm.read_text()
        cm.write_text(original+"\ntarget_compile_definitions( xrGame\n PRIVATE OXRMP_PREPARED_GUEST_PERSISTENT=1)\n")
        rejected(lambda:fixture.check_source_markers(root))  # later role not authorized by Body fixture
        cm.write_text(original)
        # Real upstream XML if present, otherwise exact synthetic marker.
        project=ROOT/"engines/openxray16/src/xrGame/xrGame.vcxproj"
        text=(subprocess.check_output(["git","-C",str(ROOT/"engines/openxray16"),"show",
              fixture.PIN+":src/xrGame/xrGame.vcxproj"]).decode("utf-8-sig")
              if project.is_file() else f'<Project xmlns="{windows.NS["m"]}">\n{windows.MARKER}\n</Project>')
        for mode,defs in ((False,()),(True,fixture.DEFINES)):
            output=windows.fragment(text,[root/"adapter path"],[root/"oxrmp_net.lib"],defs,mode)
            doc=ET.fromstring(output)
            node=doc.findall(".//m:ItemDefinitionGroup",windows.NS)[-1]
            assert node.get("Condition")=="'$(Configuration)|$(Platform)'=='Release|x64'"
            cl=node.find("m:ClCompile",windows.NS)
            assert str(root/"adapter path") in cl.find("m:AdditionalIncludeDirectories",windows.NS).text
            flags=cl.find("m:PreprocessorDefinitions",windows.NS)
            assert (flags is None) if not mode else set(flags.text.split(";"))==set(defs)|{"%(PreprocessorDefinitions)"}
        phy=windows.fragment(text,[root/"adapter path"],defines=fixture.PHYSICS_DEFINES,fixture=True)
        node=ET.fromstring(phy).findall(".//m:ItemDefinitionGroup",windows.NS)[-1]
        assert node.find("m:Link",windows.NS) is None
        assert node.find("m:ClCompile/m:PreprocessorDefinitions",windows.NS).text.split(";")==list(fixture.PHYSICS_DEFINES)+["%(PreprocessorDefinitions)"]
        # Fake XML/cache here are deliberately only plan validation, not .libs
        # or a successful build marker. Actual build helper requires fresh
        # directories, generated Release x64 target and actual native libraries.
        cache=root/"CMakeCache.txt"
        cache.write_text("OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE:BOOL=OFF\n")
        rejected(lambda:windows.fixture_archive(root))
        cache.write_text("OXRMP_MSBUILD_NATIVE_GUEST_FIXTURE:BOOL=ON\nOXRMP_ENET:BOOL=ON\nOXRMP_TESTS:BOOL=OFF\nCMAKE_GENERATOR_PLATFORM:INTERNAL=x64\n")
        target=root/"oxrmp_net.vcxproj"
        for config,accept in (("Debug|x64",False),("Release|x64",True)):
            target.write_text(f'<Project xmlns="{windows.NS["m"]}"><ItemDefinitionGroup Condition="\'$(Configuration)|$(Platform)\'==\'{config}\'"><ClCompile><PreprocessorDefinitions>OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1;%(PreprocessorDefinitions)</PreprocessorDefinitions></ClCompile></ItemDefinitionGroup></Project>')
            if accept:windows.fixture_archive(root)
            else:rejected(lambda:windows.fixture_archive(root))
    result=subprocess.run([sys.executable,str(ROOT/"tools/native_guest_fixture_build.py"),"linux-build"],capture_output=True,text=True)
    assert result.returncode!=0 and "--development-only" in result.stderr
    print("NATIVE_GUEST_FIXTURE_PLAN_OK distinct optional macro/Release archive, source guards; no build or game")
if __name__=="__main__":main()
