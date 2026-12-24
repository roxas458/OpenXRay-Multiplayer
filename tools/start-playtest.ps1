[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('host','client')][string]$Mode,
    [Parameter(Mandatory)][string]$GameRoot,
    [string]$Address='127.0.0.1',
    [ValidateRange(1,65535)][int]$Port=29860,
    [ValidatePattern('^[!-~]{1,96}$')][string]$Manifest='cop-local-test',
    [string]$ModelCatalog='',
    [switch]$CampaignSync,
    [switch]$SharedCampaign,
    [switch]$HostResidents,
    [switch]$HostResidentWalk,
    [switch]$ResidentControl,
    [switch]$NativeObjects,
    [switch]$NativeMovement,
    [switch]$NativeSpatial,
    [string]$WorldCatalog='',
    [switch]$DiscoverWorldObjects,
    [switch]$NativeInventory,
    [switch]$ApplyWorldState,
    [ValidatePattern('^[a-zA-Z0-9_.-]{1,128}$')][string]$SpawnTestSection
)
$ErrorActionPreference='Stop'
if (($HostResidents -or $HostResidentWalk) -and ($Mode -ne 'host' -or !$SharedCampaign -or $Address -ne '127.0.0.1')) { throw 'Private companion residents require a loopback Shared Campaign host.' }
if ($ResidentControl -and ($Mode -ne 'client' -or !$SharedCampaign -or $Address -ne '127.0.0.1')) { throw 'Private companion input requires a loopback Shared Campaign client.' }
if ($ApplyWorldState -and ($Mode -ne 'client' -or !$WorldCatalog)) { throw 'World state application requires client mode, an explicit world catalog and a disposable save.' }
if ($SpawnTestSection -and ($Mode -ne 'host' -or !$NativeInventory)) { throw 'Test item spawning requires host mode and -NativeInventory. Use a disposable save.' }
if ($Manifest.StartsWith('party16:') -or ($SharedCampaign -and $Manifest -notmatch '^[A-Za-z0-9._-]{1,54}$')) { throw 'Choose a short profile name. The engine adds the world IDs.' }
$root=(Resolve-Path -LiteralPath $GameRoot).Path
$exe=Join-Path $root 'bin/xrEngine.exe'
if (!(Test-Path $exe) -or !(Test-Path (Join-Path $root 'bin/xrGame.dll')) -or !(Test-Path (Join-Path $root 'fsgame.ltx'))) { throw 'Install the locally built test kit into a separate game copy first.' }
$ip=$null
if (![Net.IPAddress]::TryParse($Address,[ref]$ip) -or $ip.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or $ip.ToString() -ne $Address) { throw 'Use a canonical private IPv4 address.' }
$oct=$ip.GetAddressBytes()
if (!($oct[0] -eq 127 -or $oct[0] -eq 10 -or ($oct[0] -eq 192 -and $oct[1] -eq 168) -or ($oct[0] -eq 172 -and $oct[1] -ge 16 -and $oct[1] -le 31))) { throw 'Private or loopback IPv4 only.' }
$keys=@('OXRMP_HOST_RESIDENTS','OXRMP_HOST_RESIDENT_WALK','OXRMP_RESIDENT_CONTROL','OXRMP_MODE','OXRMP_GAME','OXRMP_ADDRESS','OXRMP_MANIFEST','OXRMP_MODEL_CATALOG','OXRMP_NATIVE_OBJECTS','OXRMP_NATIVE_MOVEMENT','OXRMP_NATIVE_SPATIAL','OXRMP_WORLD_CATALOG','OXRMP_WORLD_DISCOVERY','OXRMP_NATIVE_INVENTORY','OXRMP_SPAWN_TEST_SECTION','OXRMP_APPLY_WORLD','OXRMP_DIAGNOSTIC_LOG','OXRMP_PORT','OXRMP_CAMPAIGN_SYNC','OXRMP_SHARED_CAMPAIGN','OXRMP_LOCAL_DROPIN','OXRMP_LOCAL_DROPIN_DIR')
$old=@{}
foreach ($key in $keys) { $old[$key]=[Environment]::GetEnvironmentVariable($key,'Process') }
try {
    # Local package exchange requires a pair of disposable profiles from the dedicated launcher.
    [Environment]::SetEnvironmentVariable('OXRMP_LOCAL_DROPIN',$null,'Process')
    [Environment]::SetEnvironmentVariable('OXRMP_LOCAL_DROPIN_DIR',$null,'Process')
    $env:OXRMP_HOST_RESIDENTS=if ($HostResidents -or $HostResidentWalk) {'1'} else {'0'}
    $env:OXRMP_HOST_RESIDENT_WALK=if ($HostResidentWalk) {'1'} else {'0'}
    $env:OXRMP_RESIDENT_CONTROL=if ($ResidentControl) {'1'} else {'0'}
    $env:OXRMP_MODE=$Mode
    $env:OXRMP_GAME='cop'
    $env:OXRMP_ADDRESS=$Address
    $env:OXRMP_PORT=[string]$Port
    $env:OXRMP_MANIFEST=$Manifest
    $env:OXRMP_SHARED_CAMPAIGN=if ($SharedCampaign) {'1'} else {'0'}
    $env:OXRMP_MODEL_CATALOG=$ModelCatalog
    $env:OXRMP_CAMPAIGN_SYNC=if ($CampaignSync) {'1'} else {'0'}
    $env:OXRMP_NATIVE_OBJECTS=if ($NativeObjects -or $NativeMovement -or $NativeSpatial) {'1'} else {'0'}
    $env:OXRMP_NATIVE_MOVEMENT=if ($NativeMovement) {'1'} else {'0'}
    $env:OXRMP_NATIVE_SPATIAL=if ($NativeSpatial) {'1'} else {'0'}
    $env:OXRMP_WORLD_CATALOG=$WorldCatalog
    $env:OXRMP_WORLD_DISCOVERY=if ($DiscoverWorldObjects) {'1'} else {'0'}
    $env:OXRMP_NATIVE_INVENTORY=if ($NativeInventory) {'1'} else {'0'}
    $env:OXRMP_SPAWN_TEST_SECTION=$SpawnTestSection
    $env:OXRMP_APPLY_WORLD=if ($ApplyWorldState) {'1'} else {'0'}
    $diagDir=Join-Path $root 'oxrmp-diagnostics'
    New-Item -ItemType Directory -Path $diagDir -Force | Out-Null
    $env:OXRMP_DIAGNOSTIC_LOG=Join-Path $diagDir ("$Mode-"+(Get-Date -Format 'yyyyMMdd-HHmmss')+"-"+[guid]::NewGuid().ToString('N')+'.log')
    "OXRMP: launcher role=$Mode address=$Address port=$Port" | Set-Content -LiteralPath $env:OXRMP_DIAGNOSTIC_LOG -Encoding ascii
    Write-Host "OXRMP diagnostic log: $env:OXRMP_DIAGNOSTIC_LOG"
    Start-Process -FilePath $exe -ArgumentList '-force_flushlog','-unique_logs' -WorkingDirectory $root -Wait
} finally {
    foreach ($key in $keys) { [Environment]::SetEnvironmentVariable($key,$old[$key],'Process') }
}
