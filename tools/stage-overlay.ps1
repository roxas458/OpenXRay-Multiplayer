[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$engine=Join-Path $root 'engines/openxray16'
# Optional native guest development builds may never enter the ordinary
# overlay/ZIP packaging path, even if a caller bypasses the normal build helper.
$sourceOptions=[IO.File]::ReadAllText((Join-Path $engine 'src/xrGame/CMakeLists.txt'))
if((Test-Path -LiteralPath (Join-Path $root 'build-win-native-guest-fixture')) -or $sourceOptions -match 'OXRMP_(PREPARED_GUEST_[A-Z_]+|NATIVE_GUEST_[A-Z_]+)=1'){
    throw 'Matched native guest development fixture: ordinary overlay/ZIP packaging is forbidden.'
}
$pin='e973013044fd9afcfa4eb214a811988d14b71a0d'
$head=(& git -C $engine rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $head -ne $pin) { throw 'Unexpected engine revision' }
$dll=Join-Path $engine 'bin/x64/Release/xrGame.dll'
if (!(Test-Path -LiteralPath $dll -PathType Leaf)) { throw 'Build modified xrGame.dll first' }
$stage=Join-Path $root 'playtest-local/overlay'
if (Test-Path -LiteralPath $stage) { throw 'Overlay staging directory already exists; use a fresh checkout' }
New-Item -ItemType Directory -Path (Join-Path $stage 'bin') -Force | Out-Null
Copy-Item -LiteralPath $dll -Destination (Join-Path $stage 'bin/xrGame.dll')
Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'OXRMP-LICENSE.txt')
Copy-Item (Join-Path $engine 'License.txt') (Join-Path $stage 'OpenXRay-License.txt')
Copy-Item (Join-Path $root 'third_party/enet/LICENSE') (Join-Path $stage 'ENet-LICENSE.txt')
foreach ($name in @('LICENSE_SCOPE.md','THIRD_PARTY_NOTICES.md')) {
    Copy-Item (Join-Path $root $name) $stage
}
Copy-Item (Join-Path $root 'docs/campaign-0.9.md') (Join-Path $stage 'campaign-0.9.md')
foreach ($guide in @('windows-observer-test-ru.md','pending-observer-dialogue-ru.md','pending-observer-control.md','observer-journal-ru.md','personal-checkpoint-group.md','resident-inventory-ru.md','native-npc-display.md','native-remote-scene-lifetime.md','host-companion-residents-ru.md','companion-authority.md','local-companion-input.md','participant-quest-conditions.md','independent-party-quest-ru.md','local-dropin-playtest-ru.md','dropin-menu-ru.md','remote-client-entry.md','authoritative-world-0.15-ru.md','native-authority-roadmap-ru.md','native-one-server-audit.md','personal-native-isolation.md','native-alife-origin.md','online-agent-catalogue.md','personal-guest-state.md','dropin-bootstrap.md','quest-baseline-ru.md','host-native-baseline.md','coop-0.14-ru.md','ground-loot-playtest-ru.md','shared-dialogue-pages-ru.md','shared-shelter-objective.md','alife-incarnations.md','shared-campaign-0.13.md','shared-quest-actions.md','party-reserve-0.13.md','party-rollback-0.13.md','coop-0.13-ru.md','cooperative-menu.md','coop-0.11.md','coop-0.12.md','party-nicknames.md','dialogue-feed-0.12.md','host-weather-0.12.md','transport-v15.md','shared-journal-0.11.md','checkpoints-travel.md','handoff-0.11.md','motion-v14.md','coop-0.10.md','native-shared-dialogue-0.10.md','coop-map-handoff.md')) { Copy-Item (Join-Path $root "docs/$guide") (Join-Path $stage $guide) }
Copy-Item (Join-Path $root 'docs/overlay-playtest.md') (Join-Path $stage 'README.md')
foreach ($name in @('start-playtest.ps1','collect-playtest.ps1','start-local-dropin.ps1','local-dropin-fsgame.ltx')) {
    Copy-Item (Join-Path $root "tools/$name") $stage
}
$source=(& git -C $root rev-parse HEAD).Trim()
@("OXRMP source: $source","OpenXRay source: $pin","OXRMP version: 0.15.0-dev","Configuration: Release x64","Upstream base CI run: 45090650370","Upstream base artifact: 14780814377") | Set-Content (Join-Path $stage 'BUILD-INFO.txt') -Encoding utf8
Get-ChildItem $stage -Recurse -File | Sort-Object FullName | ForEach-Object {
    $relative=$_.FullName.Substring($stage.Length+1).Replace('\','/')
    "$((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant())  $relative"
} | Set-Content (Join-Path $stage 'SHA256SUMS.txt') -Encoding utf8
$binary=@(Get-ChildItem $stage -Recurse -File | Where-Object Extension -in @('.dll','.exe','.db','.7z'))
if ($binary.Count -ne 1 -or $binary[0].Name -ne 'xrGame.dll') { throw 'Unexpected files in overlay' }
Write-Host 'Experimental overlay staged; base engine and retail game data are not included.'
