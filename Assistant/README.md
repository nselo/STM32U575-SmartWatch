# Group5 智能手表 AI 助手 V2.00

## 第一次演示

1. 断电检查底板 S2、S3 在 UART3 一侧，S4 在 3.3 V 一侧，均为 1–2。底板网名沿用 UART3，核心板 R1、R2 实际接到 UART5 的 PD2 RX 和 PC12 TX。ESP-12F 需要可用的 AT 固件，115200 8N1。保留 PA9、PA10 供调试。
2. 在 Keil 打开 MDK-ARM 中的 uvprojx 并烧录。电脑、手机和手表使用互通的 2.4 GHz 热点或路由器。网络必须允许设备之间访问。若手机作为热点不允许访问客户端，改用独立路由器。
3. 电脑安装 Python 3.10+ 和 Pillow。在 Assistant 目录执行 python -m pip install -r requirements.txt。默认用 Windows 微软雅黑，其他系统用 WATCH_FONT 指定支持中文的字体文件。
4. 双击 Assistant/start.cmd。记录窗口显示的 WLAN 地址、8765 端口及六位 PIN。没有 DEEPSEEK_API_KEY 时进入 DEMO，回答为本地测试内容，无 API 费用。也可手动执行 python relay.py --demo --bind 电脑IPv4地址。仅在可信局域网使用，勿做公网端口映射。LAN 协议是明文，PIN 用于课堂配对，不是加密。仅允许可信专用网络访问 TCP 8765。
5. 安装 Android/build/Group5.apk，输入电脑 IPv4 和 PIN，点击连接，授予麦克风权限并保持前台。若从 Git 克隆，先在 Assistant/Android 使用 build.ps1 构建，按本机环境传入 -Sdk 和 -Jdk（或设置 ANDROID_HOME/JAVA_HOME）。需要 SDK 平台 36.1、构建工具 36.1.0、JDK 17+。构建时按提示输入个人签名口令，本地演示签名仅用于调试。
6. 在手表短按 USER 或点击首页 AI。本机有配置时自动连接。首次手动配对时在 PC 输入电脑地址，点 Next 输入 PIN，再点 Start。Edit 可修改。若电脑切换热点后 DHCP 地址改变，以电脑启动窗口的地址为准。
7. 手机显示正在聆听后提问。系统识别到句末会自动发送，聆听时再次短按可结束识别。也可手动输入再点发送。缺少系统中文语音服务时用输入法语音或文字。系统识别服务可能使用网络，手表和中转服务只接收识别文字。
8. 回答页 Prev / Next 翻页，第 0 页为问题预览，Ask 再次提问。长按约 0.9 秒取消并回主页。取消会关闭连接并丢弃迟到回答，已经送到云端的请求仍可能计费。手机、电脑服务和开发板都要保持运行。

## 接入真实 DeepSeek

在电脑个人环境变量中设置 DEEPSEEK_API_KEY，再打开新的终端启动服务。启动窗口显示 LIVE 才会发送真实请求。默认模型 deepseek-chat，可用 DEEPSEEK_MODEL 指定账号当前可用的模型。真实模式会把确认后的问题发送给 DeepSeek。不要将密钥放入单片机、安卓端或 Git。API error 请检查密钥、余额、模型和联网情况。语音识别完成会自动提交，无需第三次按键。

## 本地配置与发布

公开代码默认手动配网。需要本机预设时，参考 Core/Inc/watch_profile.h 中的注释，在已忽略的 Core/Inc/watch_local.h 写入四个宏。配对码为六位数字字符串。电脑服务读取同一份本地 PIN，缺少配置时每次启动生成随机码。修改后在 Keil 全量重编译。只在自己的开发板使用含配置的固件。不要分发本机 HEX、AXF、预处理文件或签名文件。对外构建时定义 WATCH_PUBLIC_BUILD 或从干净 Git 克隆构建。

## 答辩说明

- PA12 下降沿中断只记录事件。主循环采样消抖 30 ms，屏幕切换在 TouchGFX tick 中完成。手表未运行 RTOS。
- 手机和手表分别主动连接电脑。手机用 P 配对，手表用 W 配对。START 和 STOP 带请求号。手机 TEXT 先经电脑转交为 Q，手表将十六进制解码为问题字节，校验长度并重新组装 ASK。只有手表连接上的 ASK 匹配当前请求号及原问题，服务才调用 API。手机不能通过自身的 TEXT 消息直接调用 API。
- AT+CIPMUX=0、CIPSTART、CIPSEND、+IPD 与 CIPCLOSE 共用非阻塞 AT 调度。4 KiB 环形缓冲，按 +IPD 字节数处理拆包和粘包，应用层按换行区分消息。手机断线自动重连。手表故障后点 Retry，避免重复提交付费问题。
- 问题上限 384 UTF-8 字节。电脑每页画 288×120 的 1 位点阵，分 15 块发送。手表核对请求号、页号、块序号后显示，问题预览 1 页和回答最多 3 页合计 17280 字节。超过页数以省略号结尾。采用整段生成再分块传输，没有逐词流式输出。页面按钮以英文显示，问题和回答支持中文。
- 内置有限字库无法覆盖任意中文。W25Q128 还需管理独立的 OSPI、字体烧录和索引。当前无需启用外部 Flash。新增 AIScreen 使用 TouchGFX 的用户自定义 View 和 Presenter，未修改 generated 目录。CubeMX 中配置了 PA12，UART5 由 watch_wifi.c 直接管理，不要再启用第二套 UART5 中断。重新生成后检查 Keil 是否保留 watch_ai.c、watch_wifi.c 和 AIScreen.cpp。
- 电脑模拟器用于查看入口和配对界面。真实语音链路在固件端启用。Tests/wifi_host.c、Tests/profile_host.c 和 Tests/ai_host.c 可分别用 gcc -std=c99 -ICore/Inc 编译运行。执行 python Assistant/test_bridge.py 验证中转。执行 gcc -std=c99 -ICore/Inc Tests/ai_loopback.c -o loop.exe 后运行 python Assistant/test_loopback.py ./loop.exe 验证手表 C 程序和 Python 的点阵回环。

## 排错

- No AT reply 先核对拨动开关、ESP 供电和串口固件。Online no NTP 表示已有局域网 IP，仍可运行 AI。
- Check WiFi 检查 2.4 GHz WiFi。Link lost 或 Timeout 检查电脑 IP、防火墙、端口和热点隔离。Check PIN 检查当前配对码。Open phone 表示手机尚未连接服务。
- 安卓系统找不到识别服务时手动输入。手机和手表需要先后连接，服务同一时间仅支持一组设备。
