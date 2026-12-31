# Group5 STM32U575 智能手表 V2.00

基于 STM32U575RIT6 的课程嵌入式智能手表。裸机主循环 + 中断，TouchGFX 4.21.2 界面，ESP8266 AT 联网，Python 中转，Android 语音识别，DeepSeek 问答。屏幕为 320×240 横屏，工程保留 8 KiB 栈。

本仓库提供正式版 V2.00 的独立源码快照。首次构建请先阅读 [依赖恢复](docs/DEPENDENCIES.md) 和 [构建步骤](docs/BUILD.md)。个人配置默认留空。第三方授权范围见 [第三方说明](THIRD_PARTY_NOTICES.md)。

## 功能

- 开机 ST/group5 标识、卡皮巴拉主页、六宫格菜单；
- 设置、日期时间与 RTC、秒表；
- 环境光、温湿度、MPU6050 双轴水平仪、气泡与归零；
- MAX30102 波形、心率、血氧和最近有效值（`Last`）；
- 两路 LED、风扇 PWM、振动马达、有源蜂鸣器；
- WiFi、SNTP 校时、设置页 PC+SSID/Key 键盘；
- AI 实体键、首页 AI 图标、Android 语音识别、Python 中转、DeepSeek 问答、288×120 中文点阵分页。

正式版保留的这些页面和状态在模拟器中逐页检查过；硬件、无线、语音和真实云端链路本次未实测，详见 [docs/VERIFICATION.md](docs/VERIFICATION.md)。

## 快速开始

需要 Keil MDK 5.39、TouchGFX Designer 4.21.2、TouchGFX Environment（32 位 MinGW GCC 7.3.0 + Ruby）、Python 3.10+（Pillow）。路径通过环境变量或脚本参数传入，不在仓库中写死。

```powershell
$env:TOUCHGFX_PATH = '<TouchGFX 4.21.2 的 framework/lib/3rdparty 根目录>'
$env:TOUCHGFX_ENV  = '<TouchGFX Environment 根目录>'
$env:TOUCHGFX_TGFX = '<TouchGFX Designer 的 tgfx.exe>'
$env:KEIL_UV4      = '<Keil MDK 的 UV4.exe>'

powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -Check
powershell -ExecutionPolicy Bypass -File scripts\build-keil.ps1
powershell -ExecutionPolicy Bypass -File scripts\build-simulator.ps1
```

重新生成 TouchGFX 代码/资源时：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\regenerate-touchgfx.ps1
```

该脚本会运行 `tgfx generate`，再调用 `trim-touchgfx.ps1` 清理完整框架、备份和本机路径。详细命令、Host 测试和 Android 构建见 [docs/BUILD.md](docs/BUILD.md)。

## 硬件接线

完整引脚、I²C 地址、串口跳线和供电说明见 [docs/HARDWARE.md](docs/HARDWARE.md)。要点：

| 功能 | 引脚/地址 |
|---|---|
| I²C1 | PB6 SCL、PB7 SDA；FT6336G 0x38、MPU6050 0x69/0x68、SHT20 兼容 0x40、AP3216C 0x1E、MAX30102 0x57 |
| UART5 | PC12 TX、PD2 RX，115200 8N1，ESP-12F；S2/S3 接 1–2，S4 接 1–2（正常） |
| SPI1 / LCD | PA5 SCK、PA6 MISO、PA7 MOSI；PA4 DC、PA8 LCD 复位 |
| 触摸 | PA11 复位、PB5 中断（当前轮询）；I²C1 0x38 |
| 输出 | PC4 LED1、PC13 LED3、PC6 风扇、PC7 马达、PA15 蜂鸣器 |
| 按键/SWD | PA12 USER 低有效；PA13/PA14 SWD |
| 普通调试串口 | PA9/PA10 USART1 预留，当前未初始化；核心板 J6 选择 CH340E 或 ST-Link VCP |

改跳线前断电，并按实物丝印和原理图核对；本项目没有替维护者做硬件实测。

## 软件架构

- 主循环：`MX_TouchGFX_Process` → `watch_service` → `wifi_service` → `ai_service` → RTC 更新；
- 中断：SysTick 1 ms、TIM16 5 ms（每 4 次 VSYNC）、TIM17 100 ms（每 10 次更新时间标志）、UART5、EXTI12；
- 时钟：MSI 48 MHz → PLL → 160 MHz；RTC 使用 LSI；没有 RTOS；
- 页面、传感器算法、AI 协议、SNTP 和源码导航见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

## WiFi 与 AI 配置

公开克隆默认在设置页手动输入热点和 PIN。本机预设必须放进被 `.gitignore` 忽略的 `Core/Inc/watch_local.h`；模板在 `Core/Inc/watch_profile.h`：

```c
#define WATCH_LOCAL_SSID "YOUR_HOTSPOT"
#define WATCH_LOCAL_KEY  "YOUR_PASSWORD"
#define WATCH_LOCAL_IP   "YOUR_PC_IPV4"
#define WATCH_LOCAL_PIN  "YOUR_6_DIGITS"
```

只在自己的开发板使用包含该配置的固件；不要提交或分发带配置的 HEX/AXF/APK。没有 `watch_local.h` 时固件使用公开默认值，Keil 构建已实测通过。

电脑端：

- 双击 `Assistant/start.cmd`，或阅读 [Assistant/README.md](Assistant/README.md)；
- 安装 Python 3.10+ 和 `python -m pip install -r Assistant/requirements.txt`（Pillow）；
- 没有 `DEEPSEEK_API_KEY` 时 `relay.py` 进入离线 `DEMO`，回答为本地测试内容；
- 真实模式通过 HTTPS 请求 DeepSeek，密钥只放电脑环境变量，不能写入单片机、Android 或 Git；
- 手机端 APK 用 `Assistant/Android/build.ps1` 构建（传入 `-Sdk`/`-Jdk` 或设置 `ANDROID_HOME`/`JAVA_HOME`），手机和手表连接同一局域网；Android 语音识别、麦克风权限和真实云端链路需要设备实测。

本地 TCP 8765 为明文，PIN 只用于课堂配对，不是加密；不要在公网映射 8765。

## 模拟器与测试

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-simulator.ps1
.\TouchGFX\build\bin\simulator.exe
```

模拟器必须用 TouchGFX Environment 的 32 位 MinGW；页面使用演示数据。启动后按 `F3` 保存截图、`F5` 回启动页、`Esc` 退出。Host 测试命令：

```powershell
gcc -std=c99 -ICore\Inc Tests\wifi_host.c -o wifi_host.exe
.\wifi_host.exe
gcc -std=c99 -ICore\Inc Tests\profile_host.c -o profile_host.exe
.\profile_host.exe
gcc -std=c99 -ICore\Inc Tests\ai_host.c -o ai_host.exe
.\ai_host.exe
cd Assistant
python test_bridge.py
python test_loopback.py ..\ai_loopback.exe
```

全部命令、Keil 日志口径、Flash/RAM 和页面检查结果见 [docs/VERIFICATION.md](docs/VERIFICATION.md)。

## 常见故障

| 现象 | 优先检查 |
|---|---|
| 模拟器链接报 32 位库不兼容 | 不要用 64 位系统 GCC；改用 `$env:TOUCHGFX_ENV\MinGW` 的 7.3.0 |
| 模拟器 Makefile 报空格错误 | 工程路径不能含空格 |
| TouchGFX 重新生成后工作区突然变大 | Designer 写回完整框架和备份；运行 `scripts\trim-touchgfx.ps1` |
| 重新生成出现字体缺字警告 | 恢复原始字体并核对哈希；确认 `texts.xml` 没有孤立文本 |
| Keil Verify Failed | 保存首个失败地址和期望值，检查供电、SWD、Flash 算法和链接地址；未定位前不要全擦 |
| 触摸失效 | 检查主循环、I²C 超时、PA11、0x38 和坐标变换 |
| 健康页一直 `--`/`Last` | 检查手指遮光、红外信号范围、FIFO 溢出和 200 点窗口 |
| 水平仪不动 | 检查 MPU6050 地址 0x69/0x68、总幅值阈值和归零；实机与模拟器状态不同 |
| 风扇低档不转 | 检查 PC6 波形、350 ms 起转、供电和最低维持占空比 |
| `No AT reply` | 检查 UART5、TX/RX、S2/S3/S4、模块供电、AT 固件和 115200 |
| `Join failed` | 检查 2.4 GHz、SSID 大小写/空格和密码 |
| `Online no NTP` | 检查公网、DNS、SNTP 指令；局域网通信可能仍正常 |
| `Check phone and WiFi` | 检查电脑 IPv4、TCP 8765、防火墙、网络隔离、PIN、手机前台和 `relay.py` |
| AI 永远返回演示回答 | 检查 `start.cmd` 是否在 DEMO；设置 `DEEPSEEK_API_KEY` 后重启服务 |
| `API error` | 检查电脑公网、账号余额、密钥、模型权限和超时 |
| 固件里出现本机热点/PIN | 删除或移走 `Core/Inc/watch_local.h`，重新构建，不要分发旧输出 |

## 仓库结构

```
Core/          MCU 应用、传感器和通信逻辑
Drivers/       STM32U5 HAL、CMSIS（已跟踪）
Middlewares/   TouchGFX 等外部依赖（默认不跟踪，由脚本恢复）
TouchGFX/      Designer 工程、生成源码、GUI、模拟器和目标胶水
MDK-ARM/       Keil 工程
Assistant/     Python 中转、Android 客户端和说明
Tests/         Host C 测试
docs/          依赖、构建、验证、隐私和硬件文档
scripts/       依赖恢复/清理、TouchGFX 重新生成、Keil/模拟器构建脚本
```

## 许可证、隐私与历史

- 第三方组件与待确认项：[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)；
- 个人配置与发布检查：[docs/PRIVACY_REVIEW.md](docs/PRIVACY_REVIEW.md)；
- 自有代码的许可证由维护者决定，本次没有添加总 LICENSE；
- 本仓库仅保留 V2.00 快照，未导入开发分支及旧提交。

## 文档索引

- [docs/HARDWARE.md](docs/HARDWARE.md)：接线、引脚、跳线、传感器地址。
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)：主循环、页面、传感器算法、WiFi/SNTP 和 AI 链路。
- [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md)：依赖清单、精简理由、版本、恢复脚本。
- [docs/BUILD.md](docs/BUILD.md)：依赖恢复、TouchGFX 重新生成、Keil、模拟器、Host 测试、Android。
- [docs/VERIFICATION.md](docs/VERIFICATION.md)：基线/最终指标、实际命令、页面检查和未实测项。
- [docs/PRIVACY_REVIEW.md](docs/PRIVACY_REVIEW.md)：凭据与本地配置。
- [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)：第三方授权证据和限制。
- [Assistant/README.md](Assistant/README.md)：AI 电脑中转和 Android 使用说明。
- [TouchGFX/assets/fonts/README.md](TouchGFX/assets/fonts/README.md)：字体引用和恢复说明。
