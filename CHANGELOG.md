# 开源前精简（V2.00，2026-12-18）

仅包含正式版 V2.00。本节构建记录来自精简阶段。

- 将 `Middlewares/ST/touchgfx`（546 个文件，220.82 MiB）和四个原始 TTF（46.21 MiB）移出 Git；保留全部生成源码。新增 `scripts/restore-deps.ps1`，默认从本机 TouchGFX 4.21.2 和 Windows 字体恢复 Keil/GCC 模拟器所需子集（499 个框架文件 + 2 个字体，37.24 MiB）；`-Full` 可恢复完整框架，`-Check` 可校验。
- 删除未引用字体 `Deng.ttf`/`Dengl.ttf`；删除未被页面引用的文本 `542D16`，消除重新生成时的 3 个中文字符缺字警告。可见页面中文仍使用 Dengb，重新生成后模拟器逐页复核。
- 新增 `scripts/trim-touchgfx.ps1`、`regenerate-touchgfx.ps1`、`build-keil.ps1`、`build-simulator.ps1`；补充 `.gitignore`，忽略完整 TouchGFX、设计器备份、原始字体、`user.config` 和日志。
- 去掉 Keil 工程依赖的本机 SVD 绝对路径；删掉跟踪的 `TouchGFX/generated/user.config`；Android 构建脚本的 SDK/JDK 默认路径改为环境变量或参数。
- Keil 全量：0 错误，1 条 TouchGFX 生成代码 `zero_init` 警告；map 口径 Flash 615,108 B（600.69 KiB），RAM 264,032 B（257.84 KiB）。32 位 MinGW GCC 7.3 模拟器构建成功，18 个页面/状态检查通过；`Tests/` C 测试、Python bridge/loopback 测试通过；Android APK 可构建并签名校验通过（手机语音/真实云端未实测）。
- 独立目录复核、完整命令、依赖版本和未实测硬件项见 [docs/VERIFICATION.md](docs/VERIFICATION.md)、[docs/DEPENDENCIES.md](docs/DEPENDENCIES.md) 和 [docs/BUILD.md](docs/BUILD.md)。个人配置说明见 [docs/PRIVACY_REVIEW.md](docs/PRIVACY_REVIEW.md)。第三方授权待确认项见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。

# 智能手表 2.00 更新说明

本地预设热点、开机连接、AI 按键直连主机和中转服务一键启动。手动断开后暂停自动重连。Git 仅含注释模板，无配置时手动输入。安卓端忽略旧识别会话的迟到结果，演示安装包已签名。见 [部署与答辩说明](Assistant/README.md)。

本机 Keil 0 错误、1 条生成代码 zero_init 警告，ROM 600.91 KiB，RAM 257.85 KiB。模拟器编译、AT、按键、模拟预设、中文点阵回环通过。尚未实测开发板、安卓语音服务及真实 DeepSeek API。
