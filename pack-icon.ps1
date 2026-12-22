# Compile l'illustration fournie pour la tuile APP_ICON_DEFAULT de GTA VI 1.0.2.1.
# Aucune écriture dans le jeu. Le PNG original reste inchangé.
param(
    [Parameter(Mandatory=$true)][string] $Vicerpf,
    [string] $Game = (Join-Path $PSScriptRoot '..\Game')
)
$ErrorActionPreference = 'Stop'
$encoder = (Resolve-Path -LiteralPath $Vicerpf).Path
$store = (Resolve-Path -LiteralPath (Join-Path $Game 'data\ttdb\ui\ttdb_ui.ttpf')).Path
$art = Join-Path $PSScriptRoot 'assets\carslotsicon.png'
$work = Join-Path $PSScriptRoot '.build\icon'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$level = Join-Path $work 'level0.png'
Add-Type -AssemblyName System.Drawing
$src = [System.Drawing.Bitmap]::FromFile($art)
try {
    if ($src.Width -ne $src.Height) {throw 'Le PNG doit être carré.'}
    $bitmap = New-Object System.Drawing.Bitmap 128,128
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.CompositingMode = [System.Drawing.Drawing2D.CompositingMode]::SourceCopy
            $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
            $graphics.DrawImage($src,0,0,128,128)
        } finally { $graphics.Dispose() }
        $bitmap.Save($level,[System.Drawing.Imaging.ImageFormat]::Png)
        $rect = New-Object System.Drawing.Rectangle 0,0,128,128
        $pixels = $bitmap.LockBits($rect,[System.Drawing.Imaging.ImageLockMode]::ReadOnly,[System.Drawing.Imaging.PixelFormat]::Format32bppPArgb)
        try {
            if ($pixels.Stride -ne 512) {throw 'Format de pixels inattendu'}
            $bytes = New-Object byte[] 65536
            [System.Runtime.InteropServices.Marshal]::Copy($pixels.Scan0,$bytes,0,$bytes.Length)
        } finally { $bitmap.UnlockBits($pixels) }
    } finally { $bitmap.Dispose() }
} finally { $src.Dispose() }
& $encoder texture encode --store $store --key app_icon_default --out $work $level
if ($LASTEXITCODE -ne 0) {throw 'Conversion de la texture impossible.'}
$meta = Get-Content -LiteralPath (Join-Path $work 'chunks.json') -Raw | ConvertFrom-Json
$chunk = $meta.chunks[0]
if ($meta.key -ne '7f76bafa77b67264' -or $meta.chunks.Count -ne 1 -or $chunk.offset -ne 419528704 -or
    $chunk.stored -ne 11708 -or $chunk.size -ne 16384 -or $chunk.file -ne '419528704.bin') {
    throw 'Le catalogue de textures ne correspond pas à la version 1.0.2.1.'
}
$packed = [IO.File]::ReadAllBytes((Join-Path $work $chunk.file))
if ($packed.Length -ne $chunk.size) {throw 'Texture incomplète.'}
[IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'assets\tile.bc7'),$packed)
[IO.File]::WriteAllBytes((Join-Path $PSScriptRoot 'assets\logo.bgra'),$bytes)
