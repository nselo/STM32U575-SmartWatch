#requires -Version 5.1
<#
.SYNOPSIS
将 TouchGFX 工作树裁剪回 Keil 与 Windows GCC 模拟器所需的最小集合，并清理 Designer 备份。

.DESCRIPTION
TouchGFX Designer/tgfx generate 运行后，会把完整 TouchGFX 4.21.2 树复制回
Middlewares\ST\touchgfx，并生成 Middlewares\ST\touchgfx_backup* 备份。
本脚本删除其他内核、编译器、Linux 和 Visual Studio 库，只保留：
  - Keil: cortex_m33/Keil6.x/touchgfx_core_wchar16.lib
  - GCC 模拟器: lib/win/mingw32/libtouchgfx.a、SDL2、libjpeg
  - Designer 代码生成/字体/图片转换工具
  - framework/include 与 framework/source
并删除 Designer 自动备份和含本机路径的 TouchGFX/generated/user.config。

脚本不会修改 Git 跟踪的源码。恢复完整依赖请使用 restore-deps.ps1 -Full。
#>
[CmdletBinding()]
param(
    [string]$RepoRoot = '',
    [switch]$KeepBackups
)

$ErrorActionPreference = 'Stop'

function Write-Info([string]$Message) {
    Write-Host "[trim-touchgfx] $Message"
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

    $touchgfx = Join-Path $RepoRoot 'Middlewares\ST\touchgfx'
    if (-not (Test-Path -LiteralPath $touchgfx)) {
        throw "未找到 TouchGFX 目录：$touchgfx。请先运行 scripts\restore-deps.ps1。"
    }

    $removePaths = @(
        'lib\core\cortex_m0',
        'lib\core\cortex_m4f',
        'lib\core\cortex_m7',
        'lib\core\cortex_m33\IAR8.x',
        'lib\core\cortex_m33\gcc',
        'lib\core\cortex_m33\Keil6.x\touchgfx_core_wchar32.lib',
        'lib\linux',
        'lib\win\msvs',
        'os',
        '3rdparty\libjpeg\lib\linux',
        'framework\tools\fontconvert\build\linux',
        'framework\tools\imageconvert\build\linux'
    )

    $removedItems = 0
    foreach ($relative in $removePaths) {
        $path = Join-Path $touchgfx $relative
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Recurse -Force
            $removedItems++
            Write-Info "删除 $relative"
        }
    }

    if (-not $KeepBackups) {
        $st = Join-Path $RepoRoot 'Middlewares\ST'
        $backups = @(Get-ChildItem -LiteralPath $st -Directory -Force -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -like 'touchgfx_backup*' })
        foreach ($backup in $backups) {
            Remove-Item -LiteralPath $backup.FullName -Recurse -Force
            $removedItems++
            Write-Info "删除备份 $($backup.Name)"
        }
    }

    # tgfx generate 会把本机 TouchGFX 安装路径写入此文件，它不应出现在公开工作树中。
    $userConfig = Join-Path $RepoRoot 'TouchGFX\generated\user.config'
    if (Test-Path -LiteralPath $userConfig) {
        Remove-Item -LiteralPath $userConfig -Force
        Write-Info '删除 TouchGFX\generated\user.config'
    }

    # TouchGFX Designer 会把本机环境路径写入这两个文件；恢复为工程内相对路径。
    $gccConfig = Join-Path $RepoRoot 'TouchGFX\config\gcc\app.mk'
    if (Test-Path -LiteralPath $gccConfig) {
        $text = [System.IO.File]::ReadAllText($gccConfig)
        $newText = [regex]::Replace($text, '(?m)^touchgfx_env\s*:=.*?(?=\r?$)', 'touchgfx_env := ../../env')
        if ($newText -ne $text) {
            [System.IO.File]::WriteAllText($gccConfig, $newText, (New-Object System.Text.UTF8Encoding($false)))
            Write-Info '恢复 TouchGFX/config/gcc/app.mk 的相对环境路径'
        }
    }
    $msvsConfig = Join-Path $RepoRoot 'TouchGFX\config\msvs\Application.props'
    if (Test-Path -LiteralPath $msvsConfig) {
        $text = [System.IO.File]::ReadAllText($msvsConfig)
        $newText = [regex]::Replace($text, '<TouchGFXEnvPath>.*?</TouchGFXEnvPath>', '<TouchGFXEnvPath>..\..\..\..\env</TouchGFXEnvPath>')
        if ($newText -ne $text) {
            [System.IO.File]::WriteAllText($msvsConfig, $newText, (New-Object System.Text.UTF8Encoding($false)))
            Write-Info '恢复 TouchGFX/config/msvs/Application.props 的相对环境路径'
        }
    }

    $required = @(
        'framework\include\touchgfx\Version.hpp',
        'framework\source\platform\hal\simulator\sdl2\HALSDL2.cpp',
        'framework\tools\textconvert\main.rb',
        'framework\tools\fontconvert\build\win\fontconvert.out',
        'framework\tools\imageconvert\build\win\imageconvert.out',
        'framework\tools\imageconvert\build\msvs\ImageConvert.exe',
        'lib\core\cortex_m33\Keil6.x\touchgfx_core_wchar16.lib',
        'lib\win\mingw32\libtouchgfx.a',
        'lib\sdl2\win32\SDL2.dll',
        '3rdparty\libjpeg\lib\win32\libjpeg-8.a',
        '3rdparty\libjpeg\lib\win32\libjpeg-8.dll'
    )
    $missing = @()
    foreach ($relative in $required) {
        if (-not (Test-Path -LiteralPath (Join-Path $touchgfx $relative))) {
            $missing += $relative
        }
    }
    if ($missing.Count -gt 0) {
        throw ("裁剪后缺少必需文件：" + [Environment]::NewLine + (($missing | ForEach-Object { "  - $_" }) -join [Environment]::NewLine))
    }

    Write-Info ("完成：处理 {0} 项。TouchGFX 目录 {1:N2} MiB。" -f `
        $removedItems, ((Get-DirectorySize $touchgfx) / 1MB))
    Write-Info '可用 restore-deps.ps1 -Check 再次核对。'
    exit 0
}
catch {
    Write-Host "[trim-touchgfx] 错误：$($_.Exception.Message)" -ForegroundColor Red
    exit 1
}