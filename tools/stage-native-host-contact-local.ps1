# Local-only staging helper. Only called following a successful user-started
# matched MSBuild run; does not launch a game, upload, or install anything.
# Extract the exact negotiated contract from the source being built. Do not
# allow a manually typed archive label to drift from the matched executable.
function Get-OxrNativeKitProtocol([string]$root){
    $checkpoint=Get-Content -LiteralPath (Join-Path $root 'core/include/oxrmp/checkpoint_transfer.hpp') -Raw
    $motion=Get-Content -LiteralPath (Join-Path $root 'core/include/oxrmp/motion.hpp') -Raw
    $epochMatches=[regex]::Matches($checkpoint,'\bcapability\s*=\s*0x([0-9a-f]{8})u\s*;')
    $wireMatches=[regex]::Matches($motion,'\bwire_version\s*=\s*([1-9][0-9]{0,2})\s*;')
    if($epochMatches.Count -ne 1 -or $wireMatches.Count -ne 1){throw 'Missing unique native source protocol contract.'}
    $hex=$epochMatches[0].Groups[1].Value
    $epoch=-join @(for($i=0;$i -lt 8;$i+=2){[char][Convert]::ToByte($hex.Substring($i,2),16)})
    $wire=[int]$wireMatches[0].Groups[1].Value
    if($epoch -cnotmatch '^[A-Z0-9]{4}$' -or $wire -lt 1 -or $wire -gt 255){throw 'Invalid native source protocol contract.'}
    return @{NativeEpoch=$epoch;WireVersion=$wire}
}
function Stage-OxrNativeHostContactLocal([string]$root,[string]$engine,[string]$bin,[string]$stage,[string]$source,[string]$pin){
    if($source -cnotmatch '^[0-9a-f]{40}$' -or $pin -cne 'e973013044fd9afcfa4eb214a811988d14b71a0d'){throw 'Missing exact matched source receipt.'}
    if(Test-Path -LiteralPath $stage){throw 'Refusing to overwrite an existing local contact kit.'}
    $contract=Get-OxrNativeKitProtocol $root
    $required=@('xrEngine.exe','xrGame.dll','xrCore.dll','xrPhysics.dll','xrRender_R4.dll','xrRender_GL.dll','utils/xrCompress.exe')
    foreach($name in $required){if(!(Test-Path -LiteralPath (Join-Path $bin $name) -PathType Leaf)){throw "Missing matched binary $name"}}
    $defines=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
    $physicsDefines=@('OXRMP_PREPARED_GUEST_BODY=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
    New-Item -ItemType Directory -Path $stage,(Join-Path $stage 'bin'),(Join-Path $stage 'patches') | Out-Null
    Get-ChildItem -LiteralPath $bin -File | Where-Object Extension -in @('.dll','.exe') | Copy-Item -Destination (Join-Path $stage 'bin')
    Copy-Item (Join-Path $engine 'res/fsgame.ltx') $stage
    foreach($name in @('start-native-host-contact.ps1','start-native-guest-fixture.ps1','start-local-dropin.ps1','local-dropin-fsgame.ltx')){Copy-Item (Join-Path $root "tools/$name") $stage}
    Copy-Item (Join-Path $root 'docs/windows-managed-contact-local-ru.md') $stage
    # Keep the actual separate-PC menu path discoverable in the same matched kit.
    Copy-Item (Join-Path $root 'docs/native-vanilla-playtest-ru.md') $stage
    Copy-Item (Join-Path $root 'tools/collect-playtest.ps1') $stage
    foreach($name in @('campaign-acceptance-ru.md','vanilla-coop-contract-ru.md','windows-four-player-world-acceptance-ru.md','windows-coop-recovery-acceptance-ru.md')){Copy-Item (Join-Path $root "docs/$name") $stage}
    Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'OXRMP-LICENSE.txt')
    Copy-Item (Join-Path $engine 'License.txt') (Join-Path $stage 'OpenXRay-License.txt')
    Copy-Item (Join-Path $root 'third_party/enet/LICENSE') (Join-Path $stage 'ENet-LICENSE.txt')
    foreach($name in @('THIRD_PARTY_NOTICES.md','LICENSE_SCOPE.md')){Copy-Item (Join-Path $root $name) $stage}
    $res=Join-Path $engine 'res';$tempPatch=Join-Path $res ('oxrmp-contact-local-'+[guid]::NewGuid().ToString('N')+'.db')
    $oldPath=$env:PATH
    Push-Location $res
    try{
        $env:PATH="$bin;$oldPath"
        & (Join-Path $bin 'utils/xrCompress.exe') gamedata -ltx openxray_plus.ltx -filename ([IO.Path]::GetFileName($tempPatch))
        if($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $tempPatch -PathType Leaf)){throw 'Upstream compatibility patch compression failed.'}
        Move-Item -LiteralPath $tempPatch -Destination (Join-Path $stage 'patches/xpatch_openxray_plus.db')
    }finally{$env:PATH=$oldPath;Pop-Location;if(Test-Path -LiteralPath $tempPatch){Remove-Item -LiteralPath $tempPatch}}
    $files=@(Get-ChildItem -LiteralPath (Join-Path $stage 'bin') -File | Sort-Object Name | ForEach-Object {
        @{Path=('bin/'+$_.Name);Sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
    })
    $files+=@{Path='patches/xpatch_openxray_plus.db';Sha256=(Get-FileHash -LiteralPath (Join-Path $stage 'patches/xpatch_openxray_plus.db') -Algorithm SHA256).Hash.ToLowerInvariant()}
    # Marker written last; a partial stage cannot be launched by the helper.
    $marker=@{Format=1;Mode='matched-native-host-contact-local';Source=$source;Engine=$pin;Configuration='Release|x64';NativeEpoch=$contract.NativeEpoch;WireVersion=$contract.WireVersion;Defines=$defines;PhysicsDefines=$physicsDefines;Files=$files;FsgameSha256=(Get-FileHash -LiteralPath (Join-Path $stage 'fsgame.ltx') -Algorithm SHA256).Hash.ToLowerInvariant()}
    $marker | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $stage 'NATIVE-HOST-CONTACT.json') -Encoding UTF8
    Write-Host "Local matched contact development kit: $stage"
    Write-Host 'Not a public distribution or gameplay Ready. No game launched or installed.'
}
