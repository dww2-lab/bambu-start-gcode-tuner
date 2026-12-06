using System;
using System.Drawing;
using System.Windows.Forms;

namespace BambuGcodeTunerSetup
{
    /// <summary>
    /// 第 1 步：强制阅读免责声明。
    /// 只有滚动到文本最后一行、并且勾选确认之后，「同意并继续」才会启用。
    /// </summary>
    internal sealed class DisclaimerView : UserControl
    {
        private readonly TextBox _text;
        private readonly CheckBox _agree;
        private readonly Label _progress;
        private readonly Button _next;
        private readonly Button _quit;
        private readonly Timer _watch;
        private bool _atEnd;
        private int _ticks;

        public event EventHandler Accepted;

        public DisclaimerView(string disclaimerText)
        {
            Dock = DockStyle.Fill;
            BackColor = Ui.Bg;
            Padding = new Padding(20, 14, 20, 12);

            var root = new TableLayoutPanel
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 4,
                BackColor = Ui.Bg
            };
            root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));
            root.RowStyles.Add(new RowStyle(SizeType.AutoSize));

            // ---- 标题 ----
            var header = new FlowLayoutPanel
            {
                FlowDirection = FlowDirection.TopDown,
                WrapContents = false,
                AutoSize = true,
                Dock = DockStyle.Fill,
                Margin = new Padding(0, 0, 0, 8)
            };
            header.Controls.Add(Ui.MakeLabel("使用前必读：免责声明与风险告知", Ui.F1, Ui.Text));
            var sub = Ui.MakeLabel(
                "本程序会修改 Bambu Studio 的机器预设，并替换其安装目录下的 DLL。请完整阅读下面的全部内容。",
                Ui.Body, Ui.Dim);
            sub.MaximumSize = new Size(830, 0);
            header.Controls.Add(sub);
            root.Controls.Add(header, 0, 0);

            // ---- 正文 ----
            var boxBorder = new Panel
            {
                Dock = DockStyle.Fill,
                BackColor = Ui.Line,
                Padding = new Padding(1),
                Margin = new Padding(0, 0, 0, 8)
            };
            _text = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                WordWrap = true,
                BorderStyle = BorderStyle.None,
                BackColor = Ui.Card,
                ForeColor = Ui.Text,
                Font = Ui.Body,
                Dock = DockStyle.Fill,
                HideSelection = false,
                TabStop = true
            };
            boxBorder.Controls.Add(_text);
            root.Controls.Add(boxBorder, 0, 1);

            // ---- 同意 ----
            var agreePanel = new FlowLayoutPanel
            {
                FlowDirection = FlowDirection.TopDown,
                WrapContents = false,
                AutoSize = true,
                Dock = DockStyle.Fill,
                Margin = new Padding(0, 0, 0, 6)
            };

            _progress = Ui.MakeLabel("阅读进度：尚未读至末尾（请滚动到最后一行为止）", Ui.Body, Ui.Warn);
            agreePanel.Controls.Add(_progress);

            _agree = new CheckBox
            {
                Text = "我已完整阅读并理解上述全部免责声明与风险告知，自愿承担使用本项目可能导致的一切后果",
                Font = Ui.Body,
                ForeColor = Ui.Dim,
                AutoSize = true,
                Enabled = false,
                Margin = new Padding(0, 4, 0, 0)
            };
            _agree.CheckedChanged += delegate { UpdateNext(); };
            agreePanel.Controls.Add(_agree);
            root.Controls.Add(agreePanel, 0, 2);

            // ---- 按钮 ----
            var buttons = new FlowLayoutPanel
            {
                FlowDirection = FlowDirection.RightToLeft,
                WrapContents = false,
                AutoSize = true,
                Dock = DockStyle.Fill,
                Margin = new Padding(0)
            };

            _next = Ui.Primary("同意并继续 →", 150);
            _next.Enabled = false;
            _next.Click += delegate
            {
                if (!_atEnd || !_agree.Checked) return;
                var h = Accepted;
                if (h != null) h(this, EventArgs.Empty);
            };
            buttons.Controls.Add(_next);

            _quit = Ui.Secondary("退出（不做任何更改）", 170);
            _quit.Click += delegate
            {
                var f = FindForm();
                if (f != null) f.Close();
            };
            buttons.Controls.Add(_quit);

            root.Controls.Add(buttons, 0, 3);

            Controls.Add(root);

            // ---- 滚动检测 ----
            // TextBox 没有 VScroll 事件，靠「滚轮 / 按键 / 鼠标 / 尺寸变化」加定时器兜底，
            // 任何到达末尾的方式都会在 250ms 内被捕获。
            _text.MouseWheel += delegate { CheckEnd(); };
            _text.KeyUp += delegate { CheckEnd(); };
            _text.MouseUp += delegate { CheckEnd(); };
            _text.Resize += delegate { SetTextMargin(); CheckEnd(); };

            _watch = new Timer();
            _watch.Interval = 250;
            _watch.Tick += delegate
            {
                _ticks++;
                CheckEnd();
                // 兜底：若文本框本身没有滚动条（文本短于一屏），2 秒后直接解锁
                if (_ticks > 8 && !_atEnd && _text.IsHandleCreated)
                {
                    int total = Native.SendMessage(_text.Handle, Native.EM_GETLINECOUNT, IntPtr.Zero, IntPtr.Zero).ToInt32();
                    if (total <= VisibleLines()) MarkReachedEnd();
                }
            };
            _watch.Start();

            LoadText(disclaimerText);
            UpdateNext();   // 初始为禁用态，颜色必须先到位
        }

        private void LoadText(string text)
        {
            _text.Text = text ?? "";
            if (_text.IsHandleCreated)
            {
                SetTextMargin();
                _text.SelectionStart = 0;
                _text.SelectionLength = 0;
                _text.ScrollToCaret();
            }
            else
            {
                _text.HandleCreated += delegate
                {
                    try
                    {
                        SetTextMargin();
                        _text.SelectionStart = 0;
                        _text.SelectionLength = 0;
                        _text.ScrollToCaret();
                    }
                    catch { }
                };
            }
        }

        /// <summary>给正文加内边距，否则首行会紧贴边框、左侧没有留白。</summary>
        private void SetTextMargin()
        {
            if (!_text.IsHandleCreated) return;
            int w = _text.ClientSize.Width;
            int h = _text.ClientSize.Height;
            if (w < 60 || h < 40) return;
            var r = new Native.RECT { Left = 12, Top = 8, Right = w - 14, Bottom = h - 8 };
            try { Native.SendMessage(_text.Handle, Native.EM_SETRECT, IntPtr.Zero, ref r); }
            catch { }
        }

        private int VisibleLines()
        {
            int lineH = _text.Font.Height;
            if (lineH <= 0) lineH = 15;
            return Math.Max(1, (_text.ClientSize.Height - 6) / lineH);
        }

        private void CheckEnd()
        {
            if (_atEnd || IsDisposed) return;
            if (!_text.IsHandleCreated) return;
            if (_text.TextLength == 0) return;

            int first = Native.SendMessage(_text.Handle, Native.EM_GETFIRSTVISIBLELINE, IntPtr.Zero, IntPtr.Zero).ToInt32();
            int total = Native.SendMessage(_text.Handle, Native.EM_GETLINECOUNT, IntPtr.Zero, IntPtr.Zero).ToInt32();
            if (total <= 0) return;

            if (total <= VisibleLines() || first + VisibleLines() >= total - 1)
                MarkReachedEnd();
        }

        private void MarkReachedEnd()
        {
            if (_atEnd) return;
            _atEnd = true;
            _watch.Stop();

            _progress.Text = "阅读进度：已读至最后一行";
            _progress.ForeColor = Ui.Ok;

            _agree.Enabled = true;
            _agree.ForeColor = Ui.Text;

            UpdateNext();
        }

        private void UpdateNext()
        {
            // 颜色由 Ui.Primary 的 EnabledChanged 统一处理
            _next.Enabled = _atEnd && _agree.Checked;
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && _watch != null) _watch.Dispose();
            base.Dispose(disposing);
        }
    }
}
