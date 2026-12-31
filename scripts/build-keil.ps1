#requires -Version 5.1
<#
.SYNOPSIS
调用 Keil MDK 的 UV4.exe 对工程做全量重建，并解析编译结果。

.DESCRIPTION
使用 UV4.exe -r 重建 MDK-ARM 工程。工程本身希望 0 错误、1 条 TouchGFX 生成代码警告。
脚本会在 Core\Inc\watch_local.h 存在时给出警告：该文件含本机配置，生成的固件不要分发。

.PARAMETER Uv4Path
UV4.exe 路径。也可用环境变量 KEIL_UV4。

.PARAMETER RepoRoot
工程根目录。默认是脚本所在目录的上一级。

.PARAMETER LogPath
Keil 构建日志路径。默认写入 %TEMP%\watch-keil-build.log，避免污染工作树。
#>
[CmdletBinding()]
param(
    [string]$Uv4Path = '',
    [string]$RepoRoot = '',
    [string]$LogPath = ''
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
    $project = Join-Path $RepoRoot 'MDK-ARM\29-1_STM32U575_TouchGFX_View_Text.uvprojx'
    if (-not (Test-Path -LiteralPath $project)) {
        throw "RepoRoot 未指向本工程：$RepoRoot"
    }

    if ([string]::IsNullOrWhiteSpace($Uv4Path)) {
        if (-not [string]::IsNullOrWhiteSpace($env:KEIL_UV4)) {
            $Uv4Path = $env:KEIL_UV4
        } else {
            throw '请用 -Uv4Path 指定 UV4.exe，或设置环境变量 KEIL_UV4。'
        }
    }
    if (-not (Test-Path -LiteralPath $Uv4Path -PathType Leaf)) {
        throw "UV4.exe 不存在：$Uv4Path"
    }
    if ([string]::IsNullOrWhiteSpace($LogPath)) {
        $LogPath = Join-Path $env:TEMP 'watch-keil-build.log'
    }
    $logDirectory = Split-Path -Parent $LogPath
    if (-not [string]::IsNullOrWhiteSpace($logDirectory) -and -not (Test-Path -LiteralPath $logDirectory)) {
        New-Item -ItemType Directory -Path $logDirectory -Force | Out-Null
    }

    $localConfig = Join-Path $RepoRoot 'Core\Inc\watch_local.h'
    if (Test-Path -LiteralPath $localConfig) {
        Write-Warning '发现 Core\Inc\watch_local.h。该构建会包含本机热点/PIN/主机地址，生成的 HEX/AXF 不要分发。'
    } else {
        Write-Host '[build-keil] 未发现 watch_local.h；使用公开默认配置构建。'
    }

    Write-Host "[build-keil] $Uv4Path -r $project"
    $process = Start-Process -FilePath $Uv4Path -ArgumentList @('-r', $project, '-j0', '-o', $LogPath) -PassThru -Wait
    if (-not (Test-Path -LiteralPath $LogPath)) {
        throw "Keil 未生成日志：$LogPath"
    }
    $logText = Get-Content -LiteralPath $LogPath -Raw
    $sizeLine = [regex]::Match($logText, 'Program Size:[^\r\n]*').Value
    $resultLine = [regex]::Match($logText, '"[^\r\n]*\.axf"[^\r\n]*-\s*\d+\s+Error\(s\),\s*\d+\s+Warning\(s\)\.').Value
    if ($sizeLine) { Write-Host "[build-keil] $sizeLine" }
    if ($resultLine) { Write-Host "[build-keil] $resultLine" }
    Write-Host "[build-keil] 日志：$LogPath"

    if ($logText -match '\b0 Error\(s\)') {
        exit 0
    }
    throw "Keil 构建有错误，UV4 退出码 $($process.ExitCode)。"
}
catch {
    Write-Host "[build-keil] 错误：$($_.Exception.Message)" -ForegroundColor Red
    exit 1
}