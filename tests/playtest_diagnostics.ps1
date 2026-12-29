# Synthetic logs only. No game, network, or compilation.
$ErrorActionPreference='Stop'
$collector=Join-Path (Split-Path $PSScriptRoot -Parent) 'tools/collect-playtest.ps1'
$dir=Join-Path ([IO.Path]::GetTempPath()) ('oxrmp-logs-'+[guid]::NewGuid().ToString('N'))
function Check($ok,[string]$why){if(!$ok){throw "FAILED: $why"}}
$null=[IO.Directory]::CreateDirectory($dir)
try{
    $files=@(foreach($i in 0..3){
        $path=Join-Path $dir "role-$i.txt"
        @('Unrelated private line',"C:\private\path OXRMP: synthetic-$i",("OXRMP: credential "+('a'*96)))|Set-Content -LiteralPath $path
        $path
    })
    # A guest may never leave the title and therefore have zero OXRMP markers.
    $coldLog=Join-Path $dir 'cold.txt'; $coldOut=Join-Path $dir 'cold-summary.txt'
    @('Selected renderer: renderer_r2','Selected renderer: renderer_r4 C:\private',
        'Unrelated private line')|Set-Content -LiteralPath $coldLog
    & $collector -Role guest-1 -Log $coldLog -Output $coldOut
    $cold=Get-Content -LiteralPath $coldOut -Raw
    Check ($cold.Contains('Stock renderer mode: renderer_r2') -and $cold.Contains('No OXRMP markers found.')) 'cold renderer evidence'
    Check (!$cold.Contains('renderer_r4') -and !$cold.Contains('private line') -and !$cold.Contains('C:\private')) 'renderer suffix and private data rejected'
    $out=Join-Path $dir 'all.txt'
    & $collector -HostLog $files[0] -ClientLog $files[1] -Client2Log $files[2] -Client3Log $files[3] -Output $out
    $all=Get-Content -LiteralPath $out -Raw
    foreach($role in @('host','guest-1','guest-2','guest-3')){Check ($all.Contains("--- $role ---")) "missing $role"}
    foreach($i in 0..3){Check ($all.Contains("OXRMP: synthetic-$i")) "missing log $i"}
    Check (!$all.Contains('Unrelated private line') -and !$all.Contains('C:\private\path') -and !$all.Contains(('a'*96))) 'private lines and credential omitted'
    Check ($all.Contains('(invitation omitted)')) 'credential redaction present'
    $single=Join-Path $dir 'single.txt'
    & $collector -Role guest-3 -Log $files[3] -Output $single
    $content=Get-Content -LiteralPath $single -Raw
    Check ($content.Contains('--- guest-3 ---') -and !$content.Contains('--- host ---') -and !$content.Contains('synthetic-0')) 'separate computer'
    $rejected=$false
    try{& $collector -Role host -Log $files[0] -Output $single}catch{$rejected=$true}
    Check ($rejected -and ((Get-Content -LiteralPath $single -Raw) -ceq $content)) 'no overwrite'
    # Pure parser test, no staging, build or proprietary files.
    $parserRoot=Join-Path $dir 'parser-root';$include=Join-Path $parserRoot 'core/include/oxrmp'
    $null=[IO.Directory]::CreateDirectory($include)
    [IO.File]::WriteAllText((Join-Path $include 'checkpoint_transfer.hpp'),'constexpr std::uint32_t capability=0x4f43505au;')
    [IO.File]::WriteAllText((Join-Path $include 'motion.hpp'),'inline constexpr std::uint32_t wire_version=19;')
    . (Join-Path (Split-Path $PSScriptRoot -Parent) 'tools/stage-native-host-contact-local.ps1')
    $contract=Get-OxrNativeKitProtocol $parserRoot
    Check ($contract.NativeEpoch -ceq 'OCPZ' -and $contract.WireVersion -eq 19) 'derived source protocol and epoch'
    [IO.File]::AppendAllText((Join-Path $include 'motion.hpp'),"`ninline constexpr std::uint32_t wire_version=20;")
    $duplicateRejected=$false
    try{Get-OxrNativeKitProtocol $parserRoot|Out-Null}catch{$duplicateRejected=$true}
    Check $duplicateRejected 'ambiguous source protocol rejected'
    # Create a disposable matched kit + installation. Use synthetic bytes,
    # never original game data; both exact and stale fsgame are distinguished.
    $kit=Join-Path $dir 'kit'; $game=Join-Path $dir 'game'
    foreach($d in @($kit,$game,(Join-Path $game 'bin'),(Join-Path $game 'patches'))){$null=[IO.Directory]::CreateDirectory($d)}
    Copy-Item -LiteralPath $collector -Destination (Join-Path $kit 'collect-playtest.ps1')
    $rows=@(foreach($rel in @('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){
        $f=Join-Path $game $rel; [IO.File]::WriteAllText($f,'dummy '+$rel)
        @{Path=$rel;Sha256=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLowerInvariant()}
    })
    $cfg=Join-Path $game 'fsgame.ltx'; [IO.File]::WriteAllText($cfg,'dummy mount configuration')
    $m=@{Format=1;Mode='matched-native-host-contact-local';Source=('a'*40);Engine='e973013044fd9afcfa4eb214a811988d14b71a0d';Configuration='Release|x64';NativeEpoch='OCPZ';WireVersion=19;Files=$rows;FsgameSha256=(Get-FileHash -LiteralPath $cfg -Algorithm SHA256).Hash.ToLowerInvariant()}
    $manifest=Join-Path $kit 'NATIVE-HOST-CONTACT.json'; $m|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $manifest
    $localCollector=Join-Path $kit 'collect-playtest.ps1'
    $matchOut=Join-Path $dir 'matched.txt'; & $localCollector -Role host -Log $files[0] -Output $matchOut -GameRoot $game
    $matchResult=Get-Content -LiteralPath $matchOut -Raw
    Check ($matchResult.Contains('fsgame.ltx = matched') -and $matchResult.Contains('all staged files match')) 'matched mount config'
    Check ($matchResult.Contains('Local matched-kit native epoch: OCPZ') -and $matchResult.Contains('Local matched-kit wire version: 19')) 'matched source protocol labels'
    [IO.File]::WriteAllText($cfg,'different mount configuration')
    $badOut=Join-Path $dir 'mismatch.txt'; & $localCollector -Role host -Log $files[0] -Output $badOut -GameRoot $game
    $badResult=Get-Content -LiteralPath $badOut -Raw
    Check ($badResult.Contains('fsgame.ltx = mismatch') -and !$badResult.Contains('all staged files match')) 'stale mount config'
    $m.Remove('FsgameSha256'); $m.Remove('NativeEpoch'); $m.Remove('WireVersion'); $m|ConvertTo-Json -Depth 5|Set-Content -LiteralPath $manifest
    $legacyOut=Join-Path $dir 'legacy.txt'; & $localCollector -Role host -Log $files[0] -Output $legacyOut -GameRoot $game
    $legacyResult=Get-Content -LiteralPath $legacyOut -Raw
    Check ($legacyResult.Contains('legacy mount configuration unverified') -and !$legacyResult.Contains('all staged files match')) 'legacy manifest cannot attest mount config'
    Check ($legacyResult.Contains('protocol metadata not attested')) 'legacy protocol is not guessed'
    Write-Output 'PLAYTEST_DIAGNOSTICS_OK four roles, isolated log, redaction, no overwrite'
}finally{[IO.Directory]::Delete($dir,$true)}
