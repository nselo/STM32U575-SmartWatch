# 第三方组件与授权说明

本文件记录当前 `V2.00` 分支中第三方内容的证据、限制和待确认项。它不是法律意见；最终能否再分发、以及自有代码采用什么许可证，需要维护者和权利方确认。本仓库没有为自有代码添加统一许可证，也没有用某一许可证覆盖全部第三方内容。

## 1. 仓库内直接包含的第三方内容

| 组件 | 位置/版本 | 证据 | 限制与状态 |
|---|---|---|---|
| STM32U5 HAL Driver | `Drivers/STM32U5xx_HAL_Driver/`；HAL 1.2.0 | `LICENSE.md` / `LICENSE.txt`，BSD-3-Clause 条款 | 允许源码和二进制再分发，需保留版权/条件/免责声明，不得用 ST 名义背书；仓库保留了许可文件 |
| CMSIS Core | `Drivers/CMSIS/`；CMSIS Core 5.3 | `Drivers/CMSIS/LICENSE.txt`，Apache-2.0 | 允许再分发，需保留许可和版权声明；仓库保留了许可文件 |
| CMSIS Device STM32U5 | `Drivers/CMSIS/Device/ST/STM32U5xx/`；设备文件 1.2.0 | `LICENSE.md` / `LICENSE.txt`，Apache-2.0 | 同上；仓库保留了许可文件 |
| STM32CubeMX 生成的 Core 文件 | `Core/Inc/`、`Core/Src/` 中带 STMicroelectronics 版权头的文件 | 文件头写明版权、并指向“组件根目录 LICENSE”；仓库根目录没有该通用 LICENSE | 这些文件大多为 CubeMX/ST 生成的模板，用户逻辑在 USER CODE 区；需要确认其具体 ST 许可条款并补齐许可文件 |
| TouchGFX 生成/目标代码 | `TouchGFX/target/` 及 `TouchGFX/generated/` 中的生成源码 | `TouchGFX/target/TouchGFXHAL.cpp` 等含 STMicroelectronics 版权头；生成文件含 TouchGFX Designer 生成标记 | TouchGFX 框架已移出 Git，但生成源码仍随仓库分发；其许可继承自 TouchGFX 4.21.2，需确认 |
| startup 文件 | `MDK-ARM/startup_stm32u575xx.s`；ST 2021 版权 | 文件头有 ST 版权和“组件根目录 LICENSE”提示 | 仓库没有根 LICENSE；需确认并保留/补齐 ST 许可 |
| TouchGFX 4.21.2 | 外部安装；`TOUCHGFX_VERSION=42102` | 本地安装 `framework/include/touchgfx/Version.hpp` 说明按根目录 LICENSE 授权，但安装中未发现该 LICENSE；`Version.hpp` 写明无 LICENSE 时按 AS-IS 提供 | 许可不能确认；默认不把框架/库/工具放入 Git。仓库仍有 Designer 生成代码和模拟器项目文件，需要确认生成代码的再分发范围 |
| Maxim MAX30102 算法/驱动头 | `Core/Src/algorithm.c`、`Core/Inc/algorithm.h`、`Core/Inc/max30102.h`；MAXREFDES117，2015/2016 Maxim Integrated | 文件内附 MIT 风格许可，允许使用、复制、修改、合并、发布、再许可和/或销售，要求保留版权和许可声明 | 保留声明即可；不要删除文件头许可 |
| 课程 BSP | `Core/Src/bsp_ili9341_4line.c`、`Core/Src/bsp_ft6336.c` 及对应头文件 | 没有版权/许可头；交接资料称来自课程硬件资料 | 无法确认来源和再分发权限；需要维护者确认，必要时替换或补齐许可 |
| ST 标识/启动画面 | `TouchGFX/assets/images/st_group5_white.png`，生成到 `TouchGFX/generated/images/` | 图片含 ST 标识和 group5 文字；仓库没有商标/图片授权文件 | ST 标识属于商标/品牌资产，不能仅按开源代码许可处理；需确认课程使用范围或移除 ST 标识 |
| 其他图片 | `TouchGFX/assets/images/` 下的 `capybara_home.png`、`icon_*`、`watch_*`、`level_*`、`panel_*` | 仓库没有单独的图片授权/来源说明 | 可能为小组自绘、课程提供或外部素材；需逐项确认原始出处和许可 |
| 原始字体 | `Deng.ttf`、`Dengb.ttf`、`Dengl.ttf`、`verdana.ttf`；`texts.xml` 只引用 Dengb/verdana，Deng/Dengl 已从 Git 移除；默认恢复 Dengb/verdana | 字体源文件不在 Git；恢复脚本校验 SHA-256 | Dengb 属微软等线、Verdana 属微软字体；字体文件和由其生成的位图字体数据的再分发条款需向权利方确认 |
| TouchGFX 内部许可文件（已外部化） | `Middlewares/ST/touchgfx/framework/include/touchgfx/canvas_widget_renderer/license.txt`、`3rdparty/libjpeg/README`、`lib/sdl2/win32/README-SDL.txt` | 随 TouchGFX 4.21.2 安装分发，不随本仓库分发 | 恢复完整依赖时这些文件会一并出现；保留其原文 |

ST 标识、ST 版权头、触控/显示驱动模板和 ST 器件名称不自动等同于开源许可。正式公开前，应确认课程/实验室是否允许在该开源项目中使用这些标识和课程 BSP，或者替换掉没有明确再分发授权的素材。

## 2. 外部构建/运行依赖（不在仓库中分发）

| 依赖 | 版本/来源 | 使用方式 | 许可/注意 |
|---|---|---|---|
| SDL2 | 2.0.4，随 TouchGFX 环境提供 | Windows GCC 模拟器 | zlib 风格许可，原始 `README-SDL.txt` 在 TouchGFX 安装中；恢复依赖时保留 |
| libjpeg | 8，随 TouchGFX 环境提供 | 模拟器图片支持 | IJG 许可，`3rdparty/libjpeg/README` 在安装中；恢复依赖时保留 |
| MinGW-w64 GCC | 7.3.0（i686），TouchGFX Environment | 32 位模拟器编译 | GCC/MinGW 运行时和工具链许可；不要把它当作项目源码分发 |
| Ruby | 3.0.2，TouchGFX Environment | Designer 文本/视频资源转换 | Ruby 许可；属于外部工具 |
| TouchGFX Designer 4.21.2 | STMicroelectronics | 代码和资源生成 | 商业/专有工具及 TouchGFX 许可；需自行取得合法安装 |
| Keil MDK 5.39 / Arm Compiler 6.21 | Arm/Keil | Keil 构建 | 商业工具；需要有效许可证 |
| Keil STM32U5xx DFP | 2.2.1，工程 PackID | 设备描述/SVD | 按 Keil 设备包许可使用；不随仓库分发 |
| Python | 3.10+ | 电脑中转和测试 | PSF 许可；本次验证环境为 3.12.14 |
| Pillow | `requirements.txt` 的 `Pillow>=10` | 电脑端中文字体点阵渲染 | HPND/Pillow 许可；本次验证使用 12.3.0，未随仓库分发 |
| 微软雅黑 `msyh.ttc` | Windows 系统字体 | 电脑端题面/回答点阵渲染 | 与 Windows 字体许可相关；可由 `WATCH_FONT` 覆盖，不随仓库分发 |
| Android SDK / JDK | build-tools 36.1.0、platform android-36.1、JDK 17+ | 可选 APK 构建 | Android SDK/JDK 许可；不随仓库分发；语音识别使用系统服务 |
| PC 端演示签名密钥 | `%USERPROFILE%\.android\group5-local.jks` | 本地 APK 调试签名 | 不在仓库；签名口令由本机交互输入，仅用于课堂调试，不应公开或复用为发布签名 |

## 3. 再分发检查清单

- [x] HAL/CMSIS 许可文件随仓库保留（`Drivers/STM32U5xx_HAL_Driver/LICENSE.*`、`Drivers/CMSIS/LICENSE.txt`、`Drivers/CMSIS/Device/ST/STM32U5xx/LICENSE.*`）。
- [x] Maxim 算法版权/许可头随 `algorithm.c`、`algorithm.h`、`max30102.h` 保留。
- [x] TouchGFX 完整框架、库、工具和原始字体移出 Git，避免在未确认许可前分发大块第三方内容；其默认可恢复来源和精确版本见 [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md)。
- [ ] 确认 TouchGFX 4.21.2 生成源码的许可和必要声明。
- [ ] 确认 Core/TouchGFX target/startup 文件所指向的 ST 通用许可，并补齐根 LICENSE。
- [ ] 确认 `Dengb.ttf`、`verdana.ttf` 及生成位图字体的权利范围。
- [ ] 确认课程 BSP、ST 标识、卡皮巴拉/图标等图片的再分发权限。
- [ ] 由维护者决定自有代码、电脑中转和 Android 客户端的许可证；在决定前不要默认添加 MIT/GPL 等总许可证。

## 4. 自有代码

`Core/` 中不具名的用户逻辑、`TouchGFX/gui/` 中手写 View/Presenter、`Assistant/` 中的 Python 和 Android 代码、`Tests/`、`docs/`、`scripts/` 等没有第三方版权头的部分，其许可证由仓库维护者决定。本分支没有替维护者作出许可选择。
