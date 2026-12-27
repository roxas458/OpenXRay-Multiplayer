# Closed synthetic local files + ProcessStartInfo. No engine execution or build.
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'tools/start-native-host-contact.ps1')
function Check($ok,[string]$why){if(!$ok){throw "FAILED: $why"}}
function Reject([scriptblock]$f,[string]$why){$no=$false;try{& $f|Out-Null}catch{$no=$true};Check $no $why}
$parent=if(Test-OxrWindows){[Environment]::GetFolderPath('LocalApplicationData')}else{[IO.Path]::GetTempPath()}
$dir=Join-Path $parent ('oxr-contact-fixture-'+[guid]::NewGuid().ToString('N'))
$kit=Join-Path $dir 'kit';$one=Join-Path $dir 'host copy';$two=Join-Path $dir 'guest copy';$session=Join-Path $dir 'session'
$files=@('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')
$defs=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
$phys=@('OXRMP_PREPARED_GUEST_BODY=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
$hostKeys=@('OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE','OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE','OXRMP_HOST_NATIVE_PARTICIPANT_FIXTURE','OXRMP_HOST_NATIVE_PARTICIPANT_RESOURCES_FIXTURE','OXRMP_HOST_NATIVE_PARTICIPANT_BODY_FIXTURE','OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE','OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE')
$guestKeys=@('OXRMP_LOCAL_PREPARED_ACTOR','OXRMP_LOCAL_PREPARED_GAME','OXRMP_LOCAL_PREPARED_PHYSICS','OXRMP_LOCAL_PREPARED_WORLD','OXRMP_LOCAL_PREPARED_BODY','OXRMP_LOCAL_PERSISTENT_GUEST','OXRMP_LOCAL_MANAGED_GUEST')
$keys=$hostKeys+$guestKeys+@('OXRMP_HOST_OBSERVER_ITEMS','OXRMP_APPLY_WORLD','OXRMP_HOST_NATIVE_EXPERIMENTAL_PM','OXRMP_LOCAL_MEMBER_ID')
$old=@{};foreach($k in $keys){$old[$k]=[Environment]::GetEnvironmentVariable($k,'Process')}
try{
    foreach($d in @($kit,$one,$two)){
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'bin'));$null=[IO.Directory]::CreateDirectory((Join-Path $d 'patches'))
        [IO.File]::WriteAllText((Join-Path $d 'fsgame.ltx'),'unchanged root file')
        foreach($f in $files){[IO.File]::WriteAllText((Join-Path $d $f),"not a real executable: $f")}
    }
    Reject {Get-OxrContactManifest $kit} 'missing marker'
    $list=@(foreach($f in $files){@{Path=$f;Sha256=(Get-FileHash -LiteralPath (Join-Path $kit $f) -Algorithm SHA256).Hash.ToLowerInvariant()}})
    $mark=@{Format=1;Mode='matched-native-host-contact-local';Source=('a'*40);Engine='e973013044fd9afcfa4eb214a811988d14b71a0d';Configuration='Release|x64';Defines=$defs;PhysicsDefines=$phys;Files=$list}
    $marker=Join-Path $kit 'NATIVE-HOST-CONTACT.json'
    function Write-Marker($m){$m|ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $marker -Encoding UTF8}
    Write-Marker $mark;$m=Get-OxrContactManifest $kit
    $mark.Defines=@($defs[0..6]);Write-Marker $mark;Reject {Get-OxrContactManifest $kit} 'reject seven-flag metadata';$mark.Defines=$defs
    $mark.PhysicsDefines=@($phys[0]);Write-Marker $mark;Reject {Get-OxrContactManifest $kit} 'reject incomplete physics metadata';$mark.PhysicsDefines=$phys
    $mark.Files=@($list)+@($list[0]);Write-Marker $mark;Reject {Get-OxrContactManifest $kit} 'reject duplicates';$mark.Files=$list;Write-Marker $mark
    $layout=Get-OxrLayout $session $one $two ([guid]::NewGuid().ToString('N'));Assert-OxrFixtureCopies (Get-OxrContactManifest $kit) $layout
    $other=Join-Path $two 'bin/xrPhysics.dll';$oldPhysics=[IO.File]::ReadAllText($other);[IO.File]::WriteAllText($other,'not matched')
    Reject {Assert-OxrFixtureCopies (Get-OxrContactManifest $kit) $layout} 'different physics rejected';[IO.File]::WriteAllText($other,$oldPhysics)
    # Match the generated mount roots by actual local bytes, not game names.
    foreach($d in @($one,$two)){
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'resources'))
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'gamedata/scripts'))
        [IO.File]::WriteAllText((Join-Path $d 'resources/base.db0'),'base-content')
        [IO.File]::WriteAllText((Join-Path $d 'gamedata/scripts/test.script'),'original-sample')
        [IO.File]::WriteAllText((Join-Path $d 'root.db1'),'root-data')
    }
    [IO.File]::WriteAllText((Join-Path $one 'unmounted-notes.txt'),'host only outside mount roots')
    Assert-OxrContactResources $layout
    $script=Join-Path $two 'gamedata/scripts/test.script'
    $time=[IO.File]::GetLastWriteTimeUtc($script)
    [IO.File]::WriteAllText($script,'modified-sample')
    [IO.File]::SetLastWriteTimeUtc($script,$time)
    Reject {Assert-OxrContactResources $layout} 'same-length script replacement with preserved timestamp'
    [IO.File]::WriteAllText($script,'original-sample')
    $extra=Join-Path $two 'resources/extra.xdb9'
    [IO.File]::WriteAllText($extra,'changed mount set')
    Reject {Assert-OxrContactResources $layout} 'extra archive refused'
    [IO.File]::Delete($extra)
    $baseArchive=Join-Path $two 'root.db1';[IO.File]::Delete($baseArchive)
    Reject {Assert-OxrContactResources $layout} 'missing root archive refused'
    [IO.File]::WriteAllText($baseArchive,'root-data')
    Assert-OxrContactResources $layout
    Initialize-OxrParty $session $one $two 29860;$p=Read-OxrParty $session
    foreach($k in $keys){[Environment]::SetEnvironmentVariable($k,'ambient-not-authorized','Process')}
    $h=Get-OxrContactLaunch $p host first;$r=Get-OxrContactLaunch $p host returning;$g=Get-OxrContactLaunch $p client
    foreach($key in $hostKeys){Check ($h.EnvironmentVariables[$key] -eq '1' -and !$g.EnvironmentVariables[$key]) "host only $key"}
    foreach($key in $guestKeys){Check ($g.EnvironmentVariables[$key] -eq '1' -and !$h.EnvironmentVariables[$key]) "guest only $key"}
    Check ($h.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq 'managed-first' -and $r.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq 'managed-returning' -and !$g.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS']) 'explicit no replacement starter on return'
    $a=Get-OxrContactLaunch $p host first-armed
    Check ($a.EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq 'managed-first-armed') 'armed first is an explicit new-host mode'
    Check (!$h.EnvironmentVariables['OXRMP_HOST_NATIVE_EXPERIMENTAL_PM'] -and !$a.EnvironmentVariables['OXRMP_HOST_NATIVE_EXPERIMENTAL_PM'] -and !$g.EnvironmentVariables['OXRMP_HOST_NATIVE_EXPERIMENTAL_PM']) 'ambient or ordinary session cannot activate experimental PM'
    $explicitShot=Get-OxrContactLaunch $p host first-armed $true
    Check ($explicitShot.EnvironmentVariables['OXRMP_HOST_NATIVE_EXPERIMENTAL_PM'] -ceq '1') 'explicit local host opts in'
    Reject {Get-OxrContactLaunch $p client '' $true} 'guest cannot opt in the host'
    Check ((Get-OxrContactLaunch $p host FIRST-ARMED).EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq 'managed-first-armed') 'PowerShell ValidateSet case canonicalized'
    Reject {Get-OxrContactLaunch $p client first-armed} 'guest cannot provision passive weapon kit'
    $existing=Join-Path $p.Home 'oxrmp-personal-v1';$null=[IO.Directory]::CreateDirectory($existing)
    [IO.File]::WriteAllText((Join-Path $existing 'untouched'),'keep existing profile')
    Reject {Get-OxrContactLaunch $p host first-armed} 'no armed grant in existing personal namespace'
    Check ([IO.File]::ReadAllText((Join-Path $existing 'untouched')) -ceq 'keep existing profile') 'no profile deletion'
    Check ((Get-OxrContactLaunch $p host returning).EnvironmentVariables['OXRMP_HOST_OBSERVER_ITEMS'] -ceq 'managed-returning') 'existing returning remains available'
    foreach($si in @($h,$g)){Check ($si.EnvironmentVariables['OXRMP_ADDRESS'] -ceq '127.0.0.1' -and !$si.EnvironmentVariables['OXRMP_APPLY_WORLD'] -and $si.EnvironmentVariables['OXRMP_LOCAL_DROPIN_DIR'] -ceq $p.Dir) 'trusted loopback/private session only'}
    Reject {Get-OxrContactLaunch $p host} 'requires explicit personal starter mode';Reject {Get-OxrContactLaunch $p client first} 'guest cannot provision inventory';Reject {Get-OxrContactLaunch $p solo} 'no solo fixture'
    $normal=Get-OxrLaunch $p host;foreach($key in $keys){Check (!$normal.EnvironmentVariables[$key]) "ordinary launcher strips contact flag $key"}
    Check ($p.Roles[0].Saves -cne $p.Roles[1].Saves -and @([IO.Directory]::EnumerateFileSystemEntries($p.Roles[1].Saves)).Count -eq 0) 'independent saves and no copied host save'
    # Independent four-copy developer setup, not an engine/game launch.
    $fourSession=Join-Path $dir 'four session'
    $three=Join-Path $dir 'guest copy 2';$four=Join-Path $dir 'guest copy 3'
    foreach($d in @($three,$four)){
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'bin'))
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'patches'))
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'resources'))
        $null=[IO.Directory]::CreateDirectory((Join-Path $d 'gamedata/scripts'))
        [IO.File]::WriteAllText((Join-Path $d 'fsgame.ltx'),'unchanged root file')
        foreach($f in $files){[IO.File]::Copy((Join-Path $one $f),(Join-Path $d $f),$false)}
        foreach($f in @('resources/base.db0','gamedata/scripts/test.script','root.db1')){[IO.File]::Copy((Join-Path $one $f),(Join-Path $d $f),$false)}
    }
    Reject {Get-OxrContactLayout $fourSession $one @($two,$two) ([guid]::NewGuid().ToString('N'))} 'duplicate guest copy refused'
    $layout4=Get-OxrContactLayout $fourSession $one @($two,$three,$four) ([guid]::NewGuid().ToString('N'))
    Assert-OxrFixtureCopies $m $layout4;Assert-OxrContactResources $layout4
    $lastFile=Join-Path $four 'root.db1';[IO.File]::WriteAllText($lastFile,'wrong last copy')
    Reject {Assert-OxrContactResources $layout4} 'fourth resource mismatch refused'
    [IO.File]::WriteAllText($lastFile,'root-data')
    Initialize-OxrContactParty $fourSession $one @($two,$three,$four) 29861 ''
    $p4=Read-OxrContactParty $fourSession
    Check ($p4.Roles.Count -eq 4 -and ($p4.GuestMembers|Select-Object -Unique).Count -eq 3) 'complete independent profiles'
    $h4=Get-OxrContactLaunch $p4 host first
    Check (!$h4.EnvironmentVariables['OXRMP_LOCAL_MEMBER_ID']) 'host ambient member stripped'
    foreach($i in 1..3){
        $si=Get-OxrContactLaunch $p4 client '' $false $i
        Check ($si.WorkingDirectory -ceq $p4.Roles[$i].Root -and $si.EnvironmentVariables['OXRMP_LOCAL_MEMBER_ID'] -ceq $p4.GuestMembers[$i-1]) "selected own native client identity $i"
        Check (@([IO.Directory]::EnumerateFileSystemEntries($p4.Roles[$i].Saves)).Count -eq 0) "empty guest save folder $i"
    }
    Reject {Get-OxrContactLaunch $p4 client '' $false 4} 'no unconfigured fourth guest'
    Reject {Get-OxrContactLaunch $p4 host first-armed} 'multi-party armed starter still unsupported'
    $partyFile=Join-Path $fourSession 'guest.party'
    [IO.File]::AppendAllText($partyFile,'0')
    Reject {Read-OxrContactParty $fourSession} 'changed roster rejected before launch'
    Write-Output 'NATIVE_HOST_CONTACT_LAUNCHER_OK exact kit and game resource hashes; managed host/guest flags; no engine launch'
}finally{
    foreach($k in $keys){[Environment]::SetEnvironmentVariable($k,$old[$k],'Process')}
    if([IO.Directory]::Exists($dir)){[IO.Directory]::Delete($dir,$true)}
}
