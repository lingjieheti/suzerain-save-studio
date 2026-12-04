#Requires -Version 5.0
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][ValidateNotNullOrEmpty()][string]$GameRoot,
    [string]$PackagePath
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$game = Get-Item -LiteralPath $GameRoot
if (!$game.PSIsContainer -or !(Test-Path -LiteralPath (Join-Path $game.FullName 'Suzerain.exe') -PathType Leaf)) {
    throw 'GameRoot must contain Suzerain.exe.'
}
$player = Get-Item -LiteralPath (Join-Path $game.FullName 'UnityPlayer.dll')
if ($player.VersionInfo.ProductVersion -notmatch '^6000\.3\.27f2(?:\s|$)') {
    throw "This cache is for Unity 6000.3.27f2. Installed UnityPlayer.dll reports $($player.VersionInfo.ProductVersion)."
}

function Get-CacheFingerprint([string]$Path) {
    $archive = [IO.Compression.ZipFile]::OpenRead($Path)
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        if ($archive.Entries.Count -ne 82) { return '' }
        $rows = [Collections.Generic.List[string]]::new()
        foreach ($entry in $archive.Entries) {
            if ($entry.FullName -cnotmatch '^UnityEngine(?:\.[A-Za-z0-9_]+)*\.dll$' -or
                $entry.Length -lt 1 -or $entry.Length -gt 9841496) { return '' }
            $stream = $entry.Open()
            try { $digest = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '').ToLowerInvariant() }
            finally { $stream.Dispose() }
            $rows.Add(('{0}{1}{2}{1}{3}' -f $entry.FullName, [char]9, $entry.Length, $digest))
        }
        $rows.Sort([StringComparer]::Ordinal)
        $manifest = [string]::Join([char]10, $rows.ToArray()) + [char]10
        $hash = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($manifest))
        return [BitConverter]::ToString($hash).Replace('-', '').ToLowerInvariant()
    }
    finally { $sha.Dispose(); $archive.Dispose() }
}

# File names, sizes and SHA-256 hashes for the 82 official Windows player assemblies.
# This also accepts existing caches with different ZIP timestamps or compression.
$expected = '6c91ec855acb8c1e8b41c8800937d9a2f63e959e3dc8efb267cf7bf4b31d9c96'
$cacheDir = Join-Path $game.FullName 'BepInEx\unity-libs'
$destination = Join-Path $cacheDir '6000.3.27.zip'
if (Test-Path -LiteralPath $destination) {
    if ((Get-CacheFingerprint $destination) -ne $expected) { throw "A different cache already exists at $destination." }
    Write-Output "Verified existing cache: $destination"
    return
}

$tar = Join-Path $env:WINDIR 'System32\tar.exe'
if (!(Test-Path -LiteralPath $tar -PathType Leaf)) { throw 'The Windows tar.exe utility is required.' }
$tempRoot = [IO.DirectoryInfo]::new([IO.Path]::GetTempPath()).FullName.TrimEnd('\')
$id = [guid]::NewGuid().ToString('N')
$work = Join-Path $tempRoot ("suzerain-unity-" + $id)
$staged = Join-Path $cacheDir ('.6000.3.27.' + $id + '.tmp')
$ownsStaged = $false
if (Test-Path -LiteralPath $work) { throw "Temporary directory already exists: $work" }
$null = [IO.Directory]::CreateDirectory($work)
try {
    if ($PackagePath) {
        $package = (Get-Item -LiteralPath $PackagePath).FullName
    } else {
        # Windows Build Support (Mono), from the Unity 6000.3.27f2 release page.
        $url = 'https://download.unity3d.com/download_unity/22188f149405/MacEditorTargetInstaller/UnitySetup-Windows-Mono-Support-for-Editor-6000.3.27f2.pkg'
        $package = Join-Path $work 'Windows-Mono.pkg'
        $oldTls = [Net.ServicePointManager]::SecurityProtocol
        $client = [Net.WebClient]::new()
        try {
            [Net.ServicePointManager]::SecurityProtocol = $oldTls -bor [Net.SecurityProtocolType]::Tls12
            $client.DownloadFile($url, $package)
        } finally { $client.Dispose(); [Net.ServicePointManager]::SecurityProtocol = $oldTls }
    }
    if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne '08D8310A9C966A3F38C530E2CCC09E0B6AD928C1044BF8EC8505A4B0AE0FAE5F') {
        throw 'Unexpected Unity package SHA-256. Use the Windows Mono support package for Unity 6000.3.27f2.'
    }
    & $tar -xf $package -C $work 'TargetSupport.pkg.tmp/Payload'
    if ($LASTEXITCODE -ne 0) { throw 'Could not extract the Unity support payload.' }
    $managed = 'Variations/win64_player_nondevelopment_mono/Data/Managed'
    & $tar -xf (Join-Path $work 'TargetSupport.pkg.tmp/Payload') -C $work ("./$managed/UnityEngine*.dll")
    if ($LASTEXITCODE -ne 0) { throw 'Could not extract the Windows player assemblies.' }

    $modules = @(Get-ChildItem -LiteralPath (Join-Path $work $managed) -Filter 'UnityEngine*.dll' -File)
    if ($modules.Count -ne 82) { throw 'Expected 82 Windows player modules.' }
    $null = [IO.Directory]::CreateDirectory($cacheDir)
    $file = [IO.File]::Open($staged, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None)
    $ownsStaged = $true
    try {
        $archive = [IO.Compression.ZipArchive]::new($file, [IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($module in $modules) {
                $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $module.FullName, $module.Name)
            }
        } finally { $archive.Dispose() }
    } finally { $file.Dispose() }
    if ((Get-CacheFingerprint $staged) -ne $expected) { throw 'The extracted DLL contents failed verification.' }
    try { [IO.File]::Move($staged, $destination) }
    catch [IO.IOException] {
        if (!(Test-Path -LiteralPath $destination -PathType Leaf) -or (Get-CacheFingerprint $destination) -ne $expected) { throw }
    }
    Write-Output "Verified cache ready for BepInEx: $destination"
} finally {
    if ($ownsStaged -and (Test-Path -LiteralPath $staged)) { Remove-Item -LiteralPath $staged -Force }
    $owned = Get-Item -LiteralPath $work
    if ($owned.Parent.FullName.TrimEnd('\') -ne $tempRoot -or $owned.Name -cne ("suzerain-unity-" + $id) -or
        ($owned.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unexpected cleanup path: $($owned.FullName)" }
    Remove-Item -LiteralPath $owned.FullName -Recurse -Force
}
