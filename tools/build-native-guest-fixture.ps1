# Explicit local development-only native guest preparation build. Never use
# normal OXRMP overlay packaging or install any files into a retail game.
[CmdletBinding()]
param([switch]$DevelopmentOnly,[ValidateRange(1,4)][int]$Jobs=1)
$ErrorActionPreference='Stop'
if(!$DevelopmentOnly){throw 'Use -DevelopmentOnly in a fresh disposable source checkout; this is NOT a playable release.'}
if([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT){throw 'Windows MSBuild only; use native_guest_fixture_build.py on Linux.'}
$root=Split-Path $PSScriptRoot -Parent
$engine=Join-Path $root 'engines/openxray16'
$build=Join-Path $root 'build-win-native-guest-fixture'
$stage=Join-Path $root 'playtest-native-guest-fixture'
$bin=Join-Path $engine 'bin/x64/Release'
foreach($dir in @($build,$stage,$bin)){if(Test-Path -LiteralPath $dir){throw "Fresh disposable checkout required; refusing existing $dir"}}
function Invoke-Checked {
    param([string]$Program,[string[]]$Arguments)
    & $Program @Arguments
    if($LASTEXITCODE -ne 0){throw "$Program failed ($LASTEXITCODE)"}
}
foreach($cmd in @('git','cmake','python','nuget')){if(!(Get-Command $cmd -ErrorAction SilentlyContinue)){throw "Required tool missing from PATH: $cmd"}}
$vswhere=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio\Installer\vswhere.exe'
if(!(Test-Path $vswhere)){throw 'Install Visual Studio 2022 Desktop C++.'}
$msbuild=& $vswhere -version '[17.0,18.0)' -latest -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if(!$msbuild){throw 'Visual Studio 2022 MSBuild not found.'}
$flags=@('--prepared-guest-actor','--prepared-guest-game-context','--prepared-guest-physics','--prepared-guest-world','--prepared-guest-body','--native-guest-lifecycle-fixture','--native-guest-runtime-fixture')
$defines=@('OXRMP_PREPARED_GUEST_ACTOR=1','OXRMP_PREPARED_GUEST_GAME_CONTEXT=1','OXRMP_PREPARED_GUEST_PHYSICS=1','OXRMP_PREPARED_GUEST_WORLD=1','OXRMP_PREPARED_GUEST_BODY=1','OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1','OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1')
$physicsDefines=@('OXRMP_PREPARED_GUEST_BODY=1')
$pin='e973013044fd9afcfa4eb214a811988d14b71a0d'
Push-Location $root
try {
    Invoke-Checked git @('submodule','update','--init','engines/openxray16','third_party/enet')
    Invoke-Checked git @('-C','engines/openxray16','submodule','update','--init','--recursive')
    if((& git -C $engine rev-parse HEAD).Trim() -ne $pin -or $LASTEXITCODE -ne 0){throw 'Engine pin mismatch.'}
    if((& git -C $engine status --porcelain) -or $LASTEXITCODE -ne 0){throw 'Engine checkout is not clean. Use a fresh clone.'}
    if((& git -C $root status --porcelain --untracked-files=no) -or $LASTEXITCODE -ne 0){throw 'Tracked OXRMP source must match the exact commit before patching.'}
    $source=(& git -C $root rev-parse HEAD).Trim()
    if($LASTEXITCODE -ne 0 -or $source -cnotmatch '^[0-9a-f]{40}$'){throw 'Missing exact OXRMP source revision.'}
    Invoke-Checked python (@('tools/patch_openxray.py','--check')+$flags)
    $archive=Join-Path $build 'lib'
    Invoke-Checked cmake @('-S','.','-B',$build,'-G','Visual Studio 17 2022','-A','x64','-DOXRMP_ENET=ON','-DOXRMP_TESTS=OFF','-DOXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=ON','-DBUILD_SHARED_LIBS=OFF',"-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE=$archive",'-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL')
    Invoke-Checked cmake @('--build',$build,'--config','Release','--target','oxrmp_net','--parallel',"$Jobs")
    Invoke-Checked python (@('tools/patch_openxray.py')+$flags)
    Invoke-Checked python @('tools/native_guest_fixture_build.py','source-audit')
    Invoke-Checked python @('tools/patch_windows.py','--matched-native-guest-fixture','--check')
    Invoke-Checked python @('tools/patch_windows.py','--matched-native-guest-fixture')
    Invoke-Checked nuget @('restore','engines/openxray16/src/engine.sln')
    Invoke-Checked $msbuild @('engines/openxray16/src/engine.sln',"/m:$Jobs",'/p:Configuration=Release','/p:Platform=x64')
    $required=@('xrEngine.exe','xrGame.dll','xrCore.dll','xrPhysics.dll','xrRender_R4.dll','xrRender_GL.dll','utils/xrCompress.exe')
    foreach($name in $required){if(!(Test-Path -LiteralPath (Join-Path $bin $name) -PathType Leaf)){throw "Incomplete matched native build: $name"}}
    # Local-only directory, never regular prepare-playtest/stage-overlay, no ZIP.
    New-Item -ItemType Directory -Path $stage,(Join-Path $stage 'bin'),(Join-Path $stage 'patches') | Out-Null
    Get-ChildItem -LiteralPath $bin -File | Where-Object Extension -in @('.dll','.exe') | Copy-Item -Destination (Join-Path $stage 'bin')
    Copy-Item (Join-Path $engine 'res/fsgame.ltx') $stage
    foreach($name in @('start-native-guest-fixture.ps1','start-local-dropin.ps1','local-dropin-fsgame.ltx')){Copy-Item (Join-Path $PSScriptRoot $name) $stage}
    Copy-Item (Join-Path $root 'docs/native-guest-matched-build-ru.md') $stage
    Copy-Item (Join-Path $root 'LICENSE') (Join-Path $stage 'OXRMP-LICENSE.txt')
    Copy-Item (Join-Path $engine 'License.txt') (Join-Path $stage 'OpenXRay-License.txt')
    Copy-Item (Join-Path $root 'third_party/enet/LICENSE') (Join-Path $stage 'ENet-LICENSE.txt')
    foreach($name in @('THIRD_PARTY_NOTICES.md','LICENSE_SCOPE.md')){Copy-Item (Join-Path $root $name) $stage}
    $res=Join-Path $engine 'res';$tempPatch=Join-Path $res ('oxrmp-native-fixture-'+[guid]::NewGuid().ToString('N')+'.db')
    $oldPath=$env:PATH
    Push-Location $res
    try {
        $env:PATH="$bin;$oldPath"
        Invoke-Checked (Join-Path $bin 'utils/xrCompress.exe') @('gamedata','-ltx','openxray_plus.ltx','-filename',[IO.Path]::GetFileName($tempPatch))
        if(!(Test-Path -LiteralPath $tempPatch -PathType Leaf)){throw 'Upstream compatibility patch compression failed.'}
        Move-Item -LiteralPath $tempPatch -Destination (Join-Path $stage 'patches/xpatch_openxray_plus.db')
    } finally { $env:PATH=$oldPath;Pop-Location;if(Test-Path -LiteralPath $tempPatch){Remove-Item -LiteralPath $tempPatch} }
    # The marker is written only after the actual build + source audit and
    # every staged binary/patch succeeds. It is local provenance, not a
    # signature/Ready token or authorization to install retail files.
    $files=@(Get-ChildItem -LiteralPath (Join-Path $stage 'bin') -File | Sort-Object Name | ForEach-Object {
        @{Path=('bin/'+$_.Name);Sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()}
    })
    $files+=@{Path='patches/xpatch_openxray_plus.db';Sha256=(Get-FileHash -LiteralPath (Join-Path $stage 'patches/xpatch_openxray_plus.db') -Algorithm SHA256).Hash.ToLowerInvariant()}
    $marker=@{Format=2;Mode='matched-native-preparation-only';Source=$source;Engine=$pin;Configuration='Release|x64';Defines=$defines;PhysicsDefines=$physicsDefines;Files=$files}
    $marker | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $stage 'NATIVE-GUEST-FIXTURE.json') -Encoding UTF8
    Write-Host "Matched local development kit only: $stage"
    Write-Host 'No game started, no gameplay Ready, no normal overlay/ZIP. Do not copy to an original game installation.'
} finally {Pop-Location}
