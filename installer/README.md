# 安装程序（BambuGcodeTunerSetup）

给本项目做的一个小安装器：**先强制读完免责声明，再检测环境、校验文件、备份、替换、回滚、还原**。

- 单个 exe，约 **90 KB**
- 基于 **.NET Framework 4.7.1**（Win10 1803+ / Win11 系统自带），**用户不需要安装任何运行时**
- **不联网、不收集数据**，只做本地文件操作
- 源码与构建脚本全部放在本目录，遵循 AGPL-3.0

> 它只负责把编译好的 `BambuStudio.dll` 换进去。**它不自带 DLL，也不自带任何官方资源** —— 请按 [../docs/build-windows.md](../docs/build-windows.md) 自行编译。

---

## 1. 为什么要有「必须读完」这道门槛

本项目做的事是**修改机器预设**并**替换商业软件的 DLL**。这类操作的风险不是理论上的：关掉热床调平后网格可能不匹配当前打印板、版本不符的 DLL 会让软件启动即崩溃、官方更新会静默覆盖改动。

所以安装器不允许「下一步」直接进入安装，而是：

1. 把 `DISCLAIMER.md` **全文**（20 节、约 2 万字）显示在只读文本框里
2. 必须**滚动到最后一行**，勾选框才从禁用变为可用
3. 勾选之后，「同意并继续」才可点击
4. 只有到了第 2 页，才可能触发替换动作

这不是形式主义：**免责声明的作用取决于用户是否真的看到了第 5 节（风险清单）和第 9 节（责任限制）**。跳过式勾选会让这两节形同不存在。

### 技术上怎么保证「读到底」

WinForms 的 `TextBox` 没有公开的滚动事件，这里用了三层：

| 手段 | 触发时机 |
|---|---|
| `MouseWheel` / `KeyUp` / `MouseUp` / `Resize` | 滚轮、键盘（含 Ctrl+End）、拖动滚动条、窗口尺寸变化 |
| 250 ms 定时器 | 兜底，覆盖任何未捕获的滚动方式（含滚动条拖拽） |
| `EM_GETFIRSTVISIBLELINE` / `EM_GETLINECOUNT` | 判定「首行 + 可见行数 ≥ 总行数 - 1」即视为到达末尾 |

文本框是 `ReadOnly`，无法通过编辑绕过；勾选框初始 `Enabled = false`，只有末尾判定为真才解锁；按钮同时要求「已读到底」且「已勾选」。

文本**内嵌在 exe 里**（`EmbeddedResource`），不是从外部文件读 —— 这样别人换一个假的 `disclaimer.txt` 也改不了你要看的内容。

### 单一来源

`disclaimer.txt` 由仓库根目录的 `DISCLAIMER.md` 自动生成：

```bat
python installer\tools\md2txt.py DISCLAIMER.md installer\BambuGcodeTunerSetup\disclaimer.txt
```

`build.ps1` 每次构建都会重新生成，所以安装器里显示的文本**不可能**和仓库里的声明不一致。

---

## 2. 安装流程

```
[第 1 页] 免责声明（滚到底 + 勾选）
      ↓
[第 2 页] 自动探测 C:\Program Files\Bambu Studio
          读取 bambu-studio.exe 版本
          显示当前 DLL 大小 / 官方备份 / 安装记录
      ↓
        选择 BambuStudio.dll（默认自动找 exe 同目录 / payload\ 下）
      ↓
        校验：64 位 PE？DLL 映像？文件名？体积？版本一致？含本项目特征串？
      ↓
        确认对话框（列出源/目标路径）
      ↓
        需要时请求 UAC（此时才提权）
      ↓
        备份原 DLL（只备份一次）→ 临时文件 → 哈希校验 → 原子替换 → 再校验
      ↓
        写安装记录 bambu-gcode-tuner.install.ini
```

任一步失败：

- 校验没过 → 不执行任何写操作
- 临时文件损坏 → 删除临时文件，原文件不动
- 替换后哈希不符 → **自动从备份回滚**
- 备份都做不了 → 直接中止，不碰目标文件

### 硬性阻断项（不可跳过）

| 检查 | 原因 |
|---|---|
| 目标目录没有 `BambuStudio.dll` | 路径选错了 |
| 所选文件不是 PE / 不是 64 位 / 不是 DLL | 明显选错文件（例如选了 exe） |
| 像素架构不符（x86） | Bambu Studio 是 64 位程序 |
| **版本号与 `bambu-studio.exe` 不一致** | 跨版本替换极可能启动崩溃 |

### 提示项（可继续，但会明确警告）

- 文件名不是 `BambuStudio.dll`
- 体积小于 40 MB（官方主 DLL 通常 100 MB+）
- 读不到版本信息（官方 DLL 常常没有版本资源 —— 这时只能靠你自己确认）
- DLL 里找不到本项目特征串 `gcode_flow_cali`（可能不是本项目编译的产物）

---

## 3. 构建

```powershell
powershell -ExecutionPolicy Bypass -File installer\build.ps1
```

产物：`installer\dist\BambuGcodeTunerSetup.exe`

前置条件：

- **.NET SDK 6.0+**（`dotnet` 命令）
- **Python 3**（可选，用于重新生成内嵌的免责声明文本）

脚本会：

1. 由 `DISCLAIMER.md` 生成 `disclaimer.txt`
2. `dotnet build -c Release`（目标 `net471`）
3. 复制到 `dist\`，打印大小与 SHA256

编译细节：

- 目标框架故意选 **net471** 而不是 net8/net9，因为前者在 Win10/11 上**系统自带**；后者需要用户额外装授权运行时，会把门槛推回去
- 本机存在 4.7.1 参考程序集时直接使用（`FrameworkPathOverride`），否则回退到 NuGet 包 `Microsoft.NETFramework.ReferenceAssemblies.net471`
- 若在只有 dotnet SDK 的机器上首次构建失败于"找不到 mscorlib"，让 NuGet 联网还原一次即可

---

## 4. 命令行参数

界面是给普通用户用的；命令行给脚本和排障用。

| 参数 | 说明 |
|---|---|
| `--root "<dir>"` | 指定安装目录（默认自动探测 `Program Files\Bambu Studio`） |
| `--payload "<file>"` | 指定要安装的 DLL（默认找 exe 同目录 `BambuStudio.dll` 或 `payload\BambuStudio.dll`） |
| `--quiet` | **不显示界面**，执行完直接退出；退出码 `0` 成功 / `1` 失败 |
| `--log "<file>"` | `--quiet` 模式下的日志路径 |
| `--kill` | 目标进程在运行时直接结束它（`--quiet` 下不会弹确认） |
| `--restore` | 还原官方 DLL |
| `--elevated` | 内部使用：标记当前进程已提权 |
| `--agreed` | 内部使用：标记用户已在上一实例中阅读并同意 |
| `--auto` | 内部使用：跳过界面确认，直接执行 |

提权重启时，安装器会把自己重新拉起来：

```bat
BambuGcodeTunerSetup.exe --elevated --agreed --auto --root "..." --payload "..."
```

`--agreed` 是必需的 —— 没有它，提权后的实例仍会显示免责声明，不会直接安装。

示例：

```bat
:: 静默安装到非默认目录
BambuGcodeTunerSetup.exe --quiet --root "D:\Portable\Bambu Studio" --payload "D:\build\BambuStudio.dll" --log setup.log --kill

:: 静默还原
BambuGcodeTunerSetup.exe --quiet --restore --root "D:\Portable\Bambu Studio"
```

---

## 5. 安全设计

| 设计 | 目的 |
|---|---|
| 普通权限启动，读完声明后才提权 | 不让 UAC 弹窗出现在阅读之前（避免"先授权后知情"） |
| 备份只做一次 | 防止把已替换过的 DLL 当成官方原版备份，导致还原回不到原厂 |
| 先写 `.tuner.tmp` 再 `File.Replace` | 减少断电/崩溃造成半写文件的风险 |
| 替换前后各算一次 SHA256 | 复制损坏能被发现 |
| 失败自动回滚 | 最坏情况下回到动手前的状态 |
| 不联网、不读注册表以外的个人信息 | 安装器全程离线 |
| 安装记录单独一个 ini | 用来识别"是否装过"，不污染任何官方文件 |

---

## 6. 已知限制

- **无法自动比对版本时只能靠你**：官方 `BambuStudio.dll` 与自行编译的 DLL 都可能没有版本资源，此时安装器只能给出提示，不能替你判断
- **不校验 DLL 内容是否正确**：特征串检查只能排除"明显不是本项目的文件"，不能保证功能正常
- **官方升级后失效**：Studio 更新会重新写入 DLL，安装器的改动被静默覆盖，需要重新编译并安装
- **需要 x64 Windows**：32 位系统装不了 Bambu Studio
- **.NET Framework 4.7.1**：Win10 1803 以下需要先装框架（Win10 1803+ / Win11 自带）
- **不是卸载器**：只负责"装回去"和"还原成官方"，不清理 `%APPDATA%\BambuStudio` 里的预设改动

---

## 7. 许可

本安装器是本项目的一部分，遵循 **AGPL-3.0**。

分发 `dist\BambuGcodeTunerSetup.exe` 时，必须同时提供本目录的完整源码；本仓库就是这个形态，所以可以直接分发，但**不要**把它改成"只发 exe"。

使用前请阅读 [../DISCLAIMER.md](../DISCLAIMER.md)。
