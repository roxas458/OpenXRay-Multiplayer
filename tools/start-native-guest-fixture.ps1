# Explicit same-PC preparation-only launcher, never the default playtest.
[CmdletBinding()]
param(
    [ValidateSet('setup','check','host','client')][string]$Mode,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,23}$')][string]$Session,
    [string]$HostRoot,[string]$ClientRoot,[string]$HostSave,
    [ValidateRange(1,65535)][int]$Port=29860,[ValidateSet("Actor","Game","Physics","World","Body")][string]$PreparedStage,[switch]$DevelopmentOnly
)
$ErrorActionPreference='Stop'
# Dot-source the established local-only path/ACL/session/lock checks, without
# invoking the ordinary launcher. Save our bound arguments across dot-source.
$fixtureArguments=@{Mode=$Mode;Session=$Session;HostRoot=$HostRoot;ClientRoot=$ClientRoot;HostSave=$HostSave;Port=$Port;PortSpecified=$PSBoundParameters.ContainsKey('Port');PreparedStage=$PreparedStage;DevelopmentOnly=$DevelopmentOnly.IsPresent}
. (Join-Path $PSScriptRoot 'start-local-dropin.ps1')
function Get-OxrFixtureManifest([string]$kitRoot){
    $kitRoot=Get-OxrPath $kitRoot
    $file=Get-OxrPath (Join-Path $kitRoot 'NATIVE-GUEST-FIXTURE.json')
    if(![IO.File]::Exists($file) -or [IO.FileInfo]::new($file).Length -gt 131072){throw 'Use the explicit successful local matched-native development build, not a standard overlay/ZIP.'}
    $m=[IO.File]::ReadAllText($file)|ConvertFrom-Json
    $required=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1')
    $requiredPhysics=@('OXRMP_PREPARED_GUEST_BODY=1')
    if($m.Format -ne 2 -or $m.Mode -cne 'matched-native-preparation-only' -or $m.Source -cnotmatch '^[0-9a-f]{40}$' -or
       $m.Engine -cne 'e973013044fd9afcfa4eb214a811988d14b71a0d' -or $m.Configuration -cne 'Release|x64' -or
       (@($m.Defines).Count -ne $required.Count) -or (($required|Sort-Object) -join ';') -cne (($m.Defines|Sort-Object) -join ';') -or
       (@($m.PhysicsDefines).Count -ne $requiredPhysics.Count) -or (($requiredPhysics|Sort-Object) -join ';') -cne (($m.PhysicsDefines|Sort-Object) -join ';')){throw 'Wrong matched-native fixture build metadata.'}
    $paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if(@($m.Files).Count -lt 7 -or @($m.Files).Count -gt 256){throw 'Incomplete or invalid matched-native fixture file list.'}
    foreach($row in @($m.Files)){
        if(($row.Path -cnotmatch '^bin/[a-zA-Z0-9_.-]+\.(dll|exe)$' -and $row.Path -cne 'patches/xpatch_openxray_plus.db') -or
           $row.Sha256 -cnotmatch '^[0-9a-f]{64}$' -or !$paths.Add([string]$row.Path)){throw 'Invalid or duplicate fixture file entry.'}
        $path=Get-OxrPath (Join-Path $kitRoot $row.Path)
        if(![IO.File]::Exists($path) -or (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $row.Sha256){throw "Altered or missing fixture kit file: $($row.Path)"}
    }
    foreach($need in @('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){
        if(!$paths.Contains($need)){throw "Incomplete matched fixture kit: $need"}
    }
    return $m
}
function Assert-OxrFixtureCopies($m,$p){
    $paths=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    foreach($row in $m.Files){$null=$paths.Add([string]$row.Path)}
    foreach($r in $p.Roles){
        foreach($row in $m.Files){
            $file=Get-OxrPath (Join-Path $r.Root $row.Path)
            if(![IO.File]::Exists($file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -cne $row.Sha256){throw "Wrong native fixture file in a test copy: $file"}
        }
        foreach($f in Get-ChildItem -LiteralPath (Join-Path $r.Root 'bin') -File | Where-Object Extension -in @('.dll','.exe')){
            if(!$paths.Contains('bin/'+$f.Name)){throw "Unmatched native binary in test copy: $($f.FullName). Use disposable copies with the complete same kit."}
        }
    }
}
function Get-OxrFixtureLaunch($p,[string]$role,[string]$stage=""){
    if($role -notin @('host','client')){throw 'Invalid fixture role.'}
    if(($role -eq 'host' -and $stage) -or ($role -eq 'client' -and $stage -notin @('Actor','Game','Physics','World','Body'))){throw 'Only client requires an explicit -PreparedStage Actor|Game|Physics|World|Body.'}
    if(!$p.GuestMember){throw 'A new private durable member is required for native preparation.'}
    # Base launcher sanitizes every inherited OXRMP_* variable and verifies
    # local renderer and role flags. Add only the exact development opt-ins.
    $si=Get-OxrLaunch $p $role $false $false ($role -eq 'client') ($role -eq 'host') $true '' $false $false
    $v=$si.EnvironmentVariables
    if($role -eq 'host'){
        $v['OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE']='1'
        $v['OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE']='1'
    }else{
        $v['OXRMP_LOCAL_PREPARED_ACTOR']='1'
        if($stage -in @('Game','Physics','World','Body')){$v['OXRMP_LOCAL_PREPARED_GAME']='1'}
        if($stage -in @('Physics','World','Body')){$v['OXRMP_LOCAL_PREPARED_PHYSICS']='1'}
        if($stage -in @('World','Body')){$v['OXRMP_LOCAL_PREPARED_WORLD']='1'}
        if($stage -eq 'Body'){$v['OXRMP_LOCAL_PREPARED_BODY']='1'}
    }
    return $si
}
function Invoke-OxrNativeGuestFixture($a){
    if(!(Test-OxrWindows)){throw 'The matched fixture game launcher requires a locally verified Windows MSBuild kit.'}
    if(!$a.DevelopmentOnly -or !$a.Mode -or !$a.Session){throw 'Explicit -DevelopmentOnly -Mode setup|check|host|client -Session required. NOT playable co-op.'}
    if(($a.Mode -eq 'client' -and !$a.PreparedStage) -or ($a.Mode -ne 'client' -and $a.PreparedStage)){throw 'Only client requires explicit -PreparedStage; choose Actor, Game, Physics, World or Body.'}
    $manifest=Get-OxrFixtureManifest $PSScriptRoot
    $base=Get-OxrPath (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'OXRMP-NativeGuestFixtures')
    $homeDir=Get-OxrPath (Join-Path $base ('session-'+$a.Session))
    if($a.Mode -eq 'setup'){
        if(!$a.HostRoot -or !$a.ClientRoot){throw 'Setup requires two separately installed disposable CoP copies.'}
        # Verify the exact kit in both roots *before* allocating session dirs.
        $layout=Get-OxrLayout $homeDir $a.HostRoot $a.ClientRoot ([guid]::NewGuid().ToString('N'))
        Assert-OxrFixtureCopies $manifest $layout
        if(![IO.Directory]::Exists($base)){New-OxrPrivateDir $base}
        Test-OxrPrivateAcl $base
        Initialize-OxrParty $homeDir $a.HostRoot $a.ClientRoot $a.Port $a.HostSave
    }elseif($a.HostRoot -or $a.ClientRoot -or $a.HostSave -or $a.PortSpecified){throw 'Roots/port fixed at fixture setup; use a new session.'}
    Test-OxrPrivateAcl $base
    $p=Read-OxrParty $homeDir
    Assert-OxrFixtureCopies $manifest $p
    if(!$p.GuestMember){throw 'Fixture requires a fresh format-2 local paired member.'}
    Write-Host "Preparation-only matched build $($manifest.Source). Host saves: $($p.Roles[0].Saves)"
    Write-Host "Client saves: $($p.Roles[1].Saves). Private transfer: $($p.Dir). No gameplay Ready."
    Write-Host "Native engine logs: host $(Join-Path $p.Roles[0].App 'logs'); guest $(Join-Path $p.Roles[1].App 'logs')."
    if($a.Mode -in @('setup','check')){return}
    $roleLock=Get-OxrPath (Join-Path $homeDir ($a.Mode+'.lock'))
    $lock=[IO.File]::Open($roleLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    try{
        $si=Get-OxrFixtureLaunch $p $a.Mode $a.PreparedStage
        Write-Host "Launching native preparation fixture at 127.0.0.1:$($p.Port). Diagnostic: $($si.EnvironmentVariables['OXRMP_DIAGNOSTIC_LOG'])"
        $process=[Diagnostics.Process]::Start($si)
        try{$process.WaitForExit();if($process.ExitCode -ne 0){throw "xrEngine exited with code $($process.ExitCode)"}}finally{$process.Dispose()}
    }finally{$lock.Dispose()}
}
if($MyInvocation.InvocationName -ne '.'){Invoke-OxrNativeGuestFixture $fixtureArguments}
