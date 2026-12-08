<#
.SYNOPSIS
    Install one of the perf test saves into Project64 3.x's per-game save folder.

.DESCRIPTION
    Project64 3.x stores SRAM per ROM in
        <Project64>\Save\<ROM internal name>-<hash>\THE LEGEND OF ZELDA.sra
    and only ever reads the file with that exact name. This script:

      1. closes Project64 if it is running (it rewrites/locks SRAM on exit),
      2. finds the per-game folder (the hash cannot be computed reliably, so it
         is detected from the folders that already exist and cached),
      3. backs up the current THE LEGEND OF ZELDA.sra to .bak,
      4. copies the requested perf_saves\<name>.sra over it,
      5. verifies the size, Project64 byte order, and the in-game checksum.

    Run it from a normal PowerShell window. If Project64 is installed under
    Program Files and the copy fails with access denied, run PowerShell as
    Administrator.

.PARAMETER Save
    Save name (with or without .sra) from perf_saves, or a full path to an .sra.

.PARAMETER SaveDir
    Project64 per-game folder. Bypasses detection/caching.

.PARAMETER Project64Dir
    Project64 installation directory.

.PARAMETER ResetFolder
    Forget the cached per-game folder and detect it again. Use this if a ROM
    rebuild caused Project64 to start using a different folder.

.PARAMETER NoClose
    Do not close Project64. The copy will fail if the emulator has the save open.

.EXAMPLE
    .\install_pj64_save.ps1 01_hyrule_field_day

.EXAMPLE
    .\install_pj64_save.ps1 05_kakariko_storm -ResetFolder

.EXAMPLE
    .\install_pj64_save.ps1 12_fire_temple_boss -SaveDir 'C:\Program Files (x86)\Project64 3.0\Save\THE LEGEND OF ZELDA-248AC76B04AE7480CC0DB1047561F438'
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Save,

    [string]$SaveDir,

    [string]$Project64Dir = 'C:\Program Files (x86)\Project64 3.0',

    [switch]$ResetFolder,

    [switch]$NoClose
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$SramSize = 32768
$SaveSize = 0x1354
$SlotBase = 0x20
$ChecksumOffset = 0x1352
$ChecksumWords = 2474
$RomSaveName = 'THE LEGEND OF ZELDA.sra'
$Pj64Header = @(0x98, 0x00, 0x00, 0x00, 0x5A, 0x21, 0x10, 0x09, 0x41, 0x44, 0x4C, 0x45)
$CacheDir = Join-Path $env:LOCALAPPDATA 'oot-perf'
$CacheFile = Join-Path $CacheDir 'pj64_save_dir.txt'

function Resolve-PerfSave {
    param([string]$Value)

    if (Test-Path -LiteralPath $Value -PathType Leaf) {
        return (Resolve-Path -LiteralPath $Value).Path
    }

    $repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
    $name = $Value
    if ([IO.Path]::GetExtension($name) -eq '') {
        $name += '.sra'
    }
    $candidate = Join-Path (Join-Path $repoRoot 'perf_saves') $name
    if (-not (Test-Path -LiteralPath $candidate -PathType Leaf)) {
        throw "Save not found: $Value (also tried $candidate)"
    }
    return $candidate
}

function Swap-Words {
    param([byte[]]$Image)

    $swapped = New-Object byte[] $Image.Length
    for ($i = 0; $i -lt $Image.Length; $i += 4) {
        $swapped[$i] = $Image[$i + 3]
        $swapped[$i + 1] = $Image[$i + 2]
        $swapped[$i + 2] = $Image[$i + 1]
        $swapped[$i + 3] = $Image[$i]
    }
    return , $swapped
}

function Get-SaveInfo {
    param([byte[]]$Image)

    $info = [pscustomobject]@{
        Size = $Image.Length
        HeaderOk = $false
        ChecksumOk = $false
        Stored = 0
        Calculated = 0
        Entrance = 0
        Name = ''
    }

    if ($Image.Length -ne $SramSize) {
        return $info
    }

    $info.HeaderOk = $true
    for ($i = 0; $i -lt $Pj64Header.Count; $i++) {
        if ($Image[$i] -ne $Pj64Header[$i]) {
            $info.HeaderOk = $false
            break
        }
    }

    $sw = Swap-Words $Image
    $stored = ([int]$sw[$SlotBase + $ChecksumOffset] -shl 8) -bor [int]$sw[$SlotBase + $ChecksumOffset + 1]
    $sum = [long]0
    for ($i = 0; $i -lt $ChecksumWords; $i++) {
        if ($i -eq ($ChecksumWords - 1)) {
            continue
        }
        $sum += ([int]$sw[$SlotBase + 2 * $i] -shl 8) -bor [int]$sw[$SlotBase + 2 * $i + 1]
    }

    $info.Stored = $stored
    $info.Calculated = [int]($sum -band 0xFFFF)
    $info.ChecksumOk = ($stored -eq $info.Calculated)
    $info.Entrance = ([int]$sw[$SlotBase] -shl 24) -bor ([int]$sw[$SlotBase + 1] -shl 16) -bor
        ([int]$sw[$SlotBase + 2] -shl 8) -bor [int]$sw[$SlotBase + 3]
    $info.Name = [Text.Encoding]::ASCII.GetString($sw, $SlotBase + 0x1C, 6)
    return $info
}

function Close-Project64 {
    $proc = Get-Process Project64 -ErrorAction SilentlyContinue
    if (-not $proc) {
        Write-Host 'Project64 is not running.'
        return
    }

    Write-Host 'Closing Project64...'
    foreach ($p in $proc) {
        $null = $p.CloseMainWindow()
    }
    Start-Sleep -Seconds 2

    $still = Get-Process Project64 -ErrorAction SilentlyContinue
    if ($still) {
        Write-Host 'Project64 did not exit cleanly; terminating it.'
        $still | Stop-Process -Force
        Start-Sleep -Seconds 1
    }
}

function Select-SaveFolder {
    param([string]$Explicit, [switch]$Reset)

    $saveRoot = Join-Path $Project64Dir 'Save'
    if (-not (Test-Path -LiteralPath $saveRoot -PathType Container)) {
        throw "Project64 save directory not found: $saveRoot"
    }

    if ($Explicit) {
        if (-not (Test-Path -LiteralPath $Explicit -PathType Container)) {
            throw "Save folder not found: $Explicit"
        }
        return (Resolve-Path -LiteralPath $Explicit).Path
    }

    if (-not $Reset -and (Test-Path -LiteralPath $CacheFile -PathType Leaf)) {
        $cached = (Get-Content -LiteralPath $CacheFile -Raw).Trim()
        if ($cached -and (Test-Path -LiteralPath (Join-Path $cached $RomSaveName))) {
            Write-Host "Using cached save folder: $cached"
            Write-Host 'Pass -ResetFolder if Project64 started using a different folder.'
            return $cached
        }
    }

    $candidates = @(
        Get-ChildItem -LiteralPath $saveRoot -Directory |
            Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName $RomSaveName) } |
            ForEach-Object {
                $sra = Get-Item -LiteralPath (Join-Path $_.FullName $RomSaveName)
                [pscustomobject]@{
                    Path = $_.FullName
                    Size = $sra.Length
                    Modified = $sra.LastWriteTime
                }
            } |
            Sort-Object Modified -Descending
    )

    if ($candidates.Count -eq 0) {
        throw "No per-game save folder found under $saveRoot. Launch the ROM once and quit Project64 normally, then run this again."
    }

    # Prefer folders that already hold a real SRAM image (Project64 creates a
    # 16-byte header-only placeholder when the game has never saved).
    $real = @($candidates | Where-Object { $_.Size -ne 16 })
    $pool = if ($real.Count -gt 0) { $real } else { $candidates }

    $chosen = $pool[0]
    if ($pool.Count -gt 1) {
        Write-Host ''
        Write-Host 'Multiple Project64 save folders were found:'
        for ($i = 0; $i -lt $pool.Count; $i++) {
            Write-Host ('  [{0}] {1}  ({2} bytes, {3:yyyy-MM-dd HH:mm})' -f ($i + 1), $pool[$i].Path, $pool[$i].Size, $pool[$i].Modified)
        }
        $answer = Read-Host ('Which folder? [1]')
        if ([string]::IsNullOrWhiteSpace($answer)) {
            $answer = '1'
        }
        $index = [int]$answer - 1
        if ($index -lt 0 -or $index -ge $pool.Count) {
            throw "Invalid selection: $answer"
        }
        $chosen = $pool[$index]
    }

    New-Item -ItemType Directory -Path $CacheDir -Force | Out-Null
    Set-Content -LiteralPath $CacheFile -Value $chosen.Path -Encoding ASCII
    return $chosen.Path
}

# --- main -----------------------------------------------------------------

$sourcePath = Resolve-PerfSave $Save
$sourceBytes = [IO.File]::ReadAllBytes($sourcePath)
$sourceInfo = Get-SaveInfo $sourceBytes

if ($sourceInfo.Size -ne $SramSize) {
    throw "$sourcePath is $($sourceInfo.Size) bytes; expected $SramSize (raw N64 SRAM size)."
}
if (-not $sourceInfo.HeaderOk) {
    throw "$sourcePath does not have the Project64 3.x byte order (header should be 98 00 00 00 5A 21 10 09 41 44 4C 45). Use the .sra file, not .srm."
}
if (-not $sourceInfo.ChecksumOk) {
    throw "Source save checksum mismatch: stored $('{0:X4}' -f $sourceInfo.Stored), calculated $('{0:X4}' -f $sourceInfo.Calculated)."
}

Write-Host ("Source: {0}" -f $sourcePath)
Write-Host ("        entrance 0x{0:X3}, name '{1}', checksum {2:X4} OK" -f $sourceInfo.Entrance, $sourceInfo.Name, $sourceInfo.Stored)

if (-not $NoClose) {
    Close-Project64
}

$folder = Select-SaveFolder -Explicit $SaveDir -Reset:$ResetFolder
$destination = Join-Path $folder $RomSaveName

if (Test-Path -LiteralPath $destination) {
    $backup = $destination + '.bak'
    Copy-Item -LiteralPath $destination -Destination $backup -Force
    Write-Host ("Backed up previous save to {0}" -f $backup)
}

try {
    Copy-Item -LiteralPath $sourcePath -Destination $destination -Force
} catch [System.UnauthorizedAccessException] {
    throw "Access denied writing $destination. Run PowerShell as Administrator."
}

$installedInfo = Get-SaveInfo ([IO.File]::ReadAllBytes($destination))
$sourceHash = (Get-FileHash -LiteralPath $sourcePath -Algorithm MD5).Hash
$installedHash = (Get-FileHash -LiteralPath $destination -Algorithm MD5).Hash

Write-Host ''
Write-Host ("Installed: {0}" -f $destination)
Write-Host ("           {0} bytes, MD5 {1}" -f $installedInfo.Size, $installedHash)
Write-Host ("           header {0}, checksum {1:X4} ({2}), entrance 0x{3:X3}" -f `
        $(if ($installedInfo.HeaderOk) { 'OK' } else { 'BAD' }), `
        $installedInfo.Stored, `
        $(if ($installedInfo.ChecksumOk) { 'OK' } else { 'BAD' }), `
        $installedInfo.Entrance)

if ($sourceHash -ne $installedHash) {
    throw 'Installed file does not match the source (copy may have been blocked).'
}

Write-Host ''
Write-Host 'Launch Project64 and choose file 1 (it appears as TEST).'
