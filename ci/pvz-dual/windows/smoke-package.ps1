[CmdletBinding()]
param([Parameter(Mandatory = $true)][string] $Archive)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Hosted runner only, with a private temporary working directory and no assets.
# This tests process startup, not the game UI or gameplay.
$dir = Join-Path $env:RUNNER_TEMP ('pvz-release-smoke-' + [Guid]::NewGuid().ToString('N'))
$process = $null
try {
    Expand-Archive -LiteralPath $Archive -DestinationPath $dir
    $process = Start-Process -FilePath (Join-Path $dir 'LawnProject.exe') -WorkingDirectory $dir -PassThru
    if ($process.WaitForExit(5000)) {
        if ($process.ExitCode -ne 0) { throw "Assetless smoke exited with $($process.ExitCode)." }
        Write-Host 'Assetless smoke: Release launched and exited cleanly without data.'
    }
    else {
        Write-Host 'Assetless smoke: Release started without an early process/loader crash for 5 seconds.'
    }
}
finally {
    if ($process) {
        if (-not $process.HasExited) { Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue }
        $process.Dispose()
    }
    if (Test-Path -LiteralPath $dir) { Remove-Item -LiteralPath $dir -Recurse -Force }
}
