# 依赖清单、精简与恢复

本分支把体积大、来源或再分发条款未在仓库内确认的构建依赖移出 Git，同时保留生成源码，使普通 clone 不恢复依赖也能进行 Keil 源码阅读和 Host 测试；需要编译 Keil、构建模拟器或运行 TouchGFX Designer 时，用脚本从本机安装恢复。

## 1. 依赖分层

| 类别 | 路径 | 是否跟踪 | 用途 |
|---|---|---|---|
| 应用源码 | `Core/`、`TouchGFX/gui/`、`Assistant/`、`Tests/` | 是 | 业务、页面、电脑中转和测试 |
| ST HAL / CMSIS | `Drivers/` | 是 | STM32U5 HAL、CMSIS Core 和设备头文件 |
| TouchGFX 生成源码 | `TouchGFX/generated/` | 是 | 界面布局、字体位图、图片、文本和模拟器胶水 |
| Keil 链接库与框架 | `Middlewares/ST/touchgfx/` | 否 | Keil 的 Cortex-M33/Keil6/wchar16 库、模拟器库和 Designer 工具 |
| 原始字体 | `TouchGFX/assets/fonts/*.ttf` | 否 | Designer 重新生成字体位图的输入 |
| TouchGFX 环境 | 外部安装目录的 `MinGW\`、Ruby | 否 | 32 位模拟器编译、文本/图片转换 |
| 构建工具 | Keil MDK、TouchGFX Designer、Python、Android SDK | 否 | 构建、页面检查、Host 测试和 APK |

## 2. 记录版本

| 组件 | 本次验证版本 / 证据 |
|---|---|
| STM32U575 HAL | `__STM32U5xx_HAL_VERSION_MAIN/SUB1/SUB2` = 1.2.0 |
| CMSIS Core | `__CM_CMSIS_VERSION_MAIN/SUB` = 5.3 |
| STM32U5 CMSIS Device | `__STM32U5_CMSIS_VERSION` = 1.2.0 |
| Keil 设备支持包 | 工程 `<PackID>` = `Keil.STM32U5xx_DFP.2.2.1` |
| TouchGFX | `TOUCHGFX_VERSION` = 42102，即 4.21.2 |
| TouchGFX 环境编译器 | `g++ (i686-win32-dwarf-rev0, Built by MinGW-W64 project) 7.3.0` |
| TouchGFX 环境 Ruby | `ruby 3.0.2p107`（x64-mingw32） |
| Keil MDK | MDK Plus 5.39，工程 `pCCUsed` = V6.21::ARMCLANG |
| Python / Pillow | Python 3.12.14 / Pillow 12.3.0（本次验证环境） |
| Android 构建 | JDK 21.0.10；SDK build-tools 36.1.0；platform android-36.1 |

TouchGFX 4.21.2 的官方发行来源是 STMicroelectronics TouchGFX Designer 4.21.2。由于 TouchGFX 本地安装根目录没有随附根 `LICENSE` 文件，`Version.hpp` 又写明“若无 LICENSE 文件则按 AS-IS 提供”，本次没有把它当作可确认再分发的依赖提交到 Git。TouchGFX 版本、官方发行渠道和授权确认项见根目录的 [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)。

## 3. 精简前后

| 项目 | 基线（V2.00） | 本分支默认状态 |
|---|---:|---:|
| Git 跟踪的 TouchGFX 框架/库/工具 | 546 个文件，220.82 MiB | 0（外部恢复） |
| Git 跟踪的原始 TTF | 4 个文件，46.21 MiB | 0（恢复 2 个实际引用字体） |
| Git 跟踪的 `TouchGFX/generated/user.config` | 1 个文件，54 B | 0（忽略） |
| 外部恢复的 TouchGFX 最小子集 | — | 499 个文件，21.32 MiB |
| 外部恢复的 TTF | — | 2 个文件，15.92 MiB |
| Git 跟踪内容（含文档和脚本） | 945 个文件，279.59 MiB | 见 [VERIFICATION.md](VERIFICATION.md) 的最终统计 |

基线目录中还包含 14.10 MiB 的 Keil 编译中间/输出和 17.16 MiB 的模拟器编译输出；它们本来就不在 Git 中。`TouchGFX/build` 和 `MDK-ARM/29-1_STM32U575_TouchGFX_View_Text/` 都由 `.gitignore` 管理。

## 4. TouchGFX 子集

默认恢复的 TouchGFX 4.21.2 内容：

- `framework/include`、`framework/source`：Keil include 和 GCC 模拟器源码。
- `framework/tools/textconvert`、`videoconvert`：Designer 文本和视频转换。
- `framework/tools/fontconvert/build/win/fontconvert.out`。
- `framework/tools/imageconvert/build/win/imageconvert.out` 和 `build/msvs/ImageConvert.exe`。
- `lib/core/cortex_m33/Keil6.x/touchgfx_core_wchar16.lib`：Keil 链接的唯一库。
- `lib/win/mingw32/libtouchgfx.a`、`lib/sdl2/win32/`：GCC 模拟器。
- `3rdparty/libjpeg/include`、`3rdparty/libjpeg/lib/win32/` 和 `README`：模拟器 JPEG 支持及许可文本。

被移出默认集合的内容及原因：

| 内容 | 原因 |
|---|---|
| `cortex_m0`、`cortex_m4f`、`cortex_m7` 库 | 本工程只使用 Cortex-M33 |
| `IAR`、`gcc` 的 Cortex-M33 库 | Keil 工程只引用 Keil6.x/wchar16 |
| `wchar32` 库 | 当前生成的字体和工程使用 wchar16 |
| `lib/linux`、Linux 工具 | 不构建 Linux 模拟器 |
| `lib/win/msvs` | 本机没有 Visual Studio；需要 MSVC 模拟器时用 `-Full` 恢复 |
| `os/` | 当前目标不引用该目录 |
| 未使用的字体 `Deng.ttf`、`Dengl.ttf` | `texts.xml` 没有 Typography 引用 |
| `TouchGFX/generated/user.config` | 包含本机 TouchGFX 安装路径的 Designer 本地状态 |

如果用户需要 Visual Studio 模拟器或其他编译器，运行 `restore-deps.ps1 -Full` 恢复完整 TouchGFX 树；不要把这些体积大的内容重新提交到 Git。恢复完整 TouchGFX 后，MSVS 模拟器还需要 `PlatformToolset` 对应的 `lib/win/msvs/libtouchgfx_vXXX.lib`；完整树已经包含这些文件。

## 5. 恢复脚本

```powershell
$env:TOUCHGFX_PATH = '<TouchGFX 4.21.2 的 framework/lib/3rdparty 根目录>'
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -Check
```

- 不传 `-TouchGFXPath` 时读取环境变量 `TOUCHGFX_PATH`；两者都没有则报错。
- 字体默认从 `%WINDIR%\Fonts` 读取；可用 `-FontsPath` 指定。
- `-Check` 只校验，不复制。
- `-Force` 强制覆盖。
- `-Strict` 把字体哈希不一致视为错误。
- `-Full` 复制完整 TouchGFX 树，用于 MSVC、其他内核或其他编译器。
- 脚本可重复运行；目标文件与源文件 SHA-256 一致时跳过。

默认恢复的 499 个框架文件和 2 个 TTF 共 37.24 MiB；加上跟踪内容后，不含编译输出的工作区大小约 50 MiB，见验证报告。TouchGFX 环境本身（MinGW + Ruby）是外部工具，不计入仓库或工作区；本次验证环境约 888.76 MiB。

## 6. Designer 重新生成后的行为

`tgfx generate` 会做三件容易忽略的事：

1. 重新生成 `TouchGFX/generated/`，并重写 `config/gcc/app.mk` 和 `config/msvs/Application.props` 中的本机环境路径；
2. 把完整 TouchGFX 4.21.2 树复制回 `Middlewares/ST/touchgfx/`，因此工作区会临时增加到包含 220.82 MiB 框架；
3. 生成 `Middlewares/ST/touchgfx_backup*` 备份，重复运行会继续追加带数字后缀的目录。

因此重新生成后运行：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\trim-touchgfx.ps1
```

该脚本删除其他内核/编译器/Linux/MSVC 库、删除 `touchgfx_backup*`、删除 `TouchGFX/generated/user.config`，并把 `touchgfx_env` 和 `TouchGFXEnvPath` 恢复为工程内相对路径。它不修改用户源码。`scripts/regenerate-touchgfx.ps1` 已把 `tgfx generate` 和该清理步骤串起来。

## 7. 字体

`texts.xml` 实际引用：

- `Dengb.ttf`：`Typography_00`、`PanelNumber`、`Watch24`、`Watch32`、`Watch48`。
- `verdana.ttf`：`Default`、`Large`、`Small`。

`Deng.ttf`、`Dengl.ttf` 未被任何 Typography 引用，已从 Git 和恢复集合移除。恢复脚本校验的 SHA-256：

- `Dengb.ttf`：`236DF24BE867E527BDF810D00EB5C38F18244E776238A9F5CA937363267A9169`
- `verdana.ttf`：`6A8481FE107EE547893C018B13DBA291C2020BEC3DE5DA6525D9AC09F6BC2105`

本次恢复所用的 Windows 系统字体与上述哈希一致。详细说明和许可提示见 [TouchGFX/assets/fonts/README.md](../TouchGFX/assets/fonts/README.md)。

## 8. 字体警告与孤立文本

基线重新生成时，`texts.xml` 里的 `542D16`（`Small`，Verdana 16，内容“水平仪”）导致 3 个中文字符在 Verdana 中缺字警告。该文本Id没有出现在 `.touchgfx` 工程或任何生成页面代码中，是孤立条目；页面上的“水平仪”使用 Dengb 16，渲染正常。本次删除该孤立条目，重新生成不再出现缺字警告；可见页面在模拟器中复核通过。
