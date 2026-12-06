# 免责声明 / Disclaimer

**适用范围**：本仓库 `bambu-start-gcode-tuner` 中的全部代码、补丁、文档与脚本（下称「本项目」）。
**最后更新**：2026-12-07
**维护者**：dww2-lab（https://github.com/dww2-lab）

---

## 1. 非官方，且无任何关联

本项目是 [Bambu Studio](https://github.com/bambulab/BambuStudio) 的**非官方第三方修改**。

- 与 Bambu Lab（拓竹）及其关联公司**没有任何隶属、合作、授权、背书或支持关系**
- "Bambu Lab"、"Bambu Studio"、"A1"、"AM" 等名称与标识为其各自权利人的商标或注册商标。本项目仅在**说明适用对象**这一必要范围内使用这些名称，不主张任何商标权，也不授权他人使用
- 本项目**不是** Bambu Studio 的官方版本，**不是**固件，**不是** Bambu Lab 的产品或服务的一部分
- 因使用本项目而产生的任何问题，请勿向 Bambu Lab 寻求支持；官方也有权拒绝为修改过的安装提供支持或保修

AGPL-3.0 第 7(e) 条明确将商标权排除在代码授权之外：即使代码许可允许你修改和分发，也**不**授予你使用权利人名称或标识的权利。

## 2. 无担保

本项目按**「现状」（AS IS）**提供，不附带任何明示或默示的担保，包括但不限于对**适销性、特定用途适用性、无侵权、无缺陷、安全性、不中断运行**的担保。

在适用法律允许的最大范围内，作者与贡献者**不保证**：

- 本项目无错误、无缺陷，或能在任何环境、任何版本上正常运行
- 修改后的起始 G-code 在你的机器上产生预期的打印结果
- 你的机器预设文件不会被写坏、被官方更新覆盖，或产生其它非预期变化
- 与任何特定版本的 Bambu Studio、固件、机型、耗材相兼容

## 3. 具体风险清单（请务必读完）

本项目做的是**改写你本机上的机器预设文件**，并可选地**替换已安装的官方 DLL**。这属于有实际后果的操作：

**3.1 关闭「流量校准」**：不再执行 `M983` / `M984` 的自动 K 值测量。打印将使用机器内已保存的流量系数（或上一卷耗材的结果）。换用新耗材、尤其是第三方耗材时，可能出现挤出不足或过挤，影响尺寸精度与表面质量。

**3.2 关闭「热床调平」**：不再执行 `G29 A1 ... M500` 的重新测床。机器仍会通过后续 `G29.2 S1` 加载**上一次保存**的网格。若热床、喷嘴、打印板在两次测量之间被更换或变形，网格将不再匹配，**存在喷嘴刮擦打印板、首层失败、甚至损坏打印板的风险**。

**3.3 关闭「校准线」**：跳过第二道校准线。首层验证信息减少，异常更难在打印早期被发现。

**3.4 替换官方 DLL**：DLL 与 Bambu Studio 主程序存在绑定关系。**版本不一致时可能在启动阶段崩溃、白屏或无法加载**。属于修改 `C:\Program Files` 下受保护目录的操作，需要管理员权限，并可能被安全软件拦截或告警。

**3.5 预设被覆盖**：`%APPDATA%\BambuStudio\system\BBL` 下的预设是 Studio 从安装目录释放的副本。官方更新预设、或你执行「恢复默认」时，本项目写入的标记可能被冲掉而**不报错**，开关状态会静默回到原厂值。

**3.6 写入失败的可能性**：本项目在写盘前会做合法性自检（JSON 结构、键完整性、内容一致性），并在首次改写时生成 `.capbak` 备份。但任何软件都可能存在未被发现的缺陷，**不排除**在极端情况下损坏预设文件、导致预设库加载失败的可能。

## 4. 你的责任

使用本项目即表示你已知悉并接受：

1. **自行备份**。至少备份 `%APPDATA%\BambuStudio` 与待替换的 DLL。仓库提供的 `.capbak` 只覆盖预设文件，不覆盖其它数据。
2. **自行核对版本**。替换 DLL 前确认版本号完全一致。
3. **自行验证**。首次修改后，建议先用小件、少耗材试打，确认首层正常再投入正式打印。
4. **自行承担合规责任**。在你所在法域内，修改、编译、分发本软件是否合法，由你自行判断。本项目不构成法律意见。
5. **遵守 AGPL-3.0**。若你分发本项目的二进制或修改版本，须同时提供完整的对应源码，并保留全部版权声明。

## 5. 责任限制

在**适用法律允许的最大范围内**，作者与贡献者对你因使用或无法使用本项目而产生的任何直接、间接、附带、特殊、惩罚性损害**不承担责任**，包括但不限于：

- 打印失败、耗材浪费、时间损失
- 打印机、打印板、喷嘴、热床或其它硬件的损坏
- 数据丢失、预设损坏、生产中断
- 利润损失、商誉损失、第三方索赔
- 因无法使用官方支持或保修而产生的费用

**明确不免除的部分**：本条不排除或限制依适用法律不得排除或限制的责任，例如因**故意或重大过失**造成的损害，以及**人身伤害**责任。在中华人民共和国境内，本条的效力受《中华人民共和国民法典》等法律约束（参见第 496–498 条关于格式条款、第 506 条关于免责条款无效情形的规定）。在此类情形下，本条其余部分仍在法律允许的范围内继续有效。

**这是免责声明，不是责任保险。** 它降低的是被主张责任时的法律基础，并不能使风险消失，也不能阻止他人提起诉讼。

## 6. 无二进制分发

本仓库**仅提供源码补丁**，不提供预编译的 DLL 或可执行文件。原因有二：

1. 二进制与 Bambu Studio 的具体版本严格绑定，跨版本无兼容性
2. AGPL-3.0 要求分发二进制时同时提供完整的对应源码

若你在别处获得了声称来自本项目的二进制文件，**其来源与完整性无法由本项目保证**，请自行核实。第三方重新分发的二进制，其安全性与合规性由该第三方负责。

## 7. 不构成建议

本项目及其文档中的一切内容（含 `docs/mechanism.md` 对软件行为的分析）**不构成**任何形式的专业建议——包括法律、安全、机械或电气建议。文档描述的是作者在特定版本上的观察结果，**可能随官方更新而失效**，也可能在你的环境中不成立。

## 8. 可分割性与变更

若本声明中任何条款被认定无效或不可执行，其余条款仍完全有效。作者保留随时修订本声明的权利；修订后的版本自提交至本仓库之时生效。你在修订后继续使用本项目，视为接受修订内容。

---

## English summary

This project is an **unofficial** third-party patch for Bambu Studio. It is **not affiliated with, authorized by, endorsed by, or supported by Bambu Lab**. "Bambu Lab", "Bambu Studio" and related names are trademarks of their respective owners and are used here only descriptively.

The software is provided **"AS IS"**, without warranty of any kind, express or implied, including merchantability, fitness for a particular purpose, and non-infringement. Disabling flow calibration, bed leveling or the calibration line, and replacing the application DLL, can degrade print quality, cause print failures, damage hardware (including the build plate and nozzle), void warranties, or render the application unable to start.

**To the maximum extent permitted by applicable law**, the authors and contributors accept no liability for any direct, indirect, incidental, special or consequential damages arising from the use of or inability to use this software. Nothing in this disclaimer excludes liability that cannot be excluded by law, such as liability for intentional misconduct, gross negligence, or personal injury.

You are responsible for backing up your data, verifying version compatibility, testing on inexpensive prints first, and complying with AGPL-3.0 when redistributing. This repository distributes **source patches only**, no binaries. This document is not legal advice.
