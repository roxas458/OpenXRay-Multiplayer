[CmdletBinding()]
param([Parameter(Mandatory)][string]$HostLog,[Parameter(Mandatory)][string]$ClientLog,[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }
$lines=@('OXRMP 0.13.0 playtest diagnostic summary','Review for private information before sharing. Only matching OXRMP markers are included.')
foreach ($role in @('host','client')) {
    $path=if ($role -eq 'host') { $HostLog } else { $ClientLog }
    $lines+="--- $role ---"
    $match=Select-String -LiteralPath $path -Pattern 'OXRMP:|OXRMP remote'
    if (!$match) { $lines+='No OXRMP markers found.'; continue }
    foreach ($entry in $match) {
        # Strip the prefix before the project marker (can contain timestamps/local paths).
        $line=$entry.Line -replace '^.*?(?=OXRMP:|OXRMP remote)',''
        $lines+=$line
    }
}
$lines | Set-Content -LiteralPath $Output -Encoding utf8
Write-Host "Review the diagnostic summary: $Output"
