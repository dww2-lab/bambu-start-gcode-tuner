# 起始 G-code 调优器 — Bambu Studio 补丁

给 Bambu Studio 左侧栏加一栏「起始 G-code」，用来**真正**关掉 A1 / A1 mini 的流量校准、热床调平、校准线。

> 非官方项目，不隶属于 Bambu Lab。基于 Bambu Studio 02.09.02.62 源码修改，遵循 AGPL-3.0。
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

- 左侧栏「打印机」内容下方、「项目耗材列表」上方，新增可折叠分区 **起始 G-code**，三个二段开关（打开 / 关闭）
- 「发送打印」对话框里也有一组同款开关
- 关：把该段 `M622 J1 … M623` 区块逐行前面加 `;`，并在首尾插入 `;@@CAP-OFF <段名>` / `;@@CAP-END <段名>` 两行标记
- 开：删掉两行标记，再把区块内每行开头的 `;` 去掉一个 —— 原本是注释的行经历 `;` → `;;` → `;`，所以**可完整还原，幂等**
- 落盘只替换当前机器预设 JSON 里 `machine_start_gcode` 这一个字符串值，键入顺序、`inherits` / `include` / `instantiation` 等全部逐字节保留；首次改写自动留 `.capbak` 备份
- 切换后立刻让当前切片结果失效（走 `on_config_change` → `Print::apply`），不用再去点「发送打印」
- 中文界面显示中文，其它语言沿用官方词条

## 支持的机型

按 02.09.02.62 官方预设实测扫描（判断依据是各机型 `machine_start_gcode` 里有没有对应标记）：

| 机型 | 流量校准 | 热床调平 | 校准线 |
|---|---|---|---|
| Bambu Lab A1 0.4 | ✅ | ✅ | ✅ |
| Bambu Lab A1 mini 0.4 | ✅ | ✅ | ❌ 无此段 |
| A2L / P2S / X2D 0.4 | ❌ | ✅ | ❌ |
| P1P / P1S / P2S 以外 P 系、X1 系、H2 系、H3C、P3C | ❌ | ❌ | ❌ |

- 作者只在 **A1 0.4 nozzle** 上实测过
- 标记不存在的机型，点开关不会有任何写入（`apply()` 返回「未改动」直接返回），但**目前侧栏仍会把三个开关都显示出来**，这是已知粗糙点，见 Roadmap
- 官方更新预设版本后，标记可能变化，需要重新适配

## 安装

### 方式一：替换官方 DLL（推荐，需管理员）

1. 按 [docs/build-windows.md](docs/build-windows.md) 编译出 `BambuStudio.dll`
2. 关闭 Bambu Studio
3. 备份 `C:\Program Files\Bambu Studio\BambuStudio.dll`
4. 用编译产物覆盖它（需管理员权限）
5. 正常启动 Studio

`scripts/install.ps1` 就是上面几步的自动化版本（自提权、只备份一次、被占用时改名再拷贝）。

### 方式二：便携目录（不碰官方安装）

把整套编译产物连同官方安装目录里的资源一起复制出来，用独立配置目录启动：

```bat
bambu-studio.exe --datadir "D:\bs-dev-data"
```

好处是不需要管理员、不影响日常使用；代价是多占约 1.5 GB，且配置与正式版不共享。

## 还原

- 预设：把 `*.json.capbak` 改名回 `*.json`（`system\BBL\machine\` 下，A1 通常是 `Bambu Lab A1 0.4 nozzle template machine_start_gcode.json.capbak`）
- 或者把三个开关全部打开，`apply()` 会还原成与原文件**逐字节相同**的内容
- DLL：恢复 `BambuStudio.dll.official.bak`，或直接重装官方版本
- 彻底干净：删除 `%APPDATA%\BambuStudio\system\BBL`，重启后 Studio 会从安装目录重新释放官方预设

## 编译

需要 Windows + Visual Studio 2022（MSVC v143）+ Windows SDK。

```bat
:: 1. 取源码（与补丁同一个版本）
git clone --branch v02.09.02.62 https://github.com/bambulab/BambuStudio.git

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
| `src/slic3r/GUI/StartGcodeTunerUi.hpp` | 新增（约 40 行） | 中英双语文案（运行时按界面语言选择） |
| `src/slic3r/GUI/Plater.cpp` | +167 行 | 侧栏折叠分区、三个开关、同步与写盘 |
| `src/slic3r/GUI/SelectMachine.cpp` | +152 行 | 「发送打印」对话框同款开关 |
| `src/slic3r/GUI/SelectMachine.hpp` | +12 行 | 成员与槽声明 |

全部是**纯插入**，没有删改上游任何一行，补丁可逐块审阅。

## 已知限制

- **版本锁定**：补丁针对 02.09.02.62。其它版本要先确认 `Plater.cpp` / `SelectMachine.cpp` 对应位置没变
- **官方升级会覆盖** `BambuStudio.dll`，补丁随之失效，需要用新源码重编
- 侧栏没有隐藏「该机型不存在」的开关（对话框那边会隐藏）
- 官方更新预设库会重新释放 `system/BBL`，把你的 `;@@CAP-…` 改写冲掉（不会报错，只是恢复默认）
- 只在 A1 0.4 上实测；macOS / Linux 未验证（代码本身是跨平台 wx + 标准库）

## Roadmap

- [ ] 侧栏按 `state()` 结果隐藏不存在的段
- [ ] 独立 CLI 工具：不换 DLL，直接改自己账号下的预设 JSON（跨版本可用）
- [ ] 更多机型的段落标记表（P1S / X1C 的起始 G-code 结构不同，需要单独定位）
- [ ] 截图与 GIF

## 目录结构

```
patches/     五个统一 diff 补丁（顺序应用即可）
docs/        机制说明、编译说明、安装与风险
scripts/     构建辅助脚本、安装脚本
DISCLAIMER.md  免责声明（使用前必读）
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

Unofficial patch for Bambu Studio (≥ 02.09.02.62) that adds a **Start G-code** panel to the left sidebar. On A1 / A1 mini the "Auto bed leveling" / "Dynamic flow calibration" checkboxes in the print dialog are no-ops: the firmware still runs the `M622 J1` blocks inside the machine preset's `machine_start_gcode`. This patch lets you comment those blocks out (and restore them losslessly) from the UI, editing only the `machine_start_gcode` string of the current machine preset.

Source patches only, AGPL-3.0, no official binaries bundled. Tested on Windows with A1 0.4 nozzle. Build instructions in [docs/build-windows.md](docs/build-windows.md).
