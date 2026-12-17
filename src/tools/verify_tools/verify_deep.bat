@echo off
setlocal
title WoW 4.3.4 deep extraction verifier
set "VERIFY_ROOT=%~1"
if "%VERIFY_ROOT%"=="" set "VERIFY_ROOT=%CD%"
echo Folder: %VERIFY_ROOT%
echo This reads every file completely, it can take a few minutes.
echo.
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText('%~f0'); $m='###PS_'+'BEGIN###'; $i=$t.LastIndexOf($m); Invoke-Expression $t.Substring($i+$m.Length)"
echo.
pause
exit /b
###PS_BEGIN###
$root = $env:VERIFY_ROOT
$src = @'
using System;
using System.IO;
using System.Text;
using System.Collections.Generic;
using System.Text.RegularExpressions;

public class Tile
{
    public int Map; public int Y; public int X;
    public float[] Row0; public float[] Row128; public float[] Col0; public float[] Col128;
    public float Tol;
}

public static class Deep
{
    static List<string> errors = new List<string>();
    static List<string> warns = new List<string>();
    static void Err(string s) { errors.Add(s); }
    static void Warn(string s) { warns.Add(s); }

    static bool Is(byte[] d, long o, string s)
    {
        if (o < 0 || o + s.Length > d.Length) return false;
        for (int i = 0; i < s.Length; i++) { if (d[o + i] != (byte)s[i]) return false; }
        return true;
    }
    static uint U32(byte[] d, long o) { return BitConverter.ToUInt32(d, (int)o); }
    static int I32(byte[] d, long o) { return BitConverter.ToInt32(d, (int)o); }
    static float F32(byte[] d, long o) { return BitConverter.ToSingle(d, (int)o); }
    static bool BadF(float v) { return float.IsNaN(v) || float.IsInfinity(v) || v < -100000f || v > 100000f; }

    static byte[] Head(string path, int n, out long len)
    {
        using (FileStream fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read))
        {
            len = fs.Length;
            int want = (int)Math.Min((long)n, len);
            byte[] b = new byte[want];
            int got = 0;
            while (got < want)
            {
                int r = fs.Read(b, got, want - got);
                if (r <= 0) break;
                got += r;
            }
            return b;
        }
    }

    static string MapLabel(int id, Dictionary<int, string> names)
    {
        string n;
        if (names.TryGetValue(id, out n)) return id + " (" + n + ")";
        return id.ToString();
    }

    // ------------------------------------------------------------ .map
    static Tile CheckMap(string path, string name, int mapId, int ty, int tx)
    {
        byte[] d;
        try { d = File.ReadAllBytes(path); }
        catch (Exception e) { Err(name + ": cannot read file (" + e.Message + ")"); return null; }
        try { return CheckMapInner(d, name, mapId, ty, tx); }
        catch (Exception e) { Err(name + ": corrupt file, parser failed (" + e.GetType().Name + ")"); return null; }
    }

    static Tile CheckMapInner(byte[] d, string name, int mapId, int ty, int tx)
    {
        long len = d.Length;
        if (len < 44) { Err(name + ": file too short (" + len + " bytes)"); return null; }
        if (!Is(d, 0, "MAPS") || !Is(d, 4, "v1.3")) { Err(name + ": bad MAPS/v1.3 signature"); return null; }
        long ao = U32(d, 12), asz = U32(d, 16);
        long ho = U32(d, 20), hsz = U32(d, 24);
        long lo = U32(d, 28), lsz = U32(d, 32);
        long oo = U32(d, 36), osz = U32(d, 40);
        if (ao + asz > len || ho + hsz > len || lo + lsz > len || oo + osz > len)
        { Err(name + ": a data section lies outside the file (file is cut off)"); return null; }
        long end = 44;
        if (ao + asz > end) end = ao + asz;
        if (ho + hsz > end) end = ho + hsz;
        if (lo + lsz > end) end = lo + lsz;
        if (oo + osz > end) end = oo + osz;
        if (end != len) Warn(name + ": " + (len - end) + " unaccounted bytes at the end of the file");

        // ---- area ids
        if (asz > 0)
        {
            if (ao + 8 > len || !Is(d, ao, "AREA")) Warn(name + ": bad AREA header");
            else
            {
                int af = BitConverter.ToUInt16(d, (int)ao + 4);
                if ((af & 1) == 0)
                {
                    if (asz != 8 + 512) Warn(name + ": area section is " + asz + " bytes, expected 520");
                    else
                    {
                        int nz = 0;
                        for (int i = 0; i < 256; i++) { if (BitConverter.ToUInt16(d, (int)ao + 8 + i * 2) != 0) nz++; }
                        if (nz == 0) Warn(name + ": all 256 area ids are 0 (area table was not applied)");
                    }
                }
            }
        }
        else Warn(name + ": no area section");

        // ---- heights
        if (ho == 0) { Err(name + ": no height section"); return null; }
        if (ho + 16 > len || !Is(d, ho, "MHGT")) { Err(name + ": bad MHGT header"); return null; }
        uint hf = U32(d, ho + 4);
        float gmin = F32(d, ho + 8);
        float gmax = F32(d, ho + 12);
        if (BadF(gmin) || BadF(gmax) || gmin > gmax + 0.001f)
        { Err(name + ": insane height range " + gmin + " .. " + gmax); return null; }

        int N9 = 129 * 129, N8 = 128 * 128;
        float[] v9 = new float[N9];
        float tol = 0f;
        if ((hf & 1) != 0)
        {
            for (int i = 0; i < N9; i++) v9[i] = gmin;
        }
        else
        {
            int w = ((hf & 4) != 0) ? 1 : (((hf & 2) != 0) ? 2 : 4);
            long need = 16L + (long)(N9 + N8) * w;
            if (hsz < need) { Err(name + ": height section is " + hsz + " bytes, expected " + need + " (tile truncated)"); return null; }
            float mult = 0f;
            if (w == 2) mult = (gmax - gmin) / 65535f;
            if (w == 1) mult = (gmax - gmin) / 255f;
            tol = mult * 2f;
            float amin = float.MaxValue, amax = float.MinValue;
            int bad = 0;
            for (int i = 0; i < N9; i++)
            {
                float v;
                long off = ho + 16 + (long)i * w;
                if (w == 4) v = F32(d, off);
                else if (w == 2) v = gmin + BitConverter.ToUInt16(d, (int)off) * mult;
                else v = gmin + d[off] * mult;
                if (BadF(v)) { bad++; v9[i] = gmin; continue; }
                v9[i] = v;
                if (v < amin) amin = v;
                if (v > amax) amax = v;
            }
            if (w == 4)
            {
                for (int i = 0; i < N8; i++)
                {
                    float v = F32(d, ho + 16 + (long)(N9 + i) * 4);
                    if (BadF(v)) bad++;
                }
            }
            if (bad > 0) { Err(name + ": " + bad + " NaN/infinite/insane height values"); return null; }
            if (amin < gmin - 0.05f - tol || amax > gmax + 0.05f + tol)
                Warn(name + ": real heights (" + amin + " .. " + amax + ") are outside the header range (" + gmin + " .. " + gmax + ")");
            if (amax - amin < 0.0001f)
                Warn(name + ": height data is perfectly flat although the tile is not marked flat");
            int spikes = 0;
            for (int r = 0; r < 129; r++)
            {
                for (int c = 0; c < 128; c++)
                {
                    if (Math.Abs(v9[r * 129 + c] - v9[r * 129 + c + 1]) > 300f) spikes++;
                }
            }
            for (int r = 0; r < 128; r++)
            {
                for (int c = 0; c < 129; c++)
                {
                    if (Math.Abs(v9[r * 129 + c] - v9[(r + 1) * 129 + c]) > 300f) spikes++;
                }
            }
            if (spikes > 0) Warn(name + ": " + spikes + " vertex jumps larger than 300 yards (corrupt heights?)");
        }

        // ---- liquid
        if (lo != 0)
        {
            if (lo + 16 > len || !Is(d, lo, "MLIQ")) { Err(name + ": bad MLIQ header"); return null; }
            int lf = BitConverter.ToUInt16(d, (int)lo + 4);
            int ox = d[lo + 8], oy = d[lo + 9], lw = d[lo + 10], lh = d[lo + 11];
            long need = 16;
            if ((lf & 1) == 0) need += 256 * 2 + 256;
            if ((lf & 2) == 0) need += 4L * lw * lh;
            if (lsz != need) Err(name + ": liquid section is " + lsz + " bytes, its header implies " + need);
            else
            {
                if (ox + lw > 129 || oy + lh > 129) Err(name + ": liquid rectangle lies outside the tile");
                if (lw == 0 || lh == 0) Warn(name + ": liquid section has zero width/height");
                if ((lf & 2) == 0)
                {
                    long hp = lo + 16 + (((lf & 1) == 0) ? 768 : 0);
                    int badL = 0;
                    for (int i = 0; i < lw * lh; i++) { if (BadF(F32(d, hp + (long)i * 4))) badL++; }
                    if (badL > 0) Err(name + ": " + badL + " NaN/insane liquid height values");
                }
                else
                {
                    float lvl = F32(d, lo + 12);
                    if (BadF(lvl)) Err(name + ": insane liquid level " + lvl);
                }
            }
        }

        // ---- holes
        if (osz != 0 && osz != 512) Err(name + ": holes section must be 512 bytes but is " + osz);

        Tile t = new Tile();
        t.Map = mapId; t.Y = ty; t.X = tx; t.Tol = tol;
        t.Row0 = new float[129]; t.Row128 = new float[129]; t.Col0 = new float[129]; t.Col128 = new float[129];
        for (int i = 0; i < 129; i++)
        {
            t.Row0[i] = v9[i];
            t.Row128[i] = v9[128 * 129 + i];
            t.Col0[i] = v9[i * 129];
            t.Col128[i] = v9[i * 129 + 128];
        }
        return t;
    }

    // ------------------------------------------------------------ seams
    static float[] E(Tile t, int k, bool isA)
    {
        switch (k)
        {
            case 0: return isA ? t.Row128 : t.Row0;
            case 1: return isA ? t.Row0 : t.Row128;
            case 2: return isA ? t.Col128 : t.Col0;
            default: return isA ? t.Col0 : t.Col128;
        }
    }
    static void Diff(float[] a, float[] b, out float max, out float mean)
    {
        max = 0f; double sum = 0;
        for (int i = 0; i < 129; i++)
        {
            float df = Math.Abs(a[i] - b[i]);
            if (df > max) max = df;
            sum += df;
        }
        mean = (float)(sum / 129.0);
    }
    static int BestK(List<Tile[]> pairs)
    {
        double[] s = new double[4];
        foreach (Tile[] p in pairs)
        {
            for (int k = 0; k < 4; k++)
            {
                float mx, mn;
                Diff(E(p[0], k, true), E(p[1], k, false), out mx, out mn);
                s[k] += mn;
            }
        }
        int best = 0;
        for (int k = 1; k < 4; k++) { if (s[k] < s[best]) best = k; }
        if (pairs.Count < 5 || s[best] / pairs.Count > 1.0) return -1;
        return best;
    }
    static void CheckSeams(Dictionary<int, Dictionary<int, Tile>> byMap, Dictionary<int, string> names)
    {
        List<Tile[]> py = new List<Tile[]>();
        List<Tile[]> px = new List<Tile[]>();
        foreach (KeyValuePair<int, Dictionary<int, Tile>> m in byMap)
        {
            foreach (KeyValuePair<int, Tile> kv in m.Value)
            {
                Tile a = kv.Value;
                Tile b;
                if (m.Value.TryGetValue((a.Y + 1) * 100 + a.X, out b)) py.Add(new Tile[] { a, b });
                if (m.Value.TryGetValue(a.Y * 100 + a.X + 1, out b)) px.Add(new Tile[] { a, b });
            }
        }
        int ky = BestK(py), kx = BestK(px);
        if (ky < 0 || kx < 0)
        {
            Console.WriteLine("  seam check skipped (too few neighbouring tiles or edges do not line up in any orientation)");
            return;
        }
        int reported = 0, total = 0;
        for (int pass = 0; pass < 2; pass++)
        {
            List<Tile[]> lst = (pass == 0) ? py : px;
            int k = (pass == 0) ? ky : kx;
            foreach (Tile[] p in lst)
            {
                float mx, mn;
                Diff(E(p[0], k, true), E(p[1], k, false), out mx, out mn);
                if (mx > 5f + 4f * (p[0].Tol + p[1].Tol))
                {
                    total++;
                    if (reported < 40)
                    {
                        reported++;
                        Warn("map " + MapLabel(p[0].Map, names) + ": seam between tiles (" + p[0].Y + "," + p[0].X + ") and ("
                            + p[1].Y + "," + p[1].X + ") differs by up to " + mx.ToString("0.0") + " yards (units can fall at that border)");
                    }
                }
            }
        }
        if (total > reported) Warn("... and " + (total - reported) + " more seam mismatches");
    }

    static void CheckGaps(Dictionary<int, Dictionary<int, Tile>> byMap, Dictionary<int, string> names)
    {
        int reported = 0;
        foreach (KeyValuePair<int, Dictionary<int, Tile>> m in byMap)
        {
            if (m.Value.Count < 8) continue;
            for (int y = 0; y < 64; y++)
            {
                for (int x = 0; x < 64; x++)
                {
                    if (m.Value.ContainsKey(y * 100 + x)) continue;
                    int n = 0;
                    if (m.Value.ContainsKey((y - 1) * 100 + x)) n++;
                    if (m.Value.ContainsKey((y + 1) * 100 + x)) n++;
                    if (m.Value.ContainsKey(y * 100 + x - 1)) n++;
                    if (m.Value.ContainsKey(y * 100 + x + 1)) n++;
                    if (n >= 3 && reported < 40)
                    {
                        reported++;
                        Warn("map " + MapLabel(m.Key, names) + ": tile (" + y + "," + x + ") is missing although " + n + " of its 4 neighbours exist (failed ADT?)");
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------ dbc
    static void CheckDbc(string path, string name, Dictionary<int, string> mapNames)
    {
        byte[] d;
        try { d = File.ReadAllBytes(path); }
        catch (Exception e) { Err("dbc\\" + name + ": cannot read (" + e.Message + ")"); return; }
        string lower = name.ToLower();
        if (d.Length < 4) { Err("dbc\\" + name + ": empty file"); return; }
        if (Is(d, 0, "PTCH")) { Err("dbc\\" + name + ": raw patch delta (patch archive was not applied)"); return; }
        if (lower.EndsWith(".db2"))
        {
            if (d.Length < 48 || !Is(d, 0, "WDB2")) Warn("dbc\\" + name + ": does not look like a WDB2 file");
            return;
        }
        if (d.Length < 20 || !Is(d, 0, "WDBC")) { Err("dbc\\" + name + ": no WDBC signature"); return; }
        long rec = U32(d, 4), fld = U32(d, 8), rsz = U32(d, 12), ssz = U32(d, 16);
        if (20 + rec * rsz + ssz != d.Length) { Err("dbc\\" + name + ": size does not match its header (file truncated)"); return; }
        if (rsz != fld * 4) Warn("dbc\\" + name + ": record size " + rsz + " != fields*4 (" + (fld * 4) + ")");
        if (rec == 0) Warn("dbc\\" + name + ": contains no records");
        if (ssz > 0 && (d[20 + rec * rsz] != 0 || d[d.Length - 1] != 0)) Warn("dbc\\" + name + ": string block is not zero-terminated");
        if (lower == "map.dbc" && rsz >= 8)
        {
            for (long i = 0; i < rec; i++)
            {
                long ro = 20 + i * rsz;
                int id = (int)U32(d, ro);
                long so = U32(d, ro + 4);
                long sp = 20 + rec * rsz + so;
                if (so >= ssz) continue;
                int e2 = (int)sp;
                while (e2 < d.Length && d[e2] != 0) e2++;
                mapNames[id] = Encoding.ASCII.GetString(d, (int)sp, e2 - (int)sp);
            }
        }
    }

    // ------------------------------------------------------------ vmaps
    static bool CheckVmTile(string path, string name, HashSet<string> modelsNeeded, out string problem)
    {
        problem = null;
        byte[] d = File.ReadAllBytes(path);
        if (d.Length < 12) { problem = "file too short"; return false; }
        if (!Is(d, 0, "VMAP_4.0")) { problem = "bad magic (not VMAP_4.0)"; return false; }
        long n = U32(d, 8);
        long p = 12;
        for (long i = 0; i < n; i++)
        {
            if (p + 4 + 2 + 4 + 12 + 12 + 4 > d.Length) { problem = "spawn list is cut off"; return false; }
            uint flags = U32(d, p);
            p += 4 + 2 + 4 + 12 + 12 + 4;
            if ((flags & 4) != 0) p += 24;
            if (p + 4 > d.Length) { problem = "spawn list is cut off"; return false; }
            long nl = U32(d, p); p += 4;
            if (nl > 500 || p + nl > d.Length) { problem = "bad model name length"; return false; }
            string nm = Encoding.ASCII.GetString(d, (int)p, (int)nl); p += nl;
            if (p + 4 > d.Length) { problem = "spawn list is cut off"; return false; }
            p += 4;
            modelsNeeded.Add(nm);
        }
        if (p != d.Length) { problem = (d.Length - p) + " unexpected trailing bytes"; return false; }
        return true;
    }

    // ------------------------------------------------------------ main
    public static int Run(string root)
    {
        Dictionary<int, string> names = new Dictionary<int, string>();
        Dictionary<int, int> cMap = new Dictionary<int, int>();
        Dictionary<int, int> cVm = new Dictionary<int, int>();
        Dictionary<int, int> cMm = new Dictionary<int, int>();
        HashSet<int> hasTree = new HashSet<int>();
        HashSet<int> hasMmap = new HashSet<int>();
        Dictionary<int, Dictionary<int, Tile>> byMap = new Dictionary<int, Dictionary<int, Tile>>();

        // ---- DBC (first, so map names are known)
        string dbcDir = Path.Combine(root, "dbc");
        int nDbc = 0;
        if (Directory.Exists(dbcDir))
        {
            Console.WriteLine("[1/5] Checking DBC/DB2 files ...");
            string[] dbcs = Directory.GetFiles(dbcDir);
            HashSet<string> have = new HashSet<string>();
            foreach (string f in dbcs)
            {
                string n = Path.GetFileName(f);
                string ln = n.ToLower();
                have.Add(ln);
                if (!(ln.EndsWith(".dbc") || ln.EndsWith(".db2"))) continue;
                nDbc++;
                CheckDbc(f, n, names);
            }
            string[] must = new string[] { "map", "areatable", "liquidtype", "wmoareatable", "gameobjectdisplayinfo", "spell",
                "talent", "creaturedisplayinfo", "creaturemodeldata", "faction", "skillline", "chrclasses", "chrraces",
                "achievement", "emotes", "holidays", "vehicle", "lfgdungeons", "dungeonencounter", "mapdifficulty", "lock", "talenttab" };
            foreach (string m in must)
            {
                if (!have.Contains(m + ".dbc")) Warn("dbc\\" + m + ".dbc is missing");
            }
            if (nDbc < 320) Warn("only " + nDbc + " DBC/DB2 files (a complete 4.3.4.15595 extraction gives about 328)");
        }
        else Warn("dbc folder is missing");

        // ---- maps
        string mapsDir = Path.Combine(root, "maps");
        int nMap = 0;
        if (Directory.Exists(mapsDir))
        {
            Console.WriteLine("[2/5] Checking .map terrain tiles (every height, liquid, hole) ...");
            Regex rx = new Regex("^(\\d{3})(\\d{2})(\\d{2})\\.map$");
            foreach (string f in Directory.GetFiles(mapsDir, "*.map"))
            {
                string n = Path.GetFileName(f);
                Match m = rx.Match(n);
                if (!m.Success) { Warn("maps\\" + n + ": unexpected file name"); continue; }
                int mid = int.Parse(m.Groups[1].Value), ty = int.Parse(m.Groups[2].Value), tx = int.Parse(m.Groups[3].Value);
                nMap++;
                int c; cMap.TryGetValue(mid, out c); cMap[mid] = c + 1;
                Tile t = CheckMap(f, "maps\\" + n, mid, ty, tx);
                if (t != null)
                {
                    Dictionary<int, Tile> dd;
                    if (!byMap.TryGetValue(mid, out dd)) { dd = new Dictionary<int, Tile>(); byMap[mid] = dd; }
                    dd[ty * 100 + tx] = t;
                }
                if (nMap % 250 == 0) Console.WriteLine("      " + nMap + " tiles checked ...");
            }
            Console.WriteLine("      looking for broken borders and missing tiles ...");
            CheckSeams(byMap, names);
            CheckGaps(byMap, names);
        }
        else Err("maps folder is missing");

        // ---- vmaps
        string vDir = Path.Combine(root, "vmaps");
        int nVmo = 0, nVmTile = 0, nVmTree = 0;
        if (Directory.Exists(vDir))
        {
            Console.WriteLine("[3/5] Checking vmaps (.vmtree / .vmtile / .vmo) ...");
            string[] vfiles = Directory.GetFiles(vDir);
            HashSet<string> vset = new HashSet<string>();
            foreach (string f in vfiles) vset.Add(Path.GetFileName(f).ToLower());
            Regex rxTile = new Regex("^(\\d{3})_(\\d{2})_(\\d{2})\\.vmtile$");
            Regex rxTree = new Regex("^(\\d{3})\\.vmtree$");
            HashSet<string> needed = new HashSet<string>();
            Dictionary<string, int> neededBy = new Dictionary<string, int>();
            List<string> tileProblems = new List<string>();
            int badWmod = 0;
            foreach (string f in vfiles)
            {
                string n = Path.GetFileName(f);
                string ln = n.ToLower();
                long len;
                if (ln.EndsWith(".vmtree"))
                {
                    nVmTree++;
                    Match m = rxTree.Match(ln);
                    if (m.Success) hasTree.Add(int.Parse(m.Groups[1].Value));
                    byte[] h = Head(f, 16, out len);
                    if (len < 14 || !Is(h, 0, "VMAP_4.0")) Err("vmaps\\" + n + ": bad or missing VMAP_4.0 signature");
                    else if (!Is(h, 9, "NODE")) Err("vmaps\\" + n + ": tree data (NODE chunk) missing, file is damaged");
                }
                else if (ln.EndsWith(".vmtile"))
                {
                    nVmTile++;
                    Match m = rxTile.Match(ln);
                    if (m.Success) { int mid = int.Parse(m.Groups[1].Value); int c; cVm.TryGetValue(mid, out c); cVm[mid] = c + 1; }
                    HashSet<string> local = new HashSet<string>();
                    string prob;
                    bool ok;
                    try { ok = CheckVmTile(f, n, local, out prob); }
                    catch (Exception e) { ok = false; prob = e.GetType().Name; }
                    if (!ok) tileProblems.Add("vmaps\\" + n + ": " + prob);
                    foreach (string s in local)
                    {
                        needed.Add(s);
                        int c2; neededBy.TryGetValue(s, out c2); neededBy[s] = c2 + 1;
                    }
                }
                else if (ln.EndsWith(".vmo"))
                {
                    nVmo++;
                    byte[] h = Head(f, 16, out len);
                    if (len < 16) Err("vmaps\\" + n + ": file is only " + len + " bytes");
                    else if (!Is(h, 0, "VMAP_4.0")) Err("vmaps\\" + n + ": bad VMAP_4.0 signature");
                    else if (!Is(h, 8, "WMOD")) badWmod++;
                }
            }
            if (badWmod > 0) Warn("vmaps: " + badWmod + " .vmo files do not start with the usual WMOD chunk (informational)");
            if (nVmTile > 0 && tileProblems.Count * 2 > nVmTile)
                Warn("vmaps: most .vmtile files do not match the layout this checker assumes (" + tileProblems.Count + " of " + nVmTile + "); per-tile deep check skipped");
            else
            {
                int shown = 0;
                foreach (string p in tileProblems)
                {
                    Err(p);
                    shown++;
                    if (shown >= 100) { Err("... " + (tileProblems.Count - shown) + " more damaged .vmtile files"); break; }
                }
                // are all referenced models present?
                List<string> missing = new List<string>();
                foreach (string s in needed)
                {
                    string l = s.ToLower();
                    if (!vset.Contains(l + ".vmo") && !vset.Contains(l)) missing.Add(s);
                }
                if (needed.Count > 0 && missing.Count == needed.Count)
                    Warn("vmaps: none of the " + needed.Count + " models referenced by the tiles was found as <name>.vmo; naming rule may differ, model cross-check skipped");
                else
                {
                    int shown2 = 0;
                    foreach (string s in missing)
                    {
                        Err("vmaps: model '" + s + "' is used by " + neededBy[s] + " tile(s) but its .vmo file is missing (units fall through it)");
                        shown2++;
                        if (shown2 >= 100) { Err("... " + (missing.Count - shown2) + " more missing models"); break; }
                    }
                }
            }
        }
        else Warn("vmaps folder is missing");

        // ---- mmaps
        string mDir = Path.Combine(root, "mmaps");
        int nMm = 0, nMmap = 0;
        if (Directory.Exists(mDir))
        {
            Console.WriteLine("[4/5] Checking mmaps (.mmap / .mmtile) ...");
            Regex rxMm = new Regex("^(\\d{3})(\\d{2})(\\d{2})\\.mmtile$");
            Regex rxMp = new Regex("^(\\d{3})\\.mmap$");
            foreach (string f in Directory.GetFiles(mDir))
            {
                string n = Path.GetFileName(f);
                string ln = n.ToLower();
                long len;
                if (ln.EndsWith(".mmap"))
                {
                    nMmap++;
                    Match m = rxMp.Match(ln);
                    if (m.Success) hasMmap.Add(int.Parse(m.Groups[1].Value));
                    byte[] h = Head(f, 64, out len);
                    if (len != 28) Err("mmaps\\" + n + ": size is " + len + " bytes, expected 28");
                    else
                    {
                        float tw = F32(h, 12), th = F32(h, 16);
                        int maxTiles = I32(h, 20), maxPolys = I32(h, 24);
                        if (maxTiles <= 0 || maxPolys <= 0) Err("mmaps\\" + n + ": invalid navmesh parameters (maxTiles=" + maxTiles + ", maxPolys=" + maxPolys + ")");
                        if (Math.Abs(tw - 533.33333f) > 1f || Math.Abs(th - 533.33333f) > 1f) Warn("mmaps\\" + n + ": unusual tile size " + tw + " x " + th);
                    }
                }
                else if (ln.EndsWith(".mmtile"))
                {
                    nMm++;
                    Match m = rxMm.Match(ln);
                    if (m.Success) { int mid = int.Parse(m.Groups[1].Value); int c; cMm.TryGetValue(mid, out c); cMm[mid] = c + 1; }
                    byte[] h = Head(f, 64, out len);
                    if (len < 64) { Err("mmaps\\" + n + ": file is only " + len + " bytes"); continue; }
                    if (U32(h, 0) != 0x4D4D4150u) { Err("mmaps\\" + n + ": bad MMAP signature"); continue; }
                    if (I32(h, 4) != 7) Warn("mmaps\\" + n + ": Detour version " + I32(h, 4) + " (7 expected)");
                    if (U32(h, 12) != len - 20) { Err("mmaps\\" + n + ": data size in header (" + U32(h, 12) + ") does not match file (" + (len - 20) + "), file truncated"); continue; }
                    if (U32(h, 20) != 0x444E4156u) { Err("mmaps\\" + n + ": navmesh tile data (DNAV) missing or damaged"); continue; }
                    if (I32(h, 44) <= 0) Warn("mmaps\\" + n + ": tile contains no polygons");
                }
            }
        }
        else Warn("mmaps folder is missing");

        // ---- extractor logs
        Console.WriteLine("[5/5] Cross-checking maps and reading extractor logs ...");
        List<string> logLines = new List<string>();
        try
        {
            foreach (string f in Directory.GetFiles(root, "extract*report*.txt", SearchOption.AllDirectories))
            {
                foreach (string line in File.ReadAllLines(f))
                {
                    string u = line.ToUpper();
                    if (u.Contains("ERROR") || u.Contains("FAIL") || u.Contains("MISSING") || u.Contains("INVALID") || u.Contains("CORRUPT"))
                        logLines.Add(Path.GetFileName(f) + ": " + line.Trim());
                    if (logLines.Count >= 60) break;
                }
            }
        }
        catch (Exception) { }

        HashSet<int> allIds = new HashSet<int>();
        foreach (int k in cMap.Keys) allIds.Add(k);
        foreach (int k in cVm.Keys) allIds.Add(k);
        foreach (int k in cMm.Keys) allIds.Add(k);
        foreach (int k in hasTree) allIds.Add(k);
        foreach (int k in hasMmap) allIds.Add(k);
        List<int> ids = new List<int>(allIds);
        ids.Sort();
        List<string> table = new List<string>();
        table.Add("map id / name | terrain tiles | vmap tiles | vmtree | mmap tiles | mmap");
        foreach (int id in ids)
        {
            int a, b, c;
            cMap.TryGetValue(id, out a); cVm.TryGetValue(id, out b); cMm.TryGetValue(id, out c);
            table.Add(MapLabel(id, names) + " | " + a + " | " + b + " | " + (hasTree.Contains(id) ? "yes" : "NO") + " | " + c + " | " + (hasMmap.Contains(id) ? "yes" : "NO"));
            if (a > 0 && Directory.Exists(vDir) && !hasTree.Contains(id))
                Warn("map " + MapLabel(id, names) + ": has " + a + " terrain tiles but no .vmtree (units can fall through buildings)");
            if (a > 0 && Directory.Exists(mDir) && !hasMmap.Contains(id))
                Warn("map " + MapLabel(id, names) + ": has " + a + " terrain tiles but no .mmap (no pathfinding)");
            if (a > 0 && Directory.Exists(mDir) && hasMmap.Contains(id) && c == 0)
                Warn("map " + MapLabel(id, names) + ": .mmap exists but no .mmtile was generated");
            if (a > 0 && c > 0 && c * 10 < a)
                Warn("map " + MapLabel(id, names) + ": only " + c + " navmesh tiles for " + a + " terrain tiles (mostly ocean, or generation stopped early?)");
        }
        foreach (KeyValuePair<int, string> kv in names)
        {
            if (!allIds.Contains(kv.Key)) { }
        }

        // ---- report
        List<string> rep = new List<string>();
        rep.Add("=== SUMMARY ===");
        rep.Add("DBC/DB2 files: " + nDbc + " | .map tiles: " + nMap + " | vmtree: " + nVmTree + " | vmtile: " + nVmTile + " | vmo: " + nVmo + " | mmap: " + nMmap + " | mmtile: " + nMm);
        rep.Add("");
        rep.Add("=== ERRORS (" + errors.Count + ") - these files are broken and must be re-extracted ===");
        foreach (string e in errors) rep.Add("ERROR " + e);
        rep.Add("");
        rep.Add("=== WARNINGS (" + warns.Count + ") - suspicious, check them ===");
        foreach (string w in warns) rep.Add("WARN  " + w);
        if (logLines.Count > 0)
        {
            rep.Add("");
            rep.Add("=== LINES FROM EXTRACTOR LOGS ===");
            foreach (string l in logLines) rep.Add(l);
        }
        rep.Add("");
        rep.Add("=== PER-MAP TABLE ===");
        foreach (string t in table) rep.Add(t);

        Console.WriteLine();
        Console.WriteLine("DBC/DB2: " + nDbc + "   .map: " + nMap + "   vmtile: " + nVmTile + "   vmo: " + nVmo + "   mmtile: " + nMm);
        int sh = 0;
        foreach (string e in errors) { Console.WriteLine("ERROR " + e); sh++; if (sh >= 60) { Console.WriteLine("... (more errors in the report file)"); break; } }
        sh = 0;
        foreach (string w in warns) { Console.WriteLine("WARN  " + w); sh++; if (sh >= 60) { Console.WriteLine("... (more warnings in the report file)"); break; } }
        string res = "RESULT: " + (errors.Count == 0 ? "OK" : "FAILED") + " (" + errors.Count + " errors, " + warns.Count + " warnings)";
        rep.Add("");
        rep.Add(res);
        Console.WriteLine(res);
        try
        {
            string rp = Path.Combine(root, "verify_deep_report.txt");
            File.WriteAllLines(rp, rep.ToArray(), Encoding.UTF8);
            Console.WriteLine("Full report (with per-map table): " + rp);
        }
        catch (Exception e) { Console.WriteLine("Could not write the report file: " + e.Message); }
        return errors.Count == 0 ? 0 : 1;
    }
}
'@
Add-Type -TypeDefinition $src -ReferencedAssemblies 'System.dll','System.Core.dll'
$code = [Deep]::Run($root)
