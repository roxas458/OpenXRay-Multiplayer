# Same-PC developer test only. The user manually installs the exact locally
# compiled engine into two disposable CoP copies; never touch solo saves.
[CmdletBinding()]
param(
    [ValidateSet('setup','check','host','client')][string]$Mode,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,23}$')][string]$Session,
    [string]$HostRoot,[string]$ClientRoot,[string[]]$AdditionalClientRoots,[string]$HostSave,
    [ValidateRange(1,3)][int]$GuestIndex=1,
    [ValidateRange(1,65535)][int]$Port=29860,
    [ValidateSet('first','first-armed','returning')][string]$PrivateInventory,
    [switch]$ExperimentalGuestShot,
    [switch]$DevelopmentOnly
)
$ErrorActionPreference='Stop'
$contactArguments=@{Mode=$Mode;Session=$Session;HostRoot=$HostRoot;ClientRoot=$ClientRoot;AdditionalClientRoots=$AdditionalClientRoots;GuestIndex=$GuestIndex;GuestIndexSpecified=$PSBoundParameters.ContainsKey('GuestIndex');HostSave=$HostSave;Port=$Port;PortSpecified=$PSBoundParameters.ContainsKey('Port');PrivateInventory=$PrivateInventory;ExperimentalGuestShot=$ExperimentalGuestShot.IsPresent;DevelopmentOnly=$DevelopmentOnly.IsPresent}
. (Join-Path $PSScriptRoot 'start-native-guest-fixture.ps1')
function Get-OxrContactManifest([string]$kitRoot){
    $kitRoot=Get-OxrPath $kitRoot
    $file=Get-OxrPath (Join-Path $kitRoot 'NATIVE-HOST-CONTACT.json')
    if(![IO.File]::Exists($file) -or [IO.FileInfo]::new($file).Length -gt 131072){throw 'Use the explicit successful local matched contact kit; no standard overlay or seven-flag fixture.'}
    $m=[IO.File]::ReadAllText($file)|ConvertFrom-Json
    $required=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
    $requiredPhysics=@('OXRMP_PREPARED_GUEST_BODY=1','OXRMP_PERSISTENT_GUEST_FRONTEND=1','OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1')
    if($m.Format -ne 1 -or $m.Mode -cne 'matched-native-host-contact-local' -or $m.Source -cnotmatch '^[0-9a-f]{40}$' -or $m.Engine -cne 'e973013044fd9afcfa4eb214a811988d14b71a0d' -or $m.Configuration -cne 'Release|x64' -or
       (@($m.Defines).Count -ne $required.Count) -or (($required|Sort-Object) -join ';') -cne (($m.Defines|Sort-Object) -join ';') -or
       (@($m.PhysicsDefines).Count -ne $requiredPhysics.Count) -or (($requiredPhysics|Sort-Object) -join ';') -cne (($m.PhysicsDefines|Sort-Object) -join ';')){throw 'Wrong matched contact kit metadata.'}
    $paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if(@($m.Files).Count -lt 7 -or @($m.Files).Count -gt 256){throw 'Invalid contact kit file list.'}
    foreach($row in @($m.Files)){
        if(($row.Path -cnotmatch '^bin/[a-zA-Z0-9_.-]+\.(dll|exe)$' -and $row.Path -cne 'patches/xpatch_openxray_plus.db') -or $row.Sha256 -cnotmatch '^[0-9a-f]{64}$' -or !$paths.Add([string]$row.Path)){throw 'Invalid or duplicate contact kit file entry.'}
    }
    foreach($need in @('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){if(!$paths.Contains($need)){throw "Incomplete matched contact kit: $need"}}
    Assert-OxrFixtureCopies $m @{Roles=@(@{Root=$kitRoot})}
    return $m
}
# The generated private fsgame.ltx mounts these archive roots. Compare the
# actual local game data as well as the kit DLLs; an identical xrGame and
# matching spawn GUID alone do not prove equal scripts/levels/configuration.
# No asset is copied or uploaded. This is a local pre-launch check, not a
# cryptographic remote peer attestation or a guarantee against later edits.
function Get-OxrContactResourceFiles([string]$root){
    $root=Get-OxrPath $root
    $files=[Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
    $prefix=$root+[IO.Path]::DirectorySeparatorChar
    $dirs=[Collections.Generic.Stack[object]]::new()
    # Root archives and the stock non-recursive archive aliases.
    $dirs.Push(@{Path=$root;Loose=$false})
    foreach($name in @('mp','levels','resources','localization','patches','gamedata')){
        $path=Get-OxrPath (Join-Path $root $name)
        if([IO.File]::Exists($path)){throw "A game data directory is a file: $name"}
        if([IO.Directory]::Exists($path)){$dirs.Push(@{Path=$path;Loose=($name -eq 'gamedata')})}
    }
    $visited=0
    while($dirs.Count){
        $node=$dirs.Pop()
        foreach($entry in [IO.Directory]::EnumerateFileSystemEntries($node.Path)){
            if(++$visited -gt 250000){throw 'Resource scan exceeds the bounded developer test limit.'}
            $attr=[IO.File]::GetAttributes($entry)
            if($attr -band [IO.FileAttributes]::ReparsePoint){throw "Linked game resource is not supported: $entry"}
            if($attr -band [IO.FileAttributes]::Directory){
                if($node.Loose){$dirs.Push(@{Path=(Get-OxrPath $entry);Loose=$true})}
                continue
            }
            $extension=[IO.Path]::GetExtension($entry)
            if(!$node.Loose -and !$extension.StartsWith('.db',[StringComparison]::OrdinalIgnoreCase) -and !$extension.StartsWith('.xdb',[StringComparison]::OrdinalIgnoreCase)){continue}
            $path=Get-OxrPath $entry
            if(!$path.StartsWith($prefix,[StringComparison]::OrdinalIgnoreCase)){throw 'Resource scan escaped the selected game directory.'}
            $relative=$path.Substring($prefix.Length).Replace('\','/')
            if($files.ContainsKey($relative)){throw "Ambiguous game resource path: $relative"}
            $files.Add($relative,$path)
        }
    }
    # Empty directories are harmless; an empty base game is not a valid test.
    if($files.Count -eq 0){throw 'No mounted game resources detected.'}
    return ,$files
}
function Get-OxrContactResourceHash([string]$path){
    $before=[IO.FileInfo]::new((Get-OxrPath $path))
    if(!$before.Exists){throw "Missing game resource: $path"}
    $length=$before.Length;$mtime=$before.LastWriteTimeUtc
    $stream=[IO.File]::Open($before.FullName,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try{
        if($stream.Length -ne $length){throw "Game resource changed during check: $path"}
        $sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose()}
    }finally{$stream.Dispose()}
    $after=[IO.FileInfo]::new((Get-OxrPath $path))
    if(!$after.Exists -or $after.Length -ne $length -or $after.LastWriteTimeUtc -ne $mtime){throw "Game resource changed during check: $path"}
    return @{Length=$length;Sha=$hash}
}
# Format 3 extends only the managed development launcher. Keep the existing
# format-2 pair layout, validators, and launch arguments for old sessions.
function Get-OxrContactLayout([string]$homeDir,[string]$hostRoot,[string[]]$clients,[string]$id){
    if($clients.Count -lt 1 -or $clients.Count -gt 3){throw 'Use one host and one to three distinct guest copies.'}
    $p=Get-OxrLayout $homeDir $hostRoot $clients[0] $id
    for($i=1;$i -lt $clients.Count;++$i){
        $pair=Get-OxrLayout $homeDir $hostRoot $clients[$i] $id
        foreach($existing in $p.Roles){
            if(Test-OxrOverlap $existing.Root $pair.Roles[1].Root){throw 'Game copies must be pairwise distinct and non-overlapping.'}
        }
        $p.Roles+=@($pair.Roles[1])
    }
    return $p
}
function Test-OxrContactMembers($p,[string[]]$members){
    if($members.Count -ne ($p.Roles.Count-1) -or $members.Count -lt 2 -or $members.Count -gt 3){throw 'Invalid multi-guest member count.'}
    $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach($member in $members){
        if($member -cnotmatch '^[0-9a-f]{32}$' -or $member -ceq $p.Id -or $member -ceq '00000000000000000000000000000000' -or !$seen.Add($member)){
            throw 'Invalid or duplicate durable guest identity.'
        }
    }
}
function Initialize-OxrContactParty([string]$sessionDir,[string]$hostRoot,[string[]]$clients,[int]$port,[string]$seed){
    if($clients.Count -eq 1){Initialize-OxrParty $sessionDir $hostRoot $clients[0] $port $seed;return}
    if($port -lt 1 -or $port -gt 65535){throw 'Bad port.'}
    $id=[guid]::NewGuid().ToString('N');$p=Get-OxrContactLayout $sessionDir $hostRoot $clients $id
    $members=@(foreach($client in $clients){[guid]::NewGuid().ToString('N')})
    Test-OxrContactMembers $p $members
    if($seed){
        $seed=Get-OxrPath $seed
        if(![IO.File]::Exists($seed) -or [IO.Path]::GetExtension($seed) -ine '.scop' -or
           [IO.FileInfo]::new($seed).Length -lt 12 -or [IO.FileInfo]::new($seed).Length -gt 67108864){throw 'Choose a local .scop host save (12 bytes to 64 MiB).'}
    }
    if([IO.Directory]::Exists($sessionDir)){throw 'Session name already used. Choose a new name (setup never overwrites files).'}
    New-OxrPrivateDir $sessionDir;New-OxrPrivateDir $p.Dir
    foreach($r in $p.Roles){New-OxrPrivateDir $r.App;New-OxrPrivateDir $r.Saves;Write-OxrNew $r.Config $p.Text}
    if($seed){[IO.File]::Copy($seed,(Join-Path $p.Roles[0].Saves 'oxrmp_test_seed.scop'),$false)}
    # Exact native dropin_member format: session GUID then distinct member
    # GUIDs, without separators or newline. Primary appears once in roster.
    Write-OxrNew (Join-Path $sessionDir 'guest.member') ($id+$members[0])
    Write-OxrNew (Join-Path $sessionDir 'guest.party') ($id+($members -join ''))
    $meta=@{Format=3;Id=$id;GuestMember=$members[0];GuestMembers=$members;HostRoot=$p.Roles[0].Root;
        ClientRoots=@($p.Roles|Select-Object -Skip 1|ForEach-Object {$_.Root});Port=$port}
    Write-OxrNew (Join-Path $sessionDir 'session.json') (ConvertTo-Json $meta -Compress)
}
function Read-OxrContactParty([string]$sessionDir){
    $file=Get-OxrPath (Join-Path $sessionDir 'session.json')
    Test-OxrPrivateAcl $sessionDir
    if(![IO.File]::Exists($file) -or [IO.FileInfo]::new($file).Length -gt 8192){throw 'No valid setup marker. Run setup with a new session name first.'}
    $m=[IO.File]::ReadAllText($file)|ConvertFrom-Json
    if($m.Format -ne 3){
        $legacy=Read-OxrParty $sessionDir
        if([IO.File]::Exists((Get-OxrPath (Join-Path $sessionDir 'guest.party')))){throw 'Unexpected guest.party in old pair session; create a new multi-guest session.'}
        return $legacy
    }
    if([int]$m.Port -lt 1 -or [int]$m.Port -gt 65535){throw 'Invalid session configuration.'}
    $p=Get-OxrContactLayout $sessionDir $m.HostRoot @($m.ClientRoots) $m.Id;$p.Port=[int]$m.Port
    $members=@($m.GuestMembers)
    Test-OxrContactMembers $p $members
    if($m.GuestMember -cne $members[0]){throw 'Wrong primary guest marker.'}
    $memberFile=Get-OxrPath (Join-Path $sessionDir 'guest.member')
    $partyFile=Get-OxrPath (Join-Path $sessionDir 'guest.party')
    if(![IO.File]::Exists($memberFile) -or [IO.FileInfo]::new($memberFile).Length -ne 64 -or
       [IO.File]::ReadAllText($memberFile) -cne ($p.Id+$members[0]) -or
       ![IO.File]::Exists($partyFile) -or [IO.FileInfo]::new($partyFile).Length -ne (32*($members.Count+1)) -or
       [IO.File]::ReadAllText($partyFile) -cne ($p.Id+($members -join ''))){throw 'Missing/changed durable party marker; refusing to re-enroll.'}
    $p.GuestMember=$members[0];$p.GuestMembers=$members
    Test-OxrPrivateAcl $p.Dir;Assert-OxrTree $p.Dir
    foreach($r in $p.Roles){
        Test-OxrPrivateAcl $r.App;Test-OxrPrivateAcl $r.Saves
        if(![IO.Directory]::Exists($r.Saves) -or ![IO.File]::Exists($r.Config) -or
           ![string]::Equals([IO.File]::ReadAllText($r.Config),$p.Text,[StringComparison]::Ordinal)){throw 'Private save path or dedicated fs-ltx is missing/changed; refusing to run.'}
        Assert-OxrTree $r.App;Assert-OxrSaveFiles $r.Saves
    }
    return $p
}
function Assert-OxrContactResources($p){
    if(@($p.Roles).Count -lt 2 -or @($p.Roles).Count -gt 4){throw 'Expected two to four isolated game data roots.'}
    $left=Get-OxrContactResourceFiles $p.Roles[0].Root
    $hashes=[Collections.Generic.Dictionary[string,object]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach($key in $left.Keys){$hashes.Add($key,(Get-OxrContactResourceHash $left[$key]))}
    $scans=@(@{Root=$p.Roles[0].Root;Files=$left})
    foreach($guest in @($p.Roles | Select-Object -Skip 1)){
        $right=Get-OxrContactResourceFiles $guest.Root
        if($left.Count -ne $right.Count){throw 'The game copies have different resource file sets (archives or loose gamedata).'}
        foreach($key in $left.Keys){
            if(!$right.ContainsKey($key)){throw "Game resource only exists in one copy: $key"}
            $a=$hashes[$key];$b=Get-OxrContactResourceHash $right[$key]
            if($a.Length -ne $b.Length -or $a.Sha -cne $b.Sha){throw "Game resource differs between test copies: $key"}
        }
        $scans+=@{Root=$guest.Root;Files=$right}
    }
    # Re-enumerate to catch a changed set while hashing. No lock is held for
    # the later engine process, and no assets are copied/networked.
    foreach($pair in $scans){
        $now=Get-OxrContactResourceFiles $pair.Root
        if($now.Count -ne $pair.Files.Count){throw 'Game resource set changed during check.'}
        foreach($key in $pair.Files.Keys){if(!$now.ContainsKey($key) -or $now[$key] -cne $pair.Files[$key]){throw 'Game resource set changed during check.'}}
    }
    Write-Host "Matching local game resource files: $($left.Count) across $($p.Roles.Count) copies."
}
function Get-OxrContactLaunch($p,[string]$role,[string]$inventory='',[bool]$experimentalGuestShot=$false,[int]$guestIndex=1){
    if(!$p.GuestMember){throw 'A distinct durable guest identity is required.'}
    if($guestIndex -lt 1 -or $guestIndex -ge $p.Roles.Count){throw 'Guest index outside the configured party.'}
    if($role -eq 'host' -and $guestIndex -ne 1){throw 'GuestIndex is only for a client launch.'}
    if($p.Roles.Count -gt 2 -and ($inventory -ieq 'first-armed' -or $experimentalGuestShot)){
        throw 'Multi-guest sessions require managed supplies; armed-first and experimental shot are single-guest only.'
    }
    if($experimentalGuestShot -and $role -ne 'host'){throw 'Only the host can explicitly enable the experimental guest shot.'}
    if($role -eq 'host'){
        $inventory=$inventory.ToLowerInvariant()
        if($inventory -notin @('first','first-armed','returning')){throw 'Host requires explicit -PrivateInventory first, first-armed or returning.'}
        if($inventory -eq 'first-armed'){
            # Enumerate even reparse/dangling entries rather than treating
            # Test-Path failure as an unused namespace. Never remove/reset it.
            foreach($entry in [IO.Directory]::EnumerateFileSystemEntries($p.Home)){
                if([IO.Path]::GetFileName($entry) -ieq 'oxrmp-personal-v1'){throw 'first-armed requires a new personal namespace; use returning for an existing profile.'}
            }
        }
        $si=Get-OxrFixtureLaunch $p host
        $v=$si.EnvironmentVariables
        foreach($key in @('OXRMP_HOST_NATIVE_PARTICIPANT_FIXTURE','OXRMP_HOST_NATIVE_PARTICIPANT_RESOURCES_FIXTURE','OXRMP_HOST_NATIVE_PARTICIPANT_BODY_FIXTURE','OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE','OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE')){$v[$key]='1'}
        $v['OXRMP_HOST_OBSERVER_ITEMS']='managed-'+$inventory
    }elseif($role -eq 'client'){
        if($inventory){throw 'Only the host provisions the private personal inventory.'}
        $selected=$p.Clone()
        $selected.Roles=@($p.Roles[0],$p.Roles[$guestIndex])
        if($p.Roles.Count -gt 2){$selected.GuestMember=$p.GuestMembers[$guestIndex-1]}
        $si=Get-OxrFixtureLaunch $selected client Body
        $v=$si.EnvironmentVariables
        if($p.Roles.Count -gt 2){$v['OXRMP_LOCAL_MEMBER_ID']=$selected.GuestMember}
        $v['OXRMP_LOCAL_PERSISTENT_GUEST']='1';$v['OXRMP_LOCAL_MANAGED_GUEST']='1'
    }else{throw 'Invalid contact kit role.'}
    $si.EnvironmentVariables.Remove('OXRMP_HOST_NATIVE_EXPERIMENTAL_PM')
    if($experimentalGuestShot -and $role -eq 'host'){$si.EnvironmentVariables['OXRMP_HOST_NATIVE_EXPERIMENTAL_PM']='1'}
    if($si.EnvironmentVariables['OXRMP_ADDRESS'] -cne '127.0.0.1'){throw 'Managed development test is local loopback only.'}
    return $si
}
function Invoke-OxrNativeHostContact($a){
    if(!(Test-OxrWindows)){throw 'The matched contact game launcher requires Windows.'}
    if(!$a.DevelopmentOnly -or !$a.Mode -or !$a.Session){throw 'Explicit -DevelopmentOnly -Mode setup|check|host|client -Session required. NOT a finished co-op release.'}
    if(($a.Mode -eq 'host' -and !$a.PrivateInventory) -or ($a.Mode -ne 'host' -and $a.PrivateInventory)){throw 'Only host requires explicit -PrivateInventory first|first-armed|returning.'}
    if($a.ExperimentalGuestShot -and $a.Mode -ne 'host'){throw 'ExperimentalGuestShot is an explicit host-only opt-in.'}
    if($a.GuestIndexSpecified -and $a.Mode -ne 'client'){throw 'GuestIndex is only for a client launch.'}
    $manifest=Get-OxrContactManifest $PSScriptRoot
    $base=Get-OxrPath (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'OXRMP-NativeHostContactSessions')
    $homeDir=Get-OxrPath (Join-Path $base ('session-'+$a.Session))
    if($a.Mode -eq 'setup'){
        if(!$a.HostRoot -or !$a.ClientRoot){throw 'Setup requires a host and primary disposable client copy.'}
        $clients=@($a.ClientRoot)+@($a.AdditionalClientRoots|Where-Object {$_})
        $layout=Get-OxrContactLayout $homeDir $a.HostRoot $clients ([guid]::NewGuid().ToString('N'))
        Assert-OxrFixtureCopies $manifest $layout
        Assert-OxrContactResources $layout
        if(![IO.Directory]::Exists($base)){New-OxrPrivateDir $base}
        Test-OxrPrivateAcl $base
        Initialize-OxrContactParty $homeDir $a.HostRoot $clients $a.Port $a.HostSave
    }elseif($a.HostRoot -or $a.ClientRoot -or $a.AdditionalClientRoots -or $a.HostSave -or $a.PortSpecified){throw 'Roots/port fixed at setup; use a new session.'}
    Test-OxrPrivateAcl $base
    $p=Read-OxrContactParty $homeDir
    Assert-OxrFixtureCopies $manifest $p
    if($a.Mode -ne 'setup'){Assert-OxrContactResources $p}
    if(!$p.GuestMember){throw 'Fresh format-2 local paired member required.'}
    Write-Host "Managed development build $($manifest.Source). Host saves: $($p.Roles[0].Saves)"
    Write-Host "Private transfer: $($p.Dir). No gameplay Ready implied."
    for($i=1;$i -lt $p.Roles.Count;++$i){Write-Host "Guest ${i} saves: $($p.Roles[$i].Saves); logs: $(Join-Path $p.Roles[$i].App 'logs')."}
    Write-Host "Host logs: $(Join-Path $p.Roles[0].App 'logs')."
    if($a.Mode -in @('setup','check')){return}
    if($a.GuestIndex -lt 1 -or $a.GuestIndex -ge $p.Roles.Count){throw 'Guest index outside the configured party.'}
    $lockName=if($a.Mode -eq 'client' -and $p.Roles.Count -gt 2){$a.Mode+'-'+$a.GuestIndex+'.lock'}else{$a.Mode+'.lock'}
    $roleLock=Get-OxrPath (Join-Path $homeDir $lockName)
    $lock=[IO.File]::Open($roleLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    try{
        $si=Get-OxrContactLaunch $p $a.Mode $a.PrivateInventory ([bool]$a.ExperimentalGuestShot) $a.GuestIndex
        Write-Host "Launching explicit native contact test at 127.0.0.1:$($p.Port). Diagnostic: $($si.EnvironmentVariables['OXRMP_DIAGNOSTIC_LOG'])"
        $process=[Diagnostics.Process]::Start($si)
        try{$process.WaitForExit();if($process.ExitCode -ne 0){throw "xrEngine exited with code $($process.ExitCode)"}}finally{$process.Dispose()}
    }finally{$lock.Dispose()}
}
if($MyInvocation.InvocationName -ne '.'){Invoke-OxrNativeHostContact $contactArguments}
