using System.Drawing;
using System.Windows.Forms;

namespace BambuGcodeTunerSetup
{
    /// <summary>统一的视觉规范。颜色与字体集中在这里，避免各页面各写一套。</summary>
    internal static class Ui
    {
        public static readonly Color Bg = Color.FromArgb(244, 246, 249);
        public static readonly Color Card = Color.White;
        public static readonly Color Line = Color.FromArgb(210, 215, 222);
        public static readonly Color Text = Color.FromArgb(30, 34, 40);
        public static readonly Color Dim = Color.FromArgb(106, 114, 126);
        public static readonly Color Accent = Color.FromArgb(0, 110, 190);
        public static readonly Color AccentDark = Color.FromArgb(0, 88, 152);
        public static readonly Color Ok = Color.FromArgb(24, 128, 70);
        public static readonly Color Warn = Color.FromArgb(176, 92, 0);
        public static readonly Color Bad = Color.FromArgb(178, 38, 38);
        public static readonly Color WarnBg = Color.FromArgb(255, 246, 228);
        public static readonly Color BadBg = Color.FromArgb(253, 238, 238);

        public static readonly Font F1 = new Font("Microsoft YaHei UI", 15F, FontStyle.Bold);
        public static readonly Font F2 = new Font("Microsoft YaHei UI", 11F, FontStyle.Bold);
        public static readonly Font F3 = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold);
        public static readonly Font Body = new Font("Microsoft YaHei UI", 9F);
        public static readonly Font Small = new Font("Microsoft YaHei UI", 8.25F);
        public static readonly Font Mono = new Font("Consolas", 9F);

        public static Label MakeLabel(string text, Font font, Color color)
        {
            return new Label
            {
                Text = text,
                Font = font,
                ForeColor = color,
                AutoSize = true,
                BackColor = Color.Transparent
            };
        }

        public static readonly Color Disabled = Color.FromArgb(190, 196, 204);

        public static Button Primary(string text, int width)
        {
            var b = new Button
            {
                Text = text,
                Font = Body,
                Width = width,
                Height = 34,
                BackColor = Accent,
                ForeColor = Color.White,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand,
                UseVisualStyleBackColor = false,
                Margin = new Padding(6, 0, 0, 0)
            };
            b.FlatAppearance.BorderSize = 0;
            b.FlatAppearance.MouseOverBackColor = AccentDark;
            // 禁用态自己上色：FlatStyle.Flat 不会自动灰化背景
            b.EnabledChanged += delegate
            {
                if (b.Enabled) b.BackColor = Accent;
                else b.BackColor = Disabled;
            };
            return b;
        }

        public static Button Secondary(string text, int width)
        {
            var b = new Button
            {
                Text = text,
                Font = Body,
                Width = width,
                Height = 34,
                BackColor = Card,
                ForeColor = Text,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand,
                UseVisualStyleBackColor = false,
                Margin = new Padding(6, 0, 0, 0)
            };
            b.FlatAppearance.BorderSize = 1;
            b.FlatAppearance.BorderColor = Line;
            b.FlatAppearance.MouseOverBackColor = Color.FromArgb(238, 241, 245);
            return b;
        }

        /// <summary>白底细边框的卡片容器。</summary>
        public static Panel CardPanel(int padding)
        {
            return new Panel
            {
                BackColor = Card,
                Padding = new Padding(padding),
                Dock = DockStyle.Fill
            };
        }

        public static Panel Hairline(int height)
        {
            return new Panel { BackColor = Line, Height = height, Dock = DockStyle.Top };
        }
    }
}
