[CmdletBinding()]
param([Parameter(Mandatory)][string]$HostLog,[Parameter(Mandatory)][string]$ClientLog,[Parameter(Mandatory)][string]$Output)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }
# Only native project messages, never arbitrary game lines. Include the newer
# exact owner/PM/trajectory and local extraction diagnostics as well as OV logs.
$marker='(?<![A-Za-z0-9_])OXRMP(?:\:| remote\b| fixture\:| managed PM\:| managed avatar\:| surge export\:)'
$lines=@('OXRMP 0.15.0 playtest diagnostic summary','Review for private information before sharing. Only matching OXRMP markers are included.')
foreach ($role in @('host','client')) {
    $path=if ($role -eq 'host') { $HostLog } else { $ClientLog }
    $lines+="--- $role ---"
    $match=Select-String -LiteralPath $path -Pattern $marker -CaseSensitive
    if (!$match) { $lines+='No OXRMP markers found.'; continue }
    foreach ($entry in $match) {
        # Strip local timestamps/path prefix; the export directory itself is private.
        $found=[regex]::Match($entry.Line,$marker)
        if (!$found.Success) { continue }
        $line=$entry.Line.Substring($found.Index)
        $line=$line -replace '^OXRMP surge export: two exact mounted resources saved locally in .+$','OXRMP surge export: two exact mounted resources saved locally (path omitted)'
        $lines+=$line
    }
}
$lines | Set-Content -LiteralPath $Output -Encoding utf8
Write-Host "Review the diagnostic summary: $Output"
