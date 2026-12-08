#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
构建英文版安装器：把 BambuGcodeTunerSetup 源码复制到临时目录，
应用 EN 翻译表（行级中文片段替换），用 disclaimer-en.txt 替换内嵌声明，
然后 dotnet build 输出 BambuGcodeTunerSetup-EN.exe。

用法:
    python build_lang.py en     # 构建英文版 -> installer/dist/BambuGcodeTunerSetup-EN.exe
中文版用 installer/build.ps1（现流程），本脚本只负责 EN。
"""
import json
import os
import shutil
import subprocess
import sys
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent   # installer/
SRC = ROOT / "BambuGcodeTunerSetup"

# ---------------------------------------------------------------------------
# EN 翻译表：{文件名: [(行号, [(旧片段, 新片段), ...]), ...]}
# 行号对应当前源码；应用时校验原行确实含旧片段，替换后该行不得再含非注释中文。
# ---------------------------------------------------------------------------
T = {
 "Core.cs": [
  (177, [("未找到 Bambu Studio 安装目录", "Bambu Studio install directory not found")]),
  (267, [("未指定文件", "No file selected")]),
  (274, [("文件不存在", "File does not exist")]),
  (307, [("文件太小，不像是 PE 文件", "File too small to be a PE image")]),
  (310, [("缺少 MZ 头，不是 Windows 可执行文件", "Missing MZ header - not a Windows executable")]),
  (314, [("PE 头偏移无效", "Invalid PE header offset")]),
  (317, [("缺少 PE 签名", "Missing PE signature")]),
  (326, [("不是 64 位（x64）映像", "Not a 64-bit (x64) image")]),
  (382, [("找不到 Bambu Studio 安装目录，请手动指定或先安装官方软件",
          "Cannot find the Bambu Studio install directory. Locate it manually or install the official software first")]),
  (384, [("安装目录下没有 ", "No "), ("，路径可能不正确", " in the install directory. The path may be wrong")]),
  (387, [("安装目录下没有 ", "No "), ("，无法读取软件版本用于比对",
          " in the install directory; cannot read the application version for comparison")]),
  (391, [("尚未选择要安装的 ", "No ")]),
  (399, [("所选文件不是有效的 PE 映像：", "The selected file is not a valid PE image: "),
         ("未知原因", "unknown reason")]),
  (401, [("所选文件不是 64 位映像，Bambu Studio 是 64 位程序，不能用 32 位 DLL 替换",
          "The selected file is not a 64-bit image. Bambu Studio is a 64-bit application and cannot be replaced with a 32-bit DLL")]),
  (403, [("所选文件不是 DLL 映像（可能是 exe），请确认选对了文件",
          "The selected file is not a DLL image (it may be an exe). Please verify you picked the right file")]),
  (406, [("文件名不是 ", "The file name is not "),
         ("。如果确实要安装这个文件，请自行确认来源", ". If you really want to install this file, verify its origin yourself")]),
  (409, [("文件只有 ", "The file is only "),
         ("，官方主 DLL 通常在 100 MB 以上，请确认这不是残缺文件",
          "; the official main DLL is usually over 100 MB. Make sure this is not a truncated file")]),
  (415, [("在所选 DLL 中找不到本项目的特征字符串，它可能不是本项目编译的产物（对照 README 确认来源）",
          "This project's signature string was not found in the selected DLL; it may not be built from this project (check the README to verify its origin)")]),
  (426, [("版本不一致：软件 ", "Version mismatch: application "),
         ("，DLL ", ", DLL "),
         ("。跨版本替换极可能启动失败，安装程序已阻止",
          ". Cross-version replacement very likely fails at startup; the installer has blocked it")]),
  (429, [("版本一致：", "Version match: ")]),
  (449, [("清单版本不一致：DLL 清单标明基于软件 ", "Manifest version mismatch: the DLL manifest says it was built for application "),
         (" 编译，当前软件是 ", ", but the current application is "),
         ("。跨版本替换极可能启动失败，安装程序已阻止",
          ". Cross-version replacement very likely fails at startup; the installer has blocked it")]),
  (455, [("版本按清单确认：DLL 基于", "Version confirmed by manifest: the DLL was built for"),
         ("软件 ", " application "),
         ("清单记录的版本", "the version recorded in the manifest")]),
  (456, [(" 编译，哈希校验一致", " and the hash matches"),
         ("，与当前软件 ", ", matching the current application "),
         (" 相符", "")]),
  (475, [("DLL 无版本信息，但与上次安装的文件逐字节相同（SHA256 一致），可覆盖安装",
          "The DLL has no version info, but is byte-for-byte identical to the last installed file (SHA256 matches); it can be reinstalled")]),
  (486, [("无法读取版本信息（软件 ", "Cannot read version info (application "),
         (" / DLL ", " / DLL "), ("未知", "unknown")]),
  (487, [("），也没有可核对的清单或安装记录。请自行确认两者来自同一版本",
          "), and there is no manifest or install record to verify. Please confirm both come from the same version")]),
  (533, [("目标目录 ： ", "Target directory : ")]),
  (534, [("目标文件 ： ", "Target file     : ")]),
  (535, [("来源文件 ： ", "Source file     : ")]),
  (536, [("来源大小 ： ", "Source size     : ")]),
  (537, [("来源版本 ： ", "Source version  : "), ("（无法读取）", "(unreadable)")]),
  (542, [("目标目录下找不到 ", "Cannot find ")]),
  (547, [("找不到要安装的 DLL", "Cannot find the DLL to install")]),
  (552, [("所选文件不是有效的 64 位 DLL 映像", "The selected file is not a valid 64-bit DLL image")]),
  (560, [("Bambu Studio 正在运行，请先完全退出后再安装",
          "Bambu Studio is running. Please exit it completely before installing")]),
  (563, [("检测到 Bambu Studio 正在运行，尝试结束进程…", "Bambu Studio is running; trying to end its process...")]),
  (565, [("已结束 ", "Ended "), (" 个进程", " process(es)")]),
  (568, [("无法结束 Bambu Studio 进程，请手动退出后重试",
          "Could not end the Bambu Studio process. Exit it manually and retry")]),
  (583, [("已备份原 DLL → ", "Backed up the original DLL -> "),
         ("（", " ("), (" MB）", " MB)")]),
  (587, [("备份原 DLL 失败，已中止：", "Failed to back up the original DLL; aborted: ")]),
  (616, [("原 DLL 备份已存在，保留不覆盖（", "The original DLL backup already exists; keeping it, not overwritten ("),
         ("）", ")")]),
  (607, [("检测到 Bambu Studio 已升级，原 DLL 备份已刷新为当前版本（",
          "Bambu Studio was upgraded; the original DLL backup was refreshed to the current build ("),
         (" MB）", " MB)")]),
  (611, [("刷新原 DLL 备份失败（不影响安装）：", "Failed to refresh the original DLL backup (install continues): ")]),
  (629, [("无法读取来源文件的哈希，已中止", "Cannot read the source file hash; aborted")]),
  (637, [("写入临时文件…", "Writing temp file...")]),
  (645, [("临时文件校验失败（复制过程损坏），已中止，原文件未改动",
          "Temp file verification failed (damaged during copy); aborted, the original file is untouched")]),
  (648, [("临时文件校验通过", "Temp file verification passed")]),
  (653, [("写入临时文件失败，原文件未改动：", "Failed to write the temp file; the original file is untouched: ")]),
  (663, [("已原子替换目标 DLL", "Atomically replaced the target DLL")]),
  (667, [("原子替换失败（", "Atomic replace failed ("),
         ("），改用直接覆盖", "); falling back to direct overwrite")]),
  (677, [("已覆盖目标 DLL", "Overwrote the target DLL")]),
  (681, [("替换失败：", "Replace failed: ")]),
  (682, [("尝试回滚…", "Trying to roll back...")]),
  (694, [("替换后校验失败（哈希不一致）", "Post-replace verification failed (hash mismatch)")]),
  (695, [("尝试回滚…", "Trying to roll back...")]),
  (699, [("替换后校验通过 ： ", "Post-replace verification passed : ")]),
  (708, [("(无界面同意记录：命令行模式安装)", "(No-UI consent record: command-line install)")]),
  (718, [("note=本文件由安装程序写入，用于识别安装状态与还原；agreed_at / disclaimer_* 为免责声明同意记录",
          "note=Written by the installer to identify install state and restore; agreed_at / disclaimer_* are the disclaimer consent record")]),
  (720, [("已写入安装记录：", "Install record written: ")]),
  (724, [("写入安装记录失败（不影响已完成的替换）：", "Failed to write the install record (the completed replacement is unaffected): ")]),
  (728, [("安装完成", "Install completed")]),
  (738, [("没有可用备份，无法回滚", "No backup available; cannot roll back")]),
  (746, [("已从备份恢复原 DLL", "Restored the original DLL from backup")]),
  (754, [("多次重试后仍无法恢复原 DLL，请手动把 ",
          "Could not restore the original DLL after several retries; manually copy "),
         (" 复制回 ", " back to ")]),
  (759, [("回滚失败：", "Rollback failed: ")]),
  (773, [("目标目录 ： ", "Target directory : ")]),
  (777, [("没有找到官方备份 ", "No official backup "),
         ("，无法还原。请重装官方软件", " found; cannot restore. Reinstall the official software")]),
  (783, [("检测到 Bambu Studio 正在运行，尝试结束进程…", "Bambu Studio is running; trying to end its process...")]),
  (785, [("已结束 ", "Ended "), (" 个进程", " process(es)")]),
  (788, [("无法结束 Bambu Studio 进程，请手动退出后重试",
          "Could not end the Bambu Studio process. Exit it manually and retry")]),
  (796, [("已从备份恢复：", "Restored from backup: "), (" → ", " -> ")]),
  (800, [("还原失败：", "Restore failed: ")]),
  (809, [("已移除安装记录", "Install record removed")]),
  (814, [("移除安装记录失败（不影响已恢复的 DLL）：", "Failed to remove the install record (the restored DLL is unaffected): ")]),
  (818, [("已还原为官方 DLL", "Restored to the official DLL")]),
  (843, [("路径为空", "Path is empty")]),
  (845, [("无清单", "No manifest")]),
 ],
 "InstallView.cs": [
  (63,  [("就绪。", "Ready.")]),
  (114, [("1. 检测安装环境", "1. Check the install environment")]),
  (120, [("浏览…", "Browse...")]),
  (125, [("选择 Bambu Studio 安装目录（包含 BambuStudio.dll 的目录）",
          "Select the Bambu Studio install directory (the folder containing BambuStudio.dll)")]),
  (131, [("安装目录", "Install directory")]),
  (135, [("软件版本", "App version")]),
  (139, [("当前 DLL", "Current DLL")]),
  (143, [("官方备份", "Official backup")]),
  (147, [("安装状态", "Install status")]),
  (217, [("2. 选择要安装的 BambuStudio.dll", "2. Select the BambuStudio.dll to install")]),
  (224, [("还没有 BambuStudio.dll？请到本项目仓库的 Releases 页下载与你 Studio 版本一致的 DLL 发行包",
          "No BambuStudio.dll yet? Download the DLL release matching your Studio version from this project's Releases page")]),
  (225, [("（DLL 与 .tunerinfo 校验清单一并放入即可，安装器会自动核对版本与哈希）：",
          "(put the DLL and its .tunerinfo manifest in together; the installer verifies version and hash automatically):")]),
  (248, [("浏览…", "Browse...")]),
  (253, [("选择要安装的 BambuStudio.dll", "Select the BambuStudio.dll to install")]),
  (254, [("DLL 文件 (*.dll)|*.dll|所有文件 (*.*)|*.*", "DLL files (*.dll)|*.dll|All files (*.*)|*.*")]),
  (268, [("DLL 文件", "DLL file")]),
  (291, [("开始安装", "Install")]),
  (295, [("还原官方 DLL", "Restore official DLL")]),
  (299, [("刷新检测", "Re-check")]),
  (303, [("关闭", "Close")]),
  (328, [("未找到安装目录", "Install directory not found")]),
  (335, [("（无法读取）", "(unreadable)")]),
  (340, [("文件不存在：", "File missing: ")]),
  (344, [("已存在：", "Exists: "), ("（还原时使用）", " (used for restore)")]),
  (345, [("尚无备份（首次安装会自动创建）", "No backup yet (created automatically on first install)")]),
  (353, [("已安装本项目", "Installed by this project"), ("（", " ("), ("）", ")")]),
  (358, [("未检测到本项目的安装记录（可能是官方原版）",
          "No install record of this project found (this may be the official original)")]),
  (378, [(r"● 请选择要安装的 BambuStudio.dll（通常位于本项目构建目录 build_app\\src\\ 下）",
          r"● Select the BambuStudio.dll to install (usually under this project's build directory build_app\\src\\)")]),
  (396, [("● 校验通过", "● Verification passed")]),
  (435, [("正在执行，请勿关闭窗口…", "Working; do not close this window...")]),
  (440, [("就绪。", "Ready.")]),
  (477, [("==== 还原官方 DLL ====", "==== Restore official DLL ====")]),
  (482, [("==== 开始安装（已在前一步确认） ====", "==== Install (confirmed in the previous step) ====")]),
  (497, [("无法继续", "Cannot continue")]),
  (506, [("检测到 Bambu Studio 正在运行。", "Bambu Studio is running.")]),
  (507, [("替换 DLL 前必须先退出，否则文件被占用、替换会失败。",
          "It must be exited before replacing the DLL, otherwise the file is locked and the replacement fails.")]),
  (508, [("如果现在结束进程，未保存的工程与切片结果将丢失。",
          "If you end the process now, unsaved projects and slicer output will be lost.")]),
  (509, [("【是】结束进程并继续安装", "[Yes] End the process and continue"),
         ("【否】我先自己保存并关闭，回到本界面再点一次", "[No] I will save and close it myself, then come back and click again")]),
  (510, [("Bambu Studio 正在运行", "Bambu Studio is running")]),
  (520, [("即将把以下 DLL 替换到 Bambu Studio 安装目录：",
          "The following DLL will replace the one in the Bambu Studio install directory:")]),
  (521, [("来源：", "Source: ")]),
  (522, [("目标：", "Target: ")]),
  (523, [("安装前会自动备份原 DLL（", "The original DLL will be backed up automatically first ("),
         ("）。", ").")]),
  (524, [("安装后可随时用「还原官方 DLL」退回。", "After installation you can revert anytime via \\\"Restore official DLL\\\".")]),
  (525, [("如果版本不一致或文件来源不可靠，软件可能无法启动。", "If versions mismatch or the file source is untrustworthy, the application may fail to start."),
         ("是否继续？", " Continue?")]),
  (527, [("确认安装", "Confirm install")]),
  (553, [("没有找到官方备份 ", "No official backup "),
         ("。", " found.")]),
  (554, [("如果之前从未安装过本项目，说明当前就是官方原版，无需还原。",
          "If this project was never installed before, the current DLL is the official original and needs no restore.")]),
  (555, [("如果你是从别处替换的 DLL 且没有备份，只能重装官方软件。",
          "If you replaced the DLL from elsewhere without a backup, your only option is reinstalling the official software.")]),
  (556, [("无法还原", "Cannot restore")]),
  (561, [("将把 ", "This will copy "),
         (" 复制回 ", " back to "), ("，", ",")]),
  (562, [("并移除本项目的安装记录。", "and remove this project's install record."),
         ("是否继续？", " Continue?")]),
  (563, [("确认还原", "Confirm restore")]),
  (594, [("异常：", "Exception: ")]),
  (596, [("安装过程中出现异常：", "An exception occurred during install: "), ("失败", "Failed")]),
  (613, [("异常：", "Exception: ")]),
  (615, [("还原过程中出现异常：", "An exception occurred during restore: "), ("失败", "Failed")]),
  (627, [("执行未返回结果。", "The operation returned no result."), ("失败", "Failed")]),
  (633, [("完成：", "Done: ")]),
  (639, [("已恢复为官方原版 BambuStudio.dll，启动 Bambu Studio 应与官方一致（侧栏没有「起始 G-code」分区）。",
          "Restored to the official original BambuStudio.dll; Bambu Studio should now behave exactly like the official build (no \\\"Start G-code\\\" section in the sidebar).")]),
  (640, [("调参器写入的起始 G-code 开关状态不受影响，云端发送打印恢复正常；备份文件已保留，如需再次使用调参功能，重新运行本安装器即可。",
          "The start-G-code switch states written by the tuner are unaffected and cloud send-print works again; the backup file is kept. To use the tuner again, simply run this installer again.")]),
  (644, [("下一步：启动 Bambu Studio，在左侧栏「打印机」与「项目耗材列表」之间应看到「起始 G-code」分区。",
          "Next: start Bambu Studio - you should see the \\\"Start G-code\\\" section in the sidebar, between \\\"Printer\\\" and \\\"Project filament list\\\".")]),
  (645, [("首次修改后请重新切片；建议先用小件试打，确认首层正常。",
          "Reslice after the first change; test with a small print first and confirm the first layer is good.")]),
  (646, [("注意：补丁 DLL 会使拓竹云端「发送打印」被拦截（错误 -26，官方插件的签名校验）。需要云端打印时，先用本安装器「还原官方 DLL」——开关设置已写入机器预设，还原后依然生效。局域网打印与切片导出不受影响。",
          "Note: the patched DLL causes Bambu cloud \\\"Send Print\\\" to be blocked (error -26, the official plugin's signature check). For cloud printing, first \\\"Restore official DLL\\\" with this installer - the switch settings are written into the machine preset and keep working after the restore. LAN printing and slice export are unaffected.")]),
  (650, [("完成", "Done")]),
  (654, [("失败：", "Failed: ")]),
  (656, [("已自动回滚到原 DLL。", "Rolled back to the original DLL automatically.")]),
  (657, [("失败", "Failed")]),
  (679, [("已取消管理员授权，安装未执行。", "Admin authorization was cancelled; install not executed.")]),
  (680, [("已取消管理员授权，未做任何更改。", "Admin authorization was cancelled; nothing was changed."),
         ("已取消", "Cancelled")]),
  (685, [("请求管理员权限失败：", "Failed to request admin rights: ")]),
  (686, [("无法请求管理员权限：", "Cannot request admin rights: "), ("失败", "Failed")]),
  (693, [("启动提权进程失败：", "Failed to start the elevated process: ")]),
  (694, [("启动提权进程失败：", "Failed to start the elevated process: "), ("失败", "Failed")]),
 ],
 "DisclaimerView.cs": [
  (52,  [("使用前必读：免责声明与风险告知", "Read before use: Disclaimer and Risk Notice")]),
  (54,  [("本程序会修改 Bambu Studio 的机器预设，并替换其安装目录下的 DLL。请完整阅读下面的全部内容。",
          "This program modifies Bambu Studio's machine presets and replaces the DLL in its install directory. Read everything below in full.")]),
  (95,  [("阅读进度：尚未读至末尾（请滚动到最后一行为止）",
          "Reading progress: not yet at the end (scroll to the last line)")]),
  (100, [("我已完整阅读并理解上述全部免责声明与风险告知，自愿承担使用本项目可能导致的一切后果",
          "I have read and understood the entire disclaimer and risk notice above, and I voluntarily accept all consequences of using this project")]),
  (121, [("同意并继续 →", "Agree and Continue ->")]),
  (131, [("退出（不做任何更改）", "Exit (make no changes)")]),
  (235, [("阅读进度：已读至最后一行", "Reading progress: reached the last line")]),
 ],
 "MainForm.cs": [
  (23,  [("起始 G-code 调参器 安装程序  v", "Start G-code Tuner Setup  v")]),
  (67,  [("Bambu Studio 起始 G-code 调参器", "Bambu Studio Start G-code Tuner")]),
  (77,  [("第三方非官方工具 · 与 Bambu Lab 无任何关联 · 使用前必须完整阅读免责声明",
          "Third-party unofficial tool - Not affiliated with Bambu Lab - Read the disclaimer in full before use")]),
  (87,  [("步骤 1 / 2", "Step 1 / 2")]),
  (145, [("步骤 1 / 2", "Step 1 / 2")]),
  (163, [("步骤 2 / 2（管理员）", "Step 2 / 2 (admin)"), ("步骤 2 / 2", "Step 2 / 2")]),
  (177, [("（内嵌免责声明缺失。此状态下不得继续安装，请重新获取完整安装包。）",
          "(The embedded disclaimer is missing. Installation must not continue in this state. Please re-obtain a complete installer package.)")]),
  (189, [("（读取内嵌免责声明失败：", "(Failed to read the embedded disclaimer: "),
         ("。此状态下不得继续安装。）", ". Installation must not continue in this state.)")]),
 ],
 "Program.cs": [
  (9,   [("起始 G-code 调参器 · 安装程序", "Start G-code Tuner - Installer")]),
  (72,  [("安装程序启动时出错：", "The installer failed to start:")]),
  (73,  [("启动失败", "Startup failed")]),
  (90,  [("==== 还原官方 DLL ====", "==== Restore official DLL ====")]),
  (95,  [("==== 安装 ====", "==== Install ====")]),
  (98,  [("[阻断] ", "[Block] "), ("[提示] ", "[Warn] "), ("[通过] ", "[Pass] ")]),
  (105, [("校验未通过，已中止", "Verification failed; aborted")]),
  (115, [("异常：", "Exception: ")]),
  (116, [("异常：", "Exception: ")]),
  (120, [("结果：成功 - ", "Result: SUCCESS - "), ("结果：失败 - ", "Result: FAILED - ")]),
 ],
}


def apply_translations(target_dir):
    """把翻译表应用到目标目录的源码上，返回 (替换行数, 残留中文行数)。"""
    replaced = 0
    leftovers = []
    for fn, rules in T.items():
        p = target_dir / fn
        lines = p.read_text(encoding="utf-8").split("\n")
        by_no = {}
        for no, pairs in rules:
            by_no.setdefault(no, []).extend(pairs)
        for no, pairs in by_no.items():
            line = lines[no - 1]
            for old, new in pairs:
                if old and old in line:
                    line = line.replace(old, new)
            lines[no - 1] = line
            replaced += 1
        p.write_text("\n".join(lines), encoding="utf-8", newline="")
        # 残留检查：忽略整行注释与「代码 + // 中文尾注释」的行
        for i, ln in enumerate(lines, 1):
            if not any("\u4e00" <= ch <= "\u9fff" for ch in ln):
                continue
            code_part = ln.split("//", 1)[0]
            if any("\u4e00" <= ch <= "\u9fff" for ch in code_part):
                leftovers.append("%s:%d" % (fn, i))
    return replaced, leftovers


def main():
    lang = sys.argv[1] if len(sys.argv) > 1 else "en"
    if lang != "en":
        print("only 'en' is supported; Chinese build uses build.ps1")
        return 2

    work = ROOT / "build_en"
    if work.exists():
        shutil.rmtree(work)
    proj_dst = work / "BambuGcodeTunerSetup"
    shutil.copytree(SRC, proj_dst,
                    ignore=shutil.ignore_patterns("bin", "obj", "disclaimer.txt"))
    # 英文声明顶替内嵌资源
    shutil.copyfile(SRC / "disclaimer-en.txt", proj_dst / "disclaimer.txt")

    # csproj 元数据英文化
    csproj = proj_dst / "BambuGcodeTunerSetup.csproj"
    t = csproj.read_text(encoding="utf-8")
    t = t.replace("<AssemblyTitle>Bambu Studio 起始 G-code 调参器 安装程序</AssemblyTitle>",
                  "<AssemblyTitle>Bambu Studio Start G-code Tuner Setup</AssemblyTitle>")
    t = t.replace("<NeutralLanguage>zh-CN</NeutralLanguage>",
                  "<NeutralLanguage>en-US</NeutralLanguage>")
    csproj.write_text(t, encoding="utf-8")

    replaced, leftovers = apply_translations(proj_dst)
    print("rules applied: %d" % replaced)
    if leftovers:
        print("WARNING leftover Chinese in code lines:")
        for x in leftovers:
            print("  " + x)

    subprocess.run(["dotnet", "build", "-c", "Release"], cwd=str(proj_dst), check=True,
                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    exe = work / "BambuGcodeTunerSetup" / "bin" / "Release" / "net471" / "BambuGcodeTunerSetup.exe"
    dst = ROOT / "dist" / "BambuGcodeTunerSetup-EN.exe"
    shutil.copyfile(exe, dst)
    print("wrote %s (%d bytes)" % (dst, dst.stat().st_size))
    return 0


if __name__ == "__main__":
    sys.exit(main())
