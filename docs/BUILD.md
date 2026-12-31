# 依赖恢复与构建

本文命令默认在工程根目录执行。`<...>` 表示本机工具路径，不写入仓库。

## 1. 前置工具

| 工具 | 需要的版本 | 用途 |
|---|---|---|
| Keil MDK | 5.39，Arm Compiler 6.21（工程 `pCCUsed` 为 V6.21） | 固件全量构建 |
| Keil 设备包 | `Keil.STM32U5xx_DFP.2.2.1` | STM32U575 设备描述和 SVD |
| TouchGFX Designer | 4.21.2 | 代码、字体、图片和文本生成 |
| TouchGFX Environment | 4.21.2 自带 MinGW GCC 7.3.0（32 位）+ Ruby 3.0.2 | 模拟器编译和资源转换 |
| Python | 3.10+，Pillow >= 10 | 电脑中转、点阵渲染和 Python 测试 |
| 中文字体 | Windows `msyh.ttc` 或 `WATCH_FONT` 指定的中文字体 | 电脑端点阵渲染 |
| Android SDK/JDK | build-tools 36.1.0、platform android-36.1、JDK 17+ | 可选 Android APK |
| Git | 任意现代版本 | 版本控制 |

模拟器必须使用 TouchGFX 环境里的 **32 位** GCC 7.3.0。系统自带的 64 位 GCC 不能链接预编译的 32 位 `libtouchgfx.a`/SDL2/libjpeg 库。

## 2. 设置路径

```powershell
$env:TOUCHGFX_PATH = '<TouchGFX 4.21.2 的 framework/lib/3rdparty 根目录>'
$env:TOUCHGFX_ENV  = '<TouchGFX Environment 根目录，内含 MinGW\>'
$env:TOUCHGFX_TGFX = '<TouchGFX Designer 4.21.2 的 tgfx.exe>'
$env:KEIL_UV4      = '<Keil MDK 的 UV4.exe>'
```

这些环境变量只影响当前 PowerShell 会话，也可以改用脚本参数：

- `restore-deps.ps1 -TouchGFXPath ...`
- `build-simulator.ps1 -EnvPath ...`
- `regenerate-touchgfx.ps1 -TgfxPath ...`
- `build-keil.ps1 -Uv4Path ...`

## 3. 恢复依赖

```powershell
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -Check
```

默认恢复 TouchGFX 4.21.2 的 Keil/GCC 模拟器子集和 `Dengb.ttf`、`verdana.ttf`。脚本会检查版本（`TOUCHGFX_VERSION=42102`）和字体哈希，重复运行会跳过相同文件。

- `-Full`：恢复完整 TouchGFX 树，包括其他内核、IAR/GCC/Keil 变体、Linux 和 Visual Studio 库。
- `-FontsPath`：字体不在 Windows 字体目录时指定。
- `-Strict`：字体版本不一致直接失败。

完整说明见 [DEPENDENCIES.md](DEPENDENCIES.md)。

## 4. TouchGFX 重新生成

```powershell
powershell -ExecutionPolicy Bypass -File scripts\regenerate-touchgfx.ps1
```

脚本执行 `tgfx.exe generate -p TouchGFX -v`，然后调用 `trim-touchgfx.ps1`：

- 把 Designer 临时复制的完整 TouchGFX 树裁剪回最小集合；
- 删除 `Middlewares/ST/touchgfx_backup*` 备份；
- 删除 `TouchGFX/generated/user.config`；
- 把 `config/gcc/app.mk` 和 `config/msvs/Application.props` 恢复为工程内相对环境路径。

需要保留完整框架或备份时，给 `regenerate-touchgfx.ps1` 加 `-SkipTrim`。不要提交被重新写回的本机环境路径、完整框架、备份或 `user.config`。`tgfx generate` 会重新生成 `TouchGFX/generated/`；如果预期之外的文件变化，先用 `git diff` 检查。

本次删除了 `texts.xml` 中未被引用的 `542D16`（Verdana 16，中文“水平仪”），否则每次重新生成会出现 3 个缺字警告。可见页面使用 Dengb 16，不受影响。

## 5. Keil 全量构建

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-keil.ps1
```

或直接执行：

```powershell
& $env:KEIL_UV4 -r 'MDK-ARM\29-1_STM32U575_TouchGFX_View_Text.uvprojx' -j0 -o "$env:TEMP\watch-keil-build.log"
```

工程不依赖 `Core/Inc/watch_local.h`。没有该文件时使用公开默认配置；存在该文件时 `build-keil.ps1` 会警告生成的固件包含本机热点/PIN/主机地址，不能分发。若想强制公开构建，可在 Keil 预处理器定义中加入 `WATCH_PUBLIC_BUILD`（`watch_profile.h` 会忽略 `watch_local.h`）。

预期结果：0 错误、1 条生成代码的 `unknown attribute 'zero_init' ignored` 警告。脚本会在 0 错误时返回退出码 0，并打印 `Program Size`。工程 `SFDFile` 已改为空并关闭自定义 SVD，让 Keil 从已安装的 STM32U5 设备包解析调试视图，不再包含某个开发者的绝对路径。

## 6. Windows 模拟器

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build-simulator.ps1
```

脚本把 `$env:TOUCHGFX_ENV\MinGW\bin` 和 `...\MinGW\msys\1.0\bin` 加到 PATH，再用 `mingw32-make -f generated/simulator/gcc/Makefile build_executable` 构建。它不重新转换字体/图片/文本；这些由 Designer 生成并已纳入 Git。

- 输出：`TouchGFX\build\bin\simulator.exe`。
- 运行后按 `F3` 保存截图到 `TouchGFX\build\bin\screenshots\`，`F5` 回启动页，`Esc` 退出。
- 可加 `-Clean` 仅删除 `TouchGFX\build` 后重建。
- 工程路径不能含空格（TouchGFX GCC Makefile 的限制）。
- 模拟器页面使用演示数据；真实传感器、WiFi、SNTP、PA12 实体键、输出控制和云端问答需要实机/电脑/手机。

Visual Studio 模拟器：需要 Visual Studio 的平台工具集，并用 `restore-deps.ps1 -Full` 恢复 `lib/win/msvs/libtouchgfx_vXXX.lib`；本次机器没有 Visual Studio，未验证 MSVS 路径。

## 7. Host 测试

在工程根目录，用一个 Host C 编译器（本次使用 w64devkit GCC）编译：

```powershell
gcc -std=c99 -ICore\Inc Tests\wifi_host.c -o wifi_host.exe
.\wifi_host.exe
gcc -std=c99 -ICore\Inc Tests\profile_host.c -o profile_host.exe
.\profile_host.exe
gcc -std=c99 -ICore\Inc Tests\ai_host.c -o ai_host.exe
.\ai_host.exe
gcc -std=c99 -ICore\Inc Tests\ai_loopback.c -o ai_loopback.exe
```

Python：

```powershell
cd Assistant
python test_bridge.py
python test_loopback.py ..\ai_loopback.exe
```

Python 需要 Pillow。`relay.py` 默认用 `C:/Windows/Fonts/msyh.ttc`；其他系统或路径用 `WATCH_FONT` 指定中文字体。`test_bridge.py` 和 `test_loopback.py` 使用离线 DEMO 模式，不读取 API 密钥，不调用真实云端。

## 8. Android APK（可选）

```powershell
powershell -ExecutionPolicy Bypass -File Assistant\Android\build.ps1 -Sdk '<Android SDK>' -Jdk '<JDK>'
```

或设置 `ANDROID_HOME`、`JAVA_HOME`。输出在 `Assistant\Android\build\Group5.apk`（已忽略）。脚本用 `%USERPROFILE%\.android\group5-local.jks` 做本地演示签名，按提示输入口令，密钥和 APK 都不进入 Git；不要把该密钥或私有签名 APK 发给别人。手机语音识别、麦克风权限和真实网络链路需要在 Android 设备上实测。

## 9. 干净目录复核流程

1. 从提交导出干净目录或新建 detached worktree；
2. 运行 `restore-deps.ps1`，再运行 `-Check`；
3. 运行 `regenerate-touchgfx.ps1`（确认生成差异、备份和体积）；
4. 运行 `build-keil.ps1`；
5. 运行 `build-simulator.ps1`，启动模拟器检查页面；
6. 运行 Host C 测试和 Python 测试；
7. 检查 `git status --ignored`，确认没有未声明的本机路径、完整框架、备份或私有配置被跟踪。

本次具体命令、数字和未实测项见 [VERIFICATION.md](VERIFICATION.md)。
