param(
    [switch]$SkipCompile
)

$ErrorActionPreference = "Stop"
$BaseDir = Split-Path -Parent $PSScriptRoot
$ReleasesDir = Join-Path $PSScriptRoot "releases"
New-Item -ItemType Directory -Force -Path $ReleasesDir | Out-Null

if (-not $SkipCompile) {
    Write-Host "=== [1/3] Сборка C++ бинарников (cpp\build.bat) ===" -ForegroundColor Cyan
    & cmd /c "`"$BaseDir\cpp\build.bat`""
    if ($LASTEXITCODE -ne 0) { throw "Ошибка сборки C++ бинарников (код $LASTEXITCODE)" }
}

Write-Host "=== [2/3] Упаковка Portable релиза (ToInet-CPP-portable_amd64.zip) ===" -ForegroundColor Cyan
$OutZip = Join-Path $ReleasesDir "ToInet-CPP-portable_amd64.zip"
if (Test-Path $OutZip) { Remove-Item $OutZip -Force }

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$Items = @(
    "Qt6Core.dll", "Qt6Gui.dll", "Qt6Network.dll", "Qt6Svg.dll", "Qt6Widgets.dll",
    "README.md", "ToInet.exe", "ToInet.exe.manifest", "Toinet.ppx",
    "bin", "byedpi", "config.json", "data", "dxcompiler.dll", "dxil.dll", "evpn",
    "generic", "icon.ico", "iconengines", "imageformats", "launch.bat",
    "msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll",
    "networkinformation", "platforms", "styles", "tor", "ui",
    "vcruntime140.dll", "vcruntime140_1.dll"
)
$SkipData = @("temp", "cached-certs", "cached-descriptors", "cached-descriptors.new",
              "cached-microdesc-consensus", "cached-microdescs", "cached-microdescs.new",
              "lock", "state", "keys", "pt_state")

$zip = [System.IO.Compression.ZipFile]::Open($OutZip, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($it in $Items) {
        $p = Join-Path $BaseDir $it
        if (Test-Path $p -PathType Leaf) {
            [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $p, $it, [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
        } elseif (Test-Path $p -PathType Container) {
            Get-ChildItem -Path $p -Recurse -File | ForEach-Object {
                $rel = $_.FullName.Substring($BaseDir.Length + 1)
                if ($_.Extension -in @(".log", ".tmp", ".old")) { return }
                if ($it -eq "data") {
                    foreach ($sk in $SkipData) {
                        if ($rel -like "data\$sk*" -or $_.Name -eq $sk) { return }
                    }
                }
                [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $_.FullName, $rel, [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
            }
        }
    }
} finally {
    $zip.Dispose()
}

Write-Host "=== [3/3] Сборка One-File SFX (ToInet-CPP-one_file_amd64.exe) ===" -ForegroundColor Cyan
$vcvars = @(
    "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $vcvars) { throw "Не найден vcvars64.bat для сборки onefile_sfx.exe" }

& cmd /c "cd /d `"$BaseDir\cpp`" && `"$vcvars`" && rc.exe /nologo /fo onefile_sfx.res onefile_sfx.rc && cl.exe /nologo /O2 /EHsc /W3 /std:c++17 /utf-8 /DUNICODE /D_UNICODE onefile_sfx.cpp onefile_sfx.res /Fe:`"..\build\releases\ToInet-CPP-one_file_amd64.exe`" /link user32.lib shell32.lib /SUBSYSTEM:WINDOWS && del /q onefile_sfx.obj onefile_sfx.res 2>nul"
if ($LASTEXITCODE -ne 0) { throw "Ошибка сборки ToInet-CPP-one_file_amd64.exe (код $LASTEXITCODE)" }

Write-Host "Готово! Релизы сохранены в $ReleasesDir" -ForegroundColor Green
