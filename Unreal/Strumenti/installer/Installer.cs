// Installer di A Quarter Turn. Il gioco e uno zip accodato a questo programma: [programma][zip][lunghezza zip, 8 byte]["FGIRI001"].
// Installa per il solo utente, senza permessi da amministratore. La disinstallazione toglie solo i file elencati in installati.txt.
// Prove senza finestre: /silenzioso /cartella=C:\percorso   e   /disinstalla /silenzioso
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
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

    class Finestra : Form
    {
        readonly TextBox dove = new TextBox(); readonly Button sfoglia = new Button(), vai = new Button();
        readonly CheckBox icona = new CheckBox(); readonly ProgressBar barra = new ProgressBar(); readonly Label stato = new Label();
        bool finito, lavora;
        public Finestra(string cartella)
        {
            Text = "Installa " + Nome; ClientSize = new Size(560, 300); FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen;
            BackColor = Color.FromArgb(28, 26, 26); ForeColor = Color.White; Font = new Font("Segoe UI", 10); Icon = Icon.ExtractAssociatedIcon(Io); AutoScaleMode = AutoScaleMode.Dpi;
            var titolo = new Label { Text = "A QUARTER TURN", Font = new Font("Segoe UI", 26, FontStyle.Bold), ForeColor = Color.FromArgb(255, 130, 45), AutoSize = true, Location = new Point(22, 16) };
            var sotto = new Label { Text = "Versione di prova: 17 capitoli", AutoSize = true, Location = new Point(28, 70) };
            var et = new Label { Text = "Cartella", AutoSize = true, Location = new Point(28, 108) };
            dove.SetBounds(28, 132, 400, 26); dove.Text = cartella;
            sfoglia.SetBounds(438, 130, 94, 30); sfoglia.Text = "Cambia"; sfoglia.FlatStyle = FlatStyle.Flat;
            icona.SetBounds(28, 170, 400, 26); icona.Text = "Metti l'icona sul desktop"; icona.Checked = true;
            barra.SetBounds(28, 206, 504, 14); stato.SetBounds(28, 230, 350, 50); stato.Text = "Pronto. Non servono internet n\u00e9 permessi da amministratore.";
            vai.SetBounds(402, 240, 130, 40); vai.Text = "Installa"; vai.FlatStyle = FlatStyle.Flat; vai.BackColor = Color.FromArgb(215, 95, 20);
            sfoglia.Click += delegate { using (var d = new FolderBrowserDialog()) if (d.ShowDialog() == DialogResult.OK) dove.Text = Path.Combine(d.SelectedPath, "A Quarter Turn"); };
            vai.Click += delegate { if (finito) { Process.Start(new ProcessStartInfo(Path.Combine(dove.Text, Eseguibile)) { WorkingDirectory = dove.Text }); Close(); } else Parti(); };
            FormClosing += (o, e) => { if (lavora) e.Cancel = true; };
            Controls.AddRange(new Control[] { titolo, sotto, et, dove, sfoglia, icona, barra, stato, vai }); AcceptButton = vai;
        }
        void Parti()
        {
            string cartella = dove.Text; bool ic = icona.Checked; lavora = true;
            foreach (Control c in new Control[] { dove, sfoglia, icona, vai }) c.Enabled = false;
            stato.Text = "Installo...";
            new Thread(() =>
            {
                Exception errore = null; int prima = -1;
                try { Installa(cartella, ic, x => { if (x != prima) { prima = x; BeginInvoke((Action)(() => barra.Value = Math.Min(100, x))); } }); } catch (Exception e) { errore = e; }
                BeginInvoke((Action)(() =>
                {
                    lavora = false; vai.Enabled = true;
                    if (errore != null) { foreach (Control c in new Control[] { dove, sfoglia, icona }) c.Enabled = true; stato.Text = errore.Message; barra.Value = 0; }
                    else { finito = true; stato.Text = "Installato. Buon divertimento!"; vai.Text = "Gioca"; }
                }));
            }) { IsBackground = true }.Start();
        }
    }
}
