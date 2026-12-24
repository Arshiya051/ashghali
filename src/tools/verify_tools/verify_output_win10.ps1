param([string]$Root)
$ErrorActionPreference='Stop'
$script:Errors=New-Object 'System.Collections.Generic.List[string]'
$script:Warnings=New-Object 'System.Collections.Generic.List[string]'
function Err([string]$s){$script:Errors.Add($s)}
function Warn([string]$s){$script:Warnings.Add($s)}
function U16($b,[int]$o){[BitConverter]::ToUInt16($b,$o)}
function U32($b,[int]$o){[BitConverter]::ToUInt32($b,$o)}
function I32($b,[int]$o){[BitConverter]::ToInt32($b,$o)}
function F32($b,[int]$o){[BitConverter]::ToSingle($b,$o)}
function Sig($b,[int]$o,[string]$s){[Text.Encoding]::ASCII.GetString($b,$o,$s.Length) -ceq $s}
function CheckMap([string]$p){
 try{$b=[IO.File]::ReadAllBytes($p);$n=$b.Length
 if($n -lt 44){Err "$p : MAP header too short";return}
 if(!(Sig $b 0 'MAPS') -or !(Sig $b 4 'v1.3')){Err "$p : bad MAPS signature/version";return}
 $sec=@();for($i=0;$i -lt 4;$i++){$o=8+$i*8;$off=[long](U32 $b $o);$sz=[long](U32 $b ($o+4));if($off+$sz -gt $n){Err "$p : section outside file";return};$sec+=,@($off,$sz)}
 $ho=$sec[1][0];$hs=$sec[1][1];if(!$ho -or $hs -lt 16 -or !(Sig $b $ho 'MHGT')){Err "$p : missing/bad MHGT";return}
 $fl=U32 $b ($ho+4);$mn=F32 $b ($ho+8);$mx=F32 $b ($ho+12)
 if([float]::IsNaN($mn) -or [float]::IsInfinity($mn) -or [float]::IsNaN($mx) -or [float]::IsInfinity($mx) -or $mn -lt -100000 -or $mx -gt 100000 -or $mn -gt ($mx+0.001)){Err "$p : invalid height range";return}
 if(!($fl -band 1)){$cnt=129*129+128*128;$w=4;if($fl -band 4){$w=1}elseif($fl -band 2){$w=2};$need=16+$cnt*$w;if($hs -lt $need){Err "$p : truncated height values";return};if($w -eq 4){for($j=0;$j -lt $cnt;$j++){$v=F32 $b ($ho+16+4*$j);if([float]::IsNaN($v) -or [float]::IsInfinity($v) -or [Math]::Abs($v) -gt 100000){Err "$p : invalid height sample";return}}}}
 $lo=$sec[2][0];$ls=$sec[2][1];if($lo){if($ls -lt 16 -or !(Sig $b $lo 'MLIQ')){Err "$p : bad MLIQ";return};$lf=U16 $b ($lo+4);$x=$b[$lo+8];$y=$b[$lo+9];$w=$b[$lo+10];$h=$b[$lo+11];$lv=F32 $b ($lo+12);if($x+$w -gt 129 -or $y+$h -gt 129){Err "$p : liquid rectangle out of range";return};if(($lf -band 2) -and ([float]::IsNaN($lv) -or [float]::IsInfinity($lv))){Err "$p : invalid liquid level";return};$need=16;if(!($lf -band 1)){$need+=768};if(!($lf -band 2)){$need+=4*$w*$h};if($ls -ne $need){Err "$p : liquid section size mismatch";return}}
 if($sec[3][1] -and $sec[3][1] -ne 512){Err "$p : holes section must be 512 bytes"}
 }catch{Err "$p : $($_.Exception.Message)"}
}
function CheckDbc([string]$p){try{$b=[IO.File]::ReadAllBytes($p);if($b.Length -lt 20){Err "$p : truncated DBC";return};if(Sig $b 0 'PTCH'){Err "$p : raw PTCH patch delta";return};if(!(Sig $b 0 'WDBC')){Err "$p : missing WDBC";return};$r=U32 $b 4;$rs=U32 $b 12;$ss=U32 $b 16;if((20L+[long]$r*$rs+$ss) -ne $b.Length){Err "$p : WDBC size mismatch"}}catch{Err "$p : $($_.Exception.Message)"}}
function CheckMmap([string]$p){try{$b=[IO.File]::ReadAllBytes($p);if($b.Length -ne 28){Err "$p : .mmap must be 28 bytes";return};for($i=0;$i -lt 5;$i++){$v=F32 $b ($i*4);if([float]::IsNaN($v) -or [float]::IsInfinity($v)){Err "$p : non-finite navmesh parameters";return}};if((F32 $b 12) -le 0 -or (F32 $b 16) -le 0 -or (I32 $b 20) -le 0 -or (I32 $b 24) -le 0){Err "$p : invalid navmesh parameters"}}catch{Err "$p : $($_.Exception.Message)"}}
function CheckMmtile([string]$p){try{$b=[IO.File]::ReadAllBytes($p);if($b.Length -lt 120){Err "$p : truncated MMAP tile";return};if((U32 $b 0) -ne 0x4D4D4150 -or (U32 $b 4) -ne 7 -or (U32 $b 8) -ne 5){Err "$p : bad MMAP signature/version";return};if((U32 $b 12) -ne ($b.Length-20)){Err "$p : payload length mismatch";return};if((U32 $b 20) -ne 0x444E4156 -or (U32 $b 24) -ne 7){Err "$p : bad Detour header";return};if((U32 $b 44) -eq 0 -or (U32 $b 48) -eq 0){Err "$p : empty Detour tile"}}catch{Err "$p : $($_.Exception.Message)"}}
function CheckVmtile([string]$p,[string]$dir){
 try{$b=[IO.File]::ReadAllBytes($p);if($b.Length -lt 12 -or !(Sig $b 0 'VMAP_4.1')){Err "$p : invalid VMAP header";return};$cnt=U32 $b 8;if($cnt -eq 0 -or $cnt -gt 1000000){Err "$p : invalid spawn count";return};$o=12
 for($i=0;$i -lt $cnt;$i++){if($o+42 -gt $b.Length){Err "$p : truncated spawn $i";return};$fl=U32 $b $o;$o+=10;for($j=0;$j -lt 7;$j++){$v=F32 $b ($o+4*$j);if([float]::IsNaN($v) -or [float]::IsInfinity($v)){Err "$p : invalid transform";return}};$o+=28;if($fl -band 4){if($o+24 -gt $b.Length){Err "$p : truncated model bounds";return};$o+=24};if($o+4 -gt $b.Length){Err "$p : missing model name length";return};$nl=U32 $b $o;$o+=4;if($nl -eq 0 -or $nl -gt 500 -or $o+$nl+4 -gt $b.Length){Err "$p : invalid model name length";return};$name=[Text.Encoding]::UTF8.GetString($b,$o,$nl);$o+=$nl+4;$rel=$name.Replace('\','/');if($rel.StartsWith('/') -or $rel -match '(^|/)\.\.(/|$)'){Err "$p : unsafe model path";return};$mp=Join-Path $dir (($rel.Replace('/',[IO.Path]::DirectorySeparatorChar))+'.vmo');if(!(Test-Path -LiteralPath $mp -PathType Leaf)){Err "$p : missing model $name.vmo"}}
 if($o -ne $b.Length){Err "$p : trailing bytes after spawn records"}
 }catch{Err "$p : $($_.Exception.Message)"}
}
if(!$Root){$Root=Read-Host 'Enter Data folder path (contains maps, vmaps, mmaps, dbc)'}
try{$Root=(Resolve-Path -LiteralPath $Root).Path}catch{Write-Host "Folder not found: $Root" -ForegroundColor Red;Read-Host 'Press Enter';exit 2}
Write-Host '';Write-Host 'Ashghali MAP / DBC / VMAP / MMAP verifier' -ForegroundColor Cyan
$maps=Join-Path $Root 'maps';$dbc=Join-Path $Root 'dbc';$vmaps=Join-Path $Root 'vmaps';$mmaps=Join-Path $Root 'mmaps';$terrain=@{};$mapFiles=0;$dbcCount=0
if(Test-Path $maps -PathType Container){Get-ChildItem $maps -File | Sort-Object Name | ForEach-Object {if($_.Name -match '^(\d{3})(\d{2})(\d{2})\.map$'){$id=[int]$Matches[1];if(!$terrain.ContainsKey($id)){$terrain[$id]=0};$terrain[$id]++;$mapFiles++;CheckMap $_.FullName}}}else{Err 'maps/ folder missing'}
if(Test-Path $dbc -PathType Container){Get-ChildItem $dbc -File -Filter *.dbc | ForEach-Object {$dbcCount++;CheckDbc $_.FullName};if($dbcCount -lt 320){Warn "Only $dbcCount DBC files; expected about 328 for client 4.3.4.15595"}}else{Warn 'dbc/ folder missing'}
$trees=@{}
if(Test-Path $vmaps -PathType Container){$vf=Get-ChildItem $vmaps -File;foreach($f in $vf){if($f.Name -match '^(\d{3})\.vmtree$'){$id=[int]$Matches[1];$trees[$id]=$true;$b=[IO.File]::ReadAllBytes($f.FullName);if($b.Length -lt 8 -or !(Sig $b 0 'VMAP_4.1')){Err "$($f.FullName) : invalid tree signature"}}elseif($f.Name -match '\.vmtile$'){if($f.Name -notmatch '^(\d{3})_(\d{2})_(\d{2})\.vmtile$'){Err "$($f.FullName) : invalid tile filename"}else{CheckVmtile $f.FullName $vmaps}}};foreach($id in $terrain.Keys){if(!$trees.ContainsKey($id)){Warn "Map $id terrain exists but map-level vmtree missing"}}}else{Warn 'vmaps/ folder missing'}
$mmapHeaders=@{};$tileCount=0
if(Test-Path $mmaps -PathType Container){Get-ChildItem $mmaps -File | Sort-Object Name | ForEach-Object {$f=$_;if($f.Name -match '^(\d{3})\.mmap$'){$id=[int]$Matches[1];$mmapHeaders[$id]=$true;CheckMmap $f.FullName}elseif($f.Name -match '\.mmtile$'){if($f.Name -notmatch '^(\d{3})(\d{2})(\d{2})\.mmtile$'){Err "$($f.FullName) : invalid tile filename"}else{$id=[int]$Matches[1];$tileCount++;CheckMmtile $f.FullName;if(!$mmapHeaders.ContainsKey($id)){Warn "$($f.Name) : corresponding .mmap missing"}}}};foreach($id in $terrain.Keys){if(!$mmapHeaders.ContainsKey($id)){Warn "Map $id terrain exists but .mmap missing"}};if(!$mmapHeaders.Count -and $terrain.Count){Err 'No .mmap headers although terrain maps exist'};if($mmapHeaders.Count -and !$tileCount){Warn 'MMAP headers exist but no .mmtile tiles generated'}}else{Err 'mmaps/ folder missing; run mmaps_generator'}
Write-Host '';Write-Host "MAPS : $mapFiles tiles in $($terrain.Count) maps";Write-Host "DBC  : $dbcCount files";Write-Host "VMAP : $($trees.Count) map trees";Write-Host "MMAP : $($mmapHeaders.Count) headers, $tileCount tiles"
foreach($w in $Warnings){Write-Host "WARN  $w" -ForegroundColor Yellow};foreach($e in $Errors){Write-Host "ERROR $e" -ForegroundColor Red}
if($Errors.Count){Write-Host '';Write-Host "RESULT: FAILED ($($Errors.Count) errors, $($Warnings.Count) warnings)" -ForegroundColor Red;$code=1}else{Write-Host '';Write-Host "RESULT: OK (0 errors, $($Warnings.Count) warnings)" -ForegroundColor Green;$code=0}
Write-Host '';[void](Read-Host 'Press Enter to close');exit $code
