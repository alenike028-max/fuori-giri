# Mette un'icona .ico dentro un programma gia compilato, al posto di quella che ha. param: programma, icona
param([string]$Programma, [string]$Icona)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System; using System.Collections.Generic; using System.ComponentModel; using System.IO; using System.Runtime.InteropServices;
public static class Icone {
  delegate bool N(IntPtr m, IntPtr t, IntPtr n, IntPtr p); delegate bool L(IntPtr m, IntPtr t, IntPtr n, ushort l, IntPtr p);
  [DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] static extern IntPtr LoadLibraryEx(string f, IntPtr h, uint o);
  [DllImport("kernel32")] static extern bool FreeLibrary(IntPtr h);
  [DllImport("kernel32", CharSet=CharSet.Unicode)] static extern bool EnumResourceNames(IntPtr m, IntPtr t, N f, IntPtr p);
  [DllImport("kernel32", CharSet=CharSet.Unicode)] static extern bool EnumResourceLanguages(IntPtr m, IntPtr t, IntPtr n, L f, IntPtr p);
  [DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] static extern IntPtr BeginUpdateResource(string f, bool c);
  [DllImport("kernel32", CharSet=CharSet.Unicode, SetLastError=true)] static extern bool UpdateResource(IntPtr h, IntPtr t, IntPtr n, ushort l, byte[] d, int s);
  [DllImport("kernel32", SetLastError=true)] static extern bool EndUpdateResource(IntPtr h, bool scarta);
  static List<int[]> Elenco(IntPtr m, int tipo) { var r = new List<int[]>(); EnumResourceNames(m, (IntPtr)tipo, (a, t, n, p) => { if ((long)n < 65536) EnumResourceLanguages(a, t, n, (b, u, o, l, q) => { r.Add(new[] { (int)o, l }); return true; }, IntPtr.Zero); return true; }, IntPtr.Zero); return r; }
  static void Ok(bool b) { if (!b) throw new Win32Exception(Marshal.GetLastWin32Error()); }
  public static string Cambia(string exe, string ico) {
    IntPtr m = LoadLibraryEx(exe, IntPtr.Zero, 2); Ok(m != IntPtr.Zero); var gruppi = Elenco(m, 14); var vecchie = Elenco(m, 3); FreeLibrary(m);
    if (gruppi.Count == 0) throw new Exception("nessuna icona da sostituire in " + exe);
    byte[] f = File.ReadAllBytes(ico); int n = BitConverter.ToUInt16(f, 4); IntPtr h = BeginUpdateResource(exe, false); Ok(h != IntPtr.Zero);
    foreach (var v in vecchie) Ok(UpdateResource(h, (IntPtr)3, (IntPtr)v[0], (ushort)v[1], null, 0));
    var g = new MemoryStream(); g.Write(f, 0, 6); int lingua = gruppi[0][1];
    for (int k = 0; k < n; k++) { int o = 6 + 16 * k, lungo = BitConverter.ToInt32(f, o + 8), da = BitConverter.ToInt32(f, o + 12); var d = new byte[lungo]; Array.Copy(f, da, d, 0, lungo); Ok(UpdateResource(h, (IntPtr)3, (IntPtr)(k + 1), (ushort)lingua, d, lungo)); g.Write(f, o, 12); g.Write(BitConverter.GetBytes((ushort)(k + 1)), 0, 2); }
    foreach (var v in gruppi) Ok(UpdateResource(h, (IntPtr)14, (IntPtr)v[0], (ushort)v[1], g.ToArray(), (int)g.Length));
    Ok(EndUpdateResource(h, false)); return Path.GetFileName(exe) + ": " + n + " misure, gruppi " + gruppi.Count;
  }
}
"@
[Icone]::Cambia((Resolve-Path $Programma).Path, (Resolve-Path $Icona).Path)
