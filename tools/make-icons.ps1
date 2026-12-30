Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public static class NativeIcon {
  [DllImport("user32.dll", SetLastError=true)]
  public static extern bool DestroyIcon(IntPtr hIcon);
}
"@

function New-GoldIcon([string]$Path, [bool]$TestIcon) {
  $bmp = New-Object System.Drawing.Bitmap 64,64
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
  $g.Clear([System.Drawing.Color]::Transparent)
  $bg = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,18,25,42))
  $edge = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,67,82,111)), 2
  $g.FillRectangle($bg, 2, 2, 60, 60)
  $g.DrawRectangle($edge, 2, 2, 60, 60)

  if (-not $TestIcon) {
    $gold = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,245,183,45))
    $shine = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,255,226,145)), 3
    $shadow = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,178,111,18)), 2
    $points = [System.Drawing.Point[]]@(
      (New-Object System.Drawing.Point 10,25),
      (New-Object System.Drawing.Point 32,13),
      (New-Object System.Drawing.Point 54,25),
      (New-Object System.Drawing.Point 48,46),
      (New-Object System.Drawing.Point 16,46)
    )
    $g.FillPolygon($gold,$points)
    $g.DrawPolygon($shine,$points)
    $g.DrawLine($shine,10,25,32,34)
    $g.DrawLine($shine,32,34,54,25)
    $g.DrawLine($shadow,32,34,32,53)
    $g.DrawLine($shadow,16,46,32,53)
    $g.DrawLine($shadow,32,53,48,46)
    $spark = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,255,239,180))
    $g.FillEllipse($spark,49,8,7,7)
    $gold.Dispose();$shine.Dispose();$shadow.Dispose();$spark.Dispose()
  } else {
    $paper = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,231,239,250))
    $outline = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,133,157,191)), 2
    $clip = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,235,174,43))
    $green = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255,37,174,119))
    $white = New-Object System.Drawing.Pen ([System.Drawing.Color]::White), 5
    $g.FillRectangle($paper,14,11,36,45)
    $g.DrawRectangle($outline,14,11,36,45)
    $g.FillRectangle($clip,23,7,18,10)
    $line = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(255,129,148,174)), 2
    $g.DrawLine($line,20,25,42,25);$g.DrawLine($line,20,32,42,32);$g.DrawLine($line,20,39,35,39)
    $g.FillEllipse($green,34,34,26,26)
    $g.DrawLine($white,40,47,45,52);$g.DrawLine($white,45,52,54,41)
    $paper.Dispose();$outline.Dispose();$clip.Dispose();$green.Dispose();$white.Dispose();$line.Dispose()
  }

  $hIcon = $bmp.GetHicon()
  try {
    $ico = [System.Drawing.Icon]::FromHandle($hIcon)
    $stream = [System.IO.File]::Open($Path,[System.IO.FileMode]::Create)
    try { $ico.Save($stream) } finally { $stream.Dispose(); $ico.Dispose() }
  } finally { [void][NativeIcon]::DestroyIcon($hIcon) }
  $bg.Dispose();$edge.Dispose();$g.Dispose();$bmp.Dispose()
}

$bin = Join-Path (Split-Path $PSScriptRoot -Parent) "bin"
if (-not (Test-Path $bin)) { New-Item -ItemType Directory -Path $bin | Out-Null }
New-GoldIcon (Join-Path $bin "gold.ico") $false
New-GoldIcon (Join-Path $bin "goldtest.ico") $true
Write-Host "Created gold.ico and goldtest.ico in $bin"