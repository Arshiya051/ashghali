@echo off
setlocal
title WoW 4.3.4 extraction verifier
set "VERIFY_ROOT=%~1"
if "%VERIFY_ROOT%"=="" set "VERIFY_ROOT=%CD%"
echo Folder: %VERIFY_ROOT%
echo.
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t=[IO.File]::ReadAllText('%~f0'); $m='###PS_'+'BEGIN###'; $i=$t.LastIndexOf($m); Invoke-Expression $t.Substring($i+$m.Length)"
echo.
pause
exit /b
###PS_BEGIN###
$root = $env:VERIFY_ROOT
Add-Type -TypeDefinition @'
using System;
using System.IO;
public static class Chk
{
    static bool Is(byte[] d, int o, string s)
    {
        for (int i = 0; i < s.Length; i++) if (d[o + i] != (byte)s[i]) return false;
        return true;
    }
    public static string Map(string path)
    {
        byte[] d = File.ReadAllBytes(path);
        long len = d.Length;
        if (len < 44) return "file too short";
        if (!Is(d, 0, "MAPS") || !Is(d, 4, "v1.3")) return "bad MAPS/v1.3 signature";
        long ao = BitConverter.ToUInt32(d, 12), asz = BitConverter.ToUInt32(d, 16);
        long ho = BitConverter.ToUInt32(d, 20), hsz = BitConverter.ToUInt32(d, 24);
        long lo = BitConverter.ToUInt32(d, 28), lsz = BitConverter.ToUInt32(d, 32);
        long oo = BitConverter.ToUInt32(d, 36), osz = BitConverter.ToUInt32(d, 40);
        if (ao + asz > len || ho + hsz > len || lo + lsz > len || oo + osz > len) return "a section lies outside the file";
        if (ho == 0) return "no height section";
        if (ho + 16 > len || !Is(d, (int)ho, "MHGT")) return "bad MHGT header";
        uint flags = BitConverter.ToUInt32(d, (int)ho + 4);
        float gmin = BitConverter.ToSingle(d, (int)ho + 8);
        float gmax = BitConverter.ToSingle(d, (int)ho + 12);
        if (float.IsNaN(gmin) || float.IsNaN(gmax) || float.IsInfinity(gmin) || float.IsInfinity(gmax)
            || gmin < -100000f || gmax > 100000f || gmin > gmax + 0.001f)
            return "insane height range " + gmin + " .. " + gmax;
        if ((flags & 1) == 0)
        {
            int cnt = 129 * 129 + 128 * 128;
            int w = ((flags & 4) != 0) ? 1 : (((flags & 2) != 0) ? 2 : 4);
            long need = 16L + (long)cnt * w;
            if (hsz < need) return "height section is " + hsz + " bytes, expected " + need;
            if (w == 4)
            {
                int bad = 0;
                for (int i = 0; i < cnt; i++)
                {
                    float v = BitConverter.ToSingle(d, (int)ho + 16 + i * 4);
                    if (float.IsNaN(v) || float.IsInfinity(v) || v < -100000f || v > 100000f) bad++;
                }
                if (bad > 0) return bad + " NaN/inf/insane float heights";
            }
        }
        if (lo != 0)
        {
            if (lo + 16 > len || !Is(d, (int)lo, "MLIQ")) return "bad MLIQ header";
            int lf = BitConverter.ToUInt16(d, (int)lo + 4);
            int ox = d[lo + 8], oy = d[lo + 9], lw = d[lo + 10], lh = d[lo + 11];
            long need = 16;
            if ((lf & 1) == 0) need += 256 * 2 + 256;
            if ((lf & 2) == 0) need += 4L * lw * lh;
            if (lsz != need) return "liquid section is " + lsz + " bytes, header implies " + need;
            if (ox + lw > 129 || oy + lh > 129) return "liquid rectangle outside the tile";
        }
        if (osz != 0 && osz != 512) return "holes section must be 512 bytes, is " + osz;
        return null;
    }
    public static string Dbc(string path)
    {
        byte[] d = File.ReadAllBytes(path);
        if (d.Length < 4) return "empty file";
        if (Is(d, 0, "PTCH")) return "raw patch delta (patch archive was not applied)";
        if (d.Length < 20 || !Is(d, 0, "WDBC")) return "no WDBC signature";
        long rec = BitConverter.ToUInt32(d, 4), rsz = BitConverter.ToUInt32(d, 12), ssz = BitConverter.ToUInt32(d, 16);
        if (20 + rec * rsz + ssz != d.Length) return "size does not match header (truncated)";
        return null;
    }
}
'@

$errors = New-Object System.Collections.ArrayList
$warns  = New-Object System.Collections.ArrayList
$tiles  = @{}

# ---------- maps ----------
$mapsDir = Join-Path $root 'maps'
$nMap = 0
if (Test-Path $mapsDir) {
    foreach ($f in Get-ChildItem $mapsDir -Filter *.map) {
        if ($f.Name -notmatch '^(\d{3})(\d{2})(\d{2})\.map$') { continue }
        $mid = [int]$Matches[1]
        if (-not $tiles.ContainsKey($mid)) { $tiles[$mid] = New-Object System.Collections.ArrayList }
        [void]$tiles[$mid].Add(@([int]$Matches[2], [int]$Matches[3]))
        $nMap++
        $r = [Chk]::Map($f.FullName)
        if ($r) { [void]$errors.Add("maps\" + $f.Name + ": " + $r) }
        if (($nMap % 200) -eq 0) { Write-Host ("  checked {0} map tiles..." -f $nMap) }
    }
} else { [void]$errors.Add('maps folder is missing') }

# ---------- dbc ----------
$dbcDir = Join-Path $root 'dbc'
$nDbc = 0
if (Test-Path $dbcDir) {
    foreach ($f in Get-ChildItem $dbcDir -Filter *.dbc) {
        $nDbc++
        $r = [Chk]::Dbc($f.FullName)
        if ($r) { [void]$errors.Add("dbc\" + $f.Name + ": " + $r) }
    }
    if ($nDbc -lt 320) { [void]$warns.Add("only $nDbc .dbc files (a complete 4.3.4.15595 client gives about 328)") }
} else { [void]$warns.Add('dbc folder is missing') }

# ---------- vmaps ----------
$vDir = Join-Path $root 'vmaps'
if (Test-Path $vDir) {
    $vNames = @{}
    foreach ($f in Get-ChildItem $vDir) { $vNames[$f.Name.ToLower()] = $true }
    foreach ($mid in ($tiles.Keys | Sort-Object)) {
        $tree = ('{0:D3}.vmtree' -f $mid)
        if (-not $vNames.ContainsKey($tree)) {
            [void]$warns.Add("map ${mid}: has terrain tiles but no $tree in vmaps (units can fall through buildings)")
        }
    }
    $nTrees = @($vNames.Keys | Where-Object { $_ -like '*.vmtree' }).Count
    Write-Host "vmaps: $nTrees maps have a .vmtree"
} else { [void]$warns.Add('vmaps folder is missing') }

# ---------- mmaps ----------
$mDir = Join-Path $root 'mmaps'
if (Test-Path $mDir) {
    $mNames = @{}
    foreach ($f in Get-ChildItem $mDir) { $mNames[$f.Name.ToLower()] = $true }
    foreach ($mid in ($tiles.Keys | Sort-Object)) {
        $mm = ('{0:D3}.mmap' -f $mid)
        if (-not $mNames.ContainsKey($mm)) {
            [void]$warns.Add("map ${mid}: has terrain tiles but no $mm in mmaps (no pathfinding there)")
        }
    }
    $nTiles = @($mNames.Keys | Where-Object { $_ -like '*.mmtile' }).Count
    $nMm    = @($mNames.Keys | Where-Object { $_ -like '*.mmap' }).Count
    Write-Host "mmaps: $nMm maps with .mmap, $nTiles .mmtile files"
} else { [void]$warns.Add('mmaps folder is missing') }

# ---------- report ----------
Write-Host ''
Write-Host ("maps : {0} tiles in {1} maps checked" -f $nMap, $tiles.Count)
Write-Host ("dbc  : {0} files checked" -f $nDbc)
$lines = New-Object System.Collections.ArrayList
foreach ($w in $warns)  { [void]$lines.Add("WARN  $w") }
foreach ($e in $errors) { [void]$lines.Add("ERROR $e") }
foreach ($l in $lines) { Write-Host $l }
if ($errors.Count -eq 0) { $res = 'RESULT: OK' } else { $res = 'RESULT: FAILED' }
$res = "$res ($($errors.Count) errors, $($warns.Count) warnings)"
Write-Host $res
$rep = Join-Path $root 'verify_report.txt'
try { ($lines + $res) | Set-Content -Path $rep -Encoding UTF8; Write-Host "Report saved: $rep" } catch {}
