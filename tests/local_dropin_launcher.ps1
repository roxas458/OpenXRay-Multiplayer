# The Windows run exercises the actual NTFS ACL, junction and process launch.
# Linux PowerShell additionally exercises the same filesystem/layout/policy code.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'tools/start-local-dropin.ps1')
function Assert-OxrTest($ok,[string]$why){if(!$ok){throw "FAILED: $why"}}
function Reject-OxrTest([scriptblock]$f,[string]$why){$no=$false;try{& $f|Out-Null}catch{$no=$true};Assert-OxrTest $no $why}
$parent=if(Test-OxrWindows){[Environment]::GetFolderPath('LocalApplicationData')}else{[IO.Path]::GetTempPath()}
$oldVars=@{}
foreach($name in @('OXRMP_APPLY_WORLD','OXRMP_LOCAL_DROPIN_DIR','OXRMP_PORT','OXRMP_LOCAL_STATIC_MAP','OXRMP_LOCAL_SPECTATOR','OXRMP_LOCAL_CONTROL_OBSERVER','OXRMP_HOST_OBSERVER_WALK','OXRMP_OBSERVER_ACTIONS','OXRMP_HOST_OBSERVER_ACTIONS','OXRMP_HOST_OBSERVER_ITEMS')){$oldVars[$name]=[Environment]::GetEnvironmentVariable($name,'Process')}
$dir=Join-Path $parent ('oxrmp-launcher-'+[guid]::NewGuid().ToString('N'))
$one=Join-Path $dir 'GOG games host';$two=Join-Path $dir 'GOG games client';$sessionDir=Join-Path $dir 'playtest'
try{
    $null=[IO.Directory]::CreateDirectory($dir)
    foreach($game in @($one,$two)){
        $null=[IO.Directory]::CreateDirectory((Join-Path $game 'bin'))
        [IO.File]::WriteAllText((Join-Path $game 'fsgame.ltx'),'DO NOT REPLACE')
        foreach($f in @('xrEngine.exe','xrGame.dll','xrCore.dll','xrRender_R4.dll','xrRender_GL.dll')){[IO.File]::WriteAllText((Join-Path $game ('bin/'+$f)),'same test build')}
        $null=[IO.Directory]::CreateDirectory((Join-Path $game 'patches'))
        [IO.File]::WriteAllText((Join-Path $game 'patches/xpatch_openxray_plus.db'),'same compatibility patch')
        $null=[IO.Directory]::CreateDirectory((Join-Path $game '_appdata_/savedgames'))
        [IO.File]::WriteAllText((Join-Path $game '_appdata_/savedgames/solo.scop'),'solo')
    }
    Reject-OxrTest {Initialize-OxrParty $sessionDir $one $one 29860} 'same root'
    Reject-OxrTest {Initialize-OxrParty $sessionDir $one ($one+[IO.Path]::DirectorySeparatorChar+'..'+[IO.Path]::DirectorySeparatorChar+'GOG games client') 29860} 'dot path'
    Reject-OxrTest {Initialize-OxrParty (Join-Path $one 'session') $one $two 29860} 'overlap'
    Reject-OxrTest {Get-OxrPath ([IO.Path]::GetPathRoot($dir))} 'drive root'
    $dll=Join-Path $two 'bin/xrGame.dll';[IO.File]::WriteAllText($dll,'other DLL')
    Reject-OxrTest {Initialize-OxrParty $sessionDir $one $two 29860} 'different code'
    [IO.File]::WriteAllText($dll,'same test build')
    $seed=Join-Path $one '_appdata_/savedgames/myfixture.scop';[IO.File]::WriteAllText($seed,'fixture-not-a-retail-checkpoint')
    Initialize-OxrParty $sessionDir $one $two 29860 $seed
    Reject-OxrTest {Initialize-OxrParty $sessionDir $one $two 29860} 'never reuse setup'
    $p=Read-OxrParty $sessionDir
    Assert-OxrTest ([IO.File]::ReadAllText((Join-Path $p.Roles[0].Saves 'oxrmp_test_seed.scop')) -ceq [IO.File]::ReadAllText($seed) -and
       ![IO.File]::Exists((Join-Path $p.Roles[1].Saves 'oxrmp_test_seed.scop'))) 'optional source copied read-only to host alone'
    Assert-OxrTest ($p.Roles[0].Saves -ne $p.Roles[1].Saves) 'isolated saves'
    Assert-OxrTest (@([IO.Directory]::EnumerateFileSystemEntries($p.Dir)).Count -eq 0) 'transfer empty; guest cannot create host marker'
    $memberFile=Join-Path $sessionDir 'guest.member';$memberText=[IO.File]::ReadAllText($memberFile)
    Assert-OxrTest ($p.GuestMember -cmatch '^[0-9a-f]{32}$' -and $p.GuestMember -cne $p.Id -and $memberText -ceq ($p.Id+$p.GuestMember)) 'separate durable member identity in private session root'
    Assert-OxrTest ((Read-OxrParty $sessionDir).GuestMember -ceq $p.GuestMember) 'relaunch preserves exact member'
    [IO.File]::WriteAllText($memberFile,($p.Id+$p.Id));Reject-OxrTest {Read-OxrParty $sessionDir} 'rewritten durable member'
    [IO.File]::WriteAllText($memberFile,$memberText);$null=Read-OxrParty $sessionDir
    $metaFile=Join-Path $sessionDir 'session.json';$metaText=[IO.File]::ReadAllText($metaFile);$legacy=$metaText|ConvertFrom-Json
    $legacy.Format=1;$legacy.PSObject.Properties.Remove('GuestMember');[IO.File]::WriteAllText($metaFile,($legacy|ConvertTo-Json -Compress))
    Reject-OxrTest {Read-OxrParty $sessionDir} 'legacy session with inconsistent new marker'
    [IO.File]::Delete($memberFile);$legacyP=Read-OxrParty $sessionDir
    Assert-OxrTest (!$legacyP.GuestMember -and ![IO.File]::Exists($memberFile)) 'legacy session does not silently mint a durable identity'
    Reject-OxrTest {Get-OxrLaunch $legacyP client $false $false $true $false $true} 'legacy identity cannot pair'
    [IO.File]::WriteAllText($metaFile,$metaText);Write-OxrNew $memberFile $memberText;$null=Read-OxrParty $sessionDir
    $env:OXRMP_APPLY_WORLD='1';$env:OXRMP_LOCAL_DROPIN_DIR='stale-share';$env:OXRMP_PORT='22'
    $env:OXRMP_LOCAL_STATIC_MAP='1' # parent environment must NOT opt either child in
    $env:OXRMP_LOCAL_SPECTATOR='1'
    $env:OXRMP_LOCAL_CONTROL_OBSERVER='1';$env:OXRMP_HOST_OBSERVER_WALK='1'
    $env:OXRMP_OBSERVER_ACTIONS='1';$env:OXRMP_HOST_OBSERVER_ACTIONS='1';$env:OXRMP_HOST_OBSERVER_ITEMS='returning'
    $actionClient=Get-OxrLaunch $p client $false $false $true $false $true
    Assert-OxrTest ($actionClient.EnvironmentVariables['OXRMP_OBSERVER_ACTIONS'] -eq '1' -and
        !$actionClient.EnvironmentVariables['OXRMP_HOST_OBSERVER_ACTIONS'] -and !$actionClient.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS']) 'explicit action observer does not claim host private inventory creation'
    foreach($inventory in @('first','returning')){
        $actionHost=Get-OxrLaunch $p host $false $false $false $true $true $inventory
        Assert-OxrTest ($actionHost.EnvironmentVariables['OXRMP_HOST_OBSERVER_ACTIONS'] -eq '1' -and !$actionHost.EnvironmentVariables['OXRMP_OBSERVER_ACTIONS'] -and
            $actionHost.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq $inventory) 'explicit host-only private inventory mode'
    }
    Reject-OxrTest {Get-OxrLaunch $p client $false $false $true $false $true 'first'} 'client cannot request host private inventory'
    Reject-OxrTest {Get-OxrLaunch $p host $false $false $false $true $false 'first'} 'host private inventory requires actions'
    Reject-OxrTest {Get-OxrLaunch $p host $false $false $false $false $true 'returning'} 'host private inventory requires host walk'
    Reject-OxrTest {Get-OxrLaunch $p client $false $true $false $false $true} 'read-only spectator cannot request actions'
    Reject-OxrTest {Get-OxrLaunch $p host $false $false $false $true $true 'invalid'} 'invalid private inventory mode'
    # Viewer/body modes require the same core, renderers and compatibility
    # patch in both installed copies. A normal title preflight remains possible.
    foreach($rel in @('bin/xrCore.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){
        $bad=Join-Path $two $rel;$original=[IO.File]::ReadAllText($bad)
        [IO.File]::WriteAllText($bad,'different local native build')
        Reject-OxrTest {Get-OxrLaunch $p client $false $true} 'mismatched viewer component'
        Reject-OxrTest {Get-OxrLaunch $p host $false $false $false $true} 'mismatched host observer component'
        [IO.File]::Delete($bad)
        Reject-OxrTest {Get-OxrLaunch $p client $false $false $true} 'missing source-built viewer component'
        $preflight=Get-OxrLaunch $p client
        Assert-OxrTest (!$preflight.EnvironmentVariables['OXRMP_LOCAL_SPECTATOR']) 'normal title preflight unchanged'
        [IO.File]::WriteAllText($bad,$original)
    }
    $controlled=Get-OxrLaunch $p client $false $false $true $true
    Assert-OxrTest ($controlled.EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP'] -eq '1' -and
        $controlled.EnvironmentVariables['OXRMP_LOCAL_CONTROL_OBSERVER'] -eq '1' -and
        !$controlled.EnvironmentVariables['OXRMP_LOCAL_SPECTATOR'] -and
        !$controlled.EnvironmentVariables['OXRMP_HOST_OBSERVER_WALK']) 'only explicit controlled client, never host enable'
    $walkingHost=Get-OxrLaunch $p host $false $false $true $true
    Assert-OxrTest ($walkingHost.EnvironmentVariables['OXRMP_HOST_OBSERVER_WALK'] -eq '1' -and
        !$walkingHost.EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP'] -and
        !$walkingHost.EnvironmentVariables['OXRMP_LOCAL_CONTROL_OBSERVER']) 'only explicit host body authority'
    $spectatorClient=Get-OxrLaunch $p client $false $true
    Assert-OxrTest ($spectatorClient.EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP'] -eq '1' -and
        $spectatorClient.EnvironmentVariables['OXRMP_LOCAL_SPECTATOR'] -eq '1') 'explicit viewer gets isolated client settings'
    $spectatorHost=Get-OxrLaunch $p host $false $true
    Assert-OxrTest (!$spectatorHost.EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP'] -and
        !$spectatorHost.EnvironmentVariables['OXRMP_LOCAL_SPECTATOR']) 'host never gains observer capability'
    $checkedClient=Get-OxrLaunch $p client $true
    Assert-OxrTest ($checkedClient.EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP'] -eq '1') 'explicit local map resource check'
    Assert-OxrTest (!(Get-OxrLaunch $p host $true).EnvironmentVariables['OXRMP_LOCAL_STATIC_MAP']) 'host never enters static-map check'
    $animated=Get-OxrLaunch $p client $false $false $true $false $false "" $true
    Assert-OxrTest ($animated.EnvironmentVariables['OXRMP_LOCAL_ANIMATION_VIEW'] -eq '1') 'explicit movement-only visual animation'
    Assert-OxrTest (!(Get-OxrLaunch $p client $false $false $true).EnvironmentVariables['OXRMP_LOCAL_ANIMATION_VIEW']) 'ordinary control has no experimental animation flag'
    Reject-OxrTest {Get-OxrLaunch $p client $false $false $true $false $true "" $true} 'visual animation cannot imply action capability'
    Reject-OxrTest {Get-OxrLaunch $p host $false $false $false $true $false "" $true} 'visual animation only client'
    $corpse=Get-OxrLaunch $p client $false $false $true $false $false "" $true $true
    Assert-OxrTest ($corpse.EnvironmentVariables['OXRMP_LOCAL_CORPSE_POSE'] -eq '1') 'explicit movement-only settled corpse option'
    Assert-OxrTest (!$animated.EnvironmentVariables['OXRMP_LOCAL_CORPSE_POSE']) 'NPSA remains animation only'
    Reject-OxrTest {Get-OxrLaunch $p client $false $false $true $false $false "" $false $true} 'corpse option requires explicit animation'
    $h=Get-OxrLaunch $p host;$c=Get-OxrLaunch $p client
    foreach($si in @($h,$c)){
        $envs=$si.EnvironmentVariables
        Assert-OxrTest ($envs['OXRMP_LOCAL_DROPIN_DIR'] -ceq $p.Dir -and $envs['OXRMP_LOCAL_DROPIN'] -eq '1' -and
          $envs['OXRMP_ADDRESS'] -ceq '127.0.0.1' -and $envs['OXRMP_PORT'] -ceq '29860' -and
          $envs['OXRMP_SHARED_CAMPAIGN'] -eq '1' -and !$envs['OXRMP_APPLY_WORLD'] -and !$envs['OXRMP_LOCAL_STATIC_MAP'] -and !$envs['OXRMP_LOCAL_SPECTATOR'] -and !$envs['OXRMP_LOCAL_CONTROL_OBSERVER'] -and !$envs['OXRMP_HOST_OBSERVER_WALK'] -and !$envs['OXRMP_OBSERVER_ACTIONS'] -and !$envs['OXRMP_HOST_OBSERVER_ACTIONS'] -and !$envs['OXRMP_HOST_OBSERVER_ITEMS']) 'explicit loopback-only process settings'
        Assert-OxrTest ($si.Arguments -match ' -fsltx oxrmp_local_[0-9a-f]{32}\.ltx$') 'basename without spaces'
        Assert-OxrTest ([IO.File]::ReadAllText((Join-Path $si.WorkingDirectory 'fsgame.ltx')) -ceq 'DO NOT REPLACE') 'original fsgame preserved'
        Assert-OxrTest ([IO.File]::ReadAllText((Join-Path $si.WorkingDirectory '_appdata_/savedgames/solo.scop')) -ceq 'solo') 'solo save preserved'
    }
    Assert-OxrTest ($h.EnvironmentVariables['OXRMP_MODE'] -ceq 'host' -and $c.EnvironmentVariables['OXRMP_MODE'] -ceq 'client' -and
        $h.EnvironmentVariables['OXRMP_MANIFEST'] -ceq $c.EnvironmentVariables['OXRMP_MANIFEST'] -and $h.WorkingDirectory -ne $c.WorkingDirectory) 'separate role roots and same campaign ID'
    Assert-OxrTest ($env:OXRMP_LOCAL_DROPIN_DIR -ceq 'stale-share' -and $env:OXRMP_PORT -ceq '22') 'parent unchanged'
    Reject-OxrTest {Get-OxrLaunch $p solo} 'not available in Solo'
    $conf=$p.Roles[1].Config;$old=[IO.File]::ReadAllText($conf)
    [IO.File]::WriteAllText($conf,$old.Replace($p.Id,'other'));Reject-OxrTest {Read-OxrParty $sessionDir} 'rewritten configuration'
    [IO.File]::WriteAllText($conf,$old);$null=Read-OxrParty $sessionDir
    $link=Join-Path $p.Roles[1].Saves 'aliased-solo';$stock=Join-Path $one '_appdata_/savedgames'
    if(Test-OxrWindows){$null=New-Item -ItemType Junction -Path $link -Target $stock}
    else{$null=New-Item -ItemType SymbolicLink -Path $link -Target $stock}
    try{Reject-OxrTest {Read-OxrParty $sessionDir} 'linked save directory'}finally{[IO.Directory]::Delete($link)}
    if(Test-OxrWindows){
        $hard=Join-Path $p.Roles[1].Saves 'aliased.scop'
        $null=New-Item -ItemType HardLink -Path $hard -Target $seed
        try{Reject-OxrTest {Read-OxrParty $sessionDir} 'hard link into solo save'}finally{[IO.File]::Delete($hard)}
        Reject-OxrTest {Get-OxrPath '\\localhost\share'} 'UNC'
        Reject-OxrTest {Get-OxrPath ($one+':stream')} 'ADS'
        Reject-OxrTest {Get-OxrPath ($one+'~1')} 'short alias'
        # Launch two benign system shells using the generated ProcessStartInfo.
        # This validates Windows process/working directory/env wiring, not retail xrEngine.
        foreach($si in @($h,$c)){
            $si.FileName=$env:ComSpec;$si.Arguments='/D /C echo %OXRMP_MODE% %OXRMP_ADDRESS% %CD%';$si.RedirectStandardOutput=$true
            $child=[Diagnostics.Process]::Start($si)
            try{$out=$child.StandardOutput.ReadToEnd().Trim();$child.WaitForExit();Assert-OxrTest ($child.ExitCode -eq 0 -and $out -ceq ($si.EnvironmentVariables['OXRMP_MODE']+' 127.0.0.1 '+$si.WorkingDirectory)) 'child Windows environment'}
            finally{$child.Dispose()}
        }
    }
    Write-Output 'LOCAL_DROPIN_LAUNCHER_OK'
}finally{
    foreach($name in $oldVars.Keys){[Environment]::SetEnvironmentVariable($name,$oldVars[$name],'Process')}
    if([IO.Directory]::Exists($dir)){[IO.Directory]::Delete($dir,$true)}
}
