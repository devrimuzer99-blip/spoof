using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Management;
using System.Security.Principal;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;

namespace RobRunSpoofer
{
    static class Theme
    {
        public static readonly Color Bg = Color.FromArgb(8, 12, 10);
        public static readonly Color Panel = Color.FromArgb(14, 20, 16);
        public static readonly Color Card = Color.FromArgb(18, 28, 22);
        public static readonly Color Border = Color.FromArgb(0, 200, 106);
        public static readonly Color Text = Color.FromArgb(220, 255, 235);
        public static readonly Color Muted = Color.FromArgb(120, 160, 130);
        public static readonly Color Green = Color.FromArgb(0, 230, 118);
        public static readonly Color Yellow = Color.FromArgb(255, 193, 7);
        public static readonly Color Gray = Color.FromArgb(130, 130, 130);
        public static readonly Color Red = Color.FromArgb(255, 82, 82);
        public static readonly Color Accent = Color.FromArgb(0, 120, 70);
    }

    static class Program
    {
        public static string Root;

        [STAThread]
        static void Main()
        {
            var exeDir = Path.GetDirectoryName(Application.ExecutablePath);
            Root = Path.GetFullPath(Path.Combine(exeDir ?? ".", ".."));
            if (!File.Exists(Path.Combine(Root, "HWID_CHANGER.ps1")))
                Root = exeDir ?? Environment.CurrentDirectory;

            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }

    class MainForm : Form
    {
        readonly Dictionary<string, Panel> _pages = new Dictionary<string, Panel>();
        readonly Dictionary<string, Button> _navButtons = new Dictionary<string, Button>();
        readonly Dictionary<string, StatusCard> _cards = new Dictionary<string, StatusCard>();
        Label _verLabel;
        TextBox _infoBox;
        TextBox _cleanLog;

        public MainForm()
        {
            Text = "ROB RUN SPOOFER — Advanced System Management";
            Size = new Size(1100, 700);
            MinimumSize = new Size(960, 620);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Theme.Bg;
            ForeColor = Theme.Text;
            Font = new Font("Segoe UI", 9f);
            FormBorderStyle = FormBorderStyle.Sizable;

            BuildHeader();
            BuildSidebar();
            BuildPages();
            ShowPage("dashboard");
        }

        void BuildHeader()
        {
            var header = new Panel { Dock = DockStyle.Top, Height = 56, BackColor = Theme.Panel };
            Controls.Add(header);

            var logo = new Panel
            {
                Size = new Size(36, 36),
                Location = new Point(16, 10),
                BackColor = Theme.Border
            };
            var logoText = new Label
            {
                Text = "RR",
                ForeColor = Theme.Bg,
                BackColor = Theme.Border,
                Font = new Font("Segoe UI", 10f, FontStyle.Bold),
                Size = new Size(36, 36),
                TextAlign = ContentAlignment.MiddleCenter
            };
            logo.Controls.Add(logoText);
            header.Controls.Add(logo);

            header.Controls.Add(new Label
            {
                Text = "ROB RUN SPOOFER",
                ForeColor = Theme.Green,
                BackColor = Theme.Panel,
                Font = new Font("Segoe UI", 14f, FontStyle.Bold),
                Location = new Point(60, 8),
                AutoSize = true
            });
            header.Controls.Add(new Label
            {
                Text = "Advanced System Management",
                ForeColor = Theme.Muted,
                BackColor = Theme.Panel,
                Font = new Font("Segoe UI", 8.5f),
                Location = new Point(60, 32),
                AutoSize = true
            });
        }

        void BuildSidebar()
        {
            var sidebar = new Panel
            {
                Dock = DockStyle.Left,
                Width = 220,
                BackColor = Theme.Panel
            };
            Controls.Add(sidebar);

            var items = new[]
            {
                new { Key = "dashboard", Text = "Gosterge Paneli" },
                new { Key = "spoofer", Text = "Spoofer" },
                new { Key = "sysinfo", Text = "Sistem Bilgisi" },
                new { Key = "efi", Text = "EFI Araclari" },
                new { Key = "boot", Text = "Boot Kurtarma" },
                new { Key = "clean", Text = "Temizlik" },
                new { Key = "settings", Text = "Ayarlar" }
            };

            int y = 16;
            foreach (var item in items)
            {
                var btn = new Button
                {
                    Text = "  " + item.Text,
                    TextAlign = ContentAlignment.MiddleLeft,
                    FlatStyle = FlatStyle.Flat,
                    BackColor = Theme.Panel,
                    ForeColor = Theme.Text,
                    Font = new Font("Segoe UI", 10f),
                    Size = new Size(196, 40),
                    Location = new Point(12, y),
                    Cursor = Cursors.Hand,
                    Tag = item.Key
                };
                btn.FlatAppearance.BorderSize = 1;
                btn.FlatAppearance.BorderColor = Theme.Panel;
                btn.Click += NavClick;
                sidebar.Controls.Add(btn);
                _navButtons[item.Key] = btn;
                y += 46;
            }
        }

        void NavClick(object sender, EventArgs e)
        {
            var btn = (Button)sender;
            ShowPage(btn.Tag.ToString());
        }

        void BuildPages()
        {
            var contentHost = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Bg };
            Controls.Add(contentHost);
            contentHost.BringToFront();

            BuildDashboard(contentHost);
            BuildSpoofer(contentHost);
            BuildSysInfo(contentHost);
            BuildEfi(contentHost);
            BuildBoot(contentHost);
            BuildClean(contentHost);
            BuildSettings(contentHost);
        }

        Panel NewPage(Control parent)
        {
            var p = new Panel { Dock = DockStyle.Fill, BackColor = Theme.Bg, Visible = false };
            parent.Controls.Add(p);
            return p;
        }

        Button MakeBtn(string text, int x, int y, int w, int h, EventHandler click, Control parent)
        {
            var b = new Button
            {
                Text = text,
                FlatStyle = FlatStyle.Flat,
                BackColor = Theme.Accent,
                ForeColor = Theme.Text,
                Size = new Size(w, h),
                Location = new Point(x, y),
                Cursor = Cursors.Hand
            };
            b.FlatAppearance.BorderColor = Theme.Border;
            b.FlatAppearance.BorderSize = 1;
            b.Click += click;
            parent.Controls.Add(b);
            return b;
        }

        void BuildDashboard(Control parent)
        {
            var page = NewPage(parent);
            _pages["dashboard"] = page;

            page.Controls.Add(new Label
            {
                Text = "Rob Run Spoofer'a Hos Geldiniz",
                ForeColor = Theme.Green,
                BackColor = Theme.Bg,
                Font = new Font("Segoe UI", 18f, FontStyle.Bold),
                Location = new Point(0, 0),
                AutoSize = true
            });
            page.Controls.Add(new Label
            {
                Text = "Gelismis Sistem Yonetim Platformu",
                ForeColor = Theme.Muted,
                BackColor = Theme.Bg,
                Font = new Font("Segoe UI", 10f),
                Location = new Point(0, 36),
                AutoSize = true
            });
            _verLabel = new Label
            {
                Text = "v1.3 | Hazir",
                ForeColor = Theme.Muted,
                BackColor = Theme.Bg,
                Location = new Point(0, 58),
                AutoSize = true
            };
            page.Controls.Add(_verLabel);

            var refresh = MakeBtn("Durumu Yenile", 720, 8, 160, 36, (s, e) => RefreshDashboard(), page);
            refresh.Anchor = AnchorStyles.Top | AnchorStyles.Right;

            _cards["system"] = StatusCard.Create(page, 0, 100, 480, "SYSTEM STATUS");
            _cards["spoofer"] = StatusCard.Create(page, 500, 100, 480, "SPOOFER STATUS");
            _cards["tools"] = StatusCard.Create(page, 0, 230, 480, "TOOLS STATUS");
            _cards["boot"] = StatusCard.Create(page, 500, 230, 480, "BOOT STATUS");
        }

        void BuildSpoofer(Control parent)
        {
            var page = NewPage(parent);
            _pages["spoofer"] = page;
            AddTitle(page, "HWID Spoofer", "Mevcut HWID_CHANGER.ps1 betigini kullanir.");
            MakeBtn("[1] Tam Degistir (MAC dahil)", 0, 100, 320, 40, (s, e) => RunPs1("-Elevated", "-Yap"), page);
            MakeBtn("[2] Sadece SMBIOS + Registry", 340, 100, 320, 40, (s, e) => RunPs1("-Elevated", "-Sadece"), page);
            MakeBtn("[3] Geri Yukle", 0, 152, 320, 40, (s, e) => RunPs1("-Elevated", "-Geri"), page);
            MakeBtn("Interaktif konsol", 340, 152, 320, 40, (s, e) => RunBat("BASLAT.bat"), page);
        }

        void BuildSysInfo(Control parent)
        {
            var page = NewPage(parent);
            _pages["sysinfo"] = page;
            AddTitle(page, "Sistem Bilgisi", null);
            _infoBox = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                BackColor = Theme.Card,
                ForeColor = Theme.Text,
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Consolas", 10f),
                Location = new Point(0, 48),
                Size = new Size(900, 480),
                Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right
            };
            page.Controls.Add(_infoBox);
            MakeBtn("Yenile", 0, 540, 120, 36, (s, e) => LoadSystemInfo(), page);
        }

        void BuildEfi(Control parent)
        {
            var page = NewPage(parent);
            _pages["efi"] = page;
            AddTitle(page, "Harici Araclar", "EFI hook yok — standart Windows boot.");
            var tb = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                Text =
                    "SMBIOS ve volume seri icin:\r\n\r\n" +
                    "  tools\\amidewin\\AMIDEWINx64.EXE\r\n" +
                    "  tools\\volumeid\\Volumeid64.exe\r\n\r\n" +
                    "Araclari tools klasorune koyun.",
                BackColor = Theme.Card,
                ForeColor = Theme.Text,
                BorderStyle = BorderStyle.None,
                Font = new Font("Segoe UI", 10f),
                Location = new Point(0, 70),
                Size = new Size(900, 280)
            };
            page.Controls.Add(tb);
            MakeBtn("tools klasorunu ac", 0, 360, 200, 36, (s, e) => OpenFolder("tools"), page);
        }

        void BuildBoot(Control parent)
        {
            var page = NewPage(parent);
            _pages["boot"] = page;
            AddTitle(page, "Boot / Geri Alma", "HWID yedegi ve Razer/GCC geri yukleme.");
            MakeBtn("HWID yedegini geri yukle", 0, 80, 280, 40, (s, e) => RunPs1("-Elevated", "-Geri"), page);
            MakeBtn("GERI_AL.bat", 300, 80, 280, 40, (s, e) => RunBat("GERI_AL.bat"), page);
            MakeBtn("yedek klasorunu ac", 0, 136, 280, 40, (s, e) => OpenFolder("yedek"), page);
        }

        void BuildClean(Control parent)
        {
            var page = NewPage(parent);
            _pages["clean"] = page;
            AddTitle(page, "Anti-Cheat Temizlik", "AC_TEMIZLIK.bat — savunmasiz surucu temizligi.");
            MakeBtn("Temizligi baslat", 0, 80, 280, 40, (s, e) => RunBat("AC_TEMIZLIK.bat"), page);
            MakeBtn("Durum kontrolu", 300, 80, 280, 40, (s, e) => RunBat("DURUM_KONTROL.bat"), page);
            MakeBtn("Hizli tarama", 600, 80, 200, 40, (s, e) =>
            {
                int n = GetRiskCount();
                _cleanLog.Text = n == 0
                    ? "SONUC: TEMIZ\r\n"
                    : "SONUC: RISK VAR - " + n + " adet\r\nAC_TEMIZLIK.bat calistirin.\r\n";
            }, page);
            _cleanLog = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                BackColor = Theme.Card,
                ForeColor = Theme.Text,
                Font = new Font("Consolas", 9f),
                Location = new Point(0, 140),
                Size = new Size(900, 400),
                Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right
            };
            page.Controls.Add(_cleanLog);
        }

        void BuildSettings(Control parent)
        {
            var page = NewPage(parent);
            _pages["settings"] = page;
            AddTitle(page, "Ayarlar", null);
            page.Controls.Add(new Label
            {
                Text = "Kok klasor: " + Program.Root,
                ForeColor = Theme.Muted,
                BackColor = Theme.Bg,
                Location = new Point(0, 48),
                AutoSize = true
            });
            page.Controls.Add(new Label
            {
                Text = "Yonetici: " + (IsAdmin() ? "Evet" : "Hayir (UAC ile bazi islemler)"),
                ForeColor = Theme.Muted,
                BackColor = Theme.Bg,
                Location = new Point(0, 72),
                AutoSize = true
            });
        }

        void AddTitle(Control page, string title, string sub)
        {
            page.Controls.Add(new Label
            {
                Text = title,
                ForeColor = Theme.Green,
                BackColor = Theme.Bg,
                Font = new Font("Segoe UI", 16f, FontStyle.Bold),
                Location = new Point(0, 0),
                AutoSize = true
            });
            if (sub != null)
            {
                page.Controls.Add(new Label
                {
                    Text = sub,
                    ForeColor = Theme.Muted,
                    BackColor = Theme.Bg,
                    Font = new Font("Segoe UI", 9f),
                    Location = new Point(0, 36),
                    Size = new Size(800, 36)
                });
            }
        }

        void ShowPage(string key)
        {
            foreach (var kv in _pages)
            {
                kv.Value.Visible = kv.Key == key;
                var btn = _navButtons[kv.Key];
                if (kv.Key == key)
                {
                    btn.BackColor = Theme.Accent;
                    btn.FlatAppearance.BorderColor = Theme.Border;
                }
                else
                {
                    btn.BackColor = Theme.Panel;
                    btn.FlatAppearance.BorderColor = Theme.Panel;
                }
            }
            if (key == "sysinfo") LoadSystemInfo();
            if (key == "dashboard") RefreshDashboard();
        }

        void RefreshDashboard()
        {
            SetCard(_cards["system"], IsAdmin() ? "ok" : "warn",
                IsAdmin() ? "Yonetici oturumu aktif" : "Standart kullanici — UAC gerekli");
            int risk = GetRiskCount();
            SetCard(_cards["spoofer"], risk == 0 ? "ok" : "bad",
                risk == 0 ? "Hazir — cakisma tespit edilmedi" : "RISK: " + risk + " cakisma — once Temizlik");
            var tools = GetToolsStatus();
            SetCard(_cards["tools"], tools.Item1, tools.Item2);
            var boot = GetBootStatus();
            SetCard(_cards["boot"], boot.Item1, boot.Item2);
            _verLabel.Text = "v1.3 | " + (risk == 0 ? "Hazir" : "Dikkat");
        }

        static void SetCard(StatusCard card, string level, string text)
        {
            Color c = Theme.Green;
            if (level == "warn") c = Theme.Yellow;
            else if (level == "muted") c = Theme.Gray;
            else if (level == "bad") c = Theme.Red;
            card.Dot.BackColor = c;
            card.Detail.Text = text;
        }

        void LoadSystemInfo()
        {
            var sb = new StringBuilder();
            try
            {
                foreach (var line in SystemInfo.Lines())
                    sb.AppendLine(line);
            }
            catch (Exception ex)
            {
                sb.AppendLine("Hata: " + ex.Message);
            }
            _infoBox.Text = sb.ToString();
        }

        static bool IsAdmin()
        {
            var id = WindowsIdentity.GetCurrent();
            var p = new WindowsPrincipal(id);
            return p.IsInRole(WindowsBuiltInRole.Administrator);
        }

        static int GetRiskCount()
        {
            string[] services = { "cpuz165", "cpuz162", "uiomap", "gdrv3", "RTCore64", "MSIO", "WinDivert" };
            string[] procs = { "RazerCortex", "GCC", "goodbyedpi", "winws" };
            int n = 0;
            foreach (var s in services)
                if (ServiceExists(s)) n++;
            foreach (var pr in procs)
            {
                if (Process.GetProcessesByName(pr).Length > 0) n++;
            }
            return n;
        }

        static bool ServiceExists(string name)
        {
            try
            {
                var psi = new ProcessStartInfo("sc", "query " + name)
                {
                    RedirectStandardOutput = true,
                    UseShellExecute = false,
                    CreateNoWindow = true
                };
                var p = Process.Start(psi);
                var o = p.StandardOutput.ReadToEnd();
                p.WaitForExit();
                return p.ExitCode == 0 && !o.Contains("1060");
            }
            catch { return false; }
        }

        static Tuple<string, string> GetToolsStatus()
        {
            bool ami = FindTool("AMIDEWIN");
            bool vol = FindTool("Volumeid");
            if (ami && vol) return Tuple.Create("ok", "AMIDEWIN + VolumeID hazir");
            if (ami || vol) return Tuple.Create("warn", "Eksik arac var (tools klasoru)");
            return Tuple.Create("warn", "Registry/MAC hazir; SMBIOS icin tools gerekli");
        }

        static bool FindTool(string prefix)
        {
            string[] paths =
            {
                Path.Combine(Program.Root, "tools"),
                Program.Root,
                Environment.GetFolderPath(Environment.SpecialFolder.Desktop),
                Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads")
            };
            foreach (var root in paths)
            {
                if (!Directory.Exists(root)) continue;
                try
                {
                    foreach (var f in Directory.GetFiles(root, prefix + "*", SearchOption.AllDirectories))
                        if (f.EndsWith(".EXE", StringComparison.OrdinalIgnoreCase) ||
                            f.EndsWith(".exe", StringComparison.OrdinalIgnoreCase))
                            return true;
                }
                catch { }
            }
            return false;
        }

        static Tuple<string, string> GetBootStatus()
        {
            string p = Path.Combine(Program.Root, "yedek", "son_yedek.json");
            if (!File.Exists(p))
                return Tuple.Create("muted", "Orijinal yedek bulunamadi veya gecersiz");
            try
            {
                var text = File.ReadAllText(p);
                var m = Regex.Match(text, "\"tarih\"\\s*:\\s*\"([^\"]+)\"");
                if (m.Success) return Tuple.Create("ok", "Yedek mevcut (" + m.Groups[1].Value + ")");
            }
            catch { }
            return Tuple.Create("muted", "Yedek dosyasi okunamadi");
        }

        void OpenFolder(string rel)
        {
            string p = Path.Combine(Program.Root, rel);
            if (!Directory.Exists(p)) Directory.CreateDirectory(p);
            Process.Start("explorer.exe", p);
        }

        void RunBat(string name)
        {
            string path = Path.Combine(Program.Root, name);
            if (!File.Exists(path))
            {
                MessageBox.Show("Dosya bulunamadi: " + path, "Hata", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }
            if (!IsAdmin())
            {
                try
                {
                    Process.Start(new ProcessStartInfo(path) { Verb = "runas", WorkingDirectory = Program.Root });
                }
                catch { }
                return;
            }
            Process.Start(new ProcessStartInfo(path) { WorkingDirectory = Program.Root });
        }

        void RunPs1(params string[] args)
        {
            string ps1 = Path.Combine(Program.Root, "HWID_CHANGER.ps1");
            if (!File.Exists(ps1))
            {
                MessageBox.Show("HWID_CHANGER.ps1 bulunamadi.", "Hata", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }
            var argList = new List<string>
            {
                "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "\"" + ps1 + "\""
            };
            argList.AddRange(args);
            string argStr = string.Join(" ", argList.ToArray());
            if (!IsAdmin())
            {
                try
                {
                    Process.Start(new ProcessStartInfo("powershell.exe", argStr)
                    {
                        Verb = "runas",
                        WorkingDirectory = Program.Root
                    });
                }
                catch { }
                return;
            }
            Process.Start(new ProcessStartInfo("powershell.exe", argStr)
            {
                WorkingDirectory = Program.Root
            });
        }
    }

    class StatusCard
    {
        public Panel Dot;
        public Label Detail;

        public static StatusCard Create(Control parent, int x, int y, int w, string title)
        {
            var card = new StatusCard();
            var panel = new Panel
            {
                BackColor = Theme.Card,
                Location = new Point(x, y),
                Size = new Size(w, 110)
            };
            parent.Controls.Add(panel);

            card.Dot = new Panel
            {
                Size = new Size(10, 10),
                Location = new Point(16, 18),
                BackColor = Theme.Green
            };
            panel.Controls.Add(card.Dot);

            panel.Controls.Add(new Label
            {
                Text = title,
                ForeColor = Theme.Muted,
                BackColor = Theme.Card,
                Font = new Font("Segoe UI", 8f, FontStyle.Bold),
                Location = new Point(36, 12),
                AutoSize = true
            });

            card.Detail = new Label
            {
                Text = "...",
                ForeColor = Theme.Text,
                BackColor = Theme.Card,
                Font = new Font("Segoe UI", 9.5f),
                Location = new Point(16, 44),
                Size = new Size(w - 32, 56)
            };
            panel.Controls.Add(card.Detail);
            return card;
        }
    }

    static class SystemInfo
    {
        public static IEnumerable<string> Lines()
        {
            string uuid = Wmi("Win32_ComputerSystemProduct", "UUID");
            string board = Wmi("Win32_BaseBoard", "SerialNumber");
            string bios = Wmi("Win32_BIOS", "SerialNumber");
            string chassis = Wmi("Win32_SystemEnclosure", "SerialNumber");
            string machineGuid = Reg("HKLM\\SOFTWARE\\Microsoft\\Cryptography", "MachineGuid");
            string hwProfile = Reg("HKLM\\SYSTEM\\CurrentControlSet\\Control\\IDConfigDB\\Hardware Profiles\\0001", "HwProfileGuid");
            string sqm = Reg("HKLM\\SOFTWARE\\Microsoft\\SQMClient", "MachineId");
            string volume = VolumeSerial();
            yield return string.Format("{0,-14} : {1}", "uuid", uuid);
            yield return string.Format("{0,-14} : {1}", "board", board);
            yield return string.Format("{0,-14} : {1}", "bios", bios);
            yield return string.Format("{0,-14} : {1}", "chassis", chassis);
            yield return string.Format("{0,-14} : {1}", "machine_guid", machineGuid);
            yield return string.Format("{0,-14} : {1}", "hw_profile", hwProfile);
            yield return string.Format("{0,-14} : {1}", "sqm_id", sqm);
            yield return string.Format("{0,-14} : {1}", "volume", volume);
        }

        static string Wmi(string cls, string prop)
        {
            try
            {
                using (var s = new ManagementObjectSearcher("SELECT " + prop + " FROM " + cls))
                foreach (ManagementObject o in s.Get())
                    return (o[prop] ?? "").ToString();
            }
            catch { }
            return "";
        }

        static string Reg(string path, string name)
        {
            try
            {
                using (var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(path.Replace("HKLM\\", "")))
                {
                    if (k == null) return "";
                    var v = k.GetValue(name);
                    return v == null ? "" : v.ToString();
                }
            }
            catch { return ""; }
        }

        static string VolumeSerial()
        {
            try
            {
                var psi = new ProcessStartInfo("cmd", "/c vol C:")
                {
                    RedirectStandardOutput = true,
                    UseShellExecute = false,
                    CreateNoWindow = true
                };
                var p = Process.Start(psi);
                var o = p.StandardOutput.ReadToEnd();
                p.WaitForExit();
                var m = Regex.Match(o, @"([0-9A-Fa-f]{4}-[0-9A-Fa-f]{4})");
                return m.Success ? m.Groups[1].Value : "";
            }
            catch { return ""; }
        }
    }
}