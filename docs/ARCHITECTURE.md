# 软件架构与功能

本分支基于正式版 `main` 的 `V2.00`（V2.00）。原理交接文档和答辩 Atlas 主要描述 Demo；本分支没有把 Demo 的隐藏界面、简化健康页或校时测试改动带进来。正式版中 AI 图标、健康页波形、水平仪气泡、设置页完整选项和自动配网逻辑均在源码中保留。

## 1. 一张图看懂系统

```mermaid
flowchart LR
  T[触摸 FT6336G] -->|I2C1| M[STM32U575]
  S[温湿度 / 光照 / 加速度 / PPG] -->|I2C1| M
  K[PA12 实体键] --> M
  R[RTC / SysTick / TIM16 / TIM17] --> M
  M --> G[TouchGFX]
  G -->|SPI1 + DMA| L[ILI9341 320x240]
  M -->|GPIO / 软件 PWM| O[LED / 风扇 / 蜂鸣器 / 马达]
  M <-->|UART5| E[ESP-12F]
  E <-->|局域网 TCP 8765| P[电脑 Python relay]
  A[Android 语音识别] <--> P
  P <-->|HTTPS| D[DeepSeek]
  E <-->|SNTP| N[网络时间服务器]
```

主控读取传感器、运行算法、控制输出并组织界面；ESP8266 负责无线连接；手机负责语音听写；电脑负责 TCP 中转、HTTPS 请求和中文点阵排版。

## 2. 主循环与中断

裸机运行，不使用 RTOS。`Core/Src/main.c` 的主循环依次执行：

1. `MX_TouchGFX_Process`
2. `watch_service`
3. `wifi_service`
4. `ai_service`
5. 检查时间更新标志并读取/刷新 RTC

中断负责时间敏感的工作：SysTick 提供毫秒时基和风扇 PWM 相位、TIM16 产生 TouchGFX VSYNC、TIM17 更新时间标志、UART5 收发电平、EXTI12 记录 USER 键事件。长耗时任务拆成状态机小步骤，但单次 HAL I²C 调用仍可能阻塞，超时为 6 ms。

| 时基 | 触发频率 | 作用 |
|---|---|---|
| SysTick | 1 ms | `HAL_GetTick`、按键计时、风扇软件 PWM |
| TIM16 | 5 ms；每 4 次产生一次 VSYNC | 目标 50 Hz 界面节拍 |
| TIM17 | 100 ms；每 10 次置时间更新标志 | 主循环读取 RTC |
| RTC | 约 1 Hz | 日历和时分秒，使用 LSI，受内部振荡器误差影响 |

主时钟为 MSI 48 MHz 经 PLL1（M=3，N=10，R=1）到 160 MHz。界面目标节拍是 50 Hz，不等于每屏一定能画满 50 帧；实际帧率还受绘制耗时和 SPI 传输影响。

## 3. 页面与功能映射

| 页面/功能 | 正式版实现 | 关键文件 |
|---|---|---|
| 开机标识 | 静态 ST + group5，界面 tick 计数后进入主页 | `TouchGFX/gui/src/bootscreen_screen/` |
| 卡皮巴拉主页 | 时间、日期、秒数、AI 图标、网络状态条 | `homepage_screen/HomePageView.cpp`、`common/WatchDemo.hpp` |
| 菜单 | 水平仪、秒表、控制设备、健康、设置、环境六入口 | `menuscreen_screen/` |
| 设置 | 日期时间、24 小时制、显示秒数、触控提示音、关于设备、WiFi 面板 | `settingsscreen_screen/SettingsScreenView.cpp` |
| 日期时间与 RTC | 年/月/日/时/分加减、系统时间同步、保存到 RTC | `clockscreen_screen/`、`Core/Src/rtc.c` |
| 秒表 | 开始/暂停/继续/复位，百分秒显示和进度条 | `timerscreen_screen/TimerScreenView.cpp` |
| 水平仪 | MPU6050 双轴角度、75%/25% 滤波、归零、气泡限幅 56 像素 | `levelscreen_screen/LevelScreenView.cpp`、`watch_board.c` |
| 健康 | MAX30102 双通道 PPG、92 点红外波形、31 态/Last 最近有效值 | `healthscreen_screen/HealthScreenView.cpp`、`algorithm.c` |
| 环境 | SHT20 兼容温湿度、AP3216C 环境光 | `environmentscreen_screen/EnvironmentScreenView.cpp` |
| 控制设备 | 两路 LED、蜂鸣器、振动马达、风扇滑块和 PWM | `controlscreen_screen/ControlScreenView.cpp` |
| WiFi 与 SNTP | 设置页键盘提交、ESP AT 状态机、UTC+8 校时 | `Core/Src/watch_wifi.c` |
| AI 会话 | 首页入口/PA12 实体键、PC + PIN、监听、提交确认、点阵分页 | `TouchGFX/gui/src/common/AIScreen.cpp`、`Core/Src/watch_ai.c` |
| 中文点阵 | 电脑生成 288×120 单色页，手表分块接收并显示 | `Assistant/relay.py`、`watch_ai.c`、`AIScreen.cpp` |

### 3.1 水平仪

MPU6050 只读取加速度。每约 40 ms 从 0x3B 连读 6 字节，按大端拼成有符号三轴；总幅值过低时丢弃。倾角使用：

```text
θx = atan2(Ax, sqrt(Ay² + Az²)) × 180/π
θy = atan2(Ay, sqrt(Ax² + Az²)) × 180/π
```

代码以 0.1° 为整数单位保存，滤波为上次输出 75% + 新值 25%。校准时把当前滤波角度存入 RAM 零偏，之后减去；断电后丢失。气泡初始左上角 (86,123)，表盘中心 (100,137)；`dx = a/2`、`dy = -b/2`，每 0.2° 约 1 像素，半径超过 56 像素时沿原方向缩到圆边。角度数字独立显示，不被边界截断。

### 3.2 心率、血氧与波形

`watch_measure` 负责 MAX30102 初始化、FIFO 读取与恢复，`watch_pulse` 暴露最近有效值，`algorithm.c` 计算心率和血氧：

- 器件 ID 期望 0x15；红光和红外各 200 点滑动窗口，采样 100 Hz，FIFO 每次最多读 16 组。
- 窗口先凑 200 点，之后保留 150 点，再新增 50 点重算，理想更新间隔约 0.5 秒。
- 心率由峰间距计算；血氧由双波长归一化脉动比查表估计。只接受算法有效且心率 35–220 BPM、血氧 70–100% 的结果。
- 两路数值分别保留最近有效值并显示 `Last`；停止测量或退出页面时结束采样。
- 波形使用最近的 92 个红外点，按 `(值−最小值)×24/(最大值−最小值+1)` 映射高度，每点横向 3 像素；这不是 ECG。仅用于课程演示，未经医疗标定。

### 3.3 环境与输出

- SHT20 兼容流程：0xF3 启动温度转换，至少 95 ms 后读两字节并校验 CRC；0xF5 启动湿度转换，至少 40 ms 后读取；每轮约 1 秒。温度 T = −46.85 + 175.72×raw/65536，湿度 RH = −6 + 125×raw/65536，湿度限制在 0–100%；失败值 −999 标记无效。
- AP3216C 向 0x10 写 0 选量程、向 0x00 写 1 开 ALS；约每 400 ms 从 0x0C/0x0D 读低/高字节，照度约 raw×0.35 lx。
- `watch_apply` 写入 `WatchOutputs`：PC4/PC13 两路 LED、PC7 马达、PA15 蜂鸣器；PC6 风扇由 SysTick 每 1 ms 推进相位，20 个相位构成 20 ms 周期。占空比按 5% 向上取整；从停止启动先全速约 350 ms。百分比是占空比指令，不是测速闭环。

### 3.4 WiFi、SNTP 和 AI

- UART5 115200 8N1，接收中断写入 4096 B 环形缓冲；`wifi_service` 解析 `+IPD` 载荷并按换行分隔应用消息。
- 状态机执行 AT/ATE0、CWMODE=1、CWJAP、CIFSR、CIPSTART、CIPSEND、CIPCLOSE；加入热点超时约 25 秒，取得非零 STAIP 才标记在线。校时使用 UTC+8 和阿里/腾讯 NTP，成功写入 RTC，正常约 6 小时重试，失败约 10 分钟重试。
- 公开克隆默认手动在设置页输入热点；本机预设来自被忽略的 `Core/Inc/watch_local.h`，模板在 `Core/Inc/watch_profile.h`。
- PA12 按键由 EXTI12 只记录下降沿，主循环 30 ms 消抖；短按启动/结束聆听，长按约 900 ms 取消回主页。
- `relay.py` 依据六位 PIN 配对，用 rid 区分会话；手机不能通过 TEXT 直接触发 API，只有手表连接上的 ASK 匹配当前问题和 rid 才提交。电脑生成 288×120、1 bit/像素单色页，每页 4320 B、15 块、每块 288 B；问题 1 页 + 回答最多 3 页，合计 17 280 B（16.875 KiB）。
- 本地 TCP 是明文，PIN 仅用于课堂配对，不是加密；不要把 8765 映射到公网，不要发送敏感问题。

## 4. 模拟器与实机边界

模拟器不定义 `LINK_HARDWARE`。主页、时间、健康数据、环境数据等使用 `WatchDemo` 的演示值；控制页和水平仪页在模拟器中只改变界面状态。硬件驱动、RTOS 替代、实体键、WiFi、SNTP、MAX30102、LED/风扇/马达/蜂鸣器、手机语音识别和真实 DeepSeek 请求都只在实机或外部电脑/手机上运行。页面截图只能证明 UI 逻辑，不能替代上板测量。

## 5. 源码导航

| 路径 | 重点 |
|---|---|
| `Core/Src/main.c`、`stm32u5xx_it.c`、`gpio.c`、`tim.c`、`rtc.c` | 时钟、外设、中断、定时器和 RTC |
| `Core/Src/watch_board.c` | 触摸、传感器、水平仪、环境、心率、输出和风扇 |
| `Core/Src/algorithm.c` | MAXREFDES117 心率/血氧算法，保留 Maxim 版权和许可声明 |
| `Core/Src/watch_wifi.c` | UART5、环形缓冲、AT 状态机、SNTP |
| `Core/Src/watch_ai.c` | 按键会话、问题确认、点阵分块解码和超时 |
| `TouchGFX/gui/src/` | 用户页面 View、Presenter、AIScreen 和模拟器逻辑 |
| `TouchGFX/generated/` | Designer 生成的 UI、字体、图片和文本源码，已纳入 Git |
| `Assistant/relay.py`、`start.cmd`、`start.ps1`、`Android/` | 电脑中转、语音识别安卓端和 APK 构建 |
| `Tests/` | 主机 C 测试，可用 `gcc -std=c99 -ICore/Inc` 编译 |
| `MDK-ARM/*.uvprojx` | Keil 工程 |
| `scripts/` | 依赖恢复、TouchGFX 重建清理、Keil/模拟器构建和安全检查辅助 |
