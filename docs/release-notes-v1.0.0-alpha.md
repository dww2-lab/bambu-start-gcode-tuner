# v1.0.0-alpha

**Start G-code Tuner / 起始 G-code 调参器** — turn Bambu Studio's startup G-code calibration sections into toggleable switches / 把 Bambu Studio 开机必跑的起始 G-code 校准段变成开关。

A collapsible **"Start G-code"** panel in the sidebar and the "Send Print" dialog with three switches: **Flow Calibration / Bed Leveling / Startup Vibration Check**. 在 Bambu Studio 左侧栏和「发送打印」对话框增加可折叠的**「起始 G-code」分区**，含三个独立开关：**流量校准 / 热床调平 / 开机震动校准**（消除每次打印开始时那声巨大 "brrrr" 激振扫描，全部机型可用）。

---

## ⚠️ Cloud printing / 云端打印必读

**EN:** After installing the patched DLL, sending prints via your Bambu account is blocked with "software is not signed" (error **-26**) — this is the signature check in Bambu's closed-source network plugin. This project does **not** bypass it. Three unaffected paths:
1. **Standalone tool (recommended):** `StartGcodeTuner-StandaloneTool.zip` — a ~0.5 MB portable app that edits the machine presets **without touching the DLL at all**: same lossless rewriting logic, same three switches, and Bambu's signature check never triggers. GUI (main window + floating panel that docks to the Studio window) + CLI included.
2. **Restore workflow:** flip the switches → click **Restore official DLL** in the installer → print via cloud as usual. Switch changes live in the **machine preset**, so they keep working after the restore.
3. Slice export / SD-card printing; LAN-mode printing is expected to work (please verify).

**中文：** 安装补丁 DLL 后，拓竹账号「云端发送打印」会被拦截（「软件未签名」，错误 **-26**）——这是拓竹闭源网络插件的签名校验机制，本项目**不绕过**。三条不受影响的路径：
1. **独立版工具（推荐）：** `StartGcodeTuner-StandaloneTool.zip` —— 约 0.5 MB 绿色单文件，**完全不替换 DLL**，直接改写机器预设：同一套无损改写逻辑、同样的三开关，签名校验永远不会触发。带图形界面（主窗口 + 吸附 Studio 的悬浮面板）和命令行。
2. **还原工作流：** 拨好开关 → 安装器点「还原官方 DLL」→ 云端打印照常。开关改动写在机器预设里，还原后依然生效。
3. 切片导出 / SD 卡打印；局域网打印预计可用（请实测）。

---

## Downloads / 下载

The installer ships in two languages. 安装器分中英文两个版本。

| Asset / 资产 | Language / 语言 | Contents / 内容 |
|---|---|---|
| `StartGcodeTuner-StandaloneTool.zip` | EN+ZH / 双语界面 | **Standalone tool** (no DLL replacement, cloud printing unaffected; floating panel + main window + CLI) 独立版工具 |
| `StartGcodeTuner-v1.0.0-alpha-EN.zip` | English | Installer (EN UI) + English user guide |
| `StartGcodeTuner-v1.0.0-alpha-CN.zip` | 中文 | 安装器（中文界面）+ 中文使用教程 |

> **No prebuilt DLL is distributed / 本版不再分发预编译 DLL**
> The patched `BambuStudio.dll` is no longer published as a binary. It is bound to one exact Studio version, and shipping the binary also triggers the AGPL obligation to provide the complete corresponding source, so only source and patches are kept. / 补丁 `BambuStudio.dll` 不再以二进制形式发布：它与单一 Studio 版本强绑定，且分发二进制还要承担 AGPL 的完整对应源码义务，因此只保留源码与补丁。
>
> Build it yourself per `docs/build-windows.md` (upstream tag `v02.09.02.65` + `patches/`), or skip the DLL entirely and use the standalone tool — same preset rewrite, no signature check touched. / 按 `docs/build-windows.md` 自行编译（上游 tag `v02.09.02.65` + `patches/`），或干脆不用 DLL、改用独立版工具——改的是同一份预设，效果相同。

**Install (EN):** unzip the installer package → build or obtain a `BambuStudio.dll` for your exact Studio version → put the DLL **and** its `.tunerinfo` manifest into the installer's `payload` folder → run `StartGcodeTunerSetup.exe` → the checklist should show a green "Version match" → Install. See the User Guide in the zip.

**Upgrading Studio?** The installer now refreshes `BambuStudio.dll.official.bak` when it detects the backup belongs to an older Studio build, so "restore official" always puts back a matching DLL.
**Studio 升级过？** 安装器现在会检查备份版本：如果 `.official.bak` 来自旧版 Studio，会用当前版本刷新它，避免「还原官方」把旧版 DLL 盖到新版上。

**安装（中文）：** 解压安装器包 → 自行编译或取得与本机 Studio 版本一致的 `BambuStudio.dll` → 把 DLL 和它的 `.tunerinfo` 清单一起放进安装器的 `payload` 文件夹 → 运行 `StartGcodeTunerSetup.exe` → 校验列表显示绿色「版本一致」→ 开始安装。详见安装器压缩包内的《使用教程》。

---

## Features / 特性

- Three switches: **Flow Calibration** (M983/M984), **Bed Leveling** (G29 A1+M500) — effective on models whose start G-code contains those blocks (A1 / A1 mini); **Startup Vibration Check** (M970/M974 excitation sweep) — effective on **all models** via line-level matching. 三个开关：流量校准、热床调平（按机型显示，A1 / A1 mini 有这两段）；开机震动校准按指令行匹配，**全部机型通用**。
- When the current machine preset contains a section this tool controls, the send-print dialog **hides the official no-op checkboxes** — no more duplicated switch sets. 当前机器预设里存在本工具接管的段时，发送打印对话框会自动隐藏官方对应的无效勾选，不再出现两套开关。
- Turning the vibration check off also drops the redundant re-home right after the sweep (`G28 X ; re-home XY`, present in 22 machine templates) while keeping the initial homing. 关闭震动校准时连带去掉扫描后那次多余的补救归零（22 个机型模板里有这行），起始归零保留。
- Flow Calibration / Bed Leveling (and the retired Purge Line) are force-restored to "on" on every Studio startup; the vibration switch respects your last choice. 流量校准、热床调平（及老版本的校准线）每次启动强制恢复打开；震动校准尊重你上次的选择。
- Turning Bed Leveling or the vibration check off pops a confirmation dialog first (risk notice / degraded-calibration notice). 关闭热床调平弹风险确认框、关闭震动校准弹提示框（机器近期移动过/调过皮带会提醒）。
- Installer: forced-read disclaimer; hard blocks on missing Studio / version mismatch; DLL version resource + manifest SHA256 fallback verification; one-click restore (automatic `.official.bak`). 安装器：免责声明强制阅读；未装 Studio / 版本不一致硬阻断；DLL 版本资源 + 清单降级校验；一键还原官方 DLL。
- Everything revertible / 全程可逆.

---

## Notes / 注意

- Unsigned binary — SmartScreen may warn on first run ("More info" → "Run anyway"). 未做代码签名，首次运行会弹 SmartScreen（「更多信息」→「仍要运行」）。
- A Studio upgrade overwrites the DLL; you have to rebuild it for the new version (the switch settings in your preset survive). Studio 升级会覆盖 DLL，需要用新版本源码重新编译一份（预设里的开关设置不受影响）。
- Alpha stage: test with a small print and check the first layer. alpha 阶段请先小件试打，确认首层正常。
- Modified build of Bambu Studio's AGPL-3.0 open-source code. **Not affiliated with or endorsed by Bambu Lab. This is not official Bambu Lab software.** 基于 Bambu Studio 的 AGPL-3.0 开源代码修改构建，与拓竹（Bambu Lab）无隶属或认可关系，非拓竹官方软件。
- Disclaimer: the Chinese text is authoritative; the English translation is provided for convenience (DISCLAIMER.md / DISCLAIMER.en.md). 免责声明以中文版为准，英文版仅供参考。
