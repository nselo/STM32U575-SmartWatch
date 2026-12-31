# 验证记录

验证日期：2026-12-18。基线：正式版 `main` 的 `V2.00`；工作分支：`V2.00`。本记录只写实际执行过的内容；未实测项在第 8 节单独列出。

## 1. 基线与最终统计

| 项目 | 基线（V2.00） | 本分支（精简版 / 干净复核后） |
|---|---:|---:|
| Git 跟踪文件数 | 945 | 409 |
| Git 跟踪内容 | 293,173,391 B（279.59 MiB） | 13,263,747 B（12.65 MiB） |
| `Middlewares/ST/touchgfx` | 546 个文件，220.82 MiB | 不再跟踪；默认恢复 499 个文件，21.32 MiB |
| `TouchGFX/assets/fonts` 原始 TTF | 4 个文件，46.21 MiB | 不再跟踪；恢复 2 个文件，15.92 MiB |
| 共享 Git 对象（主仓库） | 1515 个对象，count 94.19 MiB；`.git` 94.73 MiB | 1566 个对象，pack 68.72 MiB；`.git` 69.24 MiB（提交后自动打包） |
| 工作区总大小（含构建输出） | 946 个文件，279.59 MiB（无构建输出） | 1462 个文件，81.33 MiB（干净复核；交付工作树约 81.38 MiB） |
| 工作区总大小（不含构建输出） | 279.59 MiB | 911 个文件，49.89 MiB（干净复核） |
| 默认恢复后依赖 | — | TouchGFX 21.32 + 字体 15.92 = 37.24 MiB |
| Keil 编译输出目录 | — | 14.10 MiB（308 个文件） |
| 模拟器构建目录 `TouchGFX/build` | — | 17.16 MiB（234 个文件） |
| Android 构建输出 | — | 0.08 MiB（8 个文件，已忽略；干净复核） |

说明：工作区总大小会随编译输出变化；`Middlewares/ST/touchgfx`、`TouchGFX/assets/fonts`、`TouchGFX/build`、Keil 输出目录、Android `build/` 和 `Assistant/__pycache__` 均为 `.gitignore` 内容，不属于 Git 跟踪内容。跟踪统计对应提交 精简版；本验证文档的后续更新会带来少量字节变化，最终提交以 `git ls-files` 为准。

跟踪内容的分类口径：

| 类别 | 大小 |
|---|---:|
| 保留的 Host/驱动第三方源码（`Drivers/`，HAL/CMSIS） | 8.69 MiB |
| TouchGFX 生成源码及工程文件（`TouchGFX/`，其中生成目录 3.06 MiB） | 3.48 MiB |
| 应用、Assistant、Tests、MDK 工程、文档、脚本等 | 约 0.48 MiB |
| 合计（Git 跟踪内容） | 12.65 MiB |
| 外部恢复依赖 | 37.24 MiB |
| 构建输出（Keil + 模拟器 + Android + Python 缓存） | 约 31.34 MiB |
| 工作区合计 | 81.33 MiB |

本表记录精简阶段的测试数据。公开快照额外排除了 IDE 调试配置和生成缓存，签名口令改为交互输入。

## 2. 基线编译和模拟器

以 `V2.00` 的干净 detached worktree 验证，未修改三个现有版本：

- Keil MDK 5.39 / Arm Compiler 6.21：0 错误，1 警告。日志：`Code=218768 RO-data=395008 RW-data=153796 ZI-data=110236`。警告为 TouchGFX 生成代码的 `unknown attribute 'zero_init' ignored`。
- Keil map：ER_IROM1 613,776 B；RW_IRAM1 264,032 B；RW 压缩装载 1,336 B；Total ROM 615,112 B（600.70 KiB）。
- Windows 模拟器使用 TouchGFX 环境自带 32 位 MinGW GCC 7.3.0 构建成功，`simulator.exe` 4,300,022 B。系统 64 位 GCC 和 Dev-C++ 的旧工具链与 32 位 `libtouchgfx.a` 不匹配，不能作为本工程模拟器的构建工具。

## 3. 最终 Keil 构建

命令：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-keil.ps1 -Uv4Path <UV4.exe>
```

结果：0 错误，1 警告。日志：

```text
Program Size: Code=218768 RO-data=395004 RW-data=153796 ZI-data=110236
"...axf" - 0 Error(s), 1 Warning(s).
```

警告仍是 TouchGFX 生成代码的 `zero_init` 属性，未通过改生成代码掩盖。

口径说明：

- 按 Keil 构建日志的惯用统计，Flash ≈ Code + RO + RW = 218,768 + 395,004 + 153,796 = 767,568 B（749.58 KiB）。
- 按 map 的实际装载口径：ER_IROM1 613,772 B + RW 压缩装载 1,336 B = 615,108 B（600.69 KiB）；`Total RO Size` 为 613,772 B。
- RAM = RW + ZI = 153,796 + 110,236 = 264,032 B（257.84 KiB）。

工程配置为 2 MiB Flash、768 KiB RAM。上面的 `Program Size` 和 map 口径不同，不能混用；实际可用连续堆、启动栈和链接脚本保留区请以 map 为准。本次没有上板测量 CPU 频率、栈用量或功耗。

## 4. 依赖恢复与 TouchGFX 重新生成

- `scripts/restore-deps.ps1` 从本机 TouchGFX 4.21.2 安装恢复 501 个文件（499 个框架文件 + 2 个字体）成功；重复运行复制 0 个文件，`-Check` 通过。
- `scripts/regenerate-touchgfx.ps1` 执行 `tgfx generate -p TouchGFX -v` 成功。生成后由 `trim-touchgfx.ps1` 删除完整框架、备份和 `user.config`，并恢复相对环境路径。
- 基线重新生成曾出现 3 个中文字符缺字警告，来源是未被引用的 `texts.xml` 条目 `542D16`（Verdana 16）；删除后重新生成无该警告，模拟器可见页面中文正常。
- Designer 重新生成会把完整 220.82 MiB TouchGFX 树和 `touchgfx_backup*` 写回工作区，并在 `config/gcc/app.mk`、`config/msvs/Application.props` 写入本机环境路径；这是工具行为，不是提交内容。清理后的工作区大小和备份大小见第 7 节。
- 生成前后 `TouchGFX/generated` 的差异仅为删除孤立文本对应的键、数据和缓存；可见 UI 布局、字体位图和图片未被改变。
- `tgfx generate` 的 `update_project` 把 `AIScreen.cpp` 加入 MSVC 模拟器项目，并重排 Keil 工程中的同名条目；这些生成工具更新已随分支保留。

## 5. 模拟器页面检查

构建命令：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-simulator.ps1 -EnvPath <TouchGFX Environment>
```

构建成功。启动后通过鼠标点击逐页检查，按 F3 保存 320×240 帧缓冲；以下 18 个状态实际检查过：

| 页面/状态 | 观察 |
|---|---|
| 开机页 | ST + group5 标识；随后自动进入主页 |
| 主页 | 时间、日期、AI 图标、三格网络状态、卡皮巴拉背景 |
| 菜单 | 水平仪、秒表、控制设备、健康、设置、环境六入口 |
| 水平仪 | 初始 0.0°/0.0°、气泡在中心；拖动后约 8.0°/7.6°、气泡偏移；校准后回到 0.0°/0.0° |
| 秒表 | 初始 00:00.00；点开始后计时约 00:01.45，显示暂停按钮 |
| 控制设备 | 默认界面；滑块和四个开关可操作，截图状态为风扇 58%、四个开关均显示开启 |
| 健康 | 初始 `--`/`--`；开始测量后显示 77 bpm、99% 和红外波形 |
| 环境 | 26.6 °C、57%、333 lx |
| 设置 | 日期与时间、24 小时制、显示秒数、触控提示音、关于设备、WiFi 入口 |
| 日期与时间 | 年/月/日/时/分加减、系统时间、保存 |
| 关于设备 | Group5、2.00、STM32U575RIT6、320×240、TouchGFX 4.21.2 |
| 设置-WiFi | PC 键盘、SSID/Key 输入区、Off、Join；模拟器状态显示 Simulator |
| AI | PC + PIN 输入界面和 START；模拟器不能执行真实语音/API 链路 |

模拟器数据来自 `WatchDemo`，不能证明实际传感器、按键、GPIO、WiFi 或云端行为。截图是本次验证工作区的检查产物，没有作为二进制文件提交。

## 6. Host 测试和 Android 构建

C 主机测试（`gcc -std=c99 -ICore/Inc`）：

```text
wifi_host   PASS: AT timeout, rejected input, join, IP, UTC+8, invalid clock, disconnect, unsupported SNTP
profile_host PASS: private profile boot, join, AI opens before SNTP, Off disables rejoin
ai_host     PASS: debounce, hold, TCP prompts, segmented IPD, stale ID, ASK, pages, cancel, timeout
```

Python：

```text
test_bridge.py  PASS: PIN, voice controls, stale IDs, MCU-only submit, question and answer raster
test_loopback.py PASS: C firmware + Python TCP relay + mock phone: 3 pages matched byte-for-byte
```

`test_loopback.py` 使用本次编译的 `Tests/ai_loopback.c`，没有调用真实 DeepSeek API。`test_bridge.py` 使用固定的测试夹具 PIN，不代表真实配对码。

Android APK 构建（可选，额外验证）：JDK 21.0.10、build-tools 36.1.0、platform android-36.1，`build.ps1` 返回 0，`apksigner verify` 通过 v1/v2/v3 签名验证，APK 大小 16,786 B。javac 对 `-source 8 -target 8` 给出 4 条过时选项警告。APK 和本地演示密钥都没有进入 Git；手机语音识别未在设备上实测。

## 7. 干净目录复核

验证对象是提交 `精简版` 的 detached worktree：409 个跟踪文件、12.65 MiB，目录中没有 `Middlewares/ST/touchgfx`、原始 TTF、构建输出或 `watch_local.h`。复核顺序和结果如下（命令中的本机工具路径用参数传入，不写入仓库）：

```powershell
powershell -File scripts\restore-deps.ps1 -TouchGFXPath <TouchGFX 4.21.2>
powershell -File scripts\restore-deps.ps1 -Check
powershell -File scripts\regenerate-touchgfx.ps1 -TgfxPath <tgfx.exe> -SkipTrim
powershell -File scripts\trim-touchgfx.ps1
powershell -File scripts\build-keil.ps1 -Uv4Path <UV4.exe>
powershell -File scripts\build-simulator.ps1 -EnvPath <TouchGFX Environment>
```

| 步骤 | 结果 |
|---|---|
| 恢复依赖 | 复制 501 个文件、37.24 MiB；工作区 911 个文件、49.89 MiB；`-Check` 通过 |
| TouchGFX 重新生成（未 trim） | 成功，无字体缺字警告；工作区 1458 个文件、270.71 MiB；完整框架 220.82 MiB；备份 `touchgfx_backup` 21.32 MiB（499 个文件）；跟踪文件仅 `config/gcc/app.mk`、`config/msvs/Application.props` 两处环境路径变化，没有 `TouchGFX/generated` 源码差异 |
| 执行 trim | 删除完整框架、备份和 `user.config`，恢复相对环境路径；工作区回到 911 个文件、49.89 MiB；`git status` 干净 |
| Keil 构建 | 0 错误、1 警告；`Code=218768 RO=395004 RW=153796 ZI=110236` |
| 模拟器构建 | 32 位 MinGW GCC 7.3 构建成功；重复 18 个页面/状态检查，结果与主工作树一致 |
| Host 测试 | `wifi_host`、`profile_host`、`ai_host` 均 PASS |
| Python 测试 | `test_bridge.py`、`test_loopback.py` 均 PASS，后者 3 页逐字节一致 |
| Android 构建 | 返回 0；APK 16,786 B；v1/v2/v3 签名验证通过；javac 4 条过时选项警告 |
| 构建/测试后的工作区 | 1462 个文件、81.33 MiB；`git status` 干净；跟踪内容个人路径扫描无匹配 |
| 清理 | 验证用 detached worktree 已删除；三个现有版本（release-v200、Demo、ntp-test）未被改动 |

本次干净复核的模拟器截图保存到验证工作区，没有提交到 Git。

## 8. 未实测 / 无法由本次环境证明的事项

- 上板烧录、Keil Verify、SWD 调试、供电和电池走时；
- 屏幕、触摸、SHT20/SI7006、AP3216C、MPU6050、MAX30102 的实物采样和精度；
- PC4/PC13 LED、PC7 马达、PA15 蜂鸣器、PC6 风扇 PWM 和 PA12 实体键；
- ESP8266 AT 固件、热点连接、局域网 TCP、SNTP 校时；
- Android 手机上的麦克风权限、系统语音识别和前台连接；
- 真实 DeepSeek API 鉴权、额度、网络和响应；
- 帧率、栈余量、功耗、热表现和长期稳定性；
- MSVC/Visual Studio 模拟器构建（本机没有 Visual Studio）。

这些项目在原理和代码上保留，但本次只完成了可编译/可仿真的本地验证。
