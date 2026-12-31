#requires -Version 5.1
<#
.SYNOPSIS
用 TouchGFX Designer 4.21.2 CLI 重新生成代码和资源，并清理本机路径、完整框架和备份。

.DESCRIPTION
tgfx generate 会重新生成 generated/gui_generated、fonts、images、texts 等文件，
同时把本机 TouchGFX 4.21.2 环境路径写入 config/gcc/app.mk 和 config/msvs/Application.props，
并把完整 TouchGFX 树复制回 Middlewares/ST/touchgfx，生成 touchgfx_backup* 备份。
默认在生成后调用 trim-touchgfx.ps1，把工作树裁剪回最小构建集合并恢复相对环境路径。
需要保留完整框架或备份时使用 -SkipTrim。

.PARAMETER TgfxPath
TouchGFX Designer 的 tgfx.exe 路径。也可用环境变量 TOUCHGFX_TGFX。

.PARAMETER RepoRoot
工程根目录。默认是脚本所在目录的上一级。
#>
[CmdletBinding()]
param(
    [string]$TgfxPath = '',
    [string]$RepoRoot = '',
    [switch]$SkipTrim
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
    if (-not (Test-Path -LiteralPath (Join-Path $RepoRoot 'TouchGFX\29-1_STM32U575_TouchGFX_View_Text.touchgfx'))) {
        throw "RepoRoot 未指向本工程：$RepoRoot"
    }

    if ([string]::IsNullOrWhiteSpace($TgfxPath)) {
        if (-not [string]::IsNullOrWhiteSpace($env:TOUCHGFX_TGFX)) {
            $TgfxPath = $env:TOUCHGFX_TGFX
        } else {
            throw '请用 -TgfxPath 指定 TouchGFX Designer 4.21.2 的 tgfx.exe，或设置环境变量 TOUCHGFX_TGFX。'
        }
    }
    if (-not (Test-Path -LiteralPath $TgfxPath -PathType Leaf)) {
        throw "tgfx.exe 不存在：$TgfxPath"
    }

    $project = Join-Path $RepoRoot 'TouchGFX'
    Write-Host "[regenerate-touchgfx] 运行 $TgfxPath generate -p $project -v"
    & $TgfxPath generate -p $project -v
    $generateExit = $LASTEXITCODE
    if ($generateExit -ne 0) {
        throw "tgfx generate 返回 $generateExit。"
    }

    if (-not $SkipTrim) {
        $trim = Join-Path $PSScriptRoot 'trim-touchgfx.ps1'
        if (-not (Test-Path -LiteralPath $trim)) {
            throw "缺少清理脚本：$trim"
        }
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $trim -RepoRoot $RepoRoot
        if ($LASTEXITCODE -ne 0) {
            throw "trim-touchgfx.ps1 返回 $LASTEXITCODE。"
        }
    } else {
        Write-Warning '已使用 -SkipTrim：工作树包含完整 TouchGFX 树、备份和本机环境路径，请勿直接提交。'
    }

    Write-Host '[regenerate-touchgfx] 完成。'
    exit 0
}
catch {
    Write-Host "[regenerate-touchgfx] 错误：$($_.Exception.Message)" -ForegroundColor Red
    exit 1
}