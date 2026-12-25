# Same-PC developer test only. The user manually installs the exact locally
# compiled engine into two disposable CoP copies; never touch solo saves.
[CmdletBinding()]
param(
    [ValidateSet('setup','check','host','client')][string]$Mode,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,23}$')][string]$Session,
    [string]$HostRoot,[string]$ClientRoot,[string]$HostSave,
    [ValidateRange(1,65535)][int]$Port=29860,
    [ValidateSet('first','first-armed','returning')][string]$PrivateInventory,
    [switch]$ExperimentalGuestShot,
    [switch]$DevelopmentOnly
)
$ErrorActionPreference='Stop'
$contactArguments=@{Mode=$Mode;Session=$Session;HostRoot=$HostRoot;ClientRoot=$ClientRoot;HostSave=$HostSave;Port=$Port;PortSpecified=$PSBoundParameters.ContainsKey('Port');PrivateInventory=$PrivateInventory;ExperimentalGuestShot=$ExperimentalGuestShot.IsPresent;DevelopmentOnly=$DevelopmentOnly.IsPresent}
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
function Assert-OxrContactResources($p){
    if(@($p.Roles).Count -ne 2){throw 'Expected two isolated game data roots.'}
    $left=Get-OxrContactResourceFiles $p.Roles[0].Root
    $right=Get-OxrContactResourceFiles $p.Roles[1].Root
    if($left.Count -ne $right.Count){throw 'The two game copies have different resource file sets (archives or loose gamedata).'}
    foreach($key in $left.Keys){
        if(!$right.ContainsKey($key)){throw "Game resource only exists in one copy: $key"}
        $a=Get-OxrContactResourceHash $left[$key]
        $b=Get-OxrContactResourceHash $right[$key]
        if($a.Length -ne $b.Length -or $a.Sha -cne $b.Sha){throw "Game resource differs between the two copies: $key"}
    }
    # Re-enumerate to catch a changed set while hashing. This does not claim
    # to lock the entire game directory for the later engine process.
    foreach($pair in @(@{Root=$p.Roles[0].Root;Files=$left},@{Root=$p.Roles[1].Root;Files=$right})){
        $now=Get-OxrContactResourceFiles $pair.Root
        if($now.Count -ne $pair.Files.Count){throw 'Game resource set changed during check.'}
        foreach($key in $pair.Files.Keys){if(!$now.ContainsKey($key) -or $now[$key] -cne $pair.Files[$key]){throw 'Game resource set changed during check.'}}
    }
    Write-Host "Matching local game resource files: $($left.Count)."
}
function Get-OxrContactLaunch($p,[string]$role,[string]$inventory='',[bool]$experimentalGuestShot=$false){
    if(!$p.GuestMember){throw 'A distinct durable guest identity is required.'}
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
        $si=Get-OxrFixtureLaunch $p client Body
        $v=$si.EnvironmentVariables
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
    $manifest=Get-OxrContactManifest $PSScriptRoot
    $base=Get-OxrPath (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'OXRMP-NativeHostContactSessions')
    $homeDir=Get-OxrPath (Join-Path $base ('session-'+$a.Session))
    if($a.Mode -eq 'setup'){
        if(!$a.HostRoot -or !$a.ClientRoot){throw 'Setup requires two separately installed disposable CoP copies.'}
        $layout=Get-OxrLayout $homeDir $a.HostRoot $a.ClientRoot ([guid]::NewGuid().ToString('N'))
        Assert-OxrFixtureCopies $manifest $layout
        Assert-OxrContactResources $layout
        if(![IO.Directory]::Exists($base)){New-OxrPrivateDir $base}
        Test-OxrPrivateAcl $base
        Initialize-OxrParty $homeDir $a.HostRoot $a.ClientRoot $a.Port $a.HostSave
    }elseif($a.HostRoot -or $a.ClientRoot -or $a.HostSave -or $a.PortSpecified){throw 'Roots/port fixed at setup; use a new session.'}
    Test-OxrPrivateAcl $base
    $p=Read-OxrParty $homeDir
    Assert-OxrFixtureCopies $manifest $p
    if($a.Mode -ne 'setup'){Assert-OxrContactResources $p}
    if(!$p.GuestMember){throw 'Fresh format-2 local paired member required.'}
    Write-Host "Managed development build $($manifest.Source). Host saves: $($p.Roles[0].Saves)"
    Write-Host "Client saves: $($p.Roles[1].Saves). Private transfer: $($p.Dir). No gameplay Ready implied."
    Write-Host "Native logs: host $(Join-Path $p.Roles[0].App 'logs'); guest $(Join-Path $p.Roles[1].App 'logs')."
    if($a.Mode -in @('setup','check')){return}
    $roleLock=Get-OxrPath (Join-Path $homeDir ($a.Mode+'.lock'))
    $lock=[IO.File]::Open($roleLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    try{
        $si=Get-OxrContactLaunch $p $a.Mode $a.PrivateInventory ([bool]$a.ExperimentalGuestShot)
        Write-Host "Launching explicit native contact test at 127.0.0.1:$($p.Port). Diagnostic: $($si.EnvironmentVariables['OXRMP_DIAGNOSTIC_LOG'])"
        $process=[Diagnostics.Process]::Start($si)
        try{$process.WaitForExit();if($process.ExitCode -ne 0){throw "xrEngine exited with code $($process.ExitCode)"}}finally{$process.Dispose()}
    }finally{$lock.Dispose()}
}
if($MyInvocation.InvocationName -ne '.'){Invoke-OxrNativeHostContact $contactArguments}
