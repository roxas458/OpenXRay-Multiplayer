#!/usr/bin/env python3
"""Check local-only matched kit and explicit launcher's mode/flag contracts."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
import native_host_resources_fixture_build as fixture
build=(root/'tools/build-native-host-contact.ps1').read_text(encoding='utf-8-sig')
assert '[switch]$StageLocalKit' in build, 'No explicit local kit option for manually built matched native engine'
pack=(root/'tools/stage-native-host-contact-local.ps1').read_text(encoding='utf-8-sig')
launch=(root/'tools/start-native-host-contact.ps1').read_text(encoding='utf-8-sig')
assert build.index('OXRMP_MATCHED_HOST_CONTACT_WINDOWS_COMPILE_OK')<build.index('if($StageLocalKit)',build.index('OXRMP_MATCHED_HOST_CONTACT_WINDOWS_COMPILE_OK'))
for src in (pack,launch):
    assert 'NATIVE-HOST-CONTACT.json' in src and 'matched-native-host-contact-local' in src
    for flag in fixture.GAME_DEFINES+(fixture.BODY_DEFINE,fixture.CONTACT_DEFINE):assert flag in src,flag
    for flag in fixture.PHYSICS_DEFINES+(fixture.CONTACT_DEFINE,):assert flag in src,flag
assert 'NATIVE-GUEST-FIXTURE.json' not in pack and 'Zip' not in pack
assert "'docs/native-vanilla-playtest-ru.md'" in pack, 'Matched kit must include the separate-PC game-menu guide, not only the old lab launcher'
assert "'OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE'" in launch and "'OXRMP_LOCAL_MANAGED_GUEST'" in launch
assert "'managed-'+$inventory" in launch and 'Assert-OxrFixtureCopies' in launch
assert '127.0.0.1' in launch and 'Initialize-OxrParty' in launch and 'Read-OxrParty' in launch
assert 'if($MyInvocation.InvocationName -ne' in launch
print('NATIVE_HOST_CONTACT_LOCAL_PLAN_OK matched explicit local kit, no automatic public artifact')
