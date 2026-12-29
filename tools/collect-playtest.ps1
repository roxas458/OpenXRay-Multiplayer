[CmdletBinding(DefaultParameterSetName='Group')]
param(
    [Parameter(Mandatory,ParameterSetName='Group')][string]$HostLog,
    [Parameter(Mandatory,ParameterSetName='Group')][string]$ClientLog,
    [Parameter(ParameterSetName='Group')][string]$Client2Log,
    [Parameter(ParameterSetName='Group')][string]$Client3Log,
    [Parameter(Mandatory,ParameterSetName='Single')][ValidateSet('host','guest-1','guest-2','guest-3')][string]$Role,
    [Parameter(Mandatory,ParameterSetName='Single')][string]$Log,
    [Parameter(Mandatory)][string]$Output,
    [Parameter()][string]$GameRoot
)
$ErrorActionPreference='Stop'
if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }
# Only native project messages, never arbitrary game lines. Include the newer
# exact owner/PM/trajectory and local extraction diagnostics as well as OV logs.
$marker='(?<![A-Za-z0-9_])OXRMP(?:\:| remote\b| fixture\:| managed PM\:| managed avatar\:| surge export\:)'
$rendererMarker='^Selected renderer: (renderer_r1|renderer_r2a|renderer_r2|renderer_r2\.5|renderer_r3|renderer_r4|renderer_rgl)$'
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
$lines.Add('Review before sharing. Only OXRMP markers and exact allowlisted stock renderer modes are included.')
# The manifest belongs to the matched local kit. When the tester explicitly
# supplies the install folder, compare only its staged binaries/patch to that
# manifest. A stale copy can otherwise produce misleading multiplayer logs.
# Never include the local path or actual file hash in the exported summary.
if (!$GameRoot) { $lines.Add('Local install verification skipped (no GameRoot supplied).') }
else {
    $markerPath=Join-Path $PSScriptRoot 'NATIVE-HOST-CONTACT.json'
    $manifestItem=Get-Item -LiteralPath $markerPath
    if ($manifestItem.PSIsContainer -or ($manifestItem.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $manifestItem.Length -gt 131072) {
        throw 'Expected the original matched-kit manifest beside this script.'
    }
    $m=Get-Content -LiteralPath $markerPath -Raw | ConvertFrom-Json
    if ($m.Format -ne 1 -or $m.Mode -cne 'matched-native-host-contact-local' -or
        $m.Configuration -cne 'Release|x64' -or [string]$m.Source -cnotmatch '^[0-9a-f]{40}$' -or
        $m.Engine -cne 'e973013044fd9afcfa4eb214a811988d14b71a0d' -or @($m.Files).Count -gt 128) {
        throw 'Invalid matched-kit manifest.'
    }
    $seen=@{}
    foreach ($entry in $m.Files) {
        $rel=[string]$entry.Path
        if (($rel -cnotmatch '^bin/[A-Za-z0-9_.-]+\.(dll|exe)$' -and $rel -cne 'patches/xpatch_openxray_plus.db') -or
            $seen.ContainsKey($rel) -or [string]$entry.Sha256 -cnotmatch '^[0-9a-f]{64}$') {
            throw 'Unexpected matched-kit manifest entry.'
        }
        $seen[$rel]=[string]$entry.Sha256
    }
    foreach ($required in @('bin/xrEngine.exe','bin/xrGame.dll','bin/xrCore.dll','bin/xrPhysics.dll','bin/xrRender_R4.dll','bin/xrRender_GL.dll','patches/xpatch_openxray_plus.db')) {
        if (!$seen.ContainsKey($required)) { throw 'Required matched-kit manifest entries missing.' }
    }
    $game=Get-Item -LiteralPath $GameRoot
    if (!$game.PSIsContainer -or ($game.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw 'GameRoot must be the actual local game installation directory.'
    }
    $lines.Add("Local matched-kit revision: $($m.Source)")
    $hasEpoch=$m.PSObject.Properties.Name -contains 'NativeEpoch'
    $hasWire=$m.PSObject.Properties.Name -contains 'WireVersion'
    if($hasEpoch -or $hasWire){
        if(!$hasEpoch -or !$hasWire -or [string]$m.NativeEpoch -cnotmatch '^[A-Z0-9]{4}$' -or
           [string]$m.WireVersion -cnotmatch '^[1-9][0-9]{0,2}$' -or [int]$m.WireVersion -gt 255){throw 'Invalid native kit protocol metadata.'}
        $lines.Add("Local matched-kit native epoch: $($m.NativeEpoch)")
        $lines.Add("Local matched-kit wire version: $($m.WireVersion)")
    } else { $lines.Add('Local matched-kit legacy kit: protocol metadata not attested') }

    $allMatched=$true
    $configAttested=$false
    # Old manifests cannot establish that the exact mount configuration was installed.
    if ($m.PSObject.Properties.Name -contains 'FsgameSha256') {
        if ([string]$m.FsgameSha256 -cnotmatch '^[0-9a-f]{64}$') { throw 'Invalid filesystem configuration digest.' }
        $seen['fsgame.ltx']=[string]$m.FsgameSha256
        $configAttested=$true
    } else { $lines.Add('Local install file status: legacy kit: fsgame.ltx not attested') }
    foreach ($rel in ($seen.Keys | Sort-Object)) {
        if ($rel -ceq 'fsgame.ltx') { $folder=$game.FullName }
        else { $folder=Join-Path $game.FullName ($rel.Split('/')[0]) }
        $file=Join-Path $game.FullName $rel
        $status='missing'
        if (Test-Path -LiteralPath $folder) {
            $dir=Get-Item -LiteralPath $folder
            if (!$dir.PSIsContainer -or ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)) { $status='unsupported path' }
            elseif (Test-Path -LiteralPath $file) {
                try {
                    $item=Get-Item -LiteralPath $file
                    if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { $status='unsupported path' }
                    elseif ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -ceq $seen[$rel]) { $status='matched' }
                    else { $status='mismatch' }
                } catch { $status='unreadable' }
            }
        }
        if ($status -cne 'matched') { $allMatched=$false }
        $lines.Add("Local install file status: $rel = $status")
    }
    if ($allMatched -and $configAttested) { $lines.Add('Local install verification result: all staged files match (not a runtime proof).') }
    elseif ($allMatched) { $lines.Add('Local install verification result: staged binaries and patch match; legacy mount configuration unverified.') }
    else { $lines.Add('Local install verification result: incomplete or mixed kit; replace mismatched files before interpreting gameplay logs.') }
}

foreach ($role in $logs.Keys) {
    $path=$logs[$role]
    $lines.Add("--- $role ---")
    # Stock title-screen renderer evidence remains useful even when there
    # are no native OXRMP markers. Export only the fixed allowlisted token.
    $rendererRows=@(Select-String -LiteralPath $path -Pattern $rendererMarker -CaseSensitive)
    if($rendererRows.Count){
        $mode=[regex]::Match($rendererRows[-1].Line,$rendererMarker).Groups[1].Value
        $lines.Add("Stock renderer mode: $mode")
    }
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
