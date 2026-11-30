<#
.EXAMPLE
    ./build-release.ps1
    ./build-release.ps1 -Clean
    ./build-release.ps1 -Target Leadwort
#>
param(
	[switch]$Clean,
	[string]$Target
)

$ErrorActionPreference = 'Stop'

$RepoRoot = $PSScriptRoot
$BuildDir = Join-Path $RepoRoot 'cmake-build-release'
$Cmake = 'C:/Program Files/CMake/bin/cmake.exe'
$Ninja = 'D:/areas/dev/clion/CLion 2026.1.2/bin/ninja/win/x64/ninja.exe'
$Toolchain = Join-Path $RepoRoot 'vcpkg/scripts/buildsystems/vcpkg.cmake'

if ($Clean -and (Test-Path $BuildDir)) {
	Write-Host "==> Cleaning $BuildDir" -ForegroundColor Cyan
	Remove-Item -Recurse -Force $BuildDir
}

if (-not (Test-Path (Join-Path $BuildDir 'CMakeCache.txt'))) {
	Write-Host "==> Configuring (Release)" -ForegroundColor Cyan
	& $Cmake -S $RepoRoot -B $BuildDir -G Ninja `
		"-DCMAKE_MAKE_PROGRAM=$Ninja" `
		"-DCMAKE_BUILD_TYPE=Release" `
		"-DCMAKE_C_COMPILER=C:/mingw64/bin/gcc.exe" `
		"-DCMAKE_CXX_COMPILER=C:/mingw64/bin/g++.exe" `
		"-DCMAKE_TOOLCHAIN_FILE=$Toolchain" `
		"-DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic"
	if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed (exit $LASTEXITCODE)" }
}

Write-Host "==> Compiling (Release)" -ForegroundColor Cyan
$buildArgs = @('--build', $BuildDir, '--config', 'Release')
if ($Target) { $buildArgs += @('--target', $Target) }
& $Cmake @buildArgs
if ($LASTEXITCODE -ne 0) { throw "CMake build failed (exit $LASTEXITCODE)" }

Write-Host "==> Build Release completed: $BuildDir" -ForegroundColor Green
