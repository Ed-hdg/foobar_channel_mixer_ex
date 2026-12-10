param([switch]$Manage)
$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot 'setup_neural.py'
function Find-Python311 {
    $candidates = @()
    $launcher = Get-Command py.exe -ErrorAction SilentlyContinue
    if ($launcher) {
        $found = & $launcher.Source -3.11-64 -c 'import sys; print(sys.executable)' 2>$null
        if ($LASTEXITCODE -eq 0 -and $found) { $candidates += ($found | Select-Object -Last 1) }
    }
    $candidates += (Join-Path $env:LOCALAPPDATA 'Programs\Python\Python311\python.exe')
    $candidates += (Join-Path $env:ProgramFiles 'Python311\python.exe')
    $onPath = Get-Command python.exe -ErrorAction SilentlyContinue
    if ($onPath -and $onPath.Source -notlike '*\WindowsApps\*') { $candidates += $onPath.Source }
    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate -PathType Leaf) {
            & $candidate $setup --check-python 2>$null | Out-Null
            if ($LASTEXITCODE -eq 0) { return $candidate }
        }
    }
    return $null
}
try {
    if (Get-Process foobar2000 -ErrorAction SilentlyContinue) {
        throw 'Close foobar2000 before installing.'
    }
    $python = Find-Python311
    if (-not $python) {
        $winget = Get-Command winget.exe -ErrorAction SilentlyContinue
        if (-not $winget) { throw 'Install Python 3.11 x64 from python.org, then rerun this installer.' }
        Write-Host 'Python 3.11 x64 is missing. WinGet can install it for the current user.'
        if ((Read-Host 'Install Python 3.11 x64? [y/N]') -notmatch '^(y|yes)$') { exit 0 }
        & $winget.Source install --id Python.Python.3.11 --exact --source winget --architecture x64 --scope user
        if ($LASTEXITCODE -ne 0) { throw "WinGet failed ($LASTEXITCODE). Install Python manually if needed." }
        $python = Find-Python311
        if (-not $python) { throw 'Python not detected after setup. Close this window and run INSTALL.cmd again.' }
    }
    Write-Host "Python: $python"
    if ($Manage) { & $python $setup --manage } else { & $python $setup }
    exit $LASTEXITCODE
} catch {
    Write-Error $_ -ErrorAction Continue
    exit 1
}
