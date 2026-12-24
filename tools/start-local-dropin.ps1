# OXRMP trusted same-PC playtest. Dot-sourcing defines helpers for tests only.
[CmdletBinding()]
param(
    [ValidateSet('setup','check','host','client')][string]$Mode,
    [ValidatePattern('^[a-zA-Z0-9][a-zA-Z0-9_-]{0,23}$')][string]$Session,
    [string]$HostRoot, [string]$ClientRoot, [string]$HostSave,
    [ValidateRange(1,65535)][int]$Port=29860, [switch]$StaticMapCheck, [switch]$Spectator, [switch]$ControlObserver, [switch]$HostObserverWalk, [switch]$ObserverActions, [switch]$VisualAnimation, [switch]$CorpsePose, [ValidateSet('first','returning')][string]$PrivateInventory
)
$ErrorActionPreference='Stop'
function Test-OxrWindows { return [Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT }
function Get-OxrDeviceName([string]$path){
    if (!('OxrDriveDevice' -as [type])) {
        Add-Type 'using System; using System.Text; using System.Runtime.InteropServices; public static class OxrDriveDevice {
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] public static extern uint QueryDosDevice(string name,StringBuilder target,int size); }'
    }
    $device=[Text.StringBuilder]::new(2048)
    if (![OxrDriveDevice]::QueryDosDevice($path.Substring(0,2),$device,$device.Capacity) -or $device.ToString() -notmatch '^\\Device\\HarddiskVolume[0-9]+$') {throw 'SUBST, mapped and nonstandard device aliases are not supported.'}
    return $device.ToString()
}
function Test-OxrOverlap([string]$a,[string]$b) {
    $sep=[IO.Path]::DirectorySeparatorChar
    if(Test-OxrWindows){ # Different normal drive letters can still mount the same volume.
        $a=(Get-OxrDeviceName $a)+$a.Substring(2);$b=(Get-OxrDeviceName $b)+$b.Substring(2)
    }
    return ($a.Equals($b,[StringComparison]::OrdinalIgnoreCase) -or
        $a.StartsWith($b+$sep,[StringComparison]::OrdinalIgnoreCase) -or $b.StartsWith($a+$sep,[StringComparison]::OrdinalIgnoreCase))
}
function Get-OxrPath([string]$path) {
    if (!$path -or ![IO.Path]::IsPathRooted($path) -or $path -match '(^|[\\/])\.{1,2}([\\/]|$)|[~*?"<>|\x00-\x1f]') {throw 'Use an absolute local path; relative, wildcard and short-name aliases are not allowed.'}
    if (Test-OxrWindows) {
        if ($path -notmatch '^[A-Za-z]:[\\/]' -or $path.Substring(2).Contains(':') -or $path -match '[. ]([/\\]|$)') {throw 'Use a normal absolute drive path, not UNC/device, alternate-stream or aliased paths.'}
        $drive=[IO.DriveInfo]::new($path.Substring(0,1))
        if ($drive.DriveType -ne [IO.DriveType]::Fixed) {throw 'Local drop-in requires a fixed local drive.'}
        $null=Get-OxrDeviceName $path
    }
    $full=[IO.Path]::GetFullPath($path).TrimEnd([IO.Path]::DirectorySeparatorChar,[IO.Path]::AltDirectorySeparatorChar)
    if (!$full -or $full -eq [IO.Path]::GetPathRoot($path).TrimEnd([IO.Path]::DirectorySeparatorChar)) {throw 'Do not use a drive root.'}
    $cursor=$full
    while ($cursor) {
        try {$attr=[IO.File]::GetAttributes($cursor);if ($attr -band [IO.FileAttributes]::ReparsePoint) {throw "A symlink/junction is not allowed: $cursor"}}
        catch [IO.FileNotFoundException] {} catch [IO.DirectoryNotFoundException] {}
        $cursor=[IO.Path]::GetDirectoryName($cursor)
    }
    return $full
}
function Test-OxrPrivateAcl([string]$path) {
    if (!(Test-OxrWindows)){return}
    $acl=Get-Acl -LiteralPath $path
    $me=[Security.Principal.WindowsIdentity]::GetCurrent().User.Value
    $trusted=@($me,'S-1-5-18','S-1-5-32-544')
    if ($acl.GetOwner([Security.Principal.SecurityIdentifier]).Value -notin $trusted){throw "Untrusted directory owner: $path"}
    foreach ($rule in $acl.GetAccessRules($true,$true,[Security.Principal.SecurityIdentifier])) {
        if ($rule.AccessControlType -eq 'Allow' -and $rule.IdentityReference.Value -notin $trusted){throw "Directory is shared with another account: $path"}
    }
}
function New-OxrPrivateDir([string]$path) {
    $p=Get-OxrPath $path
    if ([IO.Directory]::Exists($p) -or [IO.File]::Exists($p)){throw "Refusing to reuse an existing directory: $p"}
    $null=New-Item -ItemType Directory -Path $p -ErrorAction Stop
    if (Test-OxrWindows) {
        $me=[Security.Principal.WindowsIdentity]::GetCurrent().User
        $acl=[Security.AccessControl.DirectorySecurity]::new()
        $acl.SetOwner($me);$acl.SetAccessRuleProtection($true,$false)
        foreach ($id in @($me.Value,'S-1-5-18','S-1-5-32-544')) {
            $sid=[Security.Principal.SecurityIdentifier]::new($id)
            $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new($sid,'FullControl','ContainerInherit, ObjectInherit','None','Allow'))
        }
        Set-Acl -LiteralPath $p -AclObject $acl
        Test-OxrPrivateAcl $p
    }
}
function Write-OxrNew([string]$path,[string]$text) {
    $null=Get-OxrPath $path
    $f=[IO.File]::Open($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {$bytes=[Text.UTF8Encoding]::new($false).GetBytes($text);$f.Write($bytes,0,$bytes.Length)}finally{$f.Dispose()}
}
function Get-OxrLayout([string]$state,[string]$one,[string]$two,[string]$id) {
    if ($id -notmatch '^[0-9a-f]{32}$'){throw 'Invalid playtest ID.'}
    $state=Get-OxrPath $state;$one=Get-OxrPath $one;$two=Get-OxrPath $two
    if ((Test-OxrOverlap $one $two) -or (Test-OxrOverlap $one $state) -or (Test-OxrOverlap $two $state)){throw 'Game copies and the private playtest directory must not overlap.'}
    $role='oxrmp_local_'+$id
    $file=$role+'.ltx';$roles=@()
    foreach ($root in @($one,$two)) {
        foreach ($name in @('fsgame.ltx','bin/xrEngine.exe','bin/xrGame.dll')){
            $f=Get-OxrPath (Join-Path $root $name)
            if (![IO.File]::Exists($f)){throw "Missing test kit file: $f"}
        }
        $app=Get-OxrPath (Join-Path $root $role)
        $roles+=@{Root=$root; App=$app; Saves=(Get-OxrPath (Join-Path $app 'savedgames')); Config=(Get-OxrPath (Join-Path $root $file))}
    }
    foreach ($exe in @('bin/xrEngine.exe','bin/xrGame.dll')) {
        if ((Get-FileHash -LiteralPath (Join-Path $one $exe)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $two $exe)).Hash){throw "The two copies use different $exe builds."}
    }
    $template=[IO.File]::ReadAllText((Join-Path $PSScriptRoot 'local-dropin-fsgame.ltx')).Replace("`r`n","`n")
    $sha=[Security.Cryptography.SHA256]::Create()
    try {$hash=([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($template)))).Replace('-','').ToLowerInvariant()}finally{$sha.Dispose()}
    if ($hash -ne '0a56a608319eb03a4e0eca32b36735a504d7dd0e4c641653fbeed935952aaa60') {throw 'Wrong or altered playtest filesystem template; use the complete matching overlay.'}
    return @{Id=$id; Roles=$roles; Home=$state; Dir=(Get-OxrPath (Join-Path $state 'transfer')); File=$file; Text=$template.Replace('OXRMP_PRIVATE_ROLE_FOLDER',$role)}
}
function Assert-OxrTree([string]$path) {
    # Never follow a link inside a private profile/transfer directory on a later launch.
    $null=Get-OxrPath $path
    $pending=[Collections.Generic.Stack[string]]::new();$pending.Push($path);$count=0
    while($pending.Count){foreach($child in [IO.Directory]::EnumerateFileSystemEntries($pending.Pop())){
        if (++$count -gt 25000){throw 'Playtest directory too large; start a fresh test session.'}
        $attr=[IO.File]::GetAttributes($child)
        if($attr -band [IO.FileAttributes]::ReparsePoint){throw "Linked playtest entry: $child"}
        if($attr -band [IO.FileAttributes]::Directory){$pending.Push($child)}
    }}
}
function Assert-OxrSaveFiles([string]$saves) {
    if(!(Test-OxrWindows)){return}
    if (!('OxrFileLinks' -as [type])) {
        Add-Type 'using System; using System.IO; using System.Runtime.InteropServices; using Microsoft.Win32.SafeHandles;
        public static class OxrFileLinks {
            [StructLayout(LayoutKind.Sequential)] struct Info {
                public uint attr,cLo,cHi,aLo,aHi,wLo,wHi,serial,sizeHi,sizeLo,links,indexHi,indexLo;
            }
            [DllImport("kernel32.dll",SetLastError=true)] static extern bool GetFileInformationByHandle(SafeFileHandle h,out Info info);
            public static bool Single(string path){
                using(var f=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                    Info info;return GetFileInformationByHandle(f.SafeFileHandle,out info) && info.links==1;
                }
            }
        }'
    }
    # Even on one local volume a file (unlike a directory) can alias a solo save via a hard link.
    foreach($f in [IO.Directory]::EnumerateFiles($saves,'*',[IO.SearchOption]::AllDirectories)){
        if(![OxrFileLinks]::Single($f)){throw "A save has multiple links or an uncertain identity: $f"}
    }
}
function Initialize-OxrParty([string]$sessionDir,[string]$one,[string]$two,[int]$port,[string]$seed) {
    if($port -lt 1 -or $port -gt 65535){throw 'Bad port.'}
    $id=[guid]::NewGuid().ToString('N');$p=Get-OxrLayout $sessionDir $one $two $id
    if($seed){
        $seed=Get-OxrPath $seed
        if(![IO.File]::Exists($seed) -or [IO.Path]::GetExtension($seed) -ine '.scop' -or
           [IO.FileInfo]::new($seed).Length -lt 12 -or [IO.FileInfo]::new($seed).Length -gt 67108864){throw 'Choose a local .scop host save (12 bytes to 64 MiB).'}
    }
    if ([IO.Directory]::Exists($sessionDir)){throw 'Session name already used. Choose a new name (setup never overwrites files).'}
    New-OxrPrivateDir $sessionDir; New-OxrPrivateDir $p.Dir
    foreach($r in $p.Roles){New-OxrPrivateDir $r.App;New-OxrPrivateDir $r.Saves;Write-OxrNew $r.Config $p.Text}
    if($seed){ # Explicit copy, no overwrite and no copy to the client's profile.
        [IO.File]::Copy($seed,(Join-Path $p.Roles[0].Saves 'oxrmp_test_seed.scop'),$false)
    }
    # Stable identity of the one invited local profile; never the campaign or a
    # socket number. Keep transfer empty for native campaign marker enrollment.
    $member=[guid]::NewGuid().ToString('N')
    if($member -ceq $id -or $member -ceq '00000000000000000000000000000000'){throw 'Could not allocate distinct member identity; use a new session.'}
    Write-OxrNew (Join-Path $sessionDir 'guest.member') ($id+$member)
    $meta=@{Format=2;Id=$id;GuestMember=$member;HostRoot=$p.Roles[0].Root;ClientRoot=$p.Roles[1].Root;Port=$port}
    Write-OxrNew (Join-Path $sessionDir 'session.json') (ConvertTo-Json $meta -Compress)
}
function Read-OxrParty([string]$sessionDir){
    $file=Get-OxrPath (Join-Path $sessionDir 'session.json')
    Test-OxrPrivateAcl $sessionDir
    if (![IO.File]::Exists($file) -or [IO.FileInfo]::new($file).Length -gt 8192){throw 'No valid setup marker. Run setup with a new session name first.'}
    $m=[IO.File]::ReadAllText($file)|ConvertFrom-Json
    if ($m.Format -notin @(1,2) -or [int]$m.Port -lt 1 -or [int]$m.Port -gt 65535){throw 'Invalid session configuration.'}
    $p=Get-OxrLayout $sessionDir $m.HostRoot $m.ClientRoot $m.Id;$p.Port=[int]$m.Port
    # Old sessions remain a read-only preflight; never silently create an identity
    # or replace a marker when opening an existing session.
    $memberFile=Get-OxrPath (Join-Path $sessionDir 'guest.member')
    if($m.Format -eq 2){
        if($m.GuestMember -cnotmatch '^[0-9a-f]{32}$' -or $m.GuestMember -ceq $p.Id -or $m.GuestMember -ceq '00000000000000000000000000000000' -or
           ![IO.File]::Exists($memberFile) -or [IO.FileInfo]::new($memberFile).Length -ne 64 -or
           [IO.File]::ReadAllText($memberFile) -cne ($p.Id+$m.GuestMember)){throw 'Missing/changed durable member marker; refusing to re-enroll.'}
        $p.GuestMember=$m.GuestMember
    }elseif([IO.File]::Exists($memberFile)){throw 'Legacy session has unexpected member marker; use a new session.'}
    Test-OxrPrivateAcl $p.Dir; Assert-OxrTree $p.Dir
    foreach($r in $p.Roles){
        Test-OxrPrivateAcl $r.App; Test-OxrPrivateAcl $r.Saves
        if (![IO.Directory]::Exists($r.Saves) -or ![IO.File]::Exists($r.Config) -or ![string]::Equals([IO.File]::ReadAllText($r.Config),$p.Text,[StringComparison]::Ordinal)){throw 'Private save path or dedicated fs-ltx is missing/changed; refusing to run.'}
        Assert-OxrTree $r.App;Assert-OxrSaveFiles $r.Saves
    }
    return $p
}
# Only full native viewer/body modes require both matching renderer modules and
# the decoder/compatibility patch. Ordinary one-DLL and static-map probes are
# still valid on their original path; matching hashes alone do not claim that
# the selected renderer exports the viewer capability (native UI checks that).
function Assert-OxrViewerKit($p){
    foreach($name in @('bin/xrCore.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')){
        $one=Get-OxrPath (Join-Path $p.Roles[0].Root $name)
        $two=Get-OxrPath (Join-Path $p.Roles[1].Root $name)
        if(![IO.File]::Exists($one) -or ![IO.File]::Exists($two)){
            throw "Missing $name in a test copy. Use the same complete locally built Release x64 kit, not the xrGame-only overlay."
        }
        if((Get-FileHash -LiteralPath $one).Hash -ne (Get-FileHash -LiteralPath $two).Hash){
            throw "The two test copies have different $name files. Use the same locally built kit."
        }
    }
}
function Get-OxrLaunch($p,[string]$role,[bool]$checkMap=$false,[bool]$spectate=$false,[bool]$control=$false,[bool]$hostWalk=$false,[bool]$actions=$false,[string]$privateInventory="",[bool]$visualAnimation=$false,[bool]$corpsePose=$false){
    if($privateInventory -and ($role -ne 'host' -or !$hostWalk -or !$actions -or $privateInventory -notin @('first','returning'))){throw '-PrivateInventory first|returning requires explicit host walk and observer actions.'}
    if($actions -and !(($role -eq 'host' -and $hostWalk) -or ($role -eq 'client' -and $control))){throw 'Observer actions require host walk or controlled client.'}
    if($visualAnimation -and ($role -ne 'client' -or !$control -or $actions)){throw 'VisualAnimation requires movement-only controlled client.'}
    if($corpsePose -and (!$visualAnimation -or $role -ne 'client' -or !$control -or $actions)){throw 'CorpsePose requires explicit movement-only visual animation.'}
    if($role -notin @('host','client')){throw 'Invalid role.'}
    if($actions -and !$p.GuestMember){throw 'This legacy test session has no durable guest member. Set up a new private session before enabling observer actions.'}
    if(($role -eq 'host' -and $hostWalk) -or ($role -eq 'client' -and ($spectate -or $control))){Assert-OxrViewerKit $p}
    $r=if ($role -eq 'host'){$p.Roles[0]}else{$p.Roles[1]}
    $si=[Diagnostics.ProcessStartInfo]::new()
    $si.UseShellExecute=$false;$si.FileName=Join-Path $r.Root 'bin/xrEngine.exe';$si.WorkingDirectory=$r.Root
    # The pinned engine's sscanf stops at spaces, including quoted paths.
    # A generated ASCII basename resolves against the game's working directory.
    $si.Arguments='-force_flushlog -unique_logs -fsltx '+$p.File
    $vars=$si.EnvironmentVariables
    foreach($k in @($vars.Keys)){if($k -like 'OXRMP_*'){$vars.Remove($k)}}
    $settings=@{OXRMP_MODE=$role;OXRMP_GAME='cop';OXRMP_ADDRESS='127.0.0.1';OXRMP_PORT=[string]$p.Port;
        OXRMP_MANIFEST=('local-'+$p.Id);OXRMP_SHARED_CAMPAIGN='1';OXRMP_CAMPAIGN_SYNC='1';OXRMP_LOCAL_DROPIN='1';
        OXRMP_LOCAL_DROPIN_DIR=$p.Dir;OXRMP_DIAGNOSTIC_LOG=(Join-Path $r.App ('oxrmp-'+[guid]::NewGuid().ToString('N')+'.log'))}
    if($role -eq 'client' -and ($checkMap -or $spectate -or $control)){$settings.OXRMP_LOCAL_STATIC_MAP='1'}
    if($role -eq 'client' -and $spectate -and !$control){$settings.OXRMP_LOCAL_SPECTATOR='1'}
    if($role -eq 'client' -and $control){$settings.OXRMP_LOCAL_CONTROL_OBSERVER='1'}
    if($role -eq 'client' -and $visualAnimation){$settings.OXRMP_LOCAL_ANIMATION_VIEW='1'}
    if($role -eq 'client' -and $corpsePose){$settings.OXRMP_LOCAL_CORPSE_POSE='1'}
    if($role -eq 'host' -and $hostWalk){$settings.OXRMP_HOST_OBSERVER_WALK='1'}
    if($actions -and $role -eq 'host'){$settings.OXRMP_HOST_OBSERVER_ACTIONS='1'}
    if($actions -and $role -eq 'client'){$settings.OXRMP_OBSERVER_ACTIONS='1'}
    if($privateInventory){$settings.OXRMP_HOST_OBSERVER_ITEMS=$privateInventory}
    foreach($k in $settings.Keys){$vars[$k]=$settings[$k]}
    return $si
}
function Invoke-OxrLocalDropin {
    if (!(Test-OxrWindows)){throw 'The game launcher requires Windows.'}
    if(($StaticMapCheck -or $Spectator -or $ControlObserver) -and $Mode -ne 'client'){throw 'Static check, spectator, and control observer are only available in the private client test.'}
    if($HostObserverWalk -and $Mode -ne 'host'){throw '-HostObserverWalk is for the private host only.'}
    if($ObserverActions -and !(($Mode -eq 'host' -and $HostObserverWalk) -or ($Mode -eq 'client' -and $ControlObserver))){throw '-ObserverActions requires -HostObserverWalk or -ControlObserver.'}
    if($VisualAnimation -and ($Mode -ne 'client' -or !$ControlObserver -or $ObserverActions)){throw '-VisualAnimation requires -Mode client -ControlObserver without -ObserverActions.'}
    if($CorpsePose -and (!$VisualAnimation -or $Mode -ne 'client' -or !$ControlObserver -or $ObserverActions)){throw '-CorpsePose requires -Mode client -ControlObserver -VisualAnimation without -ObserverActions.'}
    if($PrivateInventory -and ($Mode -ne 'host' -or !$HostObserverWalk -or !$ObserverActions)){throw '-PrivateInventory requires -Mode host -HostObserverWalk -ObserverActions.'}
    if(([int]$StaticMapCheck.IsPresent+[int]$Spectator.IsPresent+[int]$ControlObserver.IsPresent) -gt 1){throw 'Choose exactly one explicit client test mode.'}
    if (!$Mode -or !$Session){throw 'Specify -Mode setup|check|host|client and -Session <name>.'}
    $base=Get-OxrPath (Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'OXRMP-Playtests')
    $homeDir=Get-OxrPath (Join-Path $base ('session-'+$Session))
    if($Mode -eq 'setup'){
        if(!$HostRoot -or !$ClientRoot){throw 'Setup requires -HostRoot and -ClientRoot pointing at two test copies.'}
        if(![IO.Directory]::Exists($base)){New-OxrPrivateDir $base}
        Test-OxrPrivateAcl $base
        Initialize-OxrParty $homeDir $HostRoot $ClientRoot $Port $HostSave
    }elseif($HostRoot -or $ClientRoot -or $HostSave -or $script:OXR_PortSpecified){throw 'Roots and port are fixed at setup; use a new session to change them.'}
    Test-OxrPrivateAcl $base
    $p=Read-OxrParty $homeDir
    Write-Host "Session $Session. Host saves: $($p.Roles[0].Saves)"
    Write-Host "Client saves: $($p.Roles[1].Saves). Private transfer: $($p.Dir)"
    if($Mode -in @('setup','check')){return}
    $roleLock=Get-OxrPath (Join-Path $homeDir ($Mode+'.lock'))
    $lock=[IO.File]::Open($roleLock,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    try{
        $si=Get-OxrLaunch $p $Mode $StaticMapCheck.IsPresent $Spectator.IsPresent $ControlObserver.IsPresent $HostObserverWalk.IsPresent $ObserverActions.IsPresent $PrivateInventory $VisualAnimation.IsPresent $CorpsePose.IsPresent
        Write-Host "Launching $Mode at 127.0.0.1:$($p.Port). Diagnostic: $($si.EnvironmentVariables['OXRMP_DIAGNOSTIC_LOG'])"
        $process=[Diagnostics.Process]::Start($si)
        try{$process.WaitForExit();if($process.ExitCode -ne 0){throw "xrEngine exited with code $($process.ExitCode)"}}finally{$process.Dispose()}
    }finally{$lock.Dispose()}
}
$script:OXR_PortSpecified=$PSBoundParameters.ContainsKey('Port')
if($MyInvocation.InvocationName -ne '.'){Invoke-OxrLocalDropin}
