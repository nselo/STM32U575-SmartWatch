#requires -Version 5.1
<#
.SYNOPSIS
恢复编译和 TouchGFX 重新生成所需的本地依赖（TouchGFX 4.21.2 与两款字体）。

.DESCRIPTION
完整工程保留生成的 GUI、字体位图和图片源码，因此克隆后即可进行 Keil 编译和 C 主机测试。
Keil 链接库、Windows 模拟器库、TouchGFX Designer 代码生成工具和原始 TTF 字体体积较大，
且部分内容的再分发许可尚未确认，因此不放入 Git，由本脚本从本机安装目录/系统字体目录恢复。

脚本可以重复运行：目标文件与源文件一致时会跳过，使用 -Force 可强制覆盖。
使用 -Check 只检查当前工作树是否完整，不复制文件。
使用 -Full 恢复完整 TouchGFX 树（其他内核、编译器、Linux 和 Visual Studio 库），默认只恢复
Keil 与 Windows GCC 模拟器所需的最小集合。
使用 -Strict 将字体版本不一致等警告视为错误。

.PARAMETER TouchGFXPath
TouchGFX 4.21.2 安装根目录，包含 framework、lib、3rdparty。可用 -TouchGFXPath 或环境变量 TOUCHGFX_PATH 指定。

.PARAMETER FontsPath
包含 Dengb.ttf 和 verdana.ttf 的目录。默认使用 Windows 字体目录 %WINDIR%\Fonts。

.PARAMETER RepoRoot
工程根目录。默认是脚本所在目录的上一级。

.EXAMPLE
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -Check
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -TouchGFXPath C:\path\to\touchgfx -FontsPath C:\Windows\Fonts
#>
[CmdletBinding()]
param(
    [string]$TouchGFXPath = '',
    [string]$FontsPath = '',
    [string]$RepoRoot = '',
    [switch]$Force,
    [switch]$Check,
    [switch]$Full,
    [switch]$Strict
)

$ErrorActionPreference = 'Stop'

$ExpectedVersion = 42102
$ExpectedVersionLabel = '4.21.2'
$TouchGFXTargetRelative = 'Middlewares\ST\touchgfx'
$FontsTargetRelative = 'TouchGFX\assets\fonts'

# 当前 texts.xml 实际只引用 Dengb.ttf 和 verdana.ttf。
$FontHashes = @{
    'Dengb.ttf'  = '236DF24BE867E527BDF810D00EB5C38F18244E776238A9F5CA937363267A9169'
    'verdana.ttf' = '6A8481FE107EE547893C018B13DBA291C2020BEC3DE5DA6525D9AC09F6BC2105'
}

# 需要完整恢复的目录（相对 TouchGFX 安装根目录）。
$CopyDirectories = @(
    'framework\include',
    'framework\source',
    'framework\tools\textconvert',
    'framework\tools\videoconvert',
    'lib\sdl2\win32',
    '3rdparty\libjpeg\include',
    '3rdparty\libjpeg\lib\win32'
)

# 只需要恢复单个 Windows/Keil 目标文件的条目。
$CopyFiles = @(
    'framework\tools\fontconvert\build\win\fontconvert.out',
    'framework\tools\imageconvert\build\win\imageconvert.out',
    'framework\tools\imageconvert\build\msvs\ImageConvert.exe',
    'lib\core\cortex_m33\Keil6.x\touchgfx_core_wchar16.lib',
    'lib\win\mingw32\libtouchgfx.a',
    '3rdparty\libjpeg\README'
)

# 恢复后必须存在的代表性文件。目录条目由 Test-Path 判断。
$RequiredItems = @(
    'framework\include\touchgfx\Version.hpp',
    'framework\include\touchgfx\Application.hpp',
    'framework\source\platform\hal\simulator\sdl2\HALSDL2.cpp',
    'framework\tools\textconvert\main.rb',
    'framework\tools\videoconvert\videoconvert.rb',
    'framework\tools\fontconvert\build\win\fontconvert.out',
    'framework\tools\imageconvert\build\win\imageconvert.out',
    'framework\tools\imageconvert\build\msvs\ImageConvert.exe',
    'lib\core\cortex_m33\Keil6.x\touchgfx_core_wchar16.lib',
    'lib\win\mingw32\libtouchgfx.a',
    'lib\sdl2\win32\SDL2.dll',
    'lib\sdl2\win32\SDL2_image.dll',
    'lib\sdl2\win32\libpng16-16.dll',
    'lib\sdl2\win32\zlib1.dll',
    '3rdparty\libjpeg\include\jpeglib.h',
    '3rdparty\libjpeg\lib\win32\libjpeg-8.a',
    '3rdparty\libjpeg\lib\win32\libjpeg-8.dll',
    '3rdparty\libjpeg\README'
)

$script:FilesCopied = 0
$script:FilesUnchanged = 0
$script:BytesCopied = 0

function Write-Info([string]$Message) {
    Write-Host "[restore-deps] $Message"
}

function Get-VersionValue([string]$VersionFile) {
    $text = Get-Content -LiteralPath $VersionFile -Raw
    $match = [regex]::Match($text, '#define\s+TOUCHGFX_VERSION\s+(\d+)')
    if (-not $match.Success) {
        throw "无法从 $VersionFile 读取 TOUCHGFX_VERSION。"
    }
    return [int]$match.Groups[1].Value
}

function Assert-RequiredItems([string]$BasePath, [string]$Label) {
    $missing = @()
    foreach ($relative in $RequiredItems) {
        $path = Join-Path $BasePath $relative
        if (-not (Test-Path -LiteralPath $path)) {
            $missing += $relative
        }
    }
    if ($missing.Count -gt 0) {
        $list = ($missing | ForEach-Object { "  - $_" }) -join [Environment]::NewLine
        throw "$Label 缺少必需文件：$([Environment]::NewLine)$list"
    }
}

function Copy-OneFile([string]$SourceFile, [string]$DestinationFile) {
    $destinationDirectory = Split-Path -Parent $DestinationFile
    if (-not (Test-Path -LiteralPath $destinationDirectory)) {
        New-Item -ItemType Directory -Path $destinationDirectory -Force | Out-Null
    }

    $shouldCopy = $true
    if ((Test-Path -LiteralPath $DestinationFile) -and (-not $Force)) {
        $sourceInfo = Get-Item -LiteralPath $SourceFile
        $destinationInfo = Get-Item -LiteralPath $DestinationFile
        if ($sourceInfo.Length -eq $destinationInfo.Length) {
            $sourceHash = (Get-FileHash -LiteralPath $SourceFile -Algorithm SHA256).Hash
            $destinationHash = (Get-FileHash -LiteralPath $DestinationFile -Algorithm SHA256).Hash
            if ($sourceHash -eq $destinationHash) {
                $shouldCopy = $false
            }
        }
    }

    if ($shouldCopy) {
        Copy-Item -LiteralPath $SourceFile -Destination $DestinationFile -Force
        $script:FilesCopied++
        $script:BytesCopied += (Get-Item -LiteralPath $DestinationFile).Length
    } else {
        $script:FilesUnchanged++
    }
}

function Copy-DirectoryTree([string]$SourceDirectory, [string]$DestinationDirectory) {
    $sourceRoot = (Get-Item -LiteralPath $SourceDirectory).FullName.TrimEnd('\')
    if (-not (Test-Path -LiteralPath $DestinationDirectory)) {
        New-Item -ItemType Directory -Path $DestinationDirectory -Force | Out-Null
    }
    $files = Get-ChildItem -LiteralPath $sourceRoot -Recurse -File -Force
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($sourceRoot.Length).TrimStart('\')
        Copy-OneFile -SourceFile $file.FullName -DestinationFile (Join-Path $DestinationDirectory $relative)
    }
}

function Get-DirectorySize([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path)) { return 0 }
    return (Get-ChildItem -LiteralPath $Path -Recurse -File -Force |
        Measure-Object -Property Length -Sum).Sum
}

try {
    if ([string]::IsNullOrWhiteSpace($RepoRoot)) {
        $RepoRoot = Split-Path -Parent $PSScriptRoot
    }
    if (-not (Test-Path -LiteralPath $RepoRoot)) {
        throw "工程根目录不存在：$RepoRoot"
    }
    $RepoRoot = (Get-Item -LiteralPath $RepoRoot).FullName
    if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot 'MDK-ARM\29-1_STM32U575_TouchGFX_View_Text.uvprojx'))) {
        throw "RepoRoot 未指向本工程：$RepoRoot"
    }

    $touchgfxTarget = Join-Path $RepoRoot $TouchGFXTargetRelative
    $fontsTarget = Join-Path $RepoRoot $FontsTargetRelative

    if ($Check) {
        if (-not (Test-Path -LiteralPath $touchgfxTarget)) {
            throw "缺少 TouchGFX 依赖目录：$touchgfxTarget。请先去掉 -Check 运行本脚本。"
        }
        $versionFile = Join-Path $touchgfxTarget 'framework\include\touchgfx\Version.hpp'
        if (-not (Test-Path -LiteralPath $versionFile)) {
            throw "缺少 TouchGFX 版本文件：$versionFile"
        }
        $version = Get-VersionValue $versionFile
        if ($version -ne $ExpectedVersion) {
            throw "TouchGFX 版本为 $version，需要 $ExpectedVersionLabel ($ExpectedVersion)。"
        }
        Assert-RequiredItems -BasePath $touchgfxTarget -Label 'TouchGFX 恢复目录'

        foreach ($fontName in $FontHashes.Keys) {
            $fontPath = Join-Path $fontsTarget $fontName
            if (-not (Test-Path -LiteralPath $fontPath)) {
                throw "缺少字体文件：$fontPath"
            }
            $fontHash = (Get-FileHash -LiteralPath $fontPath -Algorithm SHA256).Hash
            if ($fontHash -ne $FontHashes[$fontName]) {
                $message = "字体 $fontName 的 SHA-256 与基线不一致；重新生成的字形可能不同。"
                if ($Strict) { throw $message }
                Write-Warning $message
            }
        }

        Write-Info "检查通过：TouchGFX $ExpectedVersionLabel 和 fonts 均已恢复。"
        Write-Info ("TouchGFX 恢复目录：{0:N2} MiB" -f ((Get-DirectorySize $touchgfxTarget) / 1MB))
        Write-Info ("字体目录：{0:N2} MiB" -f ((Get-DirectorySize $fontsTarget) / 1MB))
        exit 0
    }

    if ([string]::IsNullOrWhiteSpace($TouchGFXPath)) {
        if (-not [string]::IsNullOrWhiteSpace($env:TOUCHGFX_PATH)) {
            $TouchGFXPath = $env:TOUCHGFX_PATH
        } else {
            throw '请用 -TouchGFXPath 指定 TouchGFX 4.21.2 安装根目录，或设置环境变量 TOUCHGFX_PATH。'
        }
    }
    if (-not (Test-Path -LiteralPath $TouchGFXPath)) {
        throw "TouchGFX 4.21.2 安装目录不存在：$TouchGFXPath。请用 -TouchGFXPath 指定。"
    }
    $TouchGFXPath = (Get-Item -LiteralPath $TouchGFXPath).FullName
    $sourceVersionFile = Join-Path $TouchGFXPath 'framework\include\touchgfx\Version.hpp'
    if (-not (Test-Path -LiteralPath $sourceVersionFile)) {
        throw "TouchGFX 安装目录缺少 framework\include\touchgfx\Version.hpp：$TouchGFXPath"
    }
    $sourceVersion = Get-VersionValue $sourceVersionFile
    if ($sourceVersion -ne $ExpectedVersion) {
        throw "TouchGFX 安装目录版本为 $sourceVersion，需要 $ExpectedVersionLabel ($ExpectedVersion)。"
    }
    foreach ($relative in $CopyDirectories) {
        if (-not (Test-Path -LiteralPath (Join-Path $TouchGFXPath $relative))) {
            throw "TouchGFX 安装目录缺少目录：$relative"
        }
    }
    foreach ($relative in $CopyFiles) {
        if (-not (Test-Path -LiteralPath (Join-Path $TouchGFXPath $relative))) {
            throw "TouchGFX 安装目录缺少文件：$relative"
        }
    }

    if ([string]::IsNullOrWhiteSpace($FontsPath)) {
        if ($env:WINDIR) {
            $FontsPath = Join-Path $env:WINDIR 'Fonts'
        } elseif ($env:SystemRoot) {
            $FontsPath = Join-Path $env:SystemRoot 'Fonts'
        } else {
            throw '无法确定 Windows 字体目录，请用 -FontsPath 指定。'
        }
    }
    if (-not (Test-Path -LiteralPath $FontsPath)) {
        throw "字体目录不存在：$FontsPath"
    }
    $FontsPath = (Get-Item -LiteralPath $FontsPath).FullName

    foreach ($fontName in $FontHashes.Keys) {
        $sourceFont = Join-Path $FontsPath $fontName
        if (-not (Test-Path -LiteralPath $sourceFont)) {
            throw "字体目录缺少 $fontName：$FontsPath"
        }
        $sourceHash = (Get-FileHash -LiteralPath $sourceFont -Algorithm SHA256).Hash
        if ($sourceHash -ne $FontHashes[$fontName]) {
            $message = "字体 $fontName 的 SHA-256 与提交时的基线不一致；生成的字形可能不同。"
            if ($Strict) { throw $message }
            Write-Warning $message
        }
    }

    Write-Info "源：TouchGFX $ExpectedVersionLabel ($TouchGFXPath)"
    Write-Info "源：字体目录 $FontsPath"
    Write-Info "目标：$touchgfxTarget"
    Write-Info "目标：$fontsTarget"

    if ($Full) {
        Write-Info '恢复完整 TouchGFX 树（包含其他内核、编译器、Linux 和 Visual Studio 库）。'
        Copy-DirectoryTree -SourceDirectory $TouchGFXPath -DestinationDirectory $touchgfxTarget
    } else {
        foreach ($relative in $CopyDirectories) {
            Copy-DirectoryTree -SourceDirectory (Join-Path $TouchGFXPath $relative) `
                -DestinationDirectory (Join-Path $touchgfxTarget $relative)
        }
        foreach ($relative in $CopyFiles) {
            Copy-OneFile -SourceFile (Join-Path $TouchGFXPath $relative) `
                -DestinationFile (Join-Path $touchgfxTarget $relative)
        }
    }
    foreach ($fontName in $FontHashes.Keys) {
        Copy-OneFile -SourceFile (Join-Path $FontsPath $fontName) `
            -DestinationFile (Join-Path $fontsTarget $fontName)
    }

    Assert-RequiredItems -BasePath $touchgfxTarget -Label 'TouchGFX 恢复目录'
    foreach ($fontName in $FontHashes.Keys) {
        if (-not (Test-Path -LiteralPath (Join-Path $fontsTarget $fontName))) {
            throw "恢复后缺少字体：$fontName"
        }
    }

    Write-Info ("完成：复制 {0} 个文件，跳过 {1} 个相同文件，写入 {2:N2} MiB。" -f `
        $script:FilesCopied, $script:FilesUnchanged, ($script:BytesCopied / 1MB))
    Write-Info ("TouchGFX 恢复目录：{0:N2} MiB" -f ((Get-DirectorySize $touchgfxTarget) / 1MB))
    Write-Info ("字体目录：{0:N2} MiB" -f ((Get-DirectorySize $fontsTarget) / 1MB))
    exit 0
}
catch {
    Write-Host "[restore-deps] 错误：$($_.Exception.Message)" -ForegroundColor Red
    exit 1
}