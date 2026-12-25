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
