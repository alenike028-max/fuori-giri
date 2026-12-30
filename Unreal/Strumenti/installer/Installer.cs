// Installer di A Quarter Turn. Il gioco e uno zip accodato a questo programma: [programma][zip][lunghezza zip, 8 byte]["FGIRI001"].
// Installa per il solo utente, senza permessi da amministratore. La disinstallazione toglie solo i file elencati in installati.txt.
// Prove senza finestre: /silenzioso /cartella=C:\percorso   e   /disinstalla /silenzioso
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

[assembly: AssemblyTitle("A Quarter Turn")]
[assembly: AssemblyProduct("A Quarter Turn")]
[assembly: AssemblyCompany("Alessandro Fina")]
[assembly: AssemblyCopyright("\u00a9 2026 Alessandro Fina")]
[assembly: AssemblyVersion("0.2.0.0")]

// Vista in sola lettura della parte finale del file.
class Fetta : Stream
{
    readonly Stream s; readonly long da, lungo; long pos;
    public Fetta(Stream s, long da, long lungo) { this.s = s; this.da = da; this.lungo = lungo; }
    public override bool CanRead { get { return true; } }
    public override bool CanSeek { get { return true; } }
    public override bool CanWrite { get { return false; } }
    public override long Length { get { return lungo; } }
    public override long Position { get { return pos; } set { pos = value; } }
    public override int Read(byte[] b, int o, int n)
    {
        if (pos >= lungo) return 0;
        s.Position = da + pos; n = s.Read(b, o, (int)Math.Min(n, lungo - pos)); pos += n; return n;
    }
    public override long Seek(long o, SeekOrigin da0) { pos = da0 == SeekOrigin.Begin ? o : da0 == SeekOrigin.Current ? pos + o : lungo + o; return pos; }
    public override void Flush() { }
    public override void SetLength(long v) { throw new NotSupportedException(); }
    public override void Write(byte[] b, int o, int n) { throw new NotSupportedException(); }
}

static class Installer
{
    const string Nome = "A Quarter Turn";
    const string Eseguibile = "FuoriGiri.exe";
    const string Elenco = "installati.txt";
    const string Rimuovi = "Disinstalla.exe";
    const string Chiave = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\AQuarterTurn";
    const string Firma = "FGIRI001";
    static string Io { get { return Assembly.GetExecutingAssembly().Location; } }

    static long[] Pacco(FileStream f)
    {
        var fine = new byte[16];
        if (f.Length < 16) return null;
        f.Position = f.Length - 16; f.Read(fine, 0, 16);
        if (Encoding.ASCII.GetString(fine, 8, 8) != Firma) return null;
        long n = BitConverter.ToInt64(fine, 0);
        return new[] { f.Length - 16 - n, n };
    }

    static void Collegamento(string dove, string cartella)
    {
        dynamic shell = Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
        dynamic l = shell.CreateShortcut(dove);
        l.TargetPath = Path.Combine(cartella, Eseguibile); l.WorkingDirectory = cartella; l.Description = Nome; l.Save();
    }
    static string Scrivania { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), Nome + ".lnk"); } }
    static string MenuStart { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs), Nome + ".lnk"); } }

    static void Installa(string cartella, bool icona, Action<int> avanza)
    {
        cartella = Path.GetFullPath(cartella);
        Directory.CreateDirectory(cartella);
        // Mai mescolarsi a cose dell'utente: la cartella deve essere vuota o gia nostra.
        if (Directory.EnumerateFileSystemEntries(cartella).Any() && !File.Exists(Path.Combine(cartella, Elenco)))
            throw new IOException("La cartella scelta contiene gi\u00e0 altri file. Scegline una vuota.");
        var messi = new List<string>();
        using (var f = new FileStream(Io, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            var p = Pacco(f);
            if (p == null) throw new IOException("L'installer \u00e8 incompleto: scaricalo o copialo di nuovo.");
            using (var zip = new ZipArchive(new Fetta(f, p[0], p[1]), ZipArchiveMode.Read))
            {
                long totale = zip.Entries.Sum(e => e.Length), fatto = 0;
                var disco = new DriveInfo(Path.GetPathRoot(cartella));
                if (disco.AvailableFreeSpace < totale + 100000000) throw new IOException("Spazio insufficiente: servono " + (totale / 1000000 + 100) + " MB.");
                var b = new byte[1 << 20];
                foreach (var e in zip.Entries)
                {
                    if (e.FullName.EndsWith("/")) continue;
                    string dove = Path.GetFullPath(Path.Combine(cartella, e.FullName));
                    if (!dove.StartsWith(cartella.TrimEnd('\\') + "\\", StringComparison.OrdinalIgnoreCase)) throw new IOException("Percorso non valido nel pacchetto.");
                    Directory.CreateDirectory(Path.GetDirectoryName(dove));
                    using (var da = e.Open()) using (var a = File.Create(dove))
                    {
                        int n; while ((n = da.Read(b, 0, b.Length)) > 0) { a.Write(b, 0, n); fatto += n; avanza((int)(fatto * 100 / Math.Max(1, totale))); }
                    }
                    messi.Add(e.FullName);
                }
            }
            // Il disinstallatore e questo stesso programma, senza il gioco in coda.
            f.Position = 0; var testa = new byte[p[0]]; int letti = 0; while (letti < testa.Length) letti += f.Read(testa, letti, testa.Length - letti);
            File.WriteAllBytes(Path.Combine(cartella, Rimuovi), testa); messi.Add(Rimuovi);
        }
        File.WriteAllLines(Path.Combine(cartella, Elenco), messi);
        Collegamento(MenuStart, cartella);
        if (icona) Collegamento(Scrivania, cartella);
        using (var k = Registry.CurrentUser.CreateSubKey(Chiave))
        {
            k.SetValue("DisplayName", Nome); k.SetValue("DisplayVersion", "0.2.0"); k.SetValue("Publisher", "Alessandro Fina");
            k.SetValue("InstallLocation", cartella); k.SetValue("DisplayIcon", Path.Combine(cartella, Eseguibile));
            k.SetValue("UninstallString", "\"" + Path.Combine(cartella, Rimuovi) + "\" /disinstalla");
            k.SetValue("NoModify", 1); k.SetValue("NoRepair", 1);
        }
    }

    static void Disinstalla(string cartella)
    {
        string elenco = Path.Combine(cartella, Elenco);
        if (!File.Exists(elenco)) throw new IOException("Non trovo l'elenco dei file installati.");
        var cartelle = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (string r in File.ReadAllLines(elenco).Concat(new[] { Elenco }))
        {
            string f = Path.GetFullPath(Path.Combine(cartella, r));
            if (!f.StartsWith(cartella.TrimEnd('\\') + "\\", StringComparison.OrdinalIgnoreCase)) continue;
            if (File.Exists(f)) File.Delete(f);
            for (string d = Path.GetDirectoryName(f); d.Length >= cartella.TrimEnd('\\').Length; d = Path.GetDirectoryName(d)) cartelle.Add(d);
        }
        foreach (string d in cartelle.OrderByDescending(x => x.Length)) if (Directory.Exists(d) && !Directory.EnumerateFileSystemEntries(d).Any()) Directory.Delete(d);
        foreach (string l in new[] { Scrivania, MenuStart }) if (File.Exists(l)) File.Delete(l);
        Registry.CurrentUser.DeleteSubKeyTree(Chiave, false);
    }

    static string Valore(string[] a, string nome) { return a.Where(x => x.StartsWith(nome, StringComparison.OrdinalIgnoreCase)).Select(x => x.Substring(nome.Length)).FirstOrDefault(); }

    [STAThread]
    static int Main(string[] a)
    {
        bool zitto = a.Contains("/silenzioso");
        Application.EnableVisualStyles();
        try
        {
            if (a.Contains("/disinstalla"))
            {
                // Un programma non puo cancellare se stesso: continua da una copia temporanea.
                string qui = Path.GetDirectoryName(Io);
                if (!zitto && MessageBox.Show("Vuoi togliere " + Nome + " dal PC?", Nome, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return 0;
                string copia = Path.Combine(Path.GetTempPath(), "FuoriGiri_disinstalla_" + Guid.NewGuid().ToString("N") + ".exe");
                File.Copy(Io, copia);
                Process.Start(new ProcessStartInfo(copia, "\"/togli=" + qui + "\"" + (zitto ? " /silenzioso" : "")) { UseShellExecute = false });
                return 0;
            }
            string togli = Valore(a, "/togli=");
            if (togli != null)
            {
                Thread.Sleep(1500);
                Disinstalla(togli);
                if (!zitto) MessageBox.Show(Nome + " \u00e8 stato tolto dal PC.", Nome);
                return 0;
            }
            string predefinita = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Programs", "A Quarter Turn");
            if (zitto) { Installa(Valore(a, "/cartella=") ?? predefinita, !a.Contains("/senzaicona"), x => { }); return 0; }
            Application.Run(new Finestra(predefinita));
            return 0;
        }
        catch (Exception e)
        {
            if (zitto) { File.WriteAllText(Path.Combine(Path.GetTempPath(), "FuoriGiri_installer_errore.txt"), e.ToString()); }
            else { MessageBox.Show(e.Message, Nome, MessageBoxButtons.OK, MessageBoxIcon.Error); }
            return 1;
        }
    }

    // La finestra: il banco dell'officina visto da Elia e un bullone che, installando, fa un quarto di giro.
    class Finestra : Form
    {
        static readonly Color Ambra = Color.FromArgb(255, 176, 84), Avorio = Color.FromArgb(240, 232, 220), Cenere = Color.FromArgb(176, 166, 152), Notte = Color.FromArgb(17, 14, 12);
        readonly TextBox dove = new TextBox(); readonly Button sfoglia = new Button(), vai = new Button(), chiudi = new Button(), riduci = new Button();
        readonly CheckBox icona = new CheckBox(); readonly System.Windows.Forms.Timer battito = new System.Windows.Forms.Timer();
        readonly Font grande = new Font("Segoe UI Light", 41), piccolo = new Font("Segoe UI", 8.5f), normale = new Font("Segoe UI", 10), corsivo = new Font("Segoe UI", 12, FontStyle.Italic), cifre = new Font("Segoe UI Light", 20);
        Bitmap fondo; float voluto, ora; string stato = "Pronto. Non servono internet n\u00e9 permessi da amministratore.";
        bool finito, lavora;

        public Finestra(string cartella)
        {
            Text = "Installa " + Nome; ClientSize = new Size(900, 500); FormBorderStyle = FormBorderStyle.None; StartPosition = FormStartPosition.CenterScreen;
            AutoScaleMode = AutoScaleMode.None; BackColor = Notte; ForeColor = Avorio; Font = normale; Icon = Icon.ExtractAssociatedIcon(Io); DoubleBuffered = true;
            fondo = Sfondo();
            dove.BorderStyle = BorderStyle.None; dove.BackColor = Color.FromArgb(30, 25, 21); dove.ForeColor = Avorio; dove.SetBounds(58, 278, 318, 22); dove.Text = cartella;
            Bottone(sfoglia, "Cambia", 396, 270, 84, 36, Color.FromArgb(46, 38, 31), Avorio);
            icona.SetBounds(48, 322, 260, 26); icona.Text = "Metti l'icona sul desktop"; icona.Checked = true; icona.BackColor = Color.Transparent; icona.ForeColor = Avorio; icona.FlatStyle = FlatStyle.Standard;
            Bottone(vai, "Installa", 48, 366, 190, 46, Ambra, Notte); vai.Font = new Font("Segoe UI Semibold", 12);
            Bottone(riduci, "\u2013", 820, 8, 34, 30, Notte, Cenere); Bottone(chiudi, "\u00d7", 858, 8, 34, 30, Notte, Cenere);
            chiudi.AccessibleName = "Chiudi"; riduci.AccessibleName = "Riduci"; chiudi.Click += delegate { Close(); }; riduci.Click += delegate { WindowState = FormWindowState.Minimized; };
            sfoglia.Click += delegate { using (var d = new FolderBrowserDialog()) if (d.ShowDialog() == DialogResult.OK) dove.Text = Path.Combine(d.SelectedPath, "A Quarter Turn"); };
            vai.Click += delegate { if (finito) { Process.Start(new ProcessStartInfo(Path.Combine(dove.Text, Eseguibile)) { WorkingDirectory = dove.Text }); Close(); } else Parti(); };
            FormClosing += (o, e) => { if (lavora) e.Cancel = true; };
            Controls.AddRange(new Control[] { dove, sfoglia, icona, vai, riduci, chiudi }); AcceptButton = vai; ActiveControl = vai;
            battito.Interval = 30; battito.Tick += delegate { if (Math.Abs(voluto - ora) < 0.0005f) return; ora += (voluto - ora) * 0.14f; Invalidate(new Rectangle(580, 215, 315, 280)); }; battito.Start();
        }

        static void Bottone(Button b, string testo, int x, int y, int l, int a, Color fondo, Color scritta)
        {
            b.SetBounds(x, y, l, a); b.Text = testo; b.FlatStyle = FlatStyle.Flat; b.BackColor = fondo; b.ForeColor = scritta; b.Cursor = Cursors.Hand;
            b.FlatAppearance.BorderSize = 0; b.FlatAppearance.MouseOverBackColor = ControlPaint.Light(fondo, 0.25f); b.FlatAppearance.MouseDownBackColor = ControlPaint.Dark(fondo, 0.05f);
        }

        // Senza cornice: la finestra si trascina prendendola da qualunque punto vuoto.
        protected override void WndProc(ref Message m) { base.WndProc(ref m); if (m.Msg == 0x84 && (int)m.Result == 1) m.Result = (IntPtr)2; }
        protected override CreateParams CreateParams { get { var c = base.CreateParams; c.ClassStyle |= 0x20000; c.Style |= 0x20000; return c; } }

        Bitmap Sfondo()
        {
            var b = new Bitmap(ClientSize.Width, ClientSize.Height); var tutto = new Rectangle(Point.Empty, b.Size);
            using (var g = Graphics.FromImage(b))
            {
                g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.Half; g.Clear(Notte);
                using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("sfondo.jpg")) if (s != null) using (var foto = Image.FromStream(s)) g.DrawImage(foto, tutto);
                using (var v = new LinearGradientBrush(tutto, Color.Black, Color.Black, 0f))
                {
                    v.InterpolationColors = new ColorBlend { Positions = new[] { 0f, 0.36f, 0.62f, 1f }, Colors = new[] { Color.FromArgb(244, Notte), Color.FromArgb(205, Notte), Color.FromArgb(20, Notte), Color.FromArgb(0, Notte) } };
                    g.FillRectangle(v, tutto);
                }
                var basso = new Rectangle(0, 230, 900, 270);
                using (var v = new LinearGradientBrush(basso, Color.FromArgb(0, Notte), Color.FromArgb(190, Notte), 90f)) g.FillRectangle(v, basso);
            }
            return b;
        }

        static void Spaziato(Graphics g, string testo, Font f, Brush c, float x, float y, float passo)
        {
            foreach (char k in testo) { g.DrawString(k.ToString(), f, c, x, y, StringFormat.GenericTypographic); x += (k == ' ' ? 4f : g.MeasureString(k.ToString(), f, 100, StringFormat.GenericTypographic).Width) + passo; }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics; g.DrawImageUnscaled(fondo, 0, 0);
            g.SmoothingMode = SmoothingMode.AntiAlias; g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
            using (var ambra = new SolidBrush(Ambra)) using (var avorio = new SolidBrush(Avorio)) using (var cenere = new SolidBrush(Cenere)) using (var campo = new SolidBrush(dove.BackColor)) using (var bordo = new Pen(Color.FromArgb(120, Ambra)))
            {
                g.FillRectangle(ambra, 48, 52, 3, 108);
                Spaziato(g, "SERRA GARAGE", piccolo, ambra, 66, 52, 3.2f);
                g.DrawString("A Quarter Turn", grande, avorio, 56, 66);
                g.DrawString("Un quarto di giro. Un rumore da niente.", corsivo, cenere, 64, 140);
                Spaziato(g, "DOVE INSTALLARE", piccolo, cenere, 48, 246, 2.2f);
                g.FillRectangle(campo, 48, 270, 340, 36); g.DrawLine(bordo, 48, 306, 388, 306);
                g.DrawString(stato, normale, avorio, new RectangleF(46, 424, 480, 40));
                g.DrawString("di Alessandro Fina   \u00b7   17 capitoli   \u00b7   versione di prova 0.2.0", piccolo, cenere, 46, 468);
            }
            Bullone(g, 735, 372);
            using (var filo = new Pen(Color.FromArgb(70, Ambra))) g.DrawRectangle(filo, 0, 0, Width - 1, Height - 1);
        }

        void Bullone(Graphics g, float cx, float cy)
        {
            for (int r = 150; r >= 124; r -= 2) using (var o = new SolidBrush(Color.FromArgb(18, Notte))) g.FillEllipse(o, cx - r, cy - r, 2 * r, 2 * r);
            // Il quadrante: un quarto di cerchio di tacche che si accendono, come nel contagiri del gioco.
            for (int k = 0; k <= 18; k++)
            {
                double a = (-90 + 5 * k) * Math.PI / 180; float c = (float)Math.Cos(a), s = (float)Math.Sin(a), lunga = k % 9 == 0 ? 18 : 10;
                using (var p = new Pen(k / 18f <= ora + 0.001f ? Ambra : Color.FromArgb(120, Cenere), k % 9 == 0 ? 3f : 2f)) g.DrawLine(p, cx + 98 * c, cy + 98 * s, cx + (98 + lunga) * c, cy + (98 + lunga) * s);
            }
            using (var p = new Pen(Color.FromArgb(70, Cenere), 1.5f)) g.DrawArc(p, cx - 92, cy - 92, 184, 184, 0, 270);
            using (var o = new SolidBrush(Color.FromArgb(120, 0, 0, 0))) g.FillEllipse(o, cx - 80, cy - 74, 168, 168);
            var t = g.Save(); g.TranslateTransform(cx, cy);
            using (var m = new LinearGradientBrush(new Rectangle(-80, -80, 160, 160), Color.FromArgb(150, 140, 126), Color.FromArgb(46, 41, 36), 60f)) g.FillEllipse(m, -78, -78, 156, 156);
            for (int r = 76; r > 58; r -= 3) using (var p = new Pen(Color.FromArgb(r % 2 == 0 ? 46 : 26, r % 2 == 0 ? Color.Black : Color.White), 1f)) g.DrawEllipse(p, -r, -r, 2 * r, 2 * r);
            float gira = 90f * ora;
            var punti = new PointF[6]; for (int k = 0; k < 6; k++) { double a = (-90 + 60 * k + gira) * Math.PI / 180; punti[k] = new PointF(62 * (float)Math.Cos(a), 62 * (float)Math.Sin(a)); }
            // Ogni fianco prende la luce della lampada, che resta ferma in alto a sinistra mentre il bullone gira.
            for (int k = 0; k < 6; k++)
            {
                PointF a = punti[k], b = punti[(k + 1) % 6]; double n = Math.Atan2(a.Y + b.Y, a.X + b.X); int luce = (int)(118 + 82 * Math.Cos(n + 2.2));
                using (var c = new SolidBrush(Color.FromArgb(luce, (int)(luce * 0.93), (int)(luce * 0.82)))) g.FillPolygon(c, new[] { a, b, new PointF(b.X * 0.8f, b.Y * 0.8f), new PointF(a.X * 0.8f, a.Y * 0.8f) });
            }
            using (var m = new LinearGradientBrush(new Rectangle(-52, -52, 104, 104), Color.FromArgb(214, 204, 188), Color.FromArgb(104, 95, 84), 55f)) { g.FillPolygon(m, punti.Select(q => new PointF(q.X * 0.81f, q.Y * 0.81f)).ToArray()); }
            for (int r = 8; r < 42; r += 4) using (var p = new Pen(Color.FromArgb(24, 40, 30, 20), 1f)) g.DrawEllipse(p, -r, -r, 2 * r, 2 * r);
            g.RotateTransform(gira);
            using (var p = new Pen(Color.FromArgb(196, 74, 20), 5f) { StartCap = LineCap.Round, EndCap = LineCap.Round }) g.DrawLine(p, 0, -14, 0, -44);
            g.Restore(t);
            using (var c = new SolidBrush(ora > 0.995f ? Ambra : Avorio)) g.DrawString((int)Math.Round(100 * ora) + "%", cifre, c, cx + 76, cy - 128);
        }

        void Parti()
        {
            string cartella = dove.Text; bool ic = icona.Checked; lavora = true;
            foreach (Control c in new Control[] { dove, sfoglia, icona, vai, chiudi }) c.Enabled = false;
            Scrivi("Stringo il bullone. Ci vuole qualche minuto.");
            new Thread(() =>
            {
                Exception errore = null; int prima = -1;
                try { Installa(cartella, ic, x => { if (x != prima) { prima = x; BeginInvoke((Action)(() => voluto = Math.Min(100, x) / 100f)); } }); } catch (Exception e) { errore = e; }
                BeginInvoke((Action)(() =>
                {
                    lavora = false; vai.Enabled = chiudi.Enabled = true;
                    if (errore != null) { foreach (Control c in new Control[] { dove, sfoglia, icona }) c.Enabled = true; voluto = 0; Scrivi(errore.Message); }
                    else { finito = true; voluto = 1; vai.Text = "Gioca"; Scrivi("Un quarto di giro. \u00c8 tutto pronto."); }
                }));
            }) { IsBackground = true }.Start();
        }
        void Scrivi(string testo) { stato = testo; Invalidate(); }
    }
}
