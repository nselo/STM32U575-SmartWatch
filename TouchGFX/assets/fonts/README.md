# 字体文件说明

本目录的原始 TTF 字体文件不属于本仓库的跟踪内容，原因是再分发许可尚未确认。
`TouchGFX/generated/fonts` 中已提交的位图字体源码会保留，因此正常构建不需要原始 TTF。

## texts.xml 实际引用

| 字体文件 | Typography | 用途 |
|---|---|---|
| `Dengb.ttf` | `Typography_00`、`PanelNumber`、`Watch24`、`Watch32`、`Watch48` | 中文界面、数字、角度、温度、百分号等 |
| `verdana.ttf` | `Default`、`Large`、`Small` | 英文、时间、日期、数字等 |

`Deng.ttf` 和 `Dengl.ttf` 在 `texts.xml` 中没有被任何 Typography 引用，已从 Git 跟踪中移除，恢复脚本也不会复制它们。

## 恢复方法

在工程根目录运行：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1
```

默认从 Windows 字体目录 `%WINDIR%\Fonts` 复制 `Dengb.ttf` 和 `verdana.ttf`。
如果字体在别处，可指定目录：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\restore-deps.ps1 -FontsPath D:\path\to\fonts
```

恢复脚本会核对 SHA-256。提交生成字体代码时使用的两个文件哈希为：

- `Dengb.ttf`：`236DF24BE867E527BDF810D00EB5C38F18244E776238A9F5CA937363267A9169`
- `verdana.ttf`：`6A8481FE107EE547893C018B13DBA291C2020BEC3DE5DA6525D9AC09F6BC2105`

如果本机字体版本不同，TouchGFX Designer 重新生成的字形可能和仓库中的位图源码略有差异。只做 Keil 编译或模拟器编译时不需要重新生成，可以直接使用仓库中的生成源码。

## 许可提示

`Dengb.ttf` 属于微软等线字体，`verdana.ttf` 属于微软 Verdana 字体；它们来自 Windows 系统字体目录。
这些字体的再分发条款需要由项目维护者从原始许可来源确认，不能仅凭“本机可读取”就认定可以随仓库分发。
详见根目录的 `THIRD_PARTY_NOTICES.md`。