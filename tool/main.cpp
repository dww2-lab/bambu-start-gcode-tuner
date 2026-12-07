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
//   --float              只启动悬浮面板（置顶小窗，自动吸附 Bambu Studio 窗口边缘）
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
static const Tr T_OPEN_FLOAT   = {"Float panel (dock to Studio)", "悬浮面板（吸附 Studio）"};

// ---- 悬浮面板 ----
static const Tr T_F_TITLE         = {"Calibration Panel",              "校准面板"};
static const Tr T_F_FLOW          = {"Flow calibration",               "流量校准"};
static const Tr T_F_BED           = {"Bed leveling",                   "热床调平"};
static const Tr T_F_VIBE          = {"Vibration calibration",          "震动校准"};
static const Tr T_F_APPLY         = {"Apply",                          "应用"};
static const Tr T_F_RESTORE       = {"Restore",                        "还原"};
static const Tr T_F_NO_STUDIO     = {"Bambu Studio not detected (parked at screen edge).", "未检测到 Bambu Studio（停靠在屏幕边）。"};
static const Tr T_F_STUDIO_ON     = {"Studio running - changes take effect after restart.", "Studio 运行中——应用后需重启 Studio 生效。"};
static const Tr T_F_READY         = {"Studio closed. Start it again to load new settings.", "Studio 已退出。重新启动后生效。"};
static const Tr T_F_APPLYING      = {"Applying...",                    "正在应用…"};
static const Tr T_F_APPLIED       = {"Applied. Start Bambu Studio to take effect.", "已应用。启动 Bambu Studio 即生效。"};
static const Tr T_F_OKNC          = {"Already in requested state.",    "已处于目标状态，无需改动。"};
static const Tr T_F_FAIL          = {"Failed: ",                       "失败："};
static const Tr T_F_RESTORING     = {"Restoring factory template...",  "正在还原出厂模板…"};
static const Tr T_F_RESTORED      = {"Factory template restored.",     "已还原出厂模板。"};
static const Tr T_F_NO_BACKUP     = {"No backup (never modified).",    "无备份（从未修改过）。"};
static const Tr T_F_CONFIRM_CLOSE = {"Bambu Studio is running. Close it and apply?\n(Unsaved jobs will prompt to save)", "检测到 Bambu Studio 正在运行。关闭它并应用？\n（未保存的作业会提示保存）"};
static const Tr T_F_CLOSE_TIMEOUT = {"Bambu Studio did not exit in time. Cancelled.", "Bambu Studio 未在限时内退出，已取消。"};
static const Tr T_F_NO_MACHINE    = {"No templates found. Run Bambu Studio once first.", "未找到模板。请先运行一次 Bambu Studio。"};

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

// 悬浮面板状态
static HWND   g_float_hwnd   = nullptr;
static DWORD  g_studio_pid   = 0;
static HWND   g_studio_hwnd  = nullptr;
static LONG   g_dock_dx      = 12;    // 面板相对 Studio 窗口右上角的吸附偏移
static LONG   g_dock_dy      = 12;
static bool   g_float_dirty  = false; // 用户改了勾选但未应用时，定时器不回写
static int    g_tick         = 0;
static bool   g_user_dragging = false; // 只有真实拖拽才更新吸附偏移
static std::wstring g_status_msg;     // 悬浮面板临时状态文字（停留几秒）
static int    g_status_hold  = 0;

static const int IDC_COMBO    = 1001;
static const int IDC_CHK_FLOW = 1002;
static const int IDC_CHK_BED  = 1003;
static const int IDC_CHK_VIBE = 1004;
static const int IDC_APPLY    = 1005;
static const int IDC_RESTORE  = 1006;
static const int IDC_REFRESH  = 1007;
static const int IDC_STATUS   = 1008;
static const int IDC_WARN     = 1009;
static const int IDC_FLOAT    = 1010;

// 悬浮面板控件 ID
static const int IDC_F_COMBO    = 2001;
static const int IDC_F_CHK_FLOW = 2002;
static const int IDC_F_CHK_BED  = 2003;
static const int IDC_F_CHK_VIBE = 2004;
static const int IDC_F_APPLY    = 2005;
static const int IDC_F_RESTORE  = 2006;
static const int IDC_F_STATUS   = 2007;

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

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// 悬浮面板（定义在后面，主窗口需要提前引用）
static void open_float_window(HINSTANCE hInst);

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
        make(L"BUTTON", TR_U(T_OPEN_FLOAT), BS_PUSHBUTTON, 366, 208, 130, 30, IDC_FLOAT);
        make(L"STATIC", TR_U(T_HINT), 0, 16, 206, 340, 40, -1);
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
        else if (id == IDC_FLOAT && code == BN_CLICKED)   open_float_window(GetModuleHandleW(nullptr));
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ----------------------------- 悬浮面板模式 --------------------------------
// 独立置顶小窗，自动吸附 Bambu Studio 窗口边缘并跟随移动。
// 不修改 Studio 程序本体（只写预设模板文件），因此不存在 -26 风险。

static std::wstring float_settings_path()
{
    const std::wstring dir = appdata_dir() + L"\\BambuGcodeTuner";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\float.ini";
}

static void float_save_settings()
{
    if (!g_float_hwnd) return;
    const int idx = (int)SendMessageW(GetDlgItem(g_float_hwnd, IDC_F_COMBO), CB_GETCURSEL, 0, 0);
    wchar_t num[32];
    swprintf(num, 32, L"%ld", g_dock_dx);
    WritePrivateProfileStringW(L"float", L"machine",
        (idx >= 0 && idx < (int)g_machines.size()) ? g_machines[idx].display.c_str() : L"",
        float_settings_path().c_str());
    WritePrivateProfileStringW(L"float", L"dx", num, float_settings_path().c_str());
    swprintf(num, 32, L"%ld", g_dock_dy);
    WritePrivateProfileStringW(L"float", L"dy", num, float_settings_path().c_str());
}

static BOOL CALLBACK float_enum_proc(HWND hwnd, LPARAM lp)
{
    if (!IsWindowVisible(hwnd)) return TRUE;
    if (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid != g_studio_pid) return TRUE;
    wchar_t title[256] = {};
    GetWindowTextW(hwnd, title, 256);
    if (!title[0]) return TRUE;
    *(HWND*)lp = hwnd;
    return FALSE;
}

static bool find_studio_window()
{
    g_studio_pid = 0;
    g_studio_hwnd = nullptr;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = { sizeof(pe) };
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            std::wstring name(pe.szExeFile);
            std::transform(name.begin(), name.end(), name.begin(), ::towlower);
            if (name == L"bambu-studio.exe" || name == L"bambustudio.exe") {
                g_studio_pid = pe.th32ProcessID;
                found = true;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    if (!found) return false;
    EnumWindows(float_enum_proc, (LPARAM)&g_studio_hwnd);
    return g_studio_hwnd != nullptr;
}

static void float_set_status(const std::wstring& s, bool hold = false)
{
    g_status_msg = s;
    g_status_hold = hold ? 20 : 0;   // 临时提示停留 ~10 秒
    if (g_float_hwnd)
        SetWindowTextW(GetDlgItem(g_float_hwnd, IDC_F_STATUS), s.c_str());
}

// 定位：吸附 Studio 窗口右上外侧；放不下时翻到左侧；Studio 最大化时贴屏幕右缘；
// Studio 最小化时隐藏面板；没有 Studio 时停靠在屏幕右上角。
static void float_position()
{
    if (!g_float_hwnd) return;
    const bool have = find_studio_window();
    RECT fr;
    GetWindowRect(g_float_hwnd, &fr);
    const int w = fr.right - fr.left;
    const int h = fr.bottom - fr.top;

    const bool hold = g_status_hold > 0;
    if (hold) --g_status_hold;

    if (!have) {
        RECT wa;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        SetWindowPos(g_float_hwnd, HWND_TOPMOST, wa.right - w - 8, wa.top + 60, 0, 0,
                     SWP_NOSIZE | SWP_NOACTIVATE);
        ShowWindow(g_float_hwnd, SW_SHOWNOACTIVATE);
        if (!hold) float_set_status(tr(T_F_NO_STUDIO));
        return;
    }
    if (IsIconic(g_studio_hwnd)) {
        ShowWindow(g_float_hwnd, SW_HIDE);
        return;
    }

    RECT sr, wa;
    GetWindowRect(g_studio_hwnd, &sr);
    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(g_studio_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    wa = mi.rcWork;

    int x, y;
    if (sr.right >= wa.right && sr.left <= wa.left) {   // Studio 最大化：贴屏幕右缘内侧
        x = wa.right - w - 8;
        y = wa.top + 60;
    } else {
        x = sr.right + g_dock_dx;
        y = sr.top + g_dock_dy;
        if (x + w > wa.right) x = sr.left - w - 8;      // 右侧放不下 → 吸附左缘
        if (y < wa.top) y = wa.top;
        if (y + h > wa.bottom) y = wa.bottom - h;
        if (x < wa.left) x = wa.left;
    }
    SetWindowPos(g_float_hwnd, HWND_TOPMOST, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
    ShowWindow(g_float_hwnd, SW_SHOWNOACTIVATE);
    if (!hold) float_set_status(tr(T_F_STUDIO_ON));
}

static MachineInfo* float_machine()
{
    if (!g_float_hwnd) return nullptr;
    const int idx = (int)SendMessageW(GetDlgItem(g_float_hwnd, IDC_F_COMBO), CB_GETCURSEL, 0, 0);
    if (idx < 0 || idx >= (int)g_machines.size()) return nullptr;
    return &g_machines[idx];
}

static void float_sync_checkboxes()
{
    MachineInfo* m = float_machine();
    const struct { int id; const char* key; } rows[] = {
        { IDC_F_CHK_FLOW, "gcode_flow_cali" },
        { IDC_F_CHK_BED,  "gcode_bed_leveling" },
        { IDC_F_CHK_VIBE, "gcode_vibration_check" },
    };
    for (int i = 0; i < 3; ++i) {
        HWND chk = GetDlgItem(g_float_hwnd, rows[i].id);
        if (!m || m->st.find(rows[i].key) == m->st.end()) {
            EnableWindow(chk, FALSE);
            CheckDlgButton(g_float_hwnd, rows[i].id, BST_UNCHECKED);
        } else {
            EnableWindow(chk, TRUE);
            CheckDlgButton(g_float_hwnd, rows[i].id, m->st.at(rows[i].key) ? BST_CHECKED : BST_UNCHECKED);
        }
    }
    EnableWindow(GetDlgItem(g_float_hwnd, IDC_F_APPLY),   m != nullptr);
    EnableWindow(GetDlgItem(g_float_hwnd, IDC_F_RESTORE), m != nullptr);
}

static void float_reload_state()
{
    MachineInfo* m = float_machine();
    if (m) {
        std::string gcode;
        if (Slic3r::GUI::start_gcode_tuner::read_gcode_from_json(m->path_u8, gcode))
            m->st = Slic3r::GUI::start_gcode_tuner::state(gcode);
    }
    float_sync_checkboxes();
}

// Studio 在跑时：询问用户是否关闭它（发送 WM_CLOSE，未保存作业由 Studio 自己提示）
static bool ensure_studio_closed()
{
    if (!studio_running()) return true;
    if (MessageBoxW(g_float_hwnd, tr(T_F_CONFIRM_CLOSE).c_str(), tr(T_F_TITLE).c_str(),
                    MB_YESNO | MB_ICONQUESTION | MB_TOPMOST) != IDYES)
        return false;
    find_studio_window();
    if (g_studio_hwnd) PostMessageW(g_studio_hwnd, WM_CLOSE, 0, 0);
    for (int i = 0; i < 150 && studio_running(); ++i) {   // 最多等 60 秒，期间保持界面响应
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(400);
    }
    if (studio_running()) {
        MessageBoxW(g_float_hwnd, tr(T_F_CLOSE_TIMEOUT).c_str(), tr(T_F_TITLE).c_str(),
                    MB_OK | MB_ICONWARNING | MB_TOPMOST);
        return false;
    }
    return true;
}

static void float_on_apply()
{
    MachineInfo* m = float_machine();
    if (!m) return;
    if (!ensure_studio_closed()) return;

    std::map<std::string, bool> want;
    want["gcode_flow_cali"]       = IsDlgButtonChecked(g_float_hwnd, IDC_F_CHK_FLOW) == BST_CHECKED;
    want["gcode_bed_leveling"]    = IsDlgButtonChecked(g_float_hwnd, IDC_F_CHK_BED)  == BST_CHECKED;
    want["gcode_vibration_check"] = IsDlgButtonChecked(g_float_hwnd, IDC_F_CHK_VIBE) == BST_CHECKED;

    float_set_status(tr(T_F_APPLYING));
    const auto r = Slic3r::GUI::start_gcode_tuner::write_preset(m->path_u8, want);
    if (!r.ok)           float_set_status(tr(T_F_FAIL) + utf8_to_w(r.error), true);
    else if (!r.changed) float_set_status(tr(T_F_OKNC), true);
    else                 float_set_status(tr(T_F_APPLIED), true);
    g_float_dirty = false;
    float_reload_state();
}

static void float_on_restore()
{
    MachineInfo* m = float_machine();
    if (!m) return;
    const std::wstring bak = m->path_w + L".capbak";
    if (GetFileAttributesW(bak.c_str()) == INVALID_FILE_ATTRIBUTES) {
        float_set_status(tr(T_F_NO_BACKUP), true);
        return;
    }
    if (!ensure_studio_closed()) return;
    float_set_status(tr(T_F_RESTORING));
    if (CopyFileW(bak.c_str(), m->path_w.c_str(), FALSE))
        float_set_status(tr(T_F_RESTORED), true);
    else
        float_set_status(tr(T_F_FAIL) + std::to_wstring(GetLastError()), true);
    g_float_dirty = false;
    float_reload_state();
}

static LRESULT CALLBACK float_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE: {
        g_float_hwnd = hwnd;
        g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        auto make = [&](const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
            HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                                     x, y, w, h, hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
            SendMessageW(c, WM_SETFONT, (WPARAM)g_font, TRUE);
            return c;
        };
        make(L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_VSCROLL, 10, 10, 230, 200, IDC_F_COMBO);
        make(L"BUTTON", TR_U(T_F_FLOW), BS_AUTOCHECKBOX, 10, 44, 230, 20, IDC_F_CHK_FLOW);
        make(L"BUTTON", TR_U(T_F_BED),  BS_AUTOCHECKBOX, 10, 66, 230, 20, IDC_F_CHK_BED);
        make(L"BUTTON", TR_U(T_F_VIBE), BS_AUTOCHECKBOX, 10, 88, 230, 20, IDC_F_CHK_VIBE);
        make(L"BUTTON", TR_U(T_F_APPLY),   BS_PUSHBUTTON, 10, 112, 112, 26, IDC_F_APPLY);
        make(L"BUTTON", TR_U(T_F_RESTORE), BS_PUSHBUTTON, 128, 112, 112, 26, IDC_F_RESTORE);
        make(L"STATIC", L"", 0, 10, 146, 230, 44, IDC_F_STATUS);

        if (g_machines.empty()) scan_machines();
        HWND combo = GetDlgItem(hwnd, IDC_F_COMBO);
        for (const auto& mc : g_machines)
            SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)mc.display.c_str());

        const std::wstring ini = float_settings_path();
        wchar_t prev[256] = {};
        GetPrivateProfileStringW(L"float", L"machine", L"", prev, 256, ini.c_str());
        g_dock_dx = GetPrivateProfileIntW(L"float", L"dx", 12, ini.c_str());
        g_dock_dy = GetPrivateProfileIntW(L"float", L"dy", 12, ini.c_str());

        if (g_machines.empty()) {
            float_set_status(tr(T_F_NO_MACHINE));
        } else {
            int idx = 0;
            if (prev[0]) {
                for (int i = 0; i < (int)g_machines.size(); ++i)
                    if (_wcsicmp(g_machines[i].display.c_str(), prev) == 0) { idx = i; break; }
            }
            SendMessageW(combo, CB_SETCURSEL, idx, 0);
            float_reload_state();
        }
        SetTimer(hwnd, 1, 500, nullptr);
        return 0;
    }
    case WM_TIMER:
        ++g_tick;
        float_position();
        if (!g_float_dirty && (g_tick % 4) == 2) float_reload_state();
        return 0;
    case WM_COMMAND: {
        const int id   = LOWORD(wp);
        const int code = HIWORD(wp);
        if (id == IDC_F_COMBO && code == CBN_SELCHANGE) {
            g_float_dirty = false;
            float_reload_state();
            float_save_settings();
        }
        else if (id == IDC_F_APPLY && code == BN_CLICKED)   float_on_apply();
        else if (id == IDC_F_RESTORE && code == BN_CLICKED) float_on_restore();
        else if ((id == IDC_F_CHK_FLOW || id == IDC_F_CHK_BED || id == IDC_F_CHK_VIBE) && code == BN_CLICKED)
            g_float_dirty = true;
        return 0;
    }
    case WM_NCLBUTTONDOWN:
        // 记录"用户在拖标题栏"，WM_EXITSIZEMOVE 只有在这种情况下才更新吸附偏移
        if (wp == HTCAPTION) g_user_dragging = true;
        break;
    case WM_EXITSIZEMOVE: {
        if (!g_user_dragging) return 0;   // 过滤程序自身移动/显示引发的假事件
        g_user_dragging = false;
        // 手动拖动后：把新位置记为吸附偏移
        if (find_studio_window() && !IsIconic(g_studio_hwnd)) {
            RECT sr, fr;
            GetWindowRect(g_studio_hwnd, &sr);
            GetWindowRect(hwnd, &fr);
            g_dock_dx = fr.left - sr.right;
            g_dock_dy = fr.top - sr.top;
            float_save_settings();
        }
        return 0;
    }
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        float_save_settings();
        g_float_hwnd = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void open_float_window(HINSTANCE hInst)
{
    if (g_float_hwnd) {
        SetForegroundWindow(g_float_hwnd);
        return;
    }
    WNDCLASSW wc = {};
    wc.lpfnWndProc   = float_wnd_proc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BambuGcodeTunerFloat";
    RegisterClassW(&wc);

    RECT rc = { 0, 0, 250, 200 };
    AdjustWindowRectEx(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE,
                       WS_EX_TOPMOST | WS_EX_TOOLWINDOW);
    CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, wc.lpszClassName, tr(T_F_TITLE).c_str(),
                    WS_POPUP | WS_CAPTION | WS_SYSMENU,
                    CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                    nullptr, nullptr, hInst, nullptr);
    ShowWindow(g_float_hwnd, SW_SHOWNOACTIVATE);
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

    // 单实例：已有运行实例时把它带到前台，直接退出
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"BambuGcodeTunerSingleInstance");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND ex = FindWindowW(L"BambuGcodeTunerFloat", nullptr);
        if (!ex) ex = FindWindowW(L"BambuGcodeTunerStandalone", nullptr);
        if (ex) {
            if (IsIconic(ex)) ShowWindow(ex, SW_RESTORE);
            SetForegroundWindow(ex);
        }
        CloseHandle(mutex);
        return 0;
    }

    // --float：只启动悬浮面板（不开主窗口）
    bool want_float = false;
    for (const auto& a : args)
        if (a == L"--float") { want_float = true; break; }

    WNDCLASSW wc = {};
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (want_float) {
        open_float_window(hInst);
    } else {
        wc.lpfnWndProc   = wnd_proc;
        wc.lpszClassName = L"BambuGcodeTunerStandalone";
        RegisterClassW(&wc);

        const std::wstring title = tr(T_TITLE);
        HWND hwnd = CreateWindowExW(0, wc.lpszClassName, title.c_str(),
                                    WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                    CW_USEDEFAULT, CW_USEDEFAULT, 530, 450,
                                    nullptr, nullptr, hInst, nullptr);
        ShowWindow(hwnd, show);
        UpdateWindow(hwnd);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
