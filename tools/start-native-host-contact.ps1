# Same-PC developer test only. The user manually installs the exact locally
# compiled engine into two disposable CoP copies; never touch solo saves.
[CmdletBinding()]
param(
    [ValidateSet('setup','check','host','client')][string]$Mode,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,23}$')][string]$Session,
    [string]$HostRoot,[string]$ClientRoot,[string]$HostSave,
    [ValidateRange(1,65535)][int]$Port=29860,
    [ValidateSet('first','returning')][string]$PrivateInventory,
    [switch]$DevelopmentOnly
)
$ErrorActionPreference='Stop'
$contactArguments=@{Mode=$Mode;Session=$Session;HostRoot=$HostRoot;ClientRoot=$ClientRoot;HostSave=$HostSave;Port=$Port;PortSpecified=$PSBoundParameters.ContainsKey('Port');PrivateInventory=$PrivateInventory;DevelopmentOnly=$DevelopmentOnly.IsPresent}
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
function Get-OxrContactLaunch($p,[string]$role,[string]$inventory=''){
    if(!$p.GuestMember){throw 'A distinct durable guest identity is required.'}
    if($role -eq 'host'){
        if($inventory -notin @('first','returning')){throw 'Host requires explicit -PrivateInventory first or returning.'}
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
    if($si.EnvironmentVariables['OXRMP_ADDRESS'] -cne '127.0.0.1'){throw 'Managed development test is local loopback only.'}
    return $si
}
function Invoke-OxrNativeHostContact($a){
    if(!(Test-OxrWindows)){throw 'The matched contact game launcher requires Windows.'}
    if(!$a.DevelopmentOnly -or !$a.Mode -or !$a.Session){throw 'Explicit -DevelopmentOnly -Mode setup|check|host|client -Session required. NOT a finished co-op release.'}
    if(($a.Mode -eq 'host' -and !$a.PrivateInventory) -or ($a.Mode -ne 'host' -and $a.PrivateInventory)){throw 'Only host requires explicit -PrivateInventory first|returning.'}
    $manifest=Get-OxrContactManifest $PSScriptRoot
    $base=Get-OxrPath (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'OXRMP-NativeHostContactSessions')
    $homeDir=Get-OxrPath (Join-Path $base ('session-'+$a.Session))
    if($a.Mode -eq 'setup'){
        if(!$a.HostRoot -or !$a.ClientRoot){throw 'Setup requires two separately installed disposable CoP copies.'}
        $layout=Get-OxrLayout $homeDir $a.HostRoot $a.ClientRoot ([guid]::NewGuid().ToString('N'))
        Assert-OxrFixtureCopies $manifest $layout
        if(![IO.Directory]::Exists($base)){New-OxrPrivateDir $base}
        Test-OxrPrivateAcl $base
        Initialize-OxrParty $homeDir $a.HostRoot $a.ClientRoot $a.Port $a.HostSave
    }elseif($a.HostRoot -or $a.ClientRoot -or $a.HostSave -or $a.PortSpecified){throw 'Roots/port fixed at setup; use a new session.'}
    Test-OxrPrivateAcl $base
    $p=Read-OxrParty $homeDir
    Assert-OxrFixtureCopies $manifest $p
    if(!$p.GuestMember){throw 'Fresh format-2 local paired member required.'}
    Write-Host "Managed development build $($manifest.Source). Host saves: $($p.Roles[0].Saves)"
    Write-Host "Client saves: $($p.Roles[1].Saves). Private transfer: $($p.Dir). No gameplay Ready implied."
    Write-Host "Native logs: host $(Join-Path $p.Roles[0].App 'logs'); guest $(Join-Path $p.Roles[1].App 'logs')."
    if($a.Mode -in @('setup','check')){return}
    $roleLock=Get-OxrPath (Join-Path $homeDir ($a.Mode+'.lock'))
    $lock=[IO.File]::Open($roleLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    try{
        $si=Get-OxrContactLaunch $p $a.Mode $a.PrivateInventory
        Write-Host "Launching explicit native contact test at 127.0.0.1:$($p.Port). Diagnostic: $($si.EnvironmentVariables['OXRMP_DIAGNOSTIC_LOG'])"
        $process=[Diagnostics.Process]::Start($si)
        try{$process.WaitForExit();if($process.ExitCode -ne 0){throw "xrEngine exited with code $($process.ExitCode)"}}finally{$process.Dispose()}
    }finally{$lock.Dispose()}
}
if($MyInvocation.InvocationName -ne '.'){Invoke-OxrNativeHostContact $contactArguments}
