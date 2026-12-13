[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$engine = Join-Path $root 'engines/openxray16'
$bin = Join-Path $engine 'bin/x64/Release'
foreach ($file in @('xrEngine.exe','xrGame.dll','utils/xrCompress.exe')) {
    if (!(Test-Path (Join-Path $bin $file))) { throw "Missing $file. Build the patched Release x64 solution first." }
}
if (!(Get-Command 7z -ErrorAction SilentlyContinue)) { throw '7z must be installed and on PATH (required by upstream packaging).' }
$out = Join-Path $root 'playtest-local'
$stage = Join-Path $out ('OXRMP-0.4.2-win64-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
if (Test-Path $stage) { throw 'Output already exists; retry with a new timestamp.' }
New-Item -ItemType Directory -Path $stage -Force | Out-Null
# Stage only built engine files and pinned upstream patch resources. Never read or copy installed game assets.
New-Item -ItemType Directory -Path (Join-Path $stage 'bin'),(Join-Path $stage 'patches') | Out-Null
Get-ChildItem $bin -File | Where-Object { $_.Extension -in @('.dll','.exe') -and $_.Name -notlike 'mfc*' } | Copy-Item -Destination (Join-Path $stage 'bin')
Copy-Item (Join-Path $engine 'res/fsgame.ltx') $stage
Copy-Item (Join-Path $engine 'License.txt') (Join-Path $stage 'OpenXRay-License.txt')
Copy-Item (Join-Path $root 'third_party/enet/LICENSE') (Join-Path $stage 'ENet-LICENSE.txt')
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.md') $stage
Copy-Item (Join-Path $root 'docs/playtest-0.4.2.md') $stage
Copy-Item (Join-Path $root 'tools/start-playtest.ps1') $stage
Copy-Item (Join-Path $root 'tools/collect-playtest.ps1') $stage
# Use the original compressor and packing configuration from the pinned engine tree.
$patchName = 'xpatch_openxray_plus.db'
$res = Join-Path $engine 'res'
$temporaryPatch = Join-Path $res ('oxrmp-playtest-' + [guid]::NewGuid().ToString('N') + '.db')
Push-Location $res
try {
    & (Join-Path $bin 'utils/xrCompress.exe') gamedata -ltx openxray_plus.ltx -filename ([IO.Path]::GetFileName($temporaryPatch))
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $temporaryPatch)) { throw 'Upstream patch compression failed.' }
    Move-Item $temporaryPatch (Join-Path $stage ('patches/' + $patchName))
} finally {
    Pop-Location
    if (Test-Path $temporaryPatch) { Remove-Item $temporaryPatch }
}
Get-ChildItem $stage -Recurse -File | Sort-Object FullName | ForEach-Object {
    $relative = $_.FullName.Substring($stage.Length + 1).Replace('\','/')
    $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $relative"
} | Set-Content (Join-Path $stage 'SHA256SUMS.txt') -Encoding utf8
Write-Host "Local test kit: $stage"
Write-Host 'Not a public distribution. Follow the license notices and use separate game copies.'
