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
    Write-Output 'PLAYTEST_DIAGNOSTICS_OK four roles, isolated log, redaction, no overwrite'
}finally{[IO.Directory]::Delete($dir,$true)}
