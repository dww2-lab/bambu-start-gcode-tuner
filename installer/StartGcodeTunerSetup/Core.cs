using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Security.Cryptography;
using System.Security.Principal;
using System.Text;

namespace BambuGcodeTunerSetup
{
    internal enum Level
    {
        Ok = 0,
        Warn = 1,
        Block = 2
    }

    internal sealed class CheckItem
    {
        public Level Level;
        public string Text = "";
    }

    internal sealed class StudioInfo
    {
        public string Root = "";
        public string ExePath = "";
        public string DllPath = "";
        public string BackupPath = "";
        public string MarkerPath = "";
        public string Version = "";
        public bool HasExe;
        public bool HasDll;
        public bool HasBackup;
        public bool HasMarker;
        public long DllSize;
        public string DllVersion = "";
        public string Error = "";

        public string DllSizeText
        {
            get
            {
                if (DllSize <= 0) return "-";
                return (DllSize / (1024.0 * 1024.0)).ToString("0.0") + " MB";
            }
        }
    }

    internal sealed class PayloadInfo
    {
        public string Path = "";
        public string FileName = "";
        public bool Exists;
        public long Size;
        public string Version = "";
        public string Sha = "";
        public bool IsPe;
        public bool IsX64;
        public bool IsDllImage;
        public bool LooksLikeTuner;
        public string Error = "";

        public string SizeText
        {
            get { return Size <= 0 ? "-" : (Size / (1024.0 * 1024.0)).ToString("0.0") + " MB"; }
        }
    }

    internal sealed class OpResult
    {
        public bool Ok;
        public bool RolledBack;
        public string Message = "";
        public List<string> Log = new List<string>();

        /// <summary>实时回调，用于把过程日志同步到界面。</summary>
        public Action<string> Sink;

        public void Add(string s)
        {
            Log.Add(s);
            if (Sink != null)
            {
                try { Sink(s); }
                catch { }
            }
        }
    }

    /// <summary>探测、校验、安装、还原。全部为纯本地文件操作，不联网。</summary>
    internal static class Core
    {
        public const string ExeName = "bambu-studio.exe";
        public const string DllName = "BambuStudio.dll";
        public const string BackupSuffix = ".official.bak";
        public const string MarkerName = "bambu-gcode-tuner.install.ini";
        public const string ProcessName = "bambu-studio";

        // ---------- 基础 ----------

        private static bool Exists(string p)
        {
            try { return !string.IsNullOrEmpty(p) && File.Exists(p); }
            catch { return false; }
        }

        public static bool IsAdmin()
        {
            try
            {
                using (var id = WindowsIdentity.GetCurrent())
                    return new WindowsPrincipal(id).IsInRole(WindowsBuiltInRole.Administrator);
            }
            catch { return false; }
        }

        public static string Sha256(string path)
        {
            try
            {
                using (var sha = SHA256.Create())
                using (var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                {
                    byte[] hash = sha.ComputeHash(fs);
                    var sb = new StringBuilder(hash.Length * 2);
                    foreach (byte b in hash) sb.Append(b.ToString("x2"));
                    return sb.ToString();
                }
            }
            catch { return ""; }
        }

        public static string FileVersion(string path)
        {
            try
            {
                if (!File.Exists(path)) return "";
                var vi = FileVersionInfo.GetVersionInfo(path);
                string v = vi.FileVersion;
                if (string.IsNullOrEmpty(v)) v = vi.ProductVersion;
                return v ?? "";
            }
            catch { return ""; }
        }

        // ---------- 安装目录 ----------

        public static string FindRoot()
        {
            var cands = new List<string>();
            string pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
            string pf86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
            string lad = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);

            if (!string.IsNullOrEmpty(pf)) cands.Add(Path.Combine(pf, "Bambu Studio"));
            if (!string.IsNullOrEmpty(pf86)) cands.Add(Path.Combine(pf86, "Bambu Studio"));
            if (!string.IsNullOrEmpty(lad)) cands.Add(Path.Combine(lad, "Programs", "Bambu Studio"));

            foreach (var c in cands)
                if (Exists(Path.Combine(c, DllName))) return c;

            foreach (var c in cands)
                if (Directory.Exists(c)) return c;

            return "";
        }

        public static StudioInfo Probe(string root)
        {
            var si = new StudioInfo();
            if (string.IsNullOrEmpty(root)) root = FindRoot();
            si.Root = root ?? "";

            if (si.Root.Length == 0)
            {
                si.Error = "未找到 Bambu Studio 安装目录";
                return si;
            }

            si.ExePath = Path.Combine(si.Root, ExeName);
            si.DllPath = Path.Combine(si.Root, DllName);
            si.BackupPath = si.DllPath + BackupSuffix;
            si.MarkerPath = Path.Combine(si.Root, MarkerName);

            si.HasExe = Exists(si.ExePath);
            si.HasDll = Exists(si.DllPath);
            si.HasBackup = Exists(si.BackupPath);
            si.HasMarker = Exists(si.MarkerPath);

            if (si.HasExe) si.Version = FileVersion(si.ExePath);
            if (si.HasDll)
            {
                try { si.DllSize = new FileInfo(si.DllPath).Length; } catch { si.DllSize = 0; }
                si.DllVersion = FileVersion(si.DllPath);
            }

            return si;
        }

        public static bool IsUnderProgramFiles(string path)
        {
            if (string.IsNullOrEmpty(path)) return false;
            try
            {
                string pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
                string pf86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
                string p = Path.GetFullPath(path).TrimEnd('\\');
                foreach (var root in new[] { pf, pf86 })
                {
                    if (string.IsNullOrEmpty(root)) continue;
                    if (p.StartsWith(Path.GetFullPath(root).TrimEnd('\\'), StringComparison.OrdinalIgnoreCase))
                        return true;
                }
            }
            catch { }
            return false;
        }

        // ---------- 进程 ----------

        public static bool IsStudioRunning()
        {
            try
            {
                return Process.GetProcessesByName(ProcessName).Length > 0
                    || Process.GetProcessesByName("BambuStudio").Length > 0;
            }
            catch { return false; }
        }

        public static int KillStudio()
        {
            int n = 0;
            foreach (var name in new[] { ProcessName, "BambuStudio" })
            {
                try
                {
                    foreach (var p in Process.GetProcessesByName(name))
                    {
                        try
                        {
                            p.Kill();
                            n++;
                        }
                        catch { }
                    }
                }
                catch { }
            }
            for (int i = 0; i < 15; i++)
            {
                if (!IsStudioRunning()) break;
                System.Threading.Thread.Sleep(300);
            }
            return n;
        }

        // ---------- PE 与载荷校验 ----------

        public static PayloadInfo Inspect(string path)
        {
            var pi = new PayloadInfo();
            pi.Path = path ?? "";
            if (string.IsNullOrEmpty(path))
            {
                pi.Error = "未指定文件";
                return pi;
            }

            pi.FileName = Path.GetFileName(path);
            if (!Exists(path))
            {
                pi.Error = "文件不存在";
                return pi;
            }

            pi.Exists = true;
            try { pi.Size = new FileInfo(path).Length; } catch { pi.Size = 0; }
            pi.Version = FileVersion(path);
            pi.LooksLikeTuner = ContainsAscii(path, "gcode_flow_cali");

            bool isPe, x64, isDll;
            string err;
            if (ReadPeHeaders(path, out isPe, out x64, out isDll, out err))
            {
                pi.IsPe = isPe;
                pi.IsX64 = x64;
                pi.IsDllImage = isDll;
            }
            else
            {
                pi.Error = err;
            }

            return pi;
        }

        public static bool ReadPeHeaders(string path, out bool isPe, out bool x64, out bool isDll, out string err)
        {
            isPe = false; x64 = false; isDll = false; err = "";
            try
            {
                using (var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                using (var br = new BinaryReader(fs))
                {
                    if (fs.Length < 0x40) { err = "文件太小，不像是 PE 文件"; return false; }

                    fs.Position = 0;
                    if (br.ReadUInt16() != 0x5A4D) { err = "缺少 MZ 头，不是 Windows 可执行文件"; return false; }

                    fs.Position = 0x3C;
                    int peOff = br.ReadInt32();
                    if (peOff <= 0 || peOff > fs.Length - 24) { err = "PE 头偏移无效"; return false; }

                    fs.Position = peOff;
                    if (br.ReadUInt32() != 0x00004550) { err = "缺少 PE 签名"; return false; }

                    ushort machine = br.ReadUInt16();
                    fs.Position = peOff + 4 + 18;
                    ushort characteristics = br.ReadUInt16();

                    x64 = machine == 0x8664;
                    isDll = (characteristics & 0x2000) != 0;
                    isPe = true;
                    if (!x64) err = "不是 64 位（x64）映像";
                    return true;
                }
            }
            catch (Exception ex)
            {
                err = ex.Message;
                return false;
            }
        }

        /// <summary>分块搜索 ASCII 串。用于确认载荷确实是本项目编译的 DLL。</summary>
        public static bool ContainsAscii(string path, string needle)
        {
            try
            {
                byte[] pat = Encoding.ASCII.GetBytes(needle);
                const int chunk = 4 * 1024 * 1024;
                using (var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                {
                    byte[] buf = new byte[chunk + pat.Length];
                    int carry = 0;
                    while (true)
                    {
                        int read = fs.Read(buf, carry, chunk);
                        if (read <= 0) return false;
                        int total = carry + read;
                        int idx = IndexOf(buf, total, pat);
                        if (idx >= 0) return true;
                        carry = Math.Min(pat.Length - 1, total);
                        Buffer.BlockCopy(buf, total - carry, buf, 0, carry);
                    }
                }
            }
            catch { return false; }
        }

        private static int IndexOf(byte[] hay, int len, byte[] pat)
        {
            int limit = len - pat.Length;
            for (int i = 0; i <= limit; i++)
            {
                if (hay[i] != pat[0]) continue;
                int j = 1;
                while (j < pat.Length && hay[i + j] == pat[j]) j++;
                if (j == pat.Length) return i;
            }
            return -1;
        }

        /// <summary>综合校验：目标可写、载荷正确、版本一致。</summary>
        public static List<CheckItem> Validate(StudioInfo si, PayloadInfo pi)
        {
            var list = new List<CheckItem>();

            if (string.IsNullOrEmpty(si.Root) || !Directory.Exists(si.Root))
                list.Add(new CheckItem { Level = Level.Block, Text = "找不到 Bambu Studio 安装目录，请手动指定或先安装官方软件" });
            else if (!si.HasDll)
                list.Add(new CheckItem { Level = Level.Block, Text = "安装目录下没有 " + DllName + "，路径可能不正确" });

            if (!si.HasExe)
                list.Add(new CheckItem { Level = Level.Warn, Text = "安装目录下没有 " + ExeName + "，无法读取软件版本用于比对" });

            if (!pi.Exists)
            {
                list.Add(new CheckItem { Level = Level.Block, Text = "尚未选择要安装的 " + DllName });
                return list;
            }

            if (pi.Error.Length > 0 && pi.IsPe)
                list.Add(new CheckItem { Level = Level.Warn, Text = pi.Error });

            if (!pi.IsPe)
                list.Add(new CheckItem { Level = Level.Block, Text = "所选文件不是有效的 PE 映像：" + (pi.Error.Length > 0 ? pi.Error : "未知原因") });
            else if (!pi.IsX64)
                list.Add(new CheckItem { Level = Level.Block, Text = "所选文件不是 64 位映像，Bambu Studio 是 64 位程序，不能用 32 位 DLL 替换" });
            else if (!pi.IsDllImage)
                list.Add(new CheckItem { Level = Level.Block, Text = "所选文件不是 DLL 映像（可能是 exe），请确认选对了文件" });

            if (!string.Equals(pi.FileName, DllName, StringComparison.OrdinalIgnoreCase))
                list.Add(new CheckItem { Level = Level.Warn, Text = "文件名不是 " + DllName + "。如果确实要安装这个文件，请自行确认来源" });

            if (pi.Size > 0 && pi.Size < 40L * 1024 * 1024)
                list.Add(new CheckItem { Level = Level.Warn, Text = "文件只有 " + pi.SizeText + "，官方主 DLL 通常在 100 MB 以上，请确认这不是残缺文件" });

            if (!pi.LooksLikeTuner)
                list.Add(new CheckItem
                {
                    Level = Level.Warn,
                    Text = "在所选 DLL 中找不到本项目的特征字符串，它可能不是本项目编译的产物（对照 README 确认来源）"
                });

            string sv = (si.Version ?? "").Trim();
            string pv = (pi.Version ?? "").Trim();
            if (sv.Length > 0 && pv.Length > 0)
            {
                if (!VersionEqual(sv, pv))
                    list.Add(new CheckItem
                    {
                        Level = Level.Block,
                        Text = "版本不一致：软件 " + sv + "，DLL " + pv + "。跨版本替换极可能启动失败，安装程序已阻止"
                    });
                else
                    list.Add(new CheckItem { Level = Level.Ok, Text = "版本一致：" + sv });
            }
            else
            {
                // 版本资源读不到时的降级比对：①配套 .tunerinfo 清单 ②安装记录里的哈希
                CheckItem fallback = null;

                // ① 构建脚本生成的配套清单（DLL 同目录同名 .tunerinfo）
                string manifestVersion, manifestSha, manifestErr;
                ReadTunerInfo(pi.Path, out manifestVersion, out manifestSha, out manifestErr);
                if (manifestSha.Length > 0)
                {
                    string shaPayload = (pi.Sha ?? "").Trim();
                    if (shaPayload.Length == 0) shaPayload = Sha256(pi.Path);
                    if (shaPayload.Length > 0 && string.Equals(manifestSha, shaPayload, StringComparison.OrdinalIgnoreCase))
                    {
                        if (sv.Length > 0 && manifestVersion.Length > 0 && !VersionEqual(sv, manifestVersion))
                            fallback = new CheckItem
                            {
                                Level = Level.Block,
                                Text = "清单版本不一致：DLL 清单标明基于软件 " + manifestVersion + " 编译，当前软件是 " + sv + "。跨版本替换极可能启动失败，安装程序已阻止"
                            };
                        else
                            fallback = new CheckItem
                            {
                                Level = Level.Ok,
                                Text = "版本按清单确认：DLL 基于" + (manifestVersion.Length > 0 ? "软件 " + manifestVersion : "清单记录的版本") +
                                       " 编译，哈希校验一致" + (sv.Length > 0 ? "，与当前软件 " + sv + " 相符" : "")
                            };
                    }
                }

                // ② 与上次安装的 DLL 逐字节相同（source_sha256 来自安装记录）
                if (fallback == null && si.HasMarker)
                {
                    var mk = ReadMarker(si.MarkerPath);
                    string prevSha;
                    mk.TryGetValue("source_sha256", out prevSha);
                    if (!string.IsNullOrEmpty(prevSha))
                    {
                        string shaPayload = (pi.Sha ?? "").Trim();
                        if (shaPayload.Length == 0) shaPayload = Sha256(pi.Path);
                        if (shaPayload.Length > 0 && string.Equals(prevSha, shaPayload, StringComparison.OrdinalIgnoreCase))
                            fallback = new CheckItem
                            {
                                Level = Level.Ok,
                                Text = "DLL 无版本信息，但与上次安装的文件逐字节相同（SHA256 一致），可覆盖安装"
                            };
                    }
                }

                if (fallback != null)
                    list.Add(fallback);
                else
                    list.Add(new CheckItem
                    {
                        Level = Level.Warn,
                        Text = "无法读取版本信息（软件 " + (sv.Length > 0 ? sv : "未知") + " / DLL " + (pv.Length > 0 ? pv : "未知") +
                               "），也没有可核对的清单或安装记录。请自行确认两者来自同一版本"
                    });
            }

            return list;
        }

        private static bool VersionEqual(string a, string b)
        {
            string na = NormalizeVersion(a);
            string nb = NormalizeVersion(b);
            return na.Length > 0 && na == nb;
        }

        private static string NormalizeVersion(string v)
        {
            if (string.IsNullOrEmpty(v)) return "";
            var sb = new StringBuilder();
            foreach (char c in v)
            {
                if (char.IsDigit(c)) sb.Append(c);
                else if (c == '.') sb.Append('.');
            }
            string s = sb.ToString().Trim('.');
            var parts = s.Split(new[] { '.' }, StringSplitOptions.RemoveEmptyEntries);
            var list = new List<string>();
            foreach (var p in parts)
            {
                string t = p.TrimStart('0');
                if (t.Length == 0) t = "0";
                list.Add(t);
            }
            return string.Join(".", list.ToArray());
        }

        // ---------- 安装 ----------

        public static OpResult Install(StudioInfo si, PayloadInfo pi, bool killRunning)
        {
            return Install(si, pi, killRunning, null);
        }

        public static OpResult Install(StudioInfo si, PayloadInfo pi, bool killRunning, Action<string> progress)
        {
            var r = new OpResult();
            r.Sink = progress;
            r.Add("目标目录 ： " + si.Root);
            r.Add("目标文件 ： " + si.DllPath);
            r.Add("来源文件 ： " + pi.Path);
            r.Add("来源大小 ： " + pi.SizeText);
            r.Add("来源版本 ： " + (pi.Version.Length > 0 ? pi.Version : "（无法读取）"));
            r.Add("");

            if (!si.HasDll)
            {
                r.Message = "目标目录下找不到 " + DllName;
                return r;
            }
            if (!pi.Exists)
            {
                r.Message = "找不到要安装的 DLL";
                return r;
            }
            if (!pi.IsPe || !pi.IsX64 || !pi.IsDllImage)
            {
                r.Message = "所选文件不是有效的 64 位 DLL 映像";
                return r;
            }

            if (IsStudioRunning())
            {
                if (!killRunning)
                {
                    r.Message = "Bambu Studio 正在运行，请先完全退出后再安装";
                    return r;
                }
                r.Add("检测到 Bambu Studio 正在运行，尝试结束进程…");
                int n = KillStudio();
                r.Add("已结束 " + n + " 个进程");
                if (IsStudioRunning())
                {
                    r.Message = "无法结束 Bambu Studio 进程，请手动退出后重试";
                    return r;
                }
            }

            // 1. 备份原 DLL（只备份一次，避免把已改过的文件当成原版）
            string shaOrig = Sha256(si.DllPath);
            long sizeOrig = 0;
            try { sizeOrig = new FileInfo(si.DllPath).Length; } catch { }

            if (!si.HasBackup)
            {
                try
                {
                    File.Copy(si.DllPath, si.BackupPath, false);
                    r.Add("已备份原 DLL → " + Path.GetFileName(si.BackupPath) + "（" + (sizeOrig / 1048576) + " MB）");
                }
                catch (Exception ex)
                {
                    r.Message = "备份原 DLL 失败，已中止：" + ex.Message;
                    return r;
                }
            }
            else
            {
                // Studio 升级后，旧备份属于上一个版本。官方 DLL 没有版本资源（FileVersion 为空），
                // 没法比版本号，改用安装记录里的 original_sha256 比对当前 DLL：不一致说明 Studio
                // 被升级过，就用当前 DLL 刷新备份，否则「还原官方」会把旧版 DLL 盖到新版上，
                // 版本错配可能直接闪退。只认非本工具构建的 DLL 作来源：本工具产物的
                // FileDescription 带 StartGcodeTuner 字样，不能拿来当"官方原版"。
                var rec = ReadMarker(si.MarkerPath);
                string recSha = rec.ContainsKey("original_sha256") ? rec["original_sha256"] : "";
                bool upgraded = !IsTunerBuild(si.DllPath) && recSha.Length > 0 && shaOrig.Length > 0 &&
                                !string.Equals(recSha, shaOrig, StringComparison.OrdinalIgnoreCase);
                if (upgraded)
                {
                    try
                    {
                        File.Copy(si.DllPath, si.BackupPath, true);
                        r.Add("检测到 Bambu Studio 已升级，原 DLL 备份已刷新为当前版本（" + (sizeOrig / 1048576) + " MB）");
                    }
                    catch (Exception ex)
                    {
                        r.Add("刷新原 DLL 备份失败（不影响安装）：" + ex.Message);
                    }
                }
                else
                {
                r.Add("原 DLL 备份已存在，保留不覆盖（" + Path.GetFileName(si.BackupPath) + "）");
                }
            }

            // 2. 若来源文件比对不上哈希，先算出来
            string shaPayload = pi.Sha;
            if (shaPayload.Length == 0)
            {
                shaPayload = Sha256(pi.Path);
                pi.Sha = shaPayload;
            }
            if (shaPayload.Length == 0)
            {
                r.Message = "无法读取来源文件的哈希，已中止";
                return r;
            }

            // 3. 先写临时文件，再替换，减少半写风险
            string tmp = si.DllPath + ".tuner.tmp";
            try
            {
                r.Add("写入临时文件…");
                if (File.Exists(tmp)) File.Delete(tmp);
                File.Copy(pi.Path, tmp, true);

                string shaTmp = Sha256(tmp);
                if (!string.Equals(shaTmp, shaPayload, StringComparison.OrdinalIgnoreCase))
                {
                    TryDelete(tmp);
                    r.Message = "临时文件校验失败（复制过程损坏），已中止，原文件未改动";
                    return r;
                }
                r.Add("临时文件校验通过");
            }
            catch (Exception ex)
            {
                TryDelete(tmp);
                r.Message = "写入临时文件失败，原文件未改动：" + ex.Message;
                return r;
            }

            // 4. 替换
            bool replaced = false;
            try
            {
                File.Replace(tmp, si.DllPath, null);
                replaced = true;
                r.Add("已原子替换目标 DLL");
            }
            catch (Exception ex)
            {
                r.Add("原子替换失败（" + ex.Message + "），改用直接覆盖");
            }

            if (!replaced)
            {
                try
                {
                    TryDelete(tmp);
                    File.Copy(pi.Path, si.DllPath, true);
                    replaced = true;
                    r.Add("已覆盖目标 DLL");
                }
                catch (Exception ex)
                {
                    r.Message = "替换失败：" + ex.Message;
                    r.Log.Add("尝试回滚…");
                    if (Rollback(si, r)) r.RolledBack = true;
                    return r;
                }
            }

            TryDelete(tmp);

            // 5. 校验结果
            string shaNew = Sha256(si.DllPath);
            if (!string.Equals(shaNew, shaPayload, StringComparison.OrdinalIgnoreCase))
            {
                r.Message = "替换后校验失败（哈希不一致）";
                r.Log.Add("尝试回滚…");
                if (Rollback(si, r)) r.RolledBack = true;
                return r;
            }
            r.Add("替换后校验通过 ： " + ShortSha(shaNew));

            // 6. 写安装记录
            try
            {
                var sb = new StringBuilder();
                sb.AppendLine("app_version=" + Program.AppVersion);
                sb.AppendLine("installed_at=" + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss"));
                sb.AppendLine("agreed_at=" + (Program.AgreedAt == DateTime.MinValue
                    ? "(无界面同意记录：命令行模式安装)"
                    : Program.AgreedAt.ToString("yyyy-MM-dd HH:mm:ss")));
                sb.AppendLine("disclaimer_version=" + Program.DisclaimerVersion);
                sb.AppendLine("disclaimer_sha256=" + Program.DisclaimerSha256);
                sb.AppendLine("source_sha256=" + shaPayload);
                sb.AppendLine("source_version=" + (pi.Version ?? ""));
                sb.AppendLine("source_size=" + pi.Size);
                sb.AppendLine("original_sha256=" + shaOrig);
                sb.AppendLine("original_size=" + sizeOrig);
                sb.AppendLine("backup_file=" + Path.GetFileName(si.BackupPath));
                sb.AppendLine("note=本文件由安装程序写入，用于识别安装状态与还原；agreed_at / disclaimer_* 为免责声明同意记录");
                File.WriteAllText(si.MarkerPath, sb.ToString(), new UTF8Encoding(false));
                r.Add("已写入安装记录：" + MarkerName);
            }
            catch (Exception ex)
            {
                r.Add("写入安装记录失败（不影响已完成的替换）：" + ex.Message);
            }

            r.Ok = true;
            r.Message = "安装完成";
            return r;
        }

        private static bool Rollback(StudioInfo si, OpResult r)
        {
            try
            {
                if (!si.HasBackup && !File.Exists(si.BackupPath))
                {
                    r.Add("没有可用备份，无法回滚");
                    return false;
                }
                for (int i = 0; i < 10; i++)
                {
                    try
                    {
                        File.Copy(si.BackupPath, si.DllPath, true);
                        r.Add("已从备份恢复原 DLL");
                        return true;
                    }
                    catch (IOException)
                    {
                        System.Threading.Thread.Sleep(400);
                    }
                }
                r.Add("多次重试后仍无法恢复原 DLL，请手动把 " + Path.GetFileName(si.BackupPath) + " 复制回 " + DllName);
                return false;
            }
            catch (Exception ex)
            {
                r.Add("回滚失败：" + ex.Message);
                return false;
            }
        }

        public static OpResult Restore(StudioInfo si)
        {
            return Restore(si, null);
        }

        public static OpResult Restore(StudioInfo si, Action<string> progress)
        {
            var r = new OpResult();
            r.Sink = progress;
            r.Add("目标目录 ： " + si.Root);

            if (!si.HasBackup && !File.Exists(si.BackupPath))
            {
                r.Message = "没有找到官方备份 " + Path.GetFileName(si.BackupPath) + "，无法还原。请重装官方软件";
                return r;
            }

            if (IsStudioRunning())
            {
                r.Add("检测到 Bambu Studio 正在运行，尝试结束进程…");
                int n = KillStudio();
                r.Add("已结束 " + n + " 个进程");
                if (IsStudioRunning())
                {
                    r.Message = "无法结束 Bambu Studio 进程，请手动退出后重试";
                    return r;
                }
            }

            try
            {
                File.Copy(si.BackupPath, si.DllPath, true);
                r.Add("已从备份恢复：" + Path.GetFileName(si.BackupPath) + " → " + DllName);
            }
            catch (Exception ex)
            {
                r.Message = "还原失败：" + ex.Message;
                return r;
            }

            try
            {
                if (File.Exists(si.MarkerPath))
                {
                    File.Delete(si.MarkerPath);
                    r.Add("已移除安装记录");
                }
            }
            catch (Exception ex)
            {
                r.Add("移除安装记录失败（不影响已恢复的 DLL）：" + ex.Message);
            }

            r.Ok = true;
            r.Message = "已还原为官方 DLL";
            return r;
        }

        private static void TryDelete(string p)
        {
            try { if (File.Exists(p)) File.Delete(p); }
            catch { }
        }

        public static string ShortSha(string sha)
        {
            if (string.IsNullOrEmpty(sha)) return "-";
            return sha.Length > 16 ? sha.Substring(0, 16) : sha;
        }

        /// <summary>
        /// 读取 DLL 配套清单（&lt;dll&gt;.tunerinfo，构建脚本生成）。
        /// 识别 dll_sha256 / studio_version / built_at 三个键；sha 不区分大小写。
        /// </summary>
        public static void ReadTunerInfo(string dllPath, out string studioVersion, out string dllSha, out string err)
        {
            studioVersion = ""; dllSha = ""; err = "";
            try
            {
                if (string.IsNullOrEmpty(dllPath)) { err = "路径为空"; return; }
                string infoPath = dllPath + ".tunerinfo";
                if (!File.Exists(infoPath)) { err = "无清单"; return; }
                foreach (var line in File.ReadAllLines(infoPath, Encoding.UTF8))
                {
                    int i = line.IndexOf('=');
                    if (i <= 0) continue;
                    string k = line.Substring(0, i).Trim();
                    string v = line.Substring(i + 1).Trim();
                    if (string.Equals(k, "studio_version", StringComparison.OrdinalIgnoreCase) && studioVersion.Length == 0)
                        studioVersion = v;
                    else if (string.Equals(k, "dll_sha256", StringComparison.OrdinalIgnoreCase) && dllSha.Length == 0)
                        dllSha = v;
                }
            }
            catch (Exception ex) { err = ex.Message; }
        }

        /// <summary>读取安装记录里的键值（用于界面显示，失败时返回空字典）。</summary>
        public static Dictionary<string, string> ReadMarker(string path)
        {
            var d = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            try
            {
                if (!File.Exists(path)) return d;
                foreach (var line in File.ReadAllLines(path, Encoding.UTF8))
                {
                    int i = line.IndexOf('=');
                    if (i <= 0) continue;
                    d[line.Substring(0, i).Trim()] = line.Substring(i + 1).Trim();
                }
            }
            catch { }
            return d;
        }

        /// <summary>判断某个 DLL 是不是本工具构建的产物（版本资源里的 FileDescription 带标记）。</summary>
        public static bool IsTunerBuild(string path)
        {
            try
            {
                if (!File.Exists(path)) return false;
                string desc = FileVersionInfo.GetVersionInfo(path).FileDescription ?? "";
                return desc.IndexOf("StartGcodeTuner", StringComparison.OrdinalIgnoreCase) >= 0;
            }
            catch { return false; }
        }
    }
}
