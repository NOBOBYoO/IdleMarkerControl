[CmdletBinding()]
param(
    [string]$VcpkgRoot = $(if ($env:VCPKG_ROOT) { $env:VCPKG_ROOT } else { "$env:USERPROFILE/vcpkg" }),
    [string]$Generator = 'Visual Studio 18 2026',
    [string[]]$GamePath = @(),
    [string[]]$CMakeArgs = @(),
    [switch]$Clean
)
$ErrorActionPreference = 'Stop'

if ($GamePath -and (Get-Process Fallout4 -ErrorAction SilentlyContinue)) { throw 'Close Fallout 4 before installing.' }
$toolchain = "$VcpkgRoot/scripts/buildsystems/vcpkg.cmake"
if (!(Test-Path -LiteralPath $toolchain)) { throw "vcpkg was not found in $VcpkgRoot. Set VCPKG_ROOT or use -VcpkgRoot." }

Push-Location $PSScriptRoot
try {
    $triplet = 'x64-windows-static-md-release'
    cmake -S . -B build -G $Generator -A x64 "-DCMAKE_TOOLCHAIN_FILE=$toolchain" "-DVCPKG_TARGET_TRIPLET=$triplet" "-DVCPKG_HOST_TRIPLET=$triplet" @CMakeArgs
    if ($LASTEXITCODE) { throw 'The configuration failed.' }
    $options = @('--config', 'RelWithDebInfo', '--target', 'IdleMarkerControl', '--parallel')
    if ($Clean) { $options += '--clean-first' }
    cmake --build build @options
    if ($LASTEXITCODE) { throw 'The build failed.' }

    $data = 'build/package/Data'
    if (Test-Path $data) { Remove-Item $data -Recurse }
    $plugins = "$data/F4SE/Plugins"
    $interface = "$plugins/IdleMarkerControl"
    New-Item -ItemType Directory -Force "$interface/ui", "$interface/licenses", "$data/Meshes/IdleMarkerControl" | Out-Null
    Copy-Item build/RelWithDebInfo/IdleMarkerControl.dll, IdleMarkerControl.ini $plugins
    Copy-Item rml/ui/* "$interface/ui"
    Copy-Item CHANGELOG.md "$interface/ui/Changelog.md"
    Copy-Item build/licenses/*.txt "$interface/licenses"
    $exceptions = (Get-Content -Raw EXCEPTIONS.md -Encoding UTF8) -replace '(?m)^#+ ', '' -replace '\*\*|`', ''
    $license = $exceptions + "`n" + (Get-Content -Raw LICENSE -Encoding UTF8)
    [IO.File]::WriteAllText("$PSScriptRoot/$interface/licenses/IdleMarkerControl.txt", $license)
    Copy-Item meshes/IdleMarkerControl/*.nif "$data/Meshes/IdleMarkerControl"
    $files = Get-ChildItem $data -Recurse -File
    Write-Output "Built $($files.Count) files in $data"

    $root = (Resolve-Path $data).Path.Length + 1
    foreach ($game in $GamePath) {
        if (!(Test-Path -LiteralPath "$game/Fallout4.exe")) { throw "Fallout 4 was not found in $game" }
        foreach ($file in $files) {
            $target = Join-Path "$game/Data" $file.FullName.Substring($root)
            if ($file.Name -eq 'IdleMarkerControl.ini' -and (Test-Path -LiteralPath $target)) { continue }
            New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
            Copy-Item -LiteralPath $file.FullName $target
            if ((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash) { throw "Not copied correctly: $target" }
        }
        Write-Output "Installed in $game"
    }
} finally {
    Pop-Location
}
