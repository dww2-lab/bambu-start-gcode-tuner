using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Text;
using System.Windows.Forms;

namespace BambuGcodeTunerSetup
{
    internal sealed class MainForm : Form
    {
        private readonly CliOptions _opt;
        private Panel _host;
        private Label _step;
        private DisclaimerView _disclaimer;
        private InstallView _install;
        private bool _installBuilt;

        public MainForm(CliOptions opt)
        {
            _opt = opt ?? new CliOptions();

            Text = "起始 G-code 调参器 安装程序  v" + Program.AppVersion;
            Font = Ui.Body;
            BackColor = Ui.Bg;
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96F, 96F);
            ClientSize = new Size(880, 700);
            MinimumSize = new Size(760, 560);
            StartPosition = FormStartPosition.CenterScreen;
            MaximizeBox = false;
            FormBorderStyle = FormBorderStyle.FixedSingle;

            BuildChrome();

            Load += delegate
            {
                ClampToScreen();
                InitPages();
            };
        }

        private void ClampToScreen()
        {
            try
            {
                var wa = Screen.FromControl(this).WorkingArea;
                if (Width > wa.Width - 20) Width = wa.Width - 20;
                if (Height > wa.Height - 20) Height = wa.Height - 20;
                if (Left < wa.Left) Left = wa.Left;
                if (Top < wa.Top) Top = wa.Top;
            }
            catch { }
        }

        private void BuildChrome()
        {
            // 内容区（先加，随后被上下两条 Dock 挤在中间）
            _host = new Panel { Dock = DockStyle.Fill, BackColor = Ui.Bg };

            // 顶部标题栏
            var top = new Panel { Dock = DockStyle.Top, Height = 74, BackColor = Ui.Card };
            var accent = new Panel { BackColor = Ui.Accent, Location = new Point(20, 20), Size = new Size(5, 34) };

            var title = new Label
            {
                Text = "起始 G-code 调参器（适用于 Bambu Studio）",
                Font = Ui.F2,
                ForeColor = Ui.Text,
                AutoSize = true,
                BackColor = Color.Transparent,
                Location = new Point(34, 18)
            };

            var subtitle = new Label
            {
                Text = "第三方非官方工具 · 与 Bambu Lab 无任何关联 · 使用前必须完整阅读免责声明",
                Font = Ui.Small,
                ForeColor = Ui.Dim,
                AutoSize = true,
                BackColor = Color.Transparent,
                Location = new Point(35, 44)
            };

            _step = new Label
            {
                Text = "步骤 1 / 2",
                Font = Ui.Body,
                ForeColor = Ui.Dim,
                AutoSize = true,
                BackColor = Color.Transparent,
                TextAlign = ContentAlignment.MiddleRight
            };

            top.Controls.Add(accent);
            top.Controls.Add(title);
            top.Controls.Add(subtitle);
            top.Controls.Add(_step);

            top.Resize += delegate
            {
                _step.Left = Math.Max(0, top.ClientSize.Width - _step.Width - 22);
                _step.Top = 28;
            };

            var topLine = new Panel { Dock = DockStyle.Bottom, Height = 1, BackColor = Ui.Line };
            top.Controls.Add(topLine);

            // 底部状态栏
            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 30, BackColor = Ui.Bg };
            var foot = new Label
            {
                Text = "v" + Program.AppVersion + "   ·   AGPL-3.0   ·   " + Program.ProjectUrl,
                Font = Ui.Small,
                ForeColor = Ui.Dim,
                Dock = DockStyle.Fill,
                TextAlign = ContentAlignment.MiddleLeft,
                Padding = new Padding(22, 0, 0, 0)
            };
            bottom.Controls.Add(foot);

            Controls.Add(_host);
            Controls.Add(bottom);
            Controls.Add(top);
        }

        private void InitPages()
        {
            bool skipDisclaimer = _opt.Elevated && _opt.Agreed;

            if (skipDisclaimer)
            {
                ShowInstallPage();
                return;
            }

            _disclaimer = new DisclaimerView(LoadDisclaimerText());
            _disclaimer.Accepted += delegate
            {
                Program.AgreedAt = DateTime.Now;   // 记录同意时刻，安装成功后写入 install.ini
                ShowInstallPage();
            };

            _host.Controls.Add(_disclaimer);
            _step.Text = "步骤 1 / 2";
        }

        private void ShowInstallPage()
        {
            if (_disclaimer != null) _host.Controls.Remove(_disclaimer);

            if (!_installBuilt)
            {
                _install = new InstallView(_opt);
                _installBuilt = true;
                _host.Controls.Add(_install);
            }
            else
            {
                _install.Visible = true;
            }

            _step.Text = _opt.Elevated ? "步骤 2 / 2（管理员）" : "步骤 2 / 2";
        }

        private static string LoadDisclaimerText()
        {
            try
            {
                var asm = Assembly.GetExecutingAssembly();
                string pick = null;
                foreach (var n in asm.GetManifestResourceNames())
                {
                    if (n.EndsWith("disclaimer.txt", StringComparison.OrdinalIgnoreCase)) { pick = n; break; }
                }
                if (pick == null)
                    return "（内嵌免责声明缺失。此状态下不得继续安装，请重新获取完整安装包。）";

                using (var s = asm.GetManifestResourceStream(pick))
                using (var r = new StreamReader(s, Encoding.UTF8))
                {
                    string raw = r.ReadToEnd();
                    // 统一成 CRLF：内嵌文本在仓库里被 git 规范成 LF，Edit 控件对纯 LF 的换行表现不稳定
                    return raw.Replace("\r\n", "\n").Replace("\r", "\n").Replace("\n", "\r\n");
                }
            }
            catch (Exception ex)
            {
                return "（读取内嵌免责声明失败：" + ex.Message + "。此状态下不得继续安装。）";
            }
        }
    }
}
