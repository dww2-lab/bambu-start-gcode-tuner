// ---------------------------------------------------------------------------
// BambuGcodeTuner.exe —— 起始 G-code 调参器（独立版）
//
// 不替换 BambuStudio.dll，直接改写 Bambu Studio 机器预设里的起始 G-code 模板，
// 因此不会触发官方网络插件的签名校验（云端发送打印报错 -26 的问题与此工具无关）。
//
// 核心改写逻辑与 DLL 补丁完全同源（StartGcodeTuner.hpp），无损、可逆、幂等：
//   关 = 段内每行前加 ';' 并加 ;@@CAP-OFF / ;@@CAP-END 标记
//   开 = 去掉标记并逐行还原；首次改写自动留 .capbak 备份
//
// 用法：直接双击运行。可选参数：
//   --datadir "<路径>"   指定 Bambu Studio 数据目录（默认 %APPDATA%\BambuStudio）
//
// 编译（MSVC，/MT 静态链接，无运行时依赖）：
//   cl /nologo /utf-8 /EHsc /std:c++17 /O2 /MT main.cpp /Fe:BambuGcodeTuner.exe ^
//      /I <BambuStudio 源码>\src ^
//      /I <boost include> ^
//      /link user32.lib gdi32.lib shell32.lib comctl32.lib advapi32.lib
// ---------------------------------------------------------------------------

#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <commctrl.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include <slic3r/GUI/StartGcodeTuner.hpp>

// ------------------------------- 双语文案 ---------------------------------

struct Tr { const char* en; const char* zh; };

static bool g_zh = false;

static std::wstring tr(const Tr& t)
{
    const char* s = g_zh ? t.zh : t.en;
    // 源码为 UTF-8，转 UTF-16
    if (!s || !*s) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n);
    return w;
}

static std::wstring utf8_to_w(const std::string& s)
{
    if (s.empty()) return std::wstring();
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

static std::string w_to_utf8(const std::wstring& w)
{
    if (w.empty()) return std::string();
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

#define TR_U(t) tr(t).c_str()

static const Tr T_TITLE        = {"Bambu Start G-code Tuner (standalone)",       "起始 G-code 调参器（独立版）"};
static const Tr T_MACHINE      = {"Printer / machine template:",                 "机型："};
static const Tr T_FLOW         = {"Flow Calibration (M983/M984)",                "流量校准（M983/M984）"};
static const Tr T_BED          = {"Bed Leveling (G29 A1 + M500)",                "热床调平（G29 A1 + M500）"};
static const Tr T_VIBE         = {"Startup Vibration Check (M970/M974)",         "开机震动校准（M970/M974）"};
static const Tr T_APPLY        = {"Apply",                                       "应用"};
static const Tr T_RESTORE      = {"Restore backup",                              "还原备份"};
static const Tr T_REFRESH      = {"Refresh",                                     "刷新"};
static const Tr T_WARN_STUDIO  = {"[!] Bambu Studio is running. Close it first - it caches presets in memory and may overwrite your changes on exit.",
                                  "[!] 检测到 Bambu Studio 正在运行。请先完全退出——它在内存里缓存预设，退出时可能把你的修改覆盖掉。"};
static const Tr T_OK_STUDIO    = {"Bambu Studio is not running.",                "Bambu Studio 未运行。"};
static const Tr T_NO_DATADIR   = {"Bambu Studio preset folder not found. Please install and run Bambu Studio once first.\r\nExpected: %APPDATA%\\BambuStudio\\system\\BBL\\machine\r\n(or pass --datadir \"<path>\")",
                                  "未找到 Bambu Studio 预设目录。请先安装并运行一次 Bambu Studio。\r\n预期位置：%APPDATA%\\BambuStudio\\system\\BBL\\machine\r\n（或用 --datadir \"<路径>\" 指定）"};
static const Tr T_NO_MACHINE   = {"No machine start-G-code templates found.",    "目录里没有机型起始 G-code 模板。"};
static const Tr T_HINT         = {"Off = comment out the G-code section (with markers). On = fully restore. A .capbak backup of each template is kept automatically. Restart Bambu Studio after applying.",
                                  "「关闭」= 注释掉对应 G-code 段（带标记，可无损还原）；「打开」= 完整还原。首次改写自动留 .capbak 备份。应用后需重启 Bambu Studio 生效。"};
static const Tr T_APPLYING     = {"Applying...",                                 "正在应用…"};
static const Tr T_APPLIED      = {"Applied. Remember to restart Bambu Studio. Backup: ", "已应用。请重启 Bambu Studio 生效。备份："};
static const Tr T_APPLY_OKNC   = {"No changes needed (already in the requested state).", "无需改动（已处于目标状态）。"};
static const Tr T_APPLY_FAIL   = {"Apply failed: ",                              "应用失败："};
static const Tr T_RESTORING    = {"Restoring backup...",                         "正在还原备份…"};
static const Tr T_RESTORED     = {"Backup restored (factory template).",         "备份已还原（恢复出厂模板）。"};
static const Tr T_NO_BACKUP    = {"No .capbak backup for this machine (it was never modified).", "此机型没有 .capbak 备份（从未被改写过）。"};
static const Tr T_RESTORE_FAIL = {"Restore failed: ",                            "还原失败："};
static const Tr T_STATE_LINE   = {"State: Flow=%s  Bed=%s  Vibe=%s",             "当前状态：流量=%s  调平=%s  震动=%s"};
static const Tr T_MISSING_SEGS = {" (sections not present on this model are disabled)", "（打勾不可用的项是此机型没有的段落）"};
static const Tr T_S_ON         = {"on",                                          "开"};
static const Tr T_S_OFF        = {"OFF",                                         "关"};
static const Tr T_S_NA         = {"n/a",                                         "无此段"};
static const Tr T_STUDIO_RUNNING = {"[BLOCKED] close Bambu Studio first.",       "【已阻止】请先退出 Bambu Studio。"};

// ------------------------------- 全局状态 ---------------------------------

struct MachineInfo
{
    std::wstring                      display;   // 机型名（文件名去掉后缀）
    std::wstring                      path_w;    // 模板 JSON 全路径（宽字符）
    std::string                       path_u8;   // UTF-8（给核心库）
    std::map<std::string, bool>       st;        // 三段状态
};

static HWND   g_hwnd          = nullptr;
static HFONT  g_font          = nullptr;
static std::wstring g_datadir;
static std::vector<MachineInfo> g_machines;

static const int IDC_COMBO    = 1001;
static const int IDC_CHK_FLOW = 1002;
static const int IDC_CHK_BED  = 1003;
static const int IDC_CHK_VIBE = 1004;
static const int IDC_APPLY    = 1005;
static const int IDC_RESTORE  = 1006;
static const int IDC_REFRESH  = 1007;
static const int IDC_STATUS   = 1008;
static const int IDC_WARN     = 1009;

// ------------------------------- 工具函数 ---------------------------------

static std::wstring appdata_dir()
{
    wchar_t buf[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf)))
        return std::wstring(buf);
    return std::wstring();
}

static bool studio_running()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = { sizeof(pe) };
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            std::wstring name(pe.szExeFile);
            std::transform(name.begin(), name.end(), name.begin(), ::towlower);
            if (name == L"bambu-studio.exe") { found = true; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static void scan_machines()
{
    g_machines.clear();
    const std::wstring pattern = g_datadir + L"\\* template machine_start_gcode.json";
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        MachineInfo m;
        m.path_w  = g_datadir + L"\\" + fd.cFileName;
        m.path_u8 = w_to_utf8(m.path_w);
        // 机型名 = 文件名去掉 " template machine_start_gcode.json"
        std::wstring name(fd.cFileName);
        const std::wstring suffix = L" template machine_start_gcode.json";
        if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
            name.resize(name.size() - suffix.size());
        m.display = name;
        std::string gcode;
        if (Slic3r::GUI::start_gcode_tuner::read_gcode_from_json(m.path_u8, gcode))
            m.st = Slic3r::GUI::start_gcode_tuner::state(gcode);
        g_machines.push_back(std::move(m));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(g_machines.begin(), g_machines.end(),
              [](const MachineInfo& a, const MachineInfo& b) { return a.display < b.display; });
}

static MachineInfo* current_machine()
{
    HWND combo = GetDlgItem(g_hwnd, IDC_COMBO);
    const int idx = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (idx < 0 || idx >= (int)g_machines.size()) return nullptr;
    return &g_machines[idx];
}

static void append_status(const std::wstring& text)
{
    HWND edit = GetDlgItem(g_hwnd, IDC_STATUS);
    const int len = GetWindowTextLengthW(edit);
    SendMessageW(edit, EM_SETSEL, len, len);
    SendMessageW(edit, EM_REPLACESEL, FALSE, (LPARAM)(text.c_str()));
    SendMessageW(edit, EM_SETSEL, (WPARAM)-1, (WPARAM)-1); // 滚到底
}

static std::wstring state_text(bool v)
{
    return tr(v ? T_S_ON : T_S_OFF);
}

static void refresh_machine_ui()
{
    MachineInfo* m = current_machine();
    const bool studio = studio_running();

    // 警告行
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_WARN), studio ? TR_U(T_WARN_STUDIO) : TR_U(T_OK_STUDIO));

    const bool have = m != nullptr;
    EnableWindow(GetDlgItem(g_hwnd, IDC_APPLY),   have && !studio);
    EnableWindow(GetDlgItem(g_hwnd, IDC_RESTORE), have && !studio);

    const struct { int id; const char* key; } rows[] = {
        { IDC_CHK_FLOW, "gcode_flow_cali"    },
        { IDC_CHK_BED,  "gcode_bed_leveling" },
        { IDC_CHK_VIBE, "gcode_vibration_check" },
    };
    std::wstring parts[3];
    for (int i = 0; i < 3; ++i) {
        HWND chk = GetDlgItem(g_hwnd, rows[i].id);
        if (!have) {
            EnableWindow(chk, FALSE);
            CheckDlgButton(g_hwnd, rows[i].id, BST_UNCHECKED);
            parts[i] = tr(T_S_NA);
            continue;
        }
        auto it = m->st.find(rows[i].key);
        if (it == m->st.end()) {
            EnableWindow(chk, FALSE); // 此机型没有该段
            CheckDlgButton(g_hwnd, rows[i].id, BST_UNCHECKED);
            parts[i] = tr(T_S_NA);
        } else {
            EnableWindow(chk, TRUE);
            CheckDlgButton(g_hwnd, rows[i].id, it->second ? BST_CHECKED : BST_UNCHECKED);
            parts[i] = state_text(it->second);
        }
    }

    // 状态框头几行：机型 + 状态概览
    if (have) {
        wchar_t line[256];
        swprintf(line, 256, tr(T_STATE_LINE).c_str(), parts[0].c_str(), parts[1].c_str(), parts[2].c_str());
        SetWindowTextW(GetDlgItem(g_hwnd, IDC_STATUS), line);
        append_status(std::wstring(L"\r\n") + tr(T_MISSING_SEGS));
    } else {
        SetWindowTextW(GetDlgItem(g_hwnd, IDC_STATUS), TR_U(T_NO_MACHINE));
    }
}

static void reload_combo()
{
    HWND combo = GetDlgItem(g_hwnd, IDC_COMBO);
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    scan_machines();
    for (const auto& m : g_machines)
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)m.display.c_str());
    if (!g_machines.empty()) SendMessageW(combo, CB_SETCURSEL, 0, 0);
    refresh_machine_ui();
}

static void on_apply()
{
    MachineInfo* m = current_machine();
    if (!m) return;
    if (studio_running()) { append_status(std::wstring(L"\r\n") + tr(T_STUDIO_RUNNING)); return; }

    std::map<std::string, bool> want;
    want["gcode_flow_cali"]      = IsDlgButtonChecked(g_hwnd, IDC_CHK_FLOW) == BST_CHECKED;
    want["gcode_bed_leveling"]   = IsDlgButtonChecked(g_hwnd, IDC_CHK_BED)  == BST_CHECKED;
    want["gcode_vibration_check"] = IsDlgButtonChecked(g_hwnd, IDC_CHK_VIBE) == BST_CHECKED;

    append_status(std::wstring(L"\r\n") + tr(T_APPLYING));
    const auto r = Slic3r::GUI::start_gcode_tuner::write_preset(m->path_u8, want);
    if (!r.ok) {
        append_status(std::wstring(L"\r\n") + tr(T_APPLY_FAIL) + utf8_to_w(r.error));
        return;
    }
    if (!r.changed) {
        append_status(std::wstring(L"\r\n") + tr(T_APPLY_OKNC));
    } else {
        append_status(std::wstring(L"\r\n") + tr(T_APPLIED) + utf8_to_w(r.backup));
    }
    // 重新加载状态
    std::string gcode;
    if (Slic3r::GUI::start_gcode_tuner::read_gcode_from_json(m->path_u8, gcode))
        m->st = Slic3r::GUI::start_gcode_tuner::state(gcode);
    refresh_machine_ui();
}

static void on_restore()
{
    MachineInfo* m = current_machine();
    if (!m) return;
    if (studio_running()) { append_status(std::wstring(L"\r\n") + tr(T_STUDIO_RUNNING)); return; }

    const std::wstring bak = m->path_w + L".capbak";
    if (GetFileAttributesW(bak.c_str()) == INVALID_FILE_ATTRIBUTES) {
        append_status(std::wstring(L"\r\n") + tr(T_NO_BACKUP));
        return;
    }
    append_status(std::wstring(L"\r\n") + tr(T_RESTORING));
    if (CopyFileW(bak.c_str(), m->path_w.c_str(), FALSE)) {
        append_status(std::wstring(L"\r\n") + tr(T_RESTORED));
        std::string gcode;
        if (Slic3r::GUI::start_gcode_tuner::read_gcode_from_json(m->path_u8, gcode))
            m->st = Slic3r::GUI::start_gcode_tuner::state(gcode);
        refresh_machine_ui();
    } else {
        append_status(std::wstring(L"\r\n") + tr(T_RESTORE_FAIL) + std::to_wstring(GetLastError()));
    }
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        g_hwnd = hwnd;
        g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

        auto make = [&](const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
            HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                                     x, y, w, h, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
            return c;
        };

        make(L"STATIC", TR_U(T_MACHINE), 0, 16, 14, 220, 20, -1);
        make(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL, 16, 36, 480, 300, IDC_COMBO);
        make(L"BUTTON", TR_U(T_FLOW), BS_AUTOCHECKBOX, 16, 78, 480, 24, IDC_CHK_FLOW);
        make(L"BUTTON", TR_U(T_BED),  BS_AUTOCHECKBOX, 16, 104, 480, 24, IDC_CHK_BED);
        make(L"BUTTON", TR_U(T_VIBE), BS_AUTOCHECKBOX, 16, 130, 480, 24, IDC_CHK_VIBE);
        make(L"BUTTON", TR_U(T_APPLY),   BS_PUSHBUTTON, 16, 166, 140, 30, IDC_APPLY);
        make(L"BUTTON", TR_U(T_RESTORE), BS_PUSHBUTTON, 166, 166, 140, 30, IDC_RESTORE);
        make(L"BUTTON", TR_U(T_REFRESH), BS_PUSHBUTTON, 316, 166, 140, 30, IDC_REFRESH);
        make(L"STATIC", TR_U(T_HINT), 0, 16, 206, 480, 40, -1);
        make(L"STATIC", L"", 0, 16, 250, 480, 20, IDC_WARN);
        HWND status = make(L"EDIT", L"", WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                           16, 274, 480, 130, IDC_STATUS);
        (void)status;

        reload_combo();
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        const int code = HIWORD(wp);
        if (id == IDC_COMBO && code == CBN_SELCHANGE) refresh_machine_ui();
        else if (id == IDC_APPLY && code == BN_CLICKED)   on_apply();
        else if (id == IDC_RESTORE && code == BN_CLICKED) on_restore();
        else if (id == IDC_REFRESH && code == BN_CLICKED) reload_combo();
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ------------------------------- CLI 模式 ---------------------------------

// 与 GUI 共用同一套扫描/应用/还原逻辑，便于自动化测试：
//   --list                    列出全部机型与三段状态
//   --set <机型> [--flow on|off] [--bed on|off] [--vibe on|off]
//   --restore <机型> / --restore-all   还原 .capbak 备份
static std::vector<std::wstring> split_args(const std::wstring& s)
{
    std::vector<std::wstring> out;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && iswspace(s[i])) ++i;
        if (i >= s.size()) break;
        if (s[i] == L'"') {
            const size_t q = s.find(L'"', i + 1);
            if (q == std::wstring::npos) break;
            out.push_back(s.substr(i + 1, q - i - 1));
            i = q + 1;
        } else {
            const size_t e = s.find_first_of(L" \t", i);
            if (e == std::wstring::npos) { out.push_back(s.substr(i)); break; }
            out.push_back(s.substr(i, e - i));
            i = e;
        }
    }
    return out;
}

static MachineInfo* find_machine(const std::wstring& name)
{
    for (auto& m : g_machines)
        if (_wcsicmp(m.display.c_str(), name.c_str()) == 0) return &m;
    for (auto& m : g_machines)                      // 退一步：子串匹配
        if (m.display.find(name) != std::wstring::npos) return &m;
    return nullptr;
}

static std::wstring g_cli_out;   // CLI 输出缓冲（最后统一刷出）

static int cli_main(const std::vector<std::wstring>& argv)
{
    auto wprint = [&](const std::wstring& s) { g_cli_out += s; };

    if (g_machines.empty()) scan_machines();
    if (g_machines.empty()) { wprint(L"NO MACHINE TEMPLATES FOUND\r\n"); return 1; }

    // 命令可能不在 argv[0]（前面可能有 --datadir），找到命令及其参数区
    size_t cmd_i = 0;
    while (cmd_i < argv.size() && argv[cmd_i] != L"--list" && argv[cmd_i] != L"--set" &&
           argv[cmd_i] != L"--restore" && argv[cmd_i] != L"--restore-all") ++cmd_i;
    if (cmd_i >= argv.size()) { wprint(L"NO COMMAND\r\n"); return 1; }
    const std::wstring cmd = argv[cmd_i];
    // 命令的操作数：cmd 后第一个非 -- 开头的参数（--set/--restore 的机型名）
    size_t operand_i = cmd_i + 1;
    if (operand_i < argv.size() && argv[operand_i].rfind(L"--", 0) == 0) operand_i = argv.size();

    if (cmd == L"--list") {
        for (const auto& m : g_machines) {
            auto get = [&](const char* k) -> std::wstring {
                auto it = m.st.find(k);
                if (it == m.st.end()) return L"n/a";
                return it->second ? L"on" : L"off";
            };
            wchar_t line[512];
            swprintf(line, 512, L"%s | flow=%s bed=%s vibe=%s\r\n",
                     m.display.c_str(), get("gcode_flow_cali").c_str(),
                     get("gcode_bed_leveling").c_str(), get("gcode_vibration_check").c_str());
            wprint(line);
        }
        return 0;
    }

    if (cmd == L"--set") {
        if (operand_i >= argv.size()) { wprint(L"MACHINE NAME REQUIRED\r\n"); return 1; }
        MachineInfo* m = find_machine(argv[operand_i]);
        if (!m) { wprint(L"MACHINE NOT FOUND\r\n"); return 1; }
        if (studio_running()) { wprint(L"STUDIO RUNNING - CLOSE IT FIRST\r\n"); return 2; }
        std::map<std::string, bool> want;
        for (size_t i = operand_i + 1; i + 1 < argv.size(); i += 2) {
            const bool on = _wcsicmp(argv[i + 1].c_str(), L"on") == 0;
            if      (_wcsicmp(argv[i].c_str(), L"--flow") == 0) want["gcode_flow_cali"]       = on;
            else if (_wcsicmp(argv[i].c_str(), L"--bed")  == 0) want["gcode_bed_leveling"]    = on;
            else if (_wcsicmp(argv[i].c_str(), L"--vibe") == 0) want["gcode_vibration_check"] = on;
        }
        const auto r = Slic3r::GUI::start_gcode_tuner::write_preset(m->path_u8, want);
        if (!r.ok) { wprint(L"FAIL: " + utf8_to_w(r.error) + L"\r\n"); return 3; }
        wprint(r.changed ? L"APPLIED, backup=" + utf8_to_w(r.backup) + L"\r\n"
                         : L"NO CHANGES NEEDED\r\n");
        return 0;
    }

    if (cmd == L"--restore" || cmd == L"--restore-all") {
        const bool all = cmd == L"--restore-all";
        MachineInfo* m = nullptr;
        if (!all) {
            if (operand_i >= argv.size()) { wprint(L"MACHINE NAME REQUIRED\r\n"); return 1; }
            m = find_machine(argv[operand_i]);
            if (!m) { wprint(L"MACHINE NOT FOUND\r\n"); return 1; }
        }
        if (studio_running()) { wprint(L"STUDIO RUNNING - CLOSE IT FIRST\r\n"); return 2; }
        int done = 0, skipped = 0;
        for (auto& mi : g_machines) {
            if (!all && mi.display != m->display) continue;
            const std::wstring bak = mi.path_w + L".capbak";
            if (GetFileAttributesW(bak.c_str()) == INVALID_FILE_ATTRIBUTES) { ++skipped; continue; }
            if (CopyFileW(bak.c_str(), mi.path_w.c_str(), FALSE)) ++done;
        }
        wchar_t line[128];
        swprintf(line, 128, L"RESTORED %d, NO-BACKUP %d\r\n", done, skipped);
        wprint(line);
        return 0;
    }

    wprint(L"UNKNOWN COMMAND\r\n");
    return 1;
}

// CLI 输出刷出：有控制台走 stdout（UTF-8，WriteFile 兼容管道重定向），
// 没有控制台（双击启动等）写到 %TEMP%\BambuGcodeTuner.out.txt
static void flush_cli_output()
{
    const std::string u8 = w_to_utf8(g_cli_out);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!out || out == INVALID_HANDLE_VALUE) {
        AttachConsole(ATTACH_PARENT_PROCESS);
        out = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    if (out && out != INVALID_HANDLE_VALUE) {
        DWORD n = 0;
        if (WriteFile(out, u8.c_str(), (DWORD)u8.size(), &n, nullptr)) return;
    }
    // 兜底：写临时文件
    wchar_t tmp[MAX_PATH] = {};
    if (GetTempPathW(MAX_PATH, tmp) > 0) {
        const std::wstring f = std::wstring(tmp) + L"BambuGcodeTuner.out.txt";
        HANDLE h = CreateFileW(f.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD n = 0;
            WriteFile(h, u8.c_str(), (DWORD)u8.size(), &n, nullptr);
            CloseHandle(h);
        }
    }
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR cmdline, int show)
{
    // 语言：简体中文环境用中文
    g_zh = (PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE);

    // 命令行：--datadir "<路径>"；--list / --set / --restore 走 CLI 模式
    g_datadir = appdata_dir() + L"\\BambuStudio\\system\\BBL\\machine";
    std::vector<std::wstring> args;
    if (cmdline) {
        args = split_args(cmdline);
        for (size_t i = 0; i + 1 < args.size(); ++i)
            if (_wcsicmp(args[i].c_str(), L"--datadir") == 0) g_datadir = args[i + 1];
        bool is_cli = false;
        for (const auto& a : args) {
            if (a == L"--list" || a == L"--set" || a == L"--restore" || a == L"--restore-all") {
                is_cli = true; break;
            }
        }
        if (is_cli) {
            const int rc = cli_main(args);
            flush_cli_output();
            return rc;
        }
    }

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSW wc = {};
    wc.lpfnWndProc   = wnd_proc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BambuGcodeTunerStandalone";
    RegisterClassW(&wc);

    const std::wstring title = tr(T_TITLE);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, title.c_str(),
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                CW_USEDEFAULT, CW_USEDEFAULT, 530, 450,
                                nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
