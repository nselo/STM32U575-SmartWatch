#requires -Version 5.1
<#
.SYNOPSIS
用 TouchGFX 4.21.2 环境中的 32 位 MinGW GCC 构建 Windows 模拟器。

.DESCRIPTION
预编译的 libtouchgfx.a、SDL2 和 libjpeg 是 32 位 Windows 库，必须使用 TouchGFX 环境自带的
MinGW GCC 7.3.0（i686-w64-mingw32）。系统里的 64 位 GCC 不能链接这些库。
本脚本只构建已经生成的资源（build_executable），不重新转换字体、图片或文本；
需要重新生成资源时先运行 scripts/regenerate-touchgfx.ps1。

.PARAMETER EnvPath
TouchGFX Environment 根目录，通常包含 MinGW\bin、MinGW\msys\1.0\bin。
也可用环境变量 TOUCHGFX_ENV。

.PARAMETER RepoRoot
工程根目录。默认是脚本所在目录的上一级。

.PARAMETER Jobs
并行编译任务数，默认 4。

.PARAMETER Clean
先删除 TouchGFX\build（仅该构建目录，不会删除生成源码）。
#>
[CmdletBinding()]
param(
    [string]$EnvPath = '',
    [string]$RepoRoot = '',
    [int]$Jobs = 4,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'

try {
    if ([string]::IsNullOrWhiteSpace($RepoRoot)) {
        $RepoRoot = Split-Path -Parent $PSScriptRoot
    }
    if (-not (Test-Path -LiteralPath $RepoRoot)) {
        throw "工程根目录不存在：$RepoRoot"
    }
    $RepoRoot = (Get-Item -LiteralPath $RepoRoot).FullName
    if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot 'TouchGFX\generated\simulator\gcc\Makefile'))) {
        throw "RepoRoot 未指向本工程：$RepoRoot"
    }
    if ($RepoRoot -match '\s') {
        throw 'TouchGFX 的 GCC Makefile 不允许工程路径包含空格。'
    }
    if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot 'Middlewares\ST\touchgfx\framework\include'))) {
        throw '缺少 TouchGFX 依赖。请先运行 scripts\restore-deps.ps1。'
    }

    if ([string]::IsNullOrWhiteSpace($EnvPath)) {
        if (-not [string]::IsNullOrWhiteSpace($env:TOUCHGFX_ENV)) {
            $EnvPath = $env:TOUCHGFX_ENV
        } else {
            throw '请用 -EnvPath 指定 TouchGFX Environment 根目录，或设置环境变量 TOUCHGFX_ENV。'
        }
    }
    if (-not (Test-Path -LiteralPath $EnvPath)) {
        throw "TouchGFX Environment 目录不存在：$EnvPath"
    }
    $EnvPath = (Get-Item -LiteralPath $EnvPath).FullName
    $mingw = Join-Path $EnvPath 'MinGW\bin'
    $msys = Join-Path $EnvPath 'MinGW\msys\1.0\bin'
    $make = Join-Path $mingw 'mingw32-make.exe'
    foreach ($required in @($mingw, $msys, $make)) {
        if (-not (Test-Path -LiteralPath $required)) {
            throw "TouchGFX Environment 缺少：$required"
        }
    }

    $env:PATH = "$mingw;$msys;$env:PATH"
    $touchgfx = Join-Path $RepoRoot 'TouchGFX'
    $buildRoot = Join-Path $touchgfx 'build'
    if ($Clean -and (Test-Path -LiteralPath $buildRoot)) {
        Remove-Item -LiteralPath $buildRoot -Recurse -Force
        Write-Host "[build-simulator] 已删除 $buildRoot"
    }

    Write-Host "[build-simulator] 使用 $make"
    & $make -C $touchgfx -f 'generated/simulator/gcc/Makefile' "-j$Jobs" build_executable
    if ($LASTEXITCODE -ne 0) {
        throw "mingw32-make 返回 $LASTEXITCODE。"
    }

    $exe = Join-Path $buildRoot 'bin\simulator.exe'
    if (-not (Test-Path -LiteralPath $exe)) {
        throw "构建结束但未找到：$exe"
    }
    Write-Host "[build-simulator] 构建成功：$exe"
    exit 0
}
catch {
    Write-Host "[build-simulator] 错误：$($_.Exception.Message)" -ForegroundColor Red
    exit 1
}