# Explicit owner-only transport of the locally staged matched development kit.
# GitHub public run artifacts are readable by others; no plaintext kit may be
# uploaded. No installed game files, original private archives, or credentials
# enter the staged input. Never launch, install, or publish a usable release.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
# Explicitly check every native exit code, including the intentional wrong-password probe.
$PSNativeCommandUseErrorActionPreference=$false
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'tools/stage-native-host-contact-local.ps1')
$contract=Get-OxrNativeKitProtocol $root
$stage=Join-Path $root 'playtest-native-host-contact-local'
$output=Join-Path $root 'protected-playtest-output'
$secret=$env:OXRMP_PLAYTEST_PASSWORD
if($secret -cnotmatch '^[A-Za-z0-9_-]{32,128}$'){throw 'Missing strong owner-only playtest password.'}
if(!(Test-Path -LiteralPath $stage -PathType Container) -or (Test-Path -LiteralPath $output)){throw 'Fresh successful matched local stage and unused protected output required.'}
$commit=(& git -C $root rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0 -or $commit -cnotmatch '^[0-9a-f]{40}$'){throw 'Missing precise source revision.'}
$markerPath=Join-Path $stage 'NATIVE-HOST-CONTACT.json'
$m=Get-Content -LiteralPath $markerPath -Raw | ConvertFrom-Json
if($m.Format -ne 1 -or $m.Mode -cne 'matched-native-host-contact-local' -or $m.Source -cne $commit -or
   $m.Engine -cne 'e973013044fd9afcfa4eb214a811988d14b71a0d' -or $m.Configuration -cne 'Release|x64' -or
   $m.NativeEpoch -cne $contract.NativeEpoch -or $m.WireVersion -ne $contract.WireVersion){
    throw 'Wrong or incomplete local kit marker.'
}
$seen=@{}
foreach($entry in $m.Files){
    $rel=[string]$entry.Path
    if(($rel -cnotmatch '^bin/[A-Za-z0-9_.-]+\.(dll|exe)$' -and $rel -cne 'patches/xpatch_openxray_plus.db') -or
       $seen.ContainsKey($rel) -or [string]$entry.Sha256 -cnotmatch '^[0-9a-f]{64}$') {throw 'Unexpected kit manifest path or digest.'}
    $file=Join-Path $stage $rel
    $item=Get-Item -LiteralPath $file
    if($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
       (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -cne $entry.Sha256){throw 'Kit file validation failed.'}
    $seen[$rel]=1
}
foreach($required in @('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){
    if(!$seen.ContainsKey($required)){throw "Missing required matched kit binary: $required"}
}
# The install-time mount configuration is as significant as the DLLs.
$fsgame=Get-Item -LiteralPath (Join-Path $stage 'fsgame.ltx')
if($fsgame.PSIsContainer -or ($fsgame.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
   [string]$m.FsgameSha256 -cnotmatch '^[0-9a-f]{64}$' -or
   (Get-FileHash -LiteralPath $fsgame.FullName -Algorithm SHA256).Hash.ToLowerInvariant() -cne $m.FsgameSha256){
    throw 'Kit filesystem configuration validation failed.'
}
$extra=@('NATIVE-HOST-CONTACT.json','fsgame.ltx','OXRMP-LICENSE.txt','OpenXRay-License.txt','ENet-LICENSE.txt','THIRD_PARTY_NOTICES.md','LICENSE_SCOPE.md',
         'native-vanilla-playtest-ru.md','campaign-acceptance-ru.md','vanilla-coop-contract-ru.md','windows-four-player-world-acceptance-ru.md','windows-coop-recovery-acceptance-ru.md','collect-playtest.ps1')
foreach($path in $extra){
    $item=Get-Item -LiteralPath (Join-Path $stage $path)
    if($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Unexpected auxiliary kit file.'}
}
# Only exact manifest files and enumerated guides/licenses. Never archive
# a directory glob, source workspace, installed game or user-provided data.
$inputs=@($seen.Keys | Sort-Object)+$extra
$seven=(Get-Command 7z.exe -ErrorAction SilentlyContinue).Source
if(!$seven){$seven=Join-Path $env:ProgramFiles '7-Zip\7z.exe'}
if(!(Test-Path -LiteralPath $seven -PathType Leaf)){throw '7-Zip is required on the Windows runner.'}
New-Item -ItemType Directory -Path $output | Out-Null
$archive=Join-Path $output ('OXRMP-gameplay-x64-'+$contract.NativeEpoch+'-'+$commit.Substring(0,12)+'.7z')
Push-Location $stage
try{
    # AES-256 7z, encrypted headers and payload. The password is only in the
    # scoped secret environment and the child process arguments; never echo it.
    & $seven @('a','-t7z','-mhe=on','-mx=5','-bso0','-bsp0','-bse2',('-p'+$secret),$archive) @inputs
    if($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $archive -PathType Leaf)){throw 'Encrypted package creation failed.'}
    & $seven @('t','-bso0','-bsp0','-bse2',('-p'+$secret),$archive)
    if($LASTEXITCODE -ne 0){throw 'Encrypted package integrity test failed.'}
    # A missing/wrong password must fail. Test the encrypted payload using a
    # deliberate distinct fixed invalid password without interactive prompts.
    $wrong='invalid-OXRMP-private-package-probe'
    & $seven @('t','-bso0','-bsp0','-bse0',('-p'+$wrong),$archive)
    if($LASTEXITCODE -eq 0){throw 'Package refused: payload was readable without the owner password.'}
} catch {
    if(Test-Path -LiteralPath $archive){Remove-Item -LiteralPath $archive -Force}
    throw
} finally {Pop-Location}
Write-Host "OXRMP_PROTECTED_PLAYTEST_PACKAGE_OK source=$commit"

# The last 7z command was deliberately expected to fail. The GitHub pwsh
# wrapper would otherwise return its nonzero exit code and skip upload.
exit 0
