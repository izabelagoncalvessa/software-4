[CmdletBinding()]
param(
    [string]$Root = (Split-Path -Parent (Split-Path -Parent $PSCommandPath))
)

$ErrorActionPreference = "Stop"

function Ensure-Tool {
    param(
        [string]$Name,
        [string]$Command,
        [string]$WingetId,
        [string]$Url
    )
    $cmd = Get-Command $Command -ErrorAction SilentlyContinue
    if ($cmd) {
        Write-Host "$Name already installed at $($cmd.Source)"
        return $cmd.Source
    }
    if ($WingetId) {
        try {
            Write-Host "Attempting winget installation for $Name ($WingetId)"
            winget install --id $WingetId --accept-package-agreements --accept-source-agreements -e -h | Out-Null
        } catch {
            $warn = "winget failed for {0}: {1}" -f $Name, $_.Exception.Message
            Write-Warning $warn
        }
    }
    $cmd = Get-Command $Command -ErrorAction SilentlyContinue
    if ($cmd) {
        Write-Host "$Name installed via winget"
        return $cmd.Source
    }
    $readme = Join-Path $Root "tools\README-tools.txt"
    if ($Url) {
        "MISSING: $Name -> $Url" | Out-File -FilePath $readme -Append -Encoding UTF8
    }
    Write-Warning "$Name unavailable; recorded in README"
    return $null
}

Ensure-Tool -Name "ImageMagick" -Command "magick" -WingetId "ImageMagick.ImageMagick" -Url "https://imagemagick.org/script/download.php"
Ensure-Tool -Name "Potrace" -Command "potrace" -WingetId "" -Url "http://potrace.sourceforge.net/"
Ensure-Tool -Name "Fiji" -Command "ImageJ-win64" -WingetId "" -Url "https://imagej.net/software/fiji/"