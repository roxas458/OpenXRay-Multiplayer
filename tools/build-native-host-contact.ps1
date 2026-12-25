# Explicit 12-option matched-source Windows compiler check. Default: no kit or retail launch.
# -StageLocalKit is a separate manual local-only development output.
[CmdletBinding()]
param([switch]$DevelopmentOnly,[ValidateRange(1,4)][int]$Jobs=1,[switch]$StageLocalKit)
$ErrorActionPreference='Stop'
if(!$DevelopmentOnly){throw 'Use -DevelopmentOnly in a fresh disposable source checkout; this is NOT a playable release.'}
if([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT){throw 'Windows MSBuild only; use native_guest_fixture_build.py on Linux.'}
$root=Split-Path $PSScriptRoot -Parent
$engine=Join-Path $root 'engines/openxray16'
$build=Join-Path $root 'build-win-native-host-contact'
$bin=Join-Path $engine 'bin/x64/Release'
$stage=Join-Path $root 'playtest-native-host-contact-local'
if($StageLocalKit -and (Test-Path -LiteralPath $stage)){throw 'Fresh local kit destination required.'}
foreach($dir in @($build,$bin)){if(Test-Path -LiteralPath $dir){throw "Fresh disposable checkout required; refusing existing $dir"}}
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
$flags=@('--prepared-guest-actor','--prepared-guest-game-context','--prepared-guest-physics','--prepared-guest-world','--prepared-guest-body','--native-guest-lifecycle-fixture','--native-guest-runtime-fixture','--persistent-guest-frontend','--native-guest-host-participant-fixture','--native-guest-host-resources-fixture','--native-guest-host-body-fixture','--native-guest-host-contact-fixture')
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
    Invoke-Checked python @('tests/windows_legacy_macro_audit.py')
    Invoke-Checked python @('tools/native_host_resources_fixture_build.py','source-check','--host-body-development','--host-primary-contact-development')
    $archive=Join-Path $build 'lib'
    Invoke-Checked cmake @('-S','.','-B',$build,'-G','Visual Studio 17 2022','-A','x64','-DOXRMP_ENET=ON','-DOXRMP_TESTS=OFF','-DOXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=ON','-DBUILD_SHARED_LIBS=OFF',"-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE=$archive",'-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL')
    Invoke-Checked cmake @('--build',$build,'--config','Release','--target','oxrmp_net','--parallel',"$Jobs")
    Invoke-Checked python (@('tools/patch_openxray.py')+$flags)
    Invoke-Checked python @('tools/native_host_resources_fixture_build.py','source-audit','--host-body-development','--host-primary-contact-development')
    Invoke-Checked python @('tools/patch_windows.py','--matched-native-host-contact-development','--check')
    Invoke-Checked python @('tools/patch_windows.py','--matched-native-host-contact-development')
    Invoke-Checked nuget @('restore','engines/openxray16/src/engine.sln')
    Invoke-Checked $msbuild @('engines/openxray16/src/engine.sln',"/m:$Jobs",'/p:Configuration=Release','/p:Platform=x64')
    $required=@('xrEngine.exe','xrGame.dll','xrCore.dll','xrPhysics.dll','xrRender_R4.dll','xrRender_GL.dll','utils/xrCompress.exe')
    foreach($name in $required){if(!(Test-Path -LiteralPath (Join-Path $bin $name) -PathType Leaf)){throw "Incomplete matched native build: $name"}}
    Write-Host "OXRMP_MATCHED_HOST_CONTACT_WINDOWS_COMPILE_OK source=$source engine=$pin"
    if($StageLocalKit){
        . (Join-Path $PSScriptRoot 'stage-native-host-contact-local.ps1')
        Stage-OxrNativeHostContactLocal $root $engine $bin $stage $source $pin
    }else{Write-Host 'Compile-only. No install, game launch, gameplay Ready, or package.'}
} finally {Pop-Location}
