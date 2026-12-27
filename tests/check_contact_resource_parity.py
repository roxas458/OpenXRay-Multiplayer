#!/usr/bin/env python3
"""Read-only pinned fsgame/LocatorAPI and local resource preflight audit."""
from pathlib import Path
import sys

root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
mount=(root/'tools/local-dropin-fsgame.ltx').read_text()
stock=(pin/'src/xrCore/LocatorAPI.cpp').read_text(encoding='utf-8-sig')
launcher=(root/'tools/start-native-host-contact.ps1').read_text()
fixture=(root/'tests/native_host_contact_launcher.ps1').read_text()
assert 'strncmp(strext(N), ".db", 3)' in stock and 'strncmp(strext(N), ".xdb", 4)' in stock
for path in ('mp','levels','resources','localization','patches','gamedata'):
    assert f'{path}\\' in mount
assert "foreach($name in @('mp','levels','resources','localization','patches','gamedata'))" in launcher
scan=launcher[launcher.index('function Get-OxrContactResourceFiles'):launcher.index('function Get-OxrContactResourceHash')]
assert 'ReparsePoint' in scan and 'EnumerateFileSystemEntries' in scan and 'OrdinalIgnoreCase' in scan
assert "$node.Loose" in scan and ".StartsWith('.db'" in scan and ".StartsWith('.xdb'" in scan
assert 'Ambiguous game resource path' in scan and 'Resource scan escaped' in scan
hash_fn=launcher[launcher.index('function Get-OxrContactResourceHash'):launcher.index('function Assert-OxrContactResources')]
assert '[IO.FileShare]::Read' in hash_fn and 'ComputeHash($stream)' in hash_fn and 'LastWriteTimeUtc' in hash_fn
assert 'Get-OxrContactResourceHash $left[$key]' in launcher and 'Get-OxrContactResourceHash $right[$key]' in launcher
assert '$a.Sha -cne $b.Sha' in launcher and 'Game resource set changed during check' in launcher
invoke=launcher[launcher.index('function Invoke-OxrNativeHostContact'): ]
assert invoke.index('Assert-OxrContactResources $layout')<invoke.index('Initialize-OxrContactParty')
assert invoke.index("if($a.Mode -ne 'setup'){Assert-OxrContactResources $p}")<invoke.index('[Diagnostics.Process]::Start')
assert 'same-length script replacement with preserved timestamp' in fixture
assert 'extra archive refused' in fixture and 'missing root archive refused' in fixture
print('CONTACT_RESOURCE_PARITY_SOURCE_OK exact mounted archives and loose gamedata checked before launch; no game started')
