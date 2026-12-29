"""Read-only source guard for the native playtest diagnostic selection."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
source=(root/'tools/collect-playtest.ps1').read_text(encoding='utf-8')
marker=re.search(r"^\$marker='([^']+)'$",source,re.M).group(1)
pattern=re.compile(marker)
for message in ('OXRMP: stock checkpoint 1','OXRMP remote actor ready',
                'OXRMP fixture: matched direct-single native guest owner prepared',
                'OXRMP managed PM: actual stock projectile source unavailable',
                'OXRMP managed avatar: exact native skeletal presentation current',
                'OXRMP surge export: two exact mounted resources saved locally in C:\\Users\\Test'):
    found=pattern.search('C:\\private\\log [2026] '+message)
    assert found and found.string[found.start():]==message
for message in ('normal script log private data','NOTOXRMP: foo','not_ OXRMPx: foo','OXRMP unrelated text'):
    assert pattern.search(message) is None
assert 'Substring($found.Index)' in source
assert 'two exact mounted resources saved locally (path omitted)' in source
assert "if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }" in source
for forbidden in ('Invoke-WebRequest','Invoke-RestMethod','Start-Process','Get-ChildItem'):
    assert forbidden not in source
print('PLAYTEST_DIAGNOSTICS_SOURCE_OK new actual stock and extraction marker coverage; no upload or overwrite')
# Separate computers must be able to collect only their own log; a four-player
# session must not require the host to move raw guest logs between machines.
for fragment in ("$Client2Log", "$Client3Log", "$Role", "$Log",
                 "'guest-1','guest-2','guest-3'", "FileMode]::CreateNew",
                 "HostLog", "ClientLog", "invitation omitted"):
    assert fragment in source, fragment
stage=(root/'tools/stage-native-host-contact-local.ps1').read_text(encoding='utf-8')
assert "'tools/collect-playtest.ps1'" in stage
# Explicit local install verification prevents a stale xrGame.dll from being
# mistaken for this playtest revision. Never search for installations or
# accept paths from the manifest outside the enumerated staged game files.
assert '[string]$GameRoot' in source
assert "Join-Path $PSScriptRoot 'NATIVE-HOST-CONTACT.json'" in source
assert "'matched-native-host-contact-local'" in source
assert "'Release|x64'" in source
assert 'Get-FileHash -LiteralPath $file -Algorithm SHA256' in source
assert "'bin/xrGame.dll'" in source and "'bin/xrEngine.exe'" in source
assert "'patches/xpatch_openxray_plus.db'" in source
assert 'ReparsePoint' in source and 'ContainsKey($rel)' in source
assert 'Local matched-kit revision:' in source
assert 'Local install file status:' in source
assert 'Local install verification skipped' in source
assert 'Local install verification result:' in source
print('PLAYTEST_LOCAL_KIT_IDENTITY_SOURCE_OK optional explicit install file hashes, no arbitrary manifest paths')
# The mounted-path configuration is part of the installed kit. Its omission
# must not be reported as a successful verification of every staged file.
assert 'FsgameSha256=' in stage and "(Join-Path $stage 'fsgame.ltx') -Algorithm SHA256" in stage
assert '$m.FsgameSha256' in source and "$seen['fsgame.ltx']" in source
assert 'legacy kit: fsgame.ltx not attested' in source
assert "if ($rel -ceq 'fsgame.ltx')" in source
# Legacy kits remain readable; a complete newer manifest declares precisely
# the epoch and wire protocol for comparing host and guest installations.
assert 'Local matched-kit native epoch:' in source and 'Local matched-kit wire version:' in source
assert 'legacy kit: protocol metadata not attested' in source
# The real failing guest log had no native markers but did report the stock
# renderer. Export only a fixed known mode, never the rest of the line/path.
renderer=re.search(r"^\$rendererMarker='([^']+)'$",source,re.M)
assert renderer, "cold-menu renderer evidence missing from diagnostic collector"
renderer_pattern=re.compile(renderer.group(1))
for mode in ('renderer_r1','renderer_r2a','renderer_r2','renderer_r2.5','renderer_r3','renderer_r4','renderer_rgl'):
    m=renderer_pattern.fullmatch('Selected renderer: '+mode)
    assert m and m.group(1)==mode
for unsafe in ('Selected renderer: renderer_r2 C:\\private',
               'prefix Selected renderer: renderer_r2','Selected renderer: secret'):
    assert not renderer_pattern.fullmatch(unsafe)
assert 'Stock renderer mode:' in source and source.index('Stock renderer mode:') < source.index('No OXRMP markers found.')
print('PLAYTEST_COLD_MENU_RENDERER_SOURCE_OK allowlisted fixed stock mode, even with no OXRMP markers')
