[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('host','client')][string]$Mode,
    [Parameter(Mandatory)][string]$GameRoot,
    [string]$Address='127.0.0.1',
    [ValidatePattern('^[!-~]{1,96}
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $GameRoot).Path
$exe=Join-Path $root 'bin/xrEngine.exe'
if (!(Test-Path $exe) -or !(Test-Path (Join-Path $root 'bin/xrGame.dll')) -or !(Test-Path (Join-Path $root 'fsgame.ltx'))) { throw 'Install the locally built test kit into a separate game copy first.' }
$ip=$null
if (![Net.IPAddress]::TryParse($Address,[ref]$ip) -or $ip.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or $ip.ToString() -ne $Address) { throw 'Use a canonical private IPv4 address.' }
$oct=$ip.GetAddressBytes()
if (!($oct[0] -eq 127 -or $oct[0] -eq 10 -or ($oct[0] -eq 192 -and $oct[1] -eq 168) -or ($oct[0] -eq 172 -and $oct[1] -ge 16 -and $oct[1] -le 31))) { throw 'Private or loopback IPv4 only.' }
# Environment applies to this process and its game child only.
$keys=@('OXRMP_MODE','OXRMP_GAME','OXRMP_ADDRESS','OXRMP_MANIFEST','OXRMP_MODEL_CATALOG')
$old=@{}
foreach ($key in $keys) { $old[$key]=[Environment]::GetEnvironmentVariable($key,'Process') }
try {
    $env:OXRMP_MODE=$Mode
    $env:OXRMP_GAME='cop'
    $env:OXRMP_ADDRESS=$Address
    $env:OXRMP_MANIFEST=$Manifest
    $env:OXRMP_MODEL_CATALOG=$ModelCatalog
    Start-Process -FilePath $exe -WorkingDirectory $root -Wait
} finally {
    foreach ($key in $keys) { [Environment]::SetEnvironmentVariable($key,$old[$key],'Process') }
}
)][string]$Manifest='cop-local-test',
    [string]$ModelCatalog=''
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $GameRoot).Path
$exe=Join-Path $root 'bin/xrEngine.exe'
if (!(Test-Path $exe) -or !(Test-Path (Join-Path $root 'bin/xrGame.dll')) -or !(Test-Path (Join-Path $root 'fsgame.ltx'))) { throw 'Install the locally built test kit into a separate game copy first.' }
$ip=$null
if (![Net.IPAddress]::TryParse($Address,[ref]$ip) -or $ip.AddressFamily -ne [Net.Sockets.AddressFamily]::InterNetwork -or $ip.ToString() -ne $Address) { throw 'Use a canonical private IPv4 address.' }
$oct=$ip.GetAddressBytes()
if (!($oct[0] -eq 127 -or $oct[0] -eq 10 -or ($oct[0] -eq 192 -and $oct[1] -eq 168) -or ($oct[0] -eq 172 -and $oct[1] -ge 16 -and $oct[1] -le 31))) { throw 'Private or loopback IPv4 only.' }
# Environment applies to this process and its game child only.
$keys=@('OXRMP_MODE','OXRMP_GAME','OXRMP_ADDRESS','OXRMP_MANIFEST')
$old=@{}
foreach ($key in $keys) { $old[$key]=[Environment]::GetEnvironmentVariable($key,'Process') }
try {
    $env:OXRMP_MODE=$Mode
    $env:OXRMP_GAME='cop'
    $env:OXRMP_ADDRESS=$Address
    $env:OXRMP_MANIFEST=$Manifest
    Start-Process -FilePath $exe -WorkingDirectory $root -Wait
} finally {
    foreach ($key in $keys) { [Environment]::SetEnvironmentVariable($key,$old[$key],'Process') }
}
