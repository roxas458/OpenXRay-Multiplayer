# Closed synthetic filesystem + ProcessStartInfo fixture; no engine executable.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'tools/start-native-guest-fixture.ps1')
function Check($ok,[string]$why){if(!$ok){throw "FAILED: $why"}}
function Reject([scriptblock]$f,[string]$why){$no=$false;try{& $f|Out-Null}catch{$no=$true};Check $no $why}
$parent=if(Test-OxrWindows){[Environment]::GetFolderPath('LocalApplicationData')}else{[IO.Path]::GetTempPath()}
$dir=Join-Path $parent ('oxr-native-fixture-'+[guid]::NewGuid().ToString('N'))
$kit=Join-Path $dir 'kit';$one=Join-Path $dir 'host copy';$two=Join-Path $dir 'client copy';$session=Join-Path $dir 'session'
$files=@('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')
$defs=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1')
$guestKeys=@('OXRMP_LOCAL_PREPARED_ACTOR','OXRMP_LOCAL_PREPARED_GAME','OXRMP_LOCAL_PREPARED_PHYSICS','OXRMP_LOCAL_PREPARED_WORLD','OXRMP_LOCAL_PREPARED_BODY')
$keys=$guestKeys+@('OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE','OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE','OXRMP_HOST_OBSERVER_ITEMS','OXRMP_APPLY_WORLD')
$old=@{};foreach($k in $keys){$old[$k]=[Environment]::GetEnvironmentVariable($k,'Process')}
try{
    foreach($d in @($kit,$one,$two)){
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'bin'))
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'patches'))
        [IO.File]::WriteAllText((Join-Path $d 'fsgame.ltx'),'unchanged fixture root file')
        foreach($f in $files){[IO.File]::WriteAllText((Join-Path $d $f),"not a real executable: $f")}
    }
    Reject {Get-OxrFixtureManifest $kit} 'ordinary kit or missing successful fixture marker'
    $list=@(foreach($f in $files){@{Path=$f;Sha256=(Get-FileHash -LiteralPath (Join-Path $kit $f) -Algorithm SHA256).Hash.ToLowerInvariant()}})
    $mark=@{Format=2;Mode='matched-native-preparation-only';Source=('a'*40);Engine='e973013044fd9afcfa4eb214a811988d14b71a0d';Configuration='Release|x64';Defines=$defs;PhysicsDefines=@('OXRMP_PREPARED_GUEST_BODY=1');Files=$list}
    $marker=Join-Path $kit 'NATIVE-GUEST-FIXTURE.json'
    function Write-Marker($m){$m|ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $marker -Encoding UTF8}
    Write-Marker $mark
    $m=Get-OxrFixtureManifest $kit
    $layout=Get-OxrLayout $session $one $two ([guid]::NewGuid().ToString('N'))
    Assert-OxrFixtureCopies $m $layout
    $other=Join-Path $two 'bin/xrPhysics.dll';$oldPhysics=[IO.File]::ReadAllText($other);[IO.File]::WriteAllText($other,'different')
    Reject {Assert-OxrFixtureCopies $m $layout} 'different physics in same-PC copy'
    [IO.File]::WriteAllText($other,$oldPhysics)
    $extra=Join-Path $two 'bin/extra.dll';[IO.File]::WriteAllText($extra,'old DLL');Reject {Assert-OxrFixtureCopies $m $layout} 'stale extra DLL';[IO.File]::Delete($extra)
    $mark.Format=1;Write-Marker $mark;Reject {Get-OxrFixtureManifest $kit} 'older no-body marker schema refused';$mark.Format=2
    $mark.PhysicsDefines=@();Write-Marker $mark;Reject {Get-OxrFixtureManifest $kit} 'missing xrPhysics body define refused';$mark.PhysicsDefines=@('OXRMP_PREPARED_GUEST_BODY=1')
    $mark.Defines=@($defs[0],$defs[1]);Write-Marker $mark;Reject {Get-OxrFixtureManifest $kit} 'partial flags not accepted'
    $mark.Defines=$defs;$mark.Files=@($list)+@($list[0]);Write-Marker $mark;Reject {Get-OxrFixtureManifest $kit} 'duplicate path rejected'
    $mark.Files=$list;Write-Marker $mark
    Initialize-OxrParty $session $one $two 29860
    $p=Read-OxrParty $session
    Assert-OxrFixtureCopies (Get-OxrFixtureManifest $kit) $p
    foreach($k in $keys){[Environment]::SetEnvironmentVariable($k,'ambient-not-authorized','Process')}
    $h=Get-OxrFixtureLaunch $p host;$g=Get-OxrFixtureLaunch $p client Body
    foreach($si in @($h,$g)){
        $envs=$si.EnvironmentVariables
        Check ($envs['OXRMP_ADDRESS'] -ceq '127.0.0.1' -and $envs['OXRMP_LOCAL_DROPIN_DIR'] -ceq $p.Dir -and
             $envs['OXRMP_SHARED_CAMPAIGN'] -eq '1' -and !$envs['OXRMP_HOST_OBSERVER_ITEMS'] -and !$envs['OXRMP_APPLY_WORLD']) 'loopback/private session only and never private-item/gameplay promotion'
        Check ([IO.File]::ReadAllText((Join-Path $si.WorkingDirectory 'fsgame.ltx')) -ceq 'unchanged fixture root file') 'original fsgame preserved'
    }
    Check ($h.EnvironmentVariables['OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE'] -eq '1' -and $h.EnvironmentVariables['OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE'] -eq '1' -and $h.EnvironmentVariables['OXRMP_HOST_OBSERVER_WALK'] -eq '1' -and $h.EnvironmentVariables['OXRMP_HOST_OBSERVER_ACTIONS'] -eq '1') 'explicit host native preparation, no default'
    Check (!$g.EnvironmentVariables['OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE'] -and $g.EnvironmentVariables['OXRMP_LOCAL_CONTROL_OBSERVER'] -eq '1' -and $g.EnvironmentVariables['OXRMP_OBSERVER_ACTIONS'] -eq '1') 'client never gains host native ownership'
    foreach($key in $guestKeys){
        Check ($g.EnvironmentVariables[$key] -eq '1' -and !$h.EnvironmentVariables[$key]) "only explicit guest $key"
    }
    Reject {Get-OxrFixtureLaunch $p client} 'no implicit guest stage'
    Reject {Get-OxrFixtureLaunch $p host Body} 'host cannot request guest world'
    Reject {Get-OxrFixtureLaunch $p client Story} 'no unproven story/admission stage'
    Reject {Get-OxrFixtureLaunch $p client Persistent} 'no unproven persistent/player stage'
    $world=Get-OxrFixtureLaunch $p client World
    Check ($world.EnvironmentVariables['OXRMP_LOCAL_PREPARED_WORLD'] -eq '1' -and !$world.EnvironmentVariables['OXRMP_LOCAL_PREPARED_BODY']) 'World does not silently activate Body'
    $game=Get-OxrFixtureLaunch $p client Game
    Check ($game.EnvironmentVariables['OXRMP_LOCAL_PREPARED_GAME'] -eq '1' -and !$game.EnvironmentVariables['OXRMP_LOCAL_PREPARED_PHYSICS'] -and !$game.EnvironmentVariables['OXRMP_LOCAL_PREPARED_WORLD'] -and !$game.EnvironmentVariables['OXRMP_LOCAL_PREPARED_BODY']) 'explicit Game-only stage'
    $normal=Get-OxrLaunch $p host;foreach($key in $keys){Check (!$normal.EnvironmentVariables[$key]) "ordinary launcher strips fixture flag $key"}
    if(Test-OxrWindows){
        # Benign shell only: prove native role env reaches a real Windows
        # child without launching xrEngine or touching an installed game.
        foreach($si in @($h,$g)){
            $role=$si.EnvironmentVariables['OXRMP_MODE']
            $flag=if($role -eq 'host'){'OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE'}else{'OXRMP_LOCAL_PREPARED_BODY'}
            $si.FileName=$env:ComSpec;$si.Arguments=("/D /C echo %OXRMP_MODE% %OXRMP_ADDRESS% %"+$flag+"%");$si.RedirectStandardOutput=$true
            $child=[Diagnostics.Process]::Start($si)
            try{$out=$child.StandardOutput.ReadToEnd().Trim();$child.WaitForExit();Check ($child.ExitCode -eq 0 -and $out -ceq ($role+' 127.0.0.1 1')) 'exact native development role in benign Windows child'}finally{$child.Dispose()}
        }
    }
    Check ($p.Roles[0].Saves -cne $p.Roles[1].Saves -and @([IO.Directory]::EnumerateFileSystemEntries($p.Roles[1].Saves)).Count -eq 0) 'independent empty guest saves'
    Reject {Get-OxrFixtureLaunch $p solo} 'no Solo fixture'
    $p.GuestMember=$null;Reject {Get-OxrFixtureLaunch $p client Body} 'no guest preparation without durable member'
    Write-Output 'NATIVE_GUEST_FIXTURE_LAUNCHER_OK exact kit hashes and loopback roles, no engine/gameplay launch'
}finally{
    foreach($k in $keys){[Environment]::SetEnvironmentVariable($k,$old[$k],'Process')}
    if([IO.Directory]::Exists($dir)){[IO.Directory]::Delete($dir,$true)}
}
