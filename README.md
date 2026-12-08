# 起始 G-code 调优器 — Bambu Studio 补丁

给 Bambu Studio 左侧栏加一栏「起始 G-code」，用来**真正**关掉 A1 / A1 mini 的流量校准、热床调平，以及**全部机型**开机时那声巨大 "brrrr" 的震动校准激振扫描。

> 非官方项目，不隶属于 Bambu Lab。基于 Bambu Studio 02.09.02.65 源码修改，遵循 AGPL-3.0。
>
> **本项目会改写机器预设、可选替换官方 DLL。使用前请阅读 [DISCLAIMER.md](DISCLAIMER.md)。**

---

## 为什么需要它

Bambu Studio 的「发送打印」对话框里有「自动热床调平」「动态流量校准」两个开关，很多人以为勾掉就能省掉那几分钟。实测在 A1 / A1 mini 上**无效**：

| 你做的操作 | 实际发生了什么 |
|---|---|
| 勾掉「自动热床调平 / 动态流量校准」 | 只写进任务参数（`BambuStudio.conf` 的 `print.bed_leveling` / `print.flow_cali`，以及发送任务时的 flag） |
| 打印机开始打印 | 固件执行的是**机器预设里的 `machine_start_gcode` 文本**，A1 用 `M622 J1 … M623` 条件块把调平、流量校准包起来 |
| 结果 | 条件块照样执行，机器照样扫一遍、测一遍；预估时间也不会变（那是切片时写死在 `slice_info.config` 的 `prediction`） |

结论：想让 A1 真的跳过这几段，唯一有效的手段是**改 `machine_start_gcode` 文本本身**。这个补丁就是把这件事做成界面上的开关。

## 它做了什么

- 左侧栏「打印机」内容下方、「项目耗材列表」上方，新增可折叠分区 **起始 G-code**，三个二段开关（打开 / 关闭）：**流量校准 / 热床调平 / 开机震动校准**
- 「发送打印」对话框里也有一组同款开关；当前机器预设里存在我们接管的段时，会**自动隐藏官方对应的无效勾选**（自动热床调平 / 动态流量校准），不会再出现两套开关并存的困惑
- 关：把该段 `M622 J1 … M623` 区块逐行前面加 `;`，并在首尾插入 `;@@CAP-OFF <段名>` / `;@@CAP-END <段名>` 两行标记
- 开机震动校准按**指令行定位**（匹配 `M970` / `M974` 激振扫描行，行首嵌 `;@@CAP-OFF gcode_vibration_check;` 标记）——各机型段落注释标记五花八门（A1 有 start/end、P1 系结尾标记带拼写错误、X1 系重复两次、H2D/P2S/X2D 等新机型没有标记），按指令行匹配反而全机型通用；只注释扫描行本身，移动/归位/换料流程全部保留
- 关掉震动校准时会**连带去掉扫描后的那次「补救归零」**（`G28 X ; re-home XY`）：它本来只为校正激振甩动后可能出现的失步，扫描不跑了这次重归零就纯属多余，留着会多顶一次限位。定位只认「最后一条扫描指令之后 + 行首 `G28 X` + 行内含 `re-home` 注释」，所以**不会误伤起始处的 `G28 X`**；22 个机型（A1 / A1 mini / P1P / P1S / X1 / X1 Carbon / X1E）模板里有这行，另 9 个机型（A2L / H2C / H2D / H2D Pro / H2S / H3C / P2S / P3C / X2D）结构不同、本来就没有这次归零，找不到目标就不动
- 开：删掉两行标记，再把区块内每行开头的 `;` 去掉一个 —— 原本是注释的行经历 `;` → `;;` → `;`，所以**可完整还原，幂等**
- 落盘只替换当前机器预设 JSON 里 `machine_start_gcode` 这一个字符串值，键入顺序、`inherits` / `include` / `instantiation` 等全部逐字节保留；首次改写自动留 `.capbak` 备份
- 切换后立刻让当前切片结果失效（走 `on_config_change` → `Print::apply`），不用再去点「发送打印」
- **关闭「热床调平」前弹风险确认框**（侧栏与发送打印对话框两条路径都会拦）：跳过 G29 后机器只复用上一次保存的网格，换板、板面有残料、板没卡到位都可能导致首层失败甚至刮板；确认才会写入，点「否」开关自动拨回
- **关闭「开机震动校准」前弹提示框**：打印中振动补偿（`M975`）不受影响，仍沿用上次校准参数；但机器被挪动/磕碰/调过皮带后共振特性已变，继续用旧参数振纹会变重。提示框里同时说明「扫描后的补救归零也会被去掉」
- **启动时自动恢复**：流量校准、热床调平（及老版本的校准线）每次启动强制回到打开状态；震动校准属于降噪偏好，**尊重你上次的选择**，不会被强制改回
- 中文界面显示中文，其它语言沿用官方词条

## 支持的机型

按 02.09.02.65 官方预设实测扫描（判断依据是各机型 `machine_start_gcode` 里有没有对应标记）：

| 机型 | 流量校准 | 热床调平 | 开机震动校准 |
|---|---|---|---|
| Bambu Lab A1 0.4 | ✅ | ✅ | ✅ |
| Bambu Lab A1 mini 0.4 | ✅ | ✅ | ✅ |
| A2L / P2S / X2D 0.4 | ❌ | ✅ | ✅ |
| P1P / P1S / P2S 以外 P 系、X1 系、H2 系、H3C、P3C | ❌ | ❌ | ✅ |

- 震动校准对全部 31 个机型预设有效：每个机型的 `machine_start_gcode` 里都有 `M970`/`M974` 激振扫描，且都是连续指令块、周围只有移动/归位指令，按行匹配即可覆盖
- 作者只在 **A1 0.4 nozzle** 上实测过
- 标记不存在的机型，点开关不会有任何写入（`apply()` 返回「未改动」直接返回），但**目前侧栏仍会把开关都显示出来**，这是已知粗糙点，见 Roadmap
- 官方更新预设版本后，标记可能变化，需要重新适配

## 安装

### 方式一：用安装程序（推荐）

`installer/dist/BambuGcodeTunerSetup.exe` —— 约 90 KB 单文件，基于 .NET Framework 4.7.1（Win10 1803+ / Win11 系统自带），**不需要安装任何运行时**。

用法：把编译好的 `BambuStudio.dll` 放在 exe 同目录（或同目录的 `payload\` 下），双击运行。

安装程序会做这些事：

1. **强制读完免责声明**：全文 2 万余字（20 节），必须滚动到最后一行，勾选框才解锁；勾选之后「同意并继续」才可点击。正文直接从 `DISCLAIMER.md` 生成并内嵌进 exe，两边不可能不一致
2. 自动探测 Bambu Studio 安装目录与版本
3. 校验所选 DLL：是不是 64 位 PE、是不是 DLL 映像、文件名、体积、版本是否与软件一致（**版本不一致直接阻断**，不允许跳过的硬性检查）
4. 检测 Studio 进程；被占用时提示，可选择一键结束（会提醒未保存内容将丢失）
5. 备份原 DLL —— **只备份一次**，避免把已替换过的文件误当成官方原版
6. 写临时文件 → 校验哈希 → 原子替换 → 再校验哈希；任一环节失败自动从备份回滚
7. 写入安装记录 `bambu-gcode-tuner.install.ini`，用于下次识别安装状态

**提权时机**：程序以普通权限启动（读声明不需要管理员），只有在你点了「开始安装」、并且确认过替换内容之后，才请求 UAC。

命令行参数（可选）：

```bat
:: 指定安装目录与 DLL
BambuGcodeTunerSetup.exe --root "D:\Portable\Bambu Studio" --payload "D:\build\BambuStudio.dll"

:: 无人值守（跳过界面，但校验一步不少；退出码 0=成功 1=失败）
BambuGcodeTunerSetup.exe --quiet --root "..." --payload "..." --log setup.log --kill

:: 只还原
BambuGcodeTunerSetup.exe --quiet --restore --root "..."
```

构建安装程序见 [installer/README.md](installer/README.md)。

![第 1 步：免责声明未读到底时，勾选框与「同意并继续」都是禁用的](docs/images/installer-step1.png)

![第 2 步：自动检测安装目录与版本，逐项校验所选 DLL](docs/images/installer-step2.png)

### 方式二：手动替换（需管理员，不推荐）

1. 按 [docs/build-windows.md](docs/build-windows.md) 编译出 `BambuStudio.dll`
2. 完全退出 Bambu Studio（任务管理器里确认没有残留进程）
3. 备份 `C:\Program Files\Bambu Studio\BambuStudio.dll`
4. 用编译产物覆盖它（需管理员权限）
5. 正常启动 Studio

手动路径没有任何校验与回滚，容易踩「版本不符 → 启动崩溃」和「把已改过的文件当原版备份」这两个坑。`scripts/install.ps1` 是这一流程的半自动版本。

### 方式三：便携目录（不碰官方安装）

把整套编译产物连同官方安装目录里的资源一起复制出来，用独立配置目录启动：

```bat
bambu-studio.exe --datadir "D:\bs-dev-data"
```

好处是不需要管理员、不影响日常使用；代价是多占约 1.5 GB，且配置与正式版不共享。

## 还原

- **DLL**：用安装程序点「还原官方 DLL」，或命令行 `BambuGcodeTunerSetup.exe --quiet --restore --root "..."`。它会把 `BambuStudio.dll.official.bak` 复制回去并移除安装记录
- 也可以手动恢复 `BambuStudio.dll.official.bak`，或直接重装官方版本
- **预设**：把 `*.json.capbak` 改名回 `*.json`（`system\BBL\machine\` 下，A1 通常是 `Bambu Lab A1 0.4 nozzle template machine_start_gcode.json.capbak`）
- 或者把三个开关全部打开，`apply()` 会还原成与原文件**逐字节相同**的内容
- **彻底干净**：删除 `%APPDATA%\BambuStudio\system\BBL`，重启后 Studio 会从安装目录重新释放官方预设

## 编译

需要 Windows + Visual Studio 2022（MSVC v143）+ Windows SDK。

```bat
:: 1. 取源码（与补丁同一个版本）
git clone --branch v02.09.02.65 https://github.com/bambulab/BambuStudio.git

:: 2. 打补丁（-c core.autocrlf=false 避免行尾被自动转换）
cd BambuStudio
git -c core.autocrlf=false apply -p1 path\to\bambu-start-gcode-tuner\patches\*.patch

:: 3. 构建依赖 + 主程序（上游脚本，首次约 1-2 小时）
build_win.bat -d C:\deps

:: 关键：必须是公开发行版配置，否则会去读空的 BambuStudioInternal 目录
:: 见 docs/build-windows.md 里的说明
```

细节、踩坑清单（PkgConfig、FFmpeg `.pc`、Boost stamp、`BBL_RELEASE_TO_PUBLIC`）见 [docs/build-windows.md](docs/build-windows.md)。

## 改了哪些文件

| 文件 | 性质 | 内容 |
|---|---|---|
| `src/slic3r/GUI/StartGcodeTuner.hpp` | 新增（约 470 行，纯标准库） | 段落定位、开关改写、JSON 定点替换、写前自检 |
| `src/slic3r/GUI/StartGcodeTunerUi.hpp` | 新增（约 80 行） | 中英双语文案（运行时按界面语言选择）+ 关闭热床调平的风险确认框 |
| `src/slic3r/GUI/Plater.cpp` | +174 行 | 侧栏折叠分区、三个开关、同步与写盘 |
| `src/slic3r/GUI/SelectMachine.cpp` | +160 行 | 「发送打印」对话框同款开关 |
| `src/slic3r/GUI/SelectMachine.hpp` | +12 行 | 成员与槽声明 |

全部是**纯插入**，没有删改上游任何一行，补丁可逐块审阅。

## 重要：云端打印限制（发送打印报错 -26）

**替换 DLL 后，用拓竹账号「云端发送打印」会被拦截**，报错：
「您的软件未签名，部分打印功能受限使用。请使用官方签名的软件版本。」（错误代码 -26）

原因：Bambu Studio 的**闭源网络插件**（`%APPDATA%\BambuStudio\plugins\bambu_networking.dll`，随 CDN 自动更新）会对宿主程序做 Authenticode 签名校验，替换过的 `BambuStudio.dll` 没有拓竹签名，云端发送即被拒绝。这是拓竹的防篡改机制，**本项目不会、也不应绕过它**。

三个不受影响的路径：

| 场景 | 是否受影响 | 说明 |
|---|---|---|
| **独立版工具（不替换 DLL）** | ❌ 不受影响 | **最省心方案**，见下 |
| **一键还原官方 DLL 后云端打印** | ❌ 不受影响 | 补丁 DLL 版的推荐工作流，见下 |
| **局域网（LAN 模式）打印** | 预计不受影响 | 局域网直连走独立代码路径，未做签名拦截（待更多机型实测确认） |
| 切片导出 / SD 卡 / U 盘打印 | ❌ 不受影响 | 与网络插件无关 |

**方案一（推荐）：独立版工具 `BambuGcodeTuner.exe`** —— 约 0.5 MB 的绿色单文件（见 Releases 的 `BambuGcodeTuner-StandaloneTool.zip`），**完全不替换 DLL**，直接改写机器预设的起始 G-code 模板：同一套无损改写逻辑、同样的三开关，签名校验永远不会触发，云端打印、账号、固件更新全部正常。支持两种界面：**悬浮面板**（`--float`，置顶小窗自动吸附 Studio 窗口右缘、跟随移动、Studio 最小化时自动隐藏，体验最接近内嵌）和传统主窗口；改完重启 Studio 生效。源码在 `tool/`，构建见 `tool/build.ps1`。

**方案二：补丁 DLL + 还原工作流** —— 开关改动写的是**机器预设 JSON**，与 DLL 无关：
> **① 拨好开关 → ② 安装程序点「还原官方 DLL」→ ③ 正常云端打印。**
> 还原后侧栏开关面板消失，但已写入的 G-code 修改**继续生效**——打印机执行的是切片文件里的内容，与哪个 DLL 无关。想再改设置时再装回补丁 DLL 即可。

## 已知限制

- **版本锁定**：补丁针对 02.09.02.65（已验证与 02.09.02.62 兼容：`Plater.cpp` / `SelectMachine.cpp` 两版完全一致，`GUI_App.cpp` 仅上游改了一处无关代码）。其它版本要先确认对应位置没变
- **官方升级会覆盖** `BambuStudio.dll`，补丁随之失效，需要用新源码重编
- 侧栏没有隐藏「该机型不存在」的开关（对话框那边会隐藏）
- 官方更新预设库会重新释放 `system/BBL`，把你的 `;@@CAP-…` 改写冲掉（不会报错，只是恢复默认）
- 只在 A1 0.4 上实测；macOS / Linux 未验证（代码本身是跨平台 wx + 标准库）

## Roadmap

- [x] 安装程序：强制阅读免责声明、版本/映像校验、备份与回滚、一键还原
- [x] 开机震动校准开关（M970/M974 行级定位，全机型通用）
- [x] 独立版工具（GUI + CLI，不替换 DLL，云端打印不受 -26 限制）
- [x] 独立版悬浮面板（`--float`：吸附 Studio 窗口边缘、跟随移动、最小化隐藏）
- [ ] 侧栏按 `state()` 结果隐藏不存在的段
- [ ] 截图与 GIF

## 目录结构

```
patches/        五个统一 diff 补丁（顺序应用即可）
docs/           机制说明、编译说明
scripts/        构建辅助脚本、安装脚本
installer/      安装程序源码（C# / WinForms）+ 构建脚本 + 生成的 exe
tool/           独立版调参工具源码（Win32 GUI + CLI，不替换 DLL）
DISCLAIMER.md   免责声明与使用条款（使用前必读，安装程序会强制阅读）
```

## 机制细节

想看清 `M622 J1` 条件块为什么挡不住、固件到底读什么、`prediction` 在哪，见 [docs/mechanism.md](docs/mechanism.md)。

## 许可与声明

- 本项目是 [Bambu Studio](https://github.com/bambulab/BambuStudio)（AGPL-3.0，基于 PrusaSlicer）的衍生修改，整体同样以 **AGPL-3.0** 发布，见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)
- **不隶属于、也未获 Bambu Lab 背书**；"Bambu Lab"、"Bambu Studio" 为其商标，此处仅作说明性使用
- 仓库**不包含**任何 Bambu 官方二进制、机器/耗材预设或图标资源，这些请从官方渠道获取
- 本项目**不发布预编译 DLL**：它绑定具体版本，且分发二进制需要同时提供完整对应源码（AGPL）。需要二进制请自行编译，或按 AGPL 自行发布并附源码
- 修改机器预设、替换官方组件属于有风险操作：可能影响打印质量、可能失去保修、极端情况下可能损坏设备。**请自行评估，作者不承担任何责任**
- 完整的免责条款、各校准项关闭后的具体后果、责任限制的边界，见 [DISCLAIMER.md](DISCLAIMER.md)（**使用前请阅读**）

## English

Unofficial patch for Bambu Studio (≥ 02.09.02.65) that adds a **Start G-code** panel to the left sidebar with three toggle switches: **Flow Calibration**, **Bed Leveling** and **Startup Vibration Check**. On A1 / A1 mini the "Auto bed leveling" / "Dynamic flow calibration" checkboxes in the print dialog are no-ops: the firmware still runs the `M622 J1` blocks inside the machine preset's `machine_start_gcode`. This patch lets you comment those blocks out (and restore them losslessly) from the UI, editing only the `machine_start_gcode` string of the current machine preset. The **Startup Vibration Check** switch targets the `M970`/`M974` excitation sweep — the loud "brrrr" shake before every print — via line-level matching that works on **all 31 machine presets**; vibration compensation during printing (`M975`) is untouched and still uses the last saved calibration; disabling it also removes the redundant `G28 X ; re-home XY` right after the sweep (it only exists to correct the toolhead after the sweep), while the initial homing is kept. Turning **bed leveling off** shows a risk-confirmation dialog first, and disabling the vibration check shows a notice about degraded print quality if the printer was recently moved or belts re-tensioned.

Source patches only, AGPL-3.0, no official binaries bundled. Tested on Windows with A1 0.4 nozzle. Build instructions in [docs/build-windows.md](docs/build-windows.md).

**Important — cloud printing restriction (error -26):** after replacing the DLL, sending prints via your Bambu account is blocked by Bambu's closed-source network plugin (`bambu_networking.dll`), which performs an Authenticode signature check on the host. This is Bambu's anti-tampering mechanism and this project does **not** bypass it. Two unaffected paths: the **standalone tool** (`BambuGcodeTuner.exe`, see `tool/` and the `BambuGcodeTuner-StandaloneTool.zip` release asset) never touches the DLL at all — same lossless rewriting logic, same switches, no signature check involved; or the restore workflow: flip the switches → restore the official DLL with the installer → print via cloud as usual — switch changes live in the **machine preset JSON**, so they keep working after the restore. LAN-mode printing and slicing/export are expected to be unaffected.
