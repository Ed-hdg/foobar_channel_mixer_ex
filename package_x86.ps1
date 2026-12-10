param([string]$WtlNoticeDirectory)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$dll = Join-Path $root 'SDK\foobar2000\foo_channel_mixer_ex\Release\foo_channel_mixer_ex.dll'
if (-not (Test-Path -LiteralPath $dll -PathType Leaf)) { throw 'Build Release | x86 first.' }
$bytes = [IO.File]::ReadAllBytes($dll)
if ($bytes.Length -lt 64 -or $bytes[0] -ne 0x4d -or $bytes[1] -ne 0x5a) { throw 'Invalid PE file.' }
$pe = [BitConverter]::ToInt32($bytes, 60)
if ($pe -lt 0 -or $pe -gt ($bytes.Length - 24) -or [BitConverter]::ToUInt32($bytes,$pe) -ne 0x4550 -or [BitConverter]::ToUInt16($bytes,$pe+4) -ne 0x14c -or (([BitConverter]::ToUInt16($bytes,$pe+22) -band 0x2000) -eq 0)) { throw 'Expected x86 PE DLL.' }
$dist = Join-Path $root 'dist'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
$stage = Join-Path ([IO.Path]::GetTempPath()) ('cmx-package-' + [guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $stage | Out-Null
try {
  Copy-Item -LiteralPath $dll -Destination $stage
  Copy-Item -LiteralPath (Join-Path $root 'SDK\sdk-license.txt') -Destination $stage
  Copy-Item -LiteralPath (Join-Path $root 'SDK\pfc\pfc-license.txt') -Destination $stage
  Copy-Item -LiteralPath (Join-Path $root 'SDK\libPPUI\libPPUI-license.txt') -Destination $stage
  Copy-Item -LiteralPath (Join-Path $root 'docs\THIRD_PARTY.md') -Destination $stage
  if ($WtlNoticeDirectory) {
    $notices = @(Get-ChildItem -LiteralPath $WtlNoticeDirectory -File)
    if ($notices.Count -eq 0) { throw 'WTL notice directory is empty.' }
    foreach ($notice in $notices) {
      Copy-Item -LiteralPath $notice.FullName -Destination (Join-Path $stage ('WTL-' + $notice.Name))
    }
  } else {
    Write-Warning 'WTL notices not supplied. Local package is for development only.'
  }
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  $output = Join-Path $dist 'foo_channel_mixer_ex.fb2k-component'
  $tempZip = Join-Path $dist ('cmx-' + [guid]::NewGuid().ToString() + '.zip')
  try {
    [IO.Compression.ZipFile]::CreateFromDirectory($stage,$tempZip)
    Move-Item -LiteralPath $tempZip -Destination $output -Force
  } finally { if (Test-Path -LiteralPath $tempZip) { Remove-Item -LiteralPath $tempZip -Force } }
  Get-FileHash -LiteralPath $output -Algorithm SHA256 | Format-List
  Write-Host "Created $output. Verify installation and licensing before release."
} finally { Remove-Item -LiteralPath $stage -Recurse -Force }
