[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string] $OutputDir
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repo = (git -C $PSScriptRoot rev-parse --show-toplevel)
if ($LASTEXITCODE -ne 0) { throw 'This script requires the original Git checkout.' }
Set-Location -LiteralPath $repo
$revision = (git rev-parse --verify HEAD)
if ($LASTEXITCODE -ne 0) { throw 'Cannot read source revision.' }
if ($env:EXPECTED_REVISION -and $revision -ne $env:EXPECTED_REVISION) {
    throw 'Unexpected checkout revision.'
}
& python 'ci/pvz-dual/verify-source.py'
if ($LASTEXITCODE -ne 0) { throw 'Source does not match the reviewed upstream content.' }
$reviewed = (Get-Content -LiteralPath 'ci/pvz-dual/upstream-tree.sha256' -Raw).Trim()

# Discover an already-installed VS 2022 with the genuine Windows x86 tools.
$vswhere = Join-Path "${env:ProgramFiles(x86)}" 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
    throw 'Visual Studio Installer vswhere.exe is required; use the windows-2022 runner.'
}
$msbuild = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if ($LASTEXITCODE -ne 0 -or -not $msbuild -or -not (Test-Path -LiteralPath $msbuild -PathType Leaf)) {
    throw 'VS 2022 MSBuild and the v143 x86/x64 C++ toolset are required.'
}

# Upstream README's exact Debug/x86 build. The solution maps x86 to Win32.
# Do not change the solution/project, inject platform flags or apply Linux patches here.
& $msbuild 'PlantsVsZombies.sln' '/p:Configuration=Debug' '/p:Platform=x86'
if ($LASTEXITCODE -ne 0) { throw "Original MSBuild failed with exit code $LASTEXITCODE." }
$exe = Join-Path $repo 'SexyAppFramework\DebugVS2005\LawnProject.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Original build output not found: $exe" }
$stream = [System.IO.File]::OpenRead($exe)
$pe = [System.IO.BinaryReader]::new($stream)
try {
    if ($stream.Length -lt 64 -or $pe.ReadUInt16() -ne 0x5A4D) { throw 'Output is not a Windows MZ executable.' }
    $stream.Position = 0x3C
    $offset = [long] $pe.ReadUInt32()
    if ($offset -lt 64 -or $offset -gt ($stream.Length - 6)) { throw 'Invalid PE header offset.' }
    $stream.Position = $offset
    if ($pe.ReadUInt32() -ne 0x00004550 -or $pe.ReadUInt16() -ne 0x014C) {
        throw 'Output is not the expected Windows x86 PE executable.'
    }
}
finally { $pe.Dispose() }

$null = New-Item -ItemType Directory -Path $OutputDir -Force
$OutputDir = (Resolve-Path -LiteralPath $OutputDir).Path
$zip = Join-Path $OutputDir "pvz-windows-x86-$revision.zip"
if (Test-Path -LiteralPath $zip) { throw "Archive already exists: $zip" }
$scratchParent = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { [System.IO.Path]::GetTempPath() }
$stage = Join-Path $scratchParent ("pvz-windows-package-" + [Guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $stage
$copy = Join-Path $stage 'LawnProject.exe'
Copy-Item -LiteralPath $exe -Destination $copy
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash
if ((Get-FileHash -Algorithm SHA256 -LiteralPath $copy).Hash -ne $hash) { throw 'Original binary changed in staging.' }
Copy-Item -LiteralPath 'LICENSE.txt' -Destination $stage
Copy-Item -LiteralPath 'ci/pvz-dual/windows/README-WINDOWS.txt' -Destination $stage
$notice = Get-Content -LiteralPath 'SexyAppFramework/MTRand.cpp' -TotalCount 36
$notice | Set-Content -LiteralPath (Join-Path $stage 'MTRand-NOTICE.txt') -Encoding utf8
$tree = (git rev-parse "$revision^{tree}")
if ($LASTEXITCODE -ne 0) { throw 'Cannot read source tree identity.' }
@(
    "source_commit=$revision"
    "source_tree=$tree"
    "reviewed_source_sha256=$reviewed"
    "platform=windows-x86"
    "build=msbuild PlantsVsZombies.sln /p:Configuration=Debug /p:Platform=x86"
    "executable_sha256=$($hash.ToLowerInvariant())"
) | Set-Content -LiteralPath (Join-Path $stage 'BUILDINFO.txt') -Encoding utf8
$files = @(Get-ChildItem -LiteralPath $stage -File | ForEach-Object FullName)
Compress-Archive -LiteralPath $files -DestinationPath $zip -CompressionLevel Optimal
Get-FileHash -Algorithm SHA256 -LiteralPath $zip
