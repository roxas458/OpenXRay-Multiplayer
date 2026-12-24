[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$engine = Join-Path $root 'engines/openxray16'
$bin = Join-Path $engine 'bin/x64/Release'
foreach ($file in @('xrEngine.exe','xrGame.dll','utils/xrCompress.exe')) {
    if (!(Test-Path (Join-Path $bin $file))) { throw "Missing $file. Build the patched Release x64 solution first." }
}
$out = Join-Path $root 'playtest-local'
$stage = Join-Path $out ('OXRMP-0.15.0-win64-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
if (Test-Path $stage) { throw 'Output already exists; retry with a new timestamp.' }
New-Item -ItemType Directory -Path $stage -Force | Out-Null
# Stage only built engine files and pinned upstream patch resources. Never read or copy installed game assets.
New-Item -ItemType Directory -Path (Join-Path $stage 'bin'),(Join-Path $stage 'patches') | Out-Null
Get-ChildItem $bin -File | Where-Object { $_.Extension -in @('.dll','.exe') -and $_.Name -notlike 'mfc*' } | Copy-Item -Destination (Join-Path $stage 'bin')
Copy-Item (Join-Path $engine 'res/fsgame.ltx') $stage
Copy-Item (Join-Path $engine 'License.txt') (Join-Path $stage 'OpenXRay-License.txt')
Copy-Item (Join-Path $root 'third_party/enet/LICENSE') (Join-Path $stage 'ENet-LICENSE.txt')
Copy-Item (Join-Path $root 'THIRD_PARTY_NOTICES.md') $stage
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'OXRMP-LICENSE.txt')
Copy-Item (Join-Path $root 'LICENSE_SCOPE.md') $stage
Copy-Item (Join-Path $root 'docs/playtest-0.4.2.md') $stage
foreach ($guide in @('pending-observer-control.md','observer-journal-ru.md','personal-checkpoint-group.md','resident-inventory-ru.md','native-npc-display.md','native-remote-scene-lifetime.md','host-companion-residents-ru.md','companion-authority.md','local-companion-input.md','participant-quest-conditions.md','independent-party-quest-ru.md','local-dropin-playtest-ru.md','dropin-menu-ru.md','remote-client-entry.md','authoritative-world-0.15-ru.md','native-authority-roadmap-ru.md','native-one-server-audit.md','personal-native-isolation.md','native-alife-origin.md','online-agent-catalogue.md','personal-guest-state.md','dropin-bootstrap.md','quest-baseline-ru.md','host-native-baseline.md','coop-0.14-ru.md','ground-loot-playtest-ru.md','shared-dialogue-pages-ru.md','shared-shelter-objective.md','alife-incarnations.md','shared-campaign-0.13.md','shared-quest-actions.md','party-reserve-0.13.md','party-rollback-0.13.md','coop-0.13-ru.md','cooperative-menu.md','coop-0.10.md','native-shared-dialogue-0.10.md','coop-map-handoff.md','coop-0.11.md','coop-0.12.md','party-nicknames.md','dialogue-feed-0.12.md','host-weather-0.12.md','transport-v15.md','shared-journal-0.11.md','checkpoints-travel.md','handoff-0.11.md','motion-v14.md')) { Copy-Item (Join-Path $root "docs/$guide") $stage }
foreach ($name in @('start-playtest.ps1','start-local-dropin.ps1','local-dropin-fsgame.ltx')) { Copy-Item (Join-Path $root "tools/$name") $stage }
Copy-Item (Join-Path $root 'tools/collect-playtest.ps1') $stage
# Use the original compressor and packing configuration from the pinned engine tree.
$patchName = 'xpatch_openxray_plus.db'
$res = Join-Path $engine 'res'
$temporaryPatch = Join-Path $res ('oxrmp-playtest-' + [guid]::NewGuid().ToString('N') + '.db')
$oldPath = $env:PATH
Push-Location $res
try {
    $env:PATH = "$bin;$oldPath"
    & (Join-Path $bin 'utils/xrCompress.exe') gamedata -ltx openxray_plus.ltx -filename ([IO.Path]::GetFileName($temporaryPatch))
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $temporaryPatch)) { throw 'Upstream patch compression failed.' }
    Move-Item $temporaryPatch (Join-Path $stage ('patches/' + $patchName))
} finally {
    $env:PATH = $oldPath
    Pop-Location
    if (Test-Path $temporaryPatch) { Remove-Item $temporaryPatch }
}
Get-ChildItem $stage -Recurse -File | Sort-Object FullName | ForEach-Object {
    $relative = $_.FullName.Substring($stage.Length + 1).Replace('\','/')
    $hash = (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $relative"
} | Set-Content (Join-Path $stage 'SHA256SUMS.txt') -Encoding utf8
foreach ($file in @('bin/xrEngine.exe','bin/xrGame.dll','patches/xpatch_openxray_plus.db','fsgame.ltx','OXRMP-LICENSE.txt','OpenXRay-License.txt','ENet-LICENSE.txt','SHA256SUMS.txt')) {
    if (!(Test-Path (Join-Path $stage $file) -PathType Leaf)) { throw "Incomplete kit: $file" }
}
$zip = "$stage.zip"
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip
Write-Host "Local test kit: $stage"
Write-Host "Local ZIP: $zip"
Write-Host 'Not a public distribution. Follow the license notices and use separate game copies.'
