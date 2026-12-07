using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace BambuGcodeTunerSetup
{
    /// <summary>
    /// 第 2 步：环境检测 + 选择载荷 + 安装 / 还原。
    /// </summary>
    internal sealed class InstallView : UserControl
    {
        private readonly CliOptions _opt;

        private TextBox _rootBox;
        private TextBox _payloadBox;
        private Label _vVersion;
        private Label _vDll;
        private Label _vBackup;
        private Label _vState;
        private Label _checkLabel;
        private Label _status;
        private TextBox _log;
        private Button _bInstall;
        private Button _bRestore;
        private Button _bRefresh;
        private Button _bClose;
        private Button _bBrowsePayload;

        private StudioInfo _si = new StudioInfo();
        private PayloadInfo _pi = new PayloadInfo();
        private bool _busy;
        private bool _autoRan;

        public InstallView(CliOptions opt)
        {
            _opt = opt ?? new CliOptions();
            Dock = DockStyle.Fill;
            BackColor = Ui.Bg;
            Padding = new Padding(20, 14, 20, 12);

            var root = new TableLayoutPanel
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 5,
                BackColor = Ui.Bg
            };
            root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));      // 环境
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));      // 载荷
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));      // 状态
            root.RowStyles.Add(new RowStyle(SizeType.Percent, 100F)); // 日志
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));      // 按钮

            root.Controls.Add(BuildEnvCard(), 0, 0);
            root.Controls.Add(BuildPayloadCard(), 0, 1);

            _status = Ui.MakeLabel("就绪。", Ui.Body, Ui.Dim);
            _status.Margin = new Padding(2, 6, 0, 4);
            root.Controls.Add(_status, 0, 2);

            _log = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                WordWrap = false,
                BorderStyle = BorderStyle.FixedSingle,
                BackColor = Color.FromArgb(252, 252, 253),
                ForeColor = Color.FromArgb(46, 52, 60),
                Font = Ui.Mono,
                Dock = DockStyle.Fill,
                HideSelection = false
            };
            root.Controls.Add(_log, 0, 3);

            root.Controls.Add(BuildButtons(), 0, 4);

            Controls.Add(root);

            Load += delegate { Reload(); MaybeAutoRun(); };
        }

        // ---------------- 界面构建 ----------------

        private Control BuildEnvCard()
        {
            var card = new Panel
            {
                BackColor = Ui.Card,
                Padding = new Padding(14, 12, 14, 12),
                Dock = DockStyle.Top,
                AutoSize = true,
                Margin = new Padding(0, 0, 0, 8)
            };

            var grid = new TableLayoutPanel
            {
                ColumnCount = 2,
                RowCount = 6,
                AutoSize = true,
                Dock = DockStyle.Top,
                BackColor = Ui.Card
            };
            grid.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 96F));
            grid.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            for (int i = 0; i < 6; i++) grid.RowStyles.Add(new RowStyle(SizeType.AutoSize));

            var head = Ui.MakeLabel("1. 检测安装环境", Ui.F3, Ui.Text);
            grid.Controls.Add(head, 0, 0);
            grid.SetColumnSpan(head, 2);

            _rootBox = new TextBox { Font = Ui.Body, BorderStyle = BorderStyle.FixedSingle };

            var browse = Ui.Secondary("浏览…", 76);
            browse.Click += delegate
            {
                using (var dlg = new FolderBrowserDialog())
                {
                    dlg.Description = "选择 Bambu Studio 安装目录（包含 BambuStudio.dll 的目录）";
                    if (Directory.Exists(_rootBox.Text)) dlg.SelectedPath = _rootBox.Text;
                    if (dlg.ShowDialog(this) == DialogResult.OK) { _rootBox.Text = dlg.SelectedPath; Reload(); }
                }
            };

            AddRow(grid, 1, "安装目录", PathRow(_rootBox, browse));

            _vVersion = Ui.MakeLabel("-", Ui.Body, Ui.Text);
            _vVersion.MaximumSize = new Size(700, 0);
            AddRow(grid, 2, "软件版本", _vVersion);

            _vDll = Ui.MakeLabel("-", Ui.Body, Ui.Text);
            _vDll.MaximumSize = new Size(700, 0);
            AddRow(grid, 3, "当前 DLL", _vDll);

            _vBackup = Ui.MakeLabel("-", Ui.Body, Ui.Text);
            _vBackup.MaximumSize = new Size(700, 0);
            AddRow(grid, 4, "官方备份", _vBackup);

            _vState = Ui.MakeLabel("-", Ui.Body, Ui.Text);
            _vState.MaximumSize = new Size(700, 0);
            AddRow(grid, 5, "安装状态", _vState);

            card.Controls.Add(grid);
            return card;
        }

        private static void AddRow(TableLayoutPanel grid, int row, string caption, Control value)
        {
            if (grid.RowStyles.Count <= row) grid.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            var lbl = Ui.MakeLabel(caption, Ui.Body, Ui.Dim);
            lbl.Margin = new Padding(0, 6, 8, 0);
            value.Margin = new Padding(0, 4, 0, 0);
            grid.Controls.Add(lbl, 0, row);
            grid.Controls.Add(value, 1, row);
        }

        /// <summary>「输入框 + 右侧按钮」一行，宽度自适应。</summary>
        private static TableLayoutPanel PathRow(TextBox box, Button btn)
        {
            var tl = new TableLayoutPanel
            {
                ColumnCount = 2,
                RowCount = 1,
                AutoSize = true,
                Dock = DockStyle.Fill,
                BackColor = Ui.Card,
                Margin = new Padding(0)
            };
            tl.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            tl.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            tl.RowStyles.Add(new RowStyle(SizeType.AutoSize));

            box.Margin = new Padding(0, 2, 0, 2);
            box.Dock = DockStyle.Fill;

            btn.Height = 26;
            btn.Margin = new Padding(6, 0, 0, 0);
            btn.Dock = DockStyle.Fill;

            tl.Controls.Add(box, 0, 0);
            tl.Controls.Add(btn, 1, 0);
            return tl;
        }

        private Control BuildPayloadCard()
        {
            var card = new Panel
            {
                BackColor = Ui.Card,
                Padding = new Padding(14, 12, 14, 12),
                Dock = DockStyle.Top,
                AutoSize = true,
                Margin = new Padding(0, 0, 0, 8)
            };

            var panel = new TableLayoutPanel
            {
                ColumnCount = 2,
                RowCount = 4,
                AutoSize = true,
                Dock = DockStyle.Top,
                BackColor = Ui.Card
            };
            panel.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 96F));
            panel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            panel.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            panel.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            panel.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            panel.RowStyles.Add(new RowStyle(SizeType.AutoSize));

            var head = Ui.MakeLabel("2. 选择要安装的 BambuStudio.dll", Ui.F3, Ui.Text);
            panel.Controls.Add(head, 0, 0);
            panel.SetColumnSpan(head, 2);

            // 提示 DLL 的正规获取渠道：本项目仓库 Releases 页（与 Studio 版本一致 + 带 .tunerinfo 校验清单）
            const string RepoUrl        = "https://github.com/dww2-lab/bambu-start-gcode-tuner/releases";
            const string RepoUrlDisplay = "github.com/dww2-lab/bambu-start-gcode-tuner/releases";
            string hintPrefix = "还没有 BambuStudio.dll？请到本项目仓库的 Releases 页下载与你 Studio 版本一致的 DLL 发行包\r\n" +
                                "（DLL 与 .tunerinfo 校验清单一并放入即可，安装器会自动核对版本与哈希）：\r\n";
            var hint = new LinkLabel
            {
                Text = hintPrefix + RepoUrlDisplay,
                Font = Ui.Body,
                ForeColor = Ui.Dim,
                LinkColor = Ui.Accent,
                ActiveLinkColor = Ui.AccentDark,
                LinkBehavior = LinkBehavior.HoverUnderline,
                AutoSize = true,
                MaximumSize = new Size(760, 0),
                Margin = new Padding(0, 4, 0, 0),
                BackColor = Ui.Card
            };
            hint.LinkArea = new LinkArea(hintPrefix.Length, RepoUrlDisplay.Length);
            hint.LinkClicked += delegate
            {
                System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(RepoUrl) { UseShellExecute = true });
            };
            panel.Controls.Add(hint, 0, 1);
            panel.SetColumnSpan(hint, 2);

            _payloadBox = new TextBox { Font = Ui.Body, BorderStyle = BorderStyle.FixedSingle, ReadOnly = true };
            _bBrowsePayload = Ui.Secondary("浏览…", 76);
            _bBrowsePayload.Click += delegate
            {
                using (var dlg = new OpenFileDialog())
                {
                    dlg.Title = "选择要安装的 BambuStudio.dll";
                    dlg.Filter = "DLL 文件 (*.dll)|*.dll|所有文件 (*.*)|*.*";
                    string cur = _payloadBox.Text;
                    if (!string.IsNullOrEmpty(cur) && File.Exists(cur))
                        dlg.InitialDirectory = Path.GetDirectoryName(cur);
                    if (dlg.ShowDialog(this) == DialogResult.OK)
                    {
                        _payloadBox.Text = dlg.FileName;
                        Revalidate();
                    }
                }
            };

            var rowPanel = PathRow(_payloadBox, _bBrowsePayload);

            AddRow(panel, 2, "DLL 文件", rowPanel);

            _checkLabel = Ui.MakeLabel("", Ui.Body, Ui.Dim);
            _checkLabel.MaximumSize = new Size(760, 0);
            _checkLabel.Margin = new Padding(0, 8, 0, 0);
            panel.Controls.Add(_checkLabel, 0, 3);
            panel.SetColumnSpan(_checkLabel, 2);

            card.Controls.Add(panel);
            return card;
        }

        private Control BuildButtons()
        {
            var row = new FlowLayoutPanel
            {
                FlowDirection = FlowDirection.RightToLeft,
                WrapContents = false,
                AutoSize = true,
                Dock = DockStyle.Fill,
                Margin = new Padding(0, 6, 0, 0)
            };

            _bInstall = Ui.Primary("开始安装", 130);
            _bInstall.Click += OnInstallClick;
            row.Controls.Add(_bInstall);

            _bRestore = Ui.Secondary("还原官方 DLL", 140);
            _bRestore.Click += OnRestoreClick;
            row.Controls.Add(_bRestore);

            _bRefresh = Ui.Secondary("刷新检测", 110);
            _bRefresh.Click += delegate { Reload(); };
            row.Controls.Add(_bRefresh);

            _bClose = Ui.Secondary("关闭", 90);
            _bClose.Click += delegate
            {
                var f = FindForm();
                if (f != null) f.Close();
            };
            row.Controls.Add(_bClose);

            return row;
        }

        // ---------------- 状态刷新 ----------------

        private void Reload()
        {
            string root = _rootBox.Text.Trim();
            if (root.Length == 0) root = _opt.Root;
            if (root.Length == 0) root = Core.FindRoot();

            _si = Core.Probe(root);
            _rootBox.Text = _si.Root;

            if (_si.Root.Length == 0)
            {
                _vVersion.Text = "-";
                _vDll.Text = "未找到安装目录";
                _vBackup.Text = "-";
                _vState.Text = "-";
                _vDll.ForeColor = Ui.Bad;
            }
            else
            {
                _vVersion.Text = _si.Version.Length > 0 ? _si.Version : "（无法读取）";
                _vVersion.ForeColor = _si.Version.Length > 0 ? Ui.Text : Ui.Warn;

                _vDll.Text = _si.HasDll
                    ? _si.DllPath + "   [" + _si.DllSizeText + (_si.DllVersion.Length > 0 ? ", " + _si.DllVersion : "") + "]"
                    : "文件不存在：" + _si.DllPath;
                _vDll.ForeColor = _si.HasDll ? Ui.Text : Ui.Bad;

                _vBackup.Text = _si.HasBackup
                    ? "已存在：" + Path.GetFileName(_si.BackupPath) + "（还原时使用）"
                    : "尚无备份（首次安装会自动创建）";
                _vBackup.ForeColor = Ui.Text;

                if (_si.HasMarker)
                {
                    var m = Core.ReadMarker(_si.MarkerPath);
                    string at;
                    m.TryGetValue("installed_at", out at);
                    _vState.Text = "已安装本项目" + (string.IsNullOrEmpty(at) ? "" : "（" + at + "）");
                    _vState.ForeColor = Ui.Ok;
                }
                else
                {
                    _vState.Text = "未检测到本项目的安装记录（可能是官方原版）";
                    _vState.ForeColor = Ui.Dim;
                }
            }

            string pl = _payloadBox.Text.Trim();
            if (pl.Length == 0) pl = _opt.Payload;
            if (pl.Length == 0) pl = GuessPayload();
            _payloadBox.Text = pl;

            Revalidate();
        }

        private void Revalidate()
        {
            _pi = Core.Inspect(_payloadBox.Text.Trim());
            var checks = Core.Validate(_si, _pi);

            if (!_pi.Exists)
            {
                _checkLabel.Text = "● 请选择要安装的 BambuStudio.dll（通常位于本项目构建目录 build_app\\src\\ 下）";
                _checkLabel.ForeColor = Ui.Dim;
                _bInstall.Enabled = false;
                _bRestore.Enabled = _si.HasBackup;
                return;
            }

            Level worst = Level.Ok;
            var sb = new System.Text.StringBuilder();
            foreach (var c in checks)
            {
                string mark = c.Level == Level.Block ? "■ " : (c.Level == Level.Warn ? "▲ " : "● ");
                sb.AppendLine(mark + c.Text);
                if ((int)c.Level > (int)worst) worst = c.Level;
            }

            if (checks.Count == 0)
            {
                sb.AppendLine("● 校验通过");
            }

            _checkLabel.Text = sb.ToString().TrimEnd();
            _checkLabel.ForeColor = worst == Level.Block ? Ui.Bad : (worst == Level.Warn ? Ui.Warn : Ui.Ok);

            _bInstall.Enabled = !_busy && worst != Level.Block;
            _bRestore.Enabled = !_busy && _si.HasBackup;
        }

        private string GuessPayload()
        {
            try
            {
                string dir = Path.GetDirectoryName(Program.ExecutablePath);
                if (string.IsNullOrEmpty(dir)) return "";
                var cands = new List<string>();
                cands.Add(Path.Combine(dir, Core.DllName));
                cands.Add(Path.Combine(dir, "payload", Core.DllName));
                cands.Add(Path.GetFullPath(Path.Combine(dir, "..", Core.DllName)));
                foreach (var c in cands)
                    if (File.Exists(c)) return Path.GetFullPath(c);
            }
            catch { }
            return "";
        }

        private void SetBusy(bool busy)
        {
            _busy = busy;
            _bRefresh.Enabled = !busy;
            _bClose.Enabled = !busy;
            _bBrowsePayload.Enabled = !busy;
            _rootBox.Enabled = !busy;

            if (busy)
            {
                _bInstall.Enabled = false;
                _bRestore.Enabled = false;
                _status.Text = "正在执行，请勿关闭窗口…";
                _status.ForeColor = Ui.Accent;
            }
            else
            {
                _status.Text = "就绪。";
                _status.ForeColor = Ui.Dim;
                Revalidate();
            }
        }

        private void SafeLog(string s)
        {
            if (s == null) return;
            if (IsDisposed) return;
            try
            {
                if (InvokeRequired) BeginInvoke((MethodInvoker)(delegate { AppendLog(s); }));
                else AppendLog(s);
            }
            catch { }
        }

        private void AppendLog(string s)
        {
            try
            {
                _log.AppendText(s + Environment.NewLine);
            }
            catch { }
        }

        // ---------------- 动作 ----------------

        private void MaybeAutoRun()
        {
            if (_autoRan) return;
            if (!_opt.Auto) return;
            _autoRan = true;

            if (_opt.Restore)
            {
                AppendLog("==== 还原官方 DLL ====");
                RunRestore();
            }
            else
            {
                AppendLog("==== 开始安装（已在前一步确认） ====");
                RunInstall(false);
            }
        }

        private void OnInstallClick(object sender, EventArgs e)
        {
            if (_busy) return;

            Reload();
            var checks = Core.Validate(_si, _pi);
            foreach (var c in checks)
            {
                if (c.Level == Level.Block)
                {
                    MessageBox.Show(this, c.Text, "无法继续", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }
            }

            bool kill = false;
            if (Core.IsStudioRunning())
            {
                var r = MessageBox.Show(this,
                    "检测到 Bambu Studio 正在运行。\r\n\r\n" +
                    "替换 DLL 前必须先退出，否则文件被占用、替换会失败。\r\n" +
                    "如果现在结束进程，未保存的工程与切片结果将丢失。\r\n\r\n" +
                    "【是】结束进程并继续安装\r\n【否】我先自己保存并关闭，回到本界面再点一次",
                    "Bambu Studio 正在运行",
                    MessageBoxButtons.YesNo,
                    MessageBoxIcon.Warning,
                    MessageBoxDefaultButton.Button2);

                if (r != DialogResult.Yes) return;
                kill = true;
            }

            string msg =
                "即将把以下 DLL 替换到 Bambu Studio 安装目录：\r\n\r\n" +
                "来源：" + _pi.Path + "\r\n" +
                "目标：" + _si.DllPath + "\r\n\r\n" +
                "安装前会自动备份原 DLL（" + Path.GetFileName(_si.BackupPath) + "）。\r\n" +
                "安装后可随时用「还原官方 DLL」退回。\r\n\r\n" +
                "如果版本不一致或文件来源不可靠，软件可能无法启动。\r\n是否继续？";

            if (MessageBox.Show(this, msg, "确认安装", MessageBoxButtons.YesNo, MessageBoxIcon.Question,
                    MessageBoxDefaultButton.Button2) != DialogResult.Yes)
                return;

            if (!Core.IsAdmin() && Core.IsUnderProgramFiles(_si.Root))
            {
                // 同意时间随命令行传给提权子进程，保证 install.ini 里的 agreed_at 是
                // 用户勾选那一刻，而不是提权重启后的时间
                string args = "--elevated --agreed --auto --root \"" + _si.Root + "\" --payload \"" + _pi.Path + "\""
                    + (Program.AgreedAt == DateTime.MinValue ? ""
                        : " --agreed-at \"" + Program.AgreedAt.ToString("yyyy-MM-dd HH:mm:ss") + "\"");
                if (RelaunchElevated(args)) return;
                return;
            }

            RunInstall(kill);
        }

        private void OnRestoreClick(object sender, EventArgs e)
        {
            if (_busy) return;

            Reload();
            if (!_si.HasBackup)
            {
                MessageBox.Show(this,
                    "没有找到官方备份 " + Core.BackupSuffix + "。\r\n\r\n" +
                    "如果之前从未安装过本项目，说明当前就是官方原版，无需还原。\r\n" +
                    "如果你是从别处替换的 DLL 且没有备份，只能重装官方软件。",
                    "无法还原", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            if (MessageBox.Show(this,
                    "将把 " + Path.GetFileName(_si.BackupPath) + " 复制回 " + Core.DllName + "，\r\n" +
                    "并移除本项目的安装记录。\r\n\r\n是否继续？",
                    "确认还原", MessageBoxButtons.YesNo, MessageBoxIcon.Question,
                    MessageBoxDefaultButton.Button2) != DialogResult.Yes)
                return;

            if (!Core.IsAdmin() && Core.IsUnderProgramFiles(_si.Root))
            {
                string args = "--elevated --agreed --auto --restore --root \"" + _si.Root + "\"";
                if (RelaunchElevated(args)) return;
                return;
            }

            RunRestore();
        }

        private async void RunInstall(bool killRunning)
        {
            var si = _si;
            var pi = _pi;

            SetBusy(true);
            try
            {
                var res = await Task.Run(delegate
                {
                    return Core.Install(si, pi, killRunning, SafeLog);
                });

                Finish(res, false);
            }
            catch (Exception ex)
            {
                AppendLog("异常：" + ex);
                SetBusy(false);
                MessageBox.Show(this, "安装过程中出现异常：\r\n\r\n" + ex.Message, "失败",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private async void RunRestore()
        {
            var si = _si;

            SetBusy(true);
            try
            {
                var res = await Task.Run(delegate { return Core.Restore(si, SafeLog); });
                Finish(res, true);
            }
            catch (Exception ex)
            {
                AppendLog("异常：" + ex);
                SetBusy(false);
                MessageBox.Show(this, "还原过程中出现异常：\r\n\r\n" + ex.Message, "失败",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void Finish(OpResult res, bool isRestore)
        {
            SetBusy(false);
            Reload();

            if (res == null)
            {
                MessageBox.Show(this, "执行未返回结果。", "失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }

            if (res.Ok)
            {
                _status.Text = "完成：" + res.Message;
                _status.ForeColor = Ui.Ok;
                string next;
                if (isRestore)
                {
                    // 还原成功：官方 DLL 没有调参功能，文案必须与安装场景区分开
                    next = "已恢复为官方原版 BambuStudio.dll，启动 Bambu Studio 应与官方一致（侧栏没有「起始 G-code」分区）。\r\n" +
                           "调参器写入的起始 G-code 开关状态不受影响，云端发送打印恢复正常；备份文件已保留，如需再次使用调参功能，重新运行本安装器即可。";
                }
                else
                {
                    next = "下一步：启动 Bambu Studio，在左侧栏「打印机」与「项目耗材列表」之间应看到「起始 G-code」分区。\r\n" +
                           "首次修改后请重新切片；建议先用小件试打，确认首层正常。\r\n\r\n" +
                           "注意：补丁 DLL 会使拓竹云端「发送打印」被拦截（错误 -26，官方插件的签名校验）。需要云端打印时，先用本安装器「还原官方 DLL」——开关设置已写入机器预设，还原后依然生效。局域网打印与切片导出不受影响。";
                }
                MessageBox.Show(this,
                    res.Message + "。\r\n\r\n" + next,
                    "完成", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            else
            {
                _status.Text = "失败：" + res.Message;
                _status.ForeColor = Ui.Bad;
                string extra = res.RolledBack ? "\r\n\r\n已自动回滚到原 DLL。" : "";
                MessageBox.Show(this, res.Message + extra, "失败", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private bool RelaunchElevated(string args)
        {
            try
            {
                var psi = new ProcessStartInfo(Program.ExecutablePath, args);
                psi.Verb = "runas";
                psi.UseShellExecute = true;
                psi.WorkingDirectory = Path.GetDirectoryName(Program.ExecutablePath);
                Process.Start(psi);

                var f = FindForm();
                if (f != null) f.Close();
                return true;
            }
            catch (Win32Exception ex)
            {
                if (ex.NativeErrorCode == 1223)
                {
                    AppendLog("已取消管理员授权，安装未执行。");
                    MessageBox.Show(this, "已取消管理员授权，未做任何更改。", "已取消",
                        MessageBoxButtons.OK, MessageBoxIcon.Information);
                }
                else
                {
                    AppendLog("请求管理员权限失败：" + ex.Message);
                    MessageBox.Show(this, "无法请求管理员权限：\r\n" + ex.Message, "失败",
                        MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
                return false;
            }
            catch (Exception ex)
            {
                AppendLog("启动提权进程失败：" + ex.Message);
                MessageBox.Show(this, "启动提权进程失败：\r\n" + ex.Message, "失败",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
                return false;
            }
        }
    }
}
