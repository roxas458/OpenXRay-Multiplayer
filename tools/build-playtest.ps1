[CmdletBinding()]
param([ValidateRange(1,8)][int]$Jobs=2)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
function Invoke-Checked {
    param([string]$Program,[string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
foreach ($cmd in @('git','cmake','python','nuget')) {
    if (!(Get-Command $cmd -ErrorAction SilentlyContinue)) { throw "Required tool missing from PATH: $cmd" }
}
$vswhere=Join-Path ([Environment]::GetEnvironmentVariable('ProgramFiles(x86)')) 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path $vswhere)) { throw 'Install Visual Studio 2022 with Desktop development with C++.' }
$msbuild=& $vswhere -version '[17.0,18.0)' -latest -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio 2022 MSBuild and x64 C++ tools not found.' }
Push-Location $root
try {
    Invoke-Checked git @('submodule','update','--init','engines/openxray16','third_party/enet')
    Invoke-Checked git @('-C','engines/openxray16','submodule','update','--init','--recursive')
    $dirty=& git -C engines/openxray16 status --porcelain
    if ($LASTEXITCODE -ne 0 -or $dirty) { throw 'Engine checkout is not clean. Use a fresh project clone; no local changes will be overwritten.' }
    Invoke-Checked python @('tools/patch_openxray.py','--check')
    Invoke-Checked python @('tools/patch_windows.py','--check')
    $archive=Join-Path $root 'build-win/lib'
    Invoke-Checked cmake @('-S','.','-B','build-win','-G','Visual Studio 17 2022','-A','x64','-DOXRMP_ENET=ON','-DOXRMP_TESTS=OFF','-DOXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=OFF','-DBUILD_SHARED_LIBS=OFF',"-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE=$archive",'-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL')
    Invoke-Checked cmake @('--build','build-win','--config','Release','--target','oxrmp_net','--parallel',"$Jobs")
    Invoke-Checked python @('tools/patch_openxray.py')
    Invoke-Checked python @('tools/patch_windows.py')
    Invoke-Checked nuget @('restore','engines/openxray16/src/engine.sln')
    Invoke-Checked $msbuild @('engines/openxray16/src/engine.sln',"/m:$Jobs",'/p:Configuration=Release','/p:Platform=x64')
    & (Join-Path $PSScriptRoot 'prepare-playtest.ps1')
} finally { Pop-Location }
