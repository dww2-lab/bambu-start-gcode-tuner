using System;
using System.Reflection;
using System.Windows.Forms;

namespace BambuGcodeTunerSetup
{
    internal static class Program
    {
        public const string AppName = "起始 G-code 调参器 · 安装程序";
        public const string AppVersion = "1.0.0";
        public const string ProjectUrl = "https://github.com/dww2-lab/bambu-start-gcode-tuner";
        public const string DisclaimerUrl = ProjectUrl + "/blob/main/DISCLAIMER.md";

        internal static CliOptions Options;

        [STAThread]
        private static void Main(string[] args)
        {
            Options = CliOptions.Parse(args);

            // 无人值守模式：不建界面，直接执行并写日志，便于脚本/批处理与自测
            if (Options.Quiet)
            {
                Environment.Exit(RunQuiet());
                return;
            }

            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);

            try
            {
                Application.Run(new MainForm(Options));
            }
            catch (Exception ex)
            {
                MessageBox.Show(
                    "安装程序启动时出错：\r\n\r\n" + ex,
                    "启动失败",
                    MessageBoxButtons.OK,
                    MessageBoxIcon.Error);
            }
        }

        private static int RunQuiet()
        {
            var lines = new System.Collections.Generic.List<string>();
            Action<string> log = delegate(string s) { lines.Add(s); };

            OpResult r;
            try
            {
                var si = Core.Probe(Options.Root);
                if (Options.Restore)
                {
                    log("==== 还原官方 DLL ====");
                    r = Core.Restore(si, log);
                }
                else
                {
                    log("==== 安装 ====");
                    var pi = Core.Inspect(Options.Payload);
                    var checks = Core.Validate(si, pi);
                    foreach (var c in checks) log(((c.Level == Level.Block) ? "[阻断] " : (c.Level == Level.Warn ? "[提示] " : "[通过] ")) + c.Text);

                    bool blocked = false;
                    foreach (var c in checks) if (c.Level == Level.Block) blocked = true;

                    if (blocked)
                    {
                        r = new OpResult { Message = "校验未通过，已中止" };
                    }
                    else
                    {
                        r = Core.Install(si, pi, Options.Kill, log);
                    }
                }
            }
            catch (Exception ex)
            {
                r = new OpResult { Message = "异常：" + ex.Message };
                log("异常：" + ex);
            }

            log("");
            log((r.Ok ? "结果：成功 - " : "结果：失败 - ") + r.Message);

            string path = Options.LogPath;
            if (string.IsNullOrEmpty(path))
                path = System.IO.Path.Combine(System.IO.Path.GetTempPath(), "bambu-gcode-tuner-setup.log");
            try
            {
                System.IO.File.WriteAllLines(path, lines.ToArray(), new System.Text.UTF8Encoding(false));
            }
            catch { }

            return r.Ok ? 0 : 1;
        }

        public static string ExecutablePath
        {
            get
            {
                try { return Assembly.GetExecutingAssembly().Location; }
                catch { return Application.ExecutablePath; }
            }
        }
    }

    /// <summary>命令行参数。提权重启时用它把状态传给新实例。</summary>
    internal sealed class CliOptions
    {
        public bool Elevated;
        public bool Agreed;
        public bool Auto;
        public bool Restore;
        public bool Quiet;
        public bool Kill;
        public string Payload = "";
        public string Root = "";
        public string LogPath = "";

        public static CliOptions Parse(string[] args)
        {
            var o = new CliOptions();
            if (args == null) return o;

            for (int i = 0; i < args.Length; i++)
            {
                string a = (args[i] ?? "").Trim().ToLowerInvariant();
                switch (a)
                {
                    case "--elevated":
                        o.Elevated = true;
                        break;
                    case "--agreed":
                        o.Agreed = true;
                        break;
                    case "--auto":
                        o.Auto = true;
                        break;
                    case "--restore":
                        o.Restore = true;
                        break;
                    case "--quiet":
                        o.Quiet = true;
                        break;
                    case "--kill":
                        o.Kill = true;
                        break;
                    case "--log":
                        if (i + 1 < args.Length) o.LogPath = args[++i];
                        break;
                    case "--payload":
                        if (i + 1 < args.Length) o.Payload = args[++i];
                        break;
                    case "--root":
                        if (i + 1 < args.Length) o.Root = args[++i];
                        break;
                }
            }
            return o;
        }
    }
}
