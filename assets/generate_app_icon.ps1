$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$assetsDir = "e:\CLion_Projects\MemoDesktop\assets"
$pngPath = Join-Path $assetsDir "app_icon.png"
$icoPath = Join-Path $assetsDir "app_icon.ico"
$size = 256

$bitmap = New-Object System.Drawing.Bitmap($size, $size)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$graphics.Clear([System.Drawing.Color]::Transparent)

$noteBrush = New-Object System.Drawing.SolidBrush([System.Drawing.ColorTranslator]::FromHtml("#F5E9CF"))
$borderPen = New-Object System.Drawing.Pen([System.Drawing.ColorTranslator]::FromHtml("#D2B98A"), 8)
$accentBrush = New-Object System.Drawing.SolidBrush([System.Drawing.ColorTranslator]::FromHtml("#CFA748"))
$linePen = New-Object System.Drawing.Pen([System.Drawing.ColorTranslator]::FromHtml("#8A755A"), 10)
$linePen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
$linePen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round

$path = New-Object System.Drawing.Drawing2D.GraphicsPath
$path.AddArc(20, 16, 48, 48, 180, 90)
$path.AddArc(168, 16, 48, 48, 270, 90)
$path.AddArc(168, 168, 48, 48, 0, 90)
$path.AddArc(20, 168, 48, 48, 90, 90)
$path.CloseFigure()
$graphics.FillPath($noteBrush, $path)
$graphics.DrawPath($borderPen, $path)

$foldPoints = New-Object 'System.Drawing.Point[]' 3
$foldPoints[0] = New-Object System.Drawing.Point(158, 20)
$foldPoints[1] = New-Object System.Drawing.Point(212, 20)
$foldPoints[2] = New-Object System.Drawing.Point(212, 74)
$foldBrush = New-Object System.Drawing.SolidBrush([System.Drawing.ColorTranslator]::FromHtml("#EFDDB8"))
$graphics.FillPolygon($foldBrush, $foldPoints)
$graphics.DrawLine($borderPen, 158, 20, 212, 74)

$graphics.FillEllipse($accentBrush, 42, 48, 22, 22)
$graphics.DrawLine($linePen, 42, 98, 174, 98)
$graphics.DrawLine($linePen, 42, 132, 174, 132)
$graphics.DrawLine($linePen, 42, 166, 136, 166)

$bitmap.Save($pngPath, [System.Drawing.Imaging.ImageFormat]::Png)
$icon = [System.Drawing.Icon]::FromHandle($bitmap.GetHicon())
$fileStream = [System.IO.File]::Create($icoPath)
$icon.Save($fileStream)
$fileStream.Dispose()

$graphics.Dispose()
$noteBrush.Dispose()
$borderPen.Dispose()
$accentBrush.Dispose()
$linePen.Dispose()
$foldBrush.Dispose()
$path.Dispose()
$bitmap.Dispose()

Write-Output "Created $pngPath"
Write-Output "Created $icoPath"
