[CmdletBinding(DefaultParameterSetName='Group')]
param(
    [Parameter(Mandatory,ParameterSetName='Group')][string]$HostLog,
    [Parameter(Mandatory,ParameterSetName='Group')][string]$ClientLog,
    [Parameter(ParameterSetName='Group')][string]$Client2Log,
    [Parameter(ParameterSetName='Group')][string]$Client3Log,
    [Parameter(Mandatory,ParameterSetName='Single')][ValidateSet('host','guest-1','guest-2','guest-3')][string]$Role,
    [Parameter(Mandatory,ParameterSetName='Single')][string]$Log,
    [Parameter(Mandatory)][string]$Output
)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }
# Only native project messages, never arbitrary game lines. Include the newer
# exact owner/PM/trajectory and local extraction diagnostics as well as OV logs.
$marker='(?<![A-Za-z0-9_])OXRMP(?:\:| remote\b| fixture\:| managed PM\:| managed avatar\:| surge export\:)'
$logs=[ordered]@{}
if ($PSCmdlet.ParameterSetName -eq 'Single') { $logs[$Role.ToLowerInvariant()]=$Log }
else {
    $logs['host']=$HostLog
    $logs['guest-1']=$ClientLog
    if ($Client2Log) { $logs['guest-2']=$Client2Log }
    if ($Client3Log) { $logs['guest-3']=$Client3Log }
}
$lines=[System.Collections.Generic.List[string]]::new()
$lines.Add('OXRMP 0.15.0 playtest diagnostic summary')
$lines.Add('Review for private information before sharing. Only matching OXRMP markers are included.')
foreach ($role in $logs.Keys) {
    $path=$logs[$role]
    $lines.Add("--- $role ---")
    $match=Select-String -LiteralPath $path -Pattern $marker -CaseSensitive
    if (!$match) { $lines.Add('No OXRMP markers found.'); continue }
    foreach ($entry in $match) {
        # Strip local timestamps/path prefix; the export directory itself is private.
        $found=[regex]::Match($entry.Line,$marker)
        if (!$found.Success) { continue }
        $line=$entry.Line.Substring($found.Index)
        $line=$line -replace '^OXRMP surge export: two exact mounted resources saved locally in .+$','OXRMP surge export: two exact mounted resources saved locally (path omitted)'
        # The join credential is exactly 96 lowercase hex characters; redact
        # any matching value even if a diagnostic accidentally includes it.
        $line=$line -replace '(?<![0-9a-f])[0-9a-f]{96}(?![0-9a-f])','(invitation omitted)'
        $lines.Add($line)
    }
}
# CreateNew is atomic even if another diagnostic process races this one.
$outPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$stream=[IO.File]::Open($outPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try {
    $writer=[IO.StreamWriter]::new($stream,[Text.UTF8Encoding]::new($false))
    try { foreach ($line in $lines) { $writer.WriteLine($line) } }
    finally { $writer.Dispose() }
} finally { $stream.Dispose() }
Write-Host "Review the diagnostic summary: $Output"
