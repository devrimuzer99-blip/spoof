param([switch]$Elevated,[switch]$Yap,[switch]$Sadece,[switch]$Geri,[switch]$Durum)
$ErrorActionPreference = 'Continue'
$kok = $PSScriptRoot
$yedekKlasor = Join-Path $kok 'yedek'
$sonYedek = Join-Path $yedekKlasor 'son_yedek.json'
$ilkYedek = Join-Path $yedekKlasor 'ilk_yedek.json'
$log = Join-Path $kok 'spoof_log.txt'
New-Item -ItemType Directory -Force -Path $yedekKlasor -ErrorAction SilentlyContinue | Out-Null
if (-not (Test-Path -LiteralPath $yedekKlasor)) {
  $yedekKlasor = Join-Path $env:TEMP 'RobRun_HWID_yedek'
  $sonYedek    = Join-Path $yedekKlasor 'son_yedek.json'
  $ilkYedek    = Join-Path $yedekKlasor 'ilk_yedek.json'
  $log         = Join-Path $env:TEMP 'robrun_hwid_log.txt'
  New-Item -ItemType Directory -Force -Path $yedekKlasor | Out-Null
  Write-Host '[i] Klasor salt okunur - yedekler TEMP altina yazilacak.' -ForegroundColor Yellow
}

function Say($t,$c='Gray'){ Write-Host $t -ForegroundColor $c }
function Log($t){ ('[' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '] ' + $t) | Out-File $log -Append -Encoding UTF8 }
function RH([int]$n){ $s=''; for($i=0;$i -lt $n;$i++){ $s += '0123456789ABCDEF'[(Get-Random -Maximum 16)] }; return $s }
function Num([int]$n){ $s=''; for($i=0;$i -lt $n;$i++){ $s += '0123456789'[(Get-Random -Maximum 10)] }; return $s }

function Duz($o){ $s = ($o | Out-String); $p = $s.Split([char]10); $r = @(); foreach($x in $p){ $y = $x.Trim(); if($y){ $r += $y } }; return ($r -join ' ') }

function TestNet {
  $a = Test-NetConnection 8.8.8.8 -Port 443 -InformationLevel Quiet -ErrorAction SilentlyContinue
  if (-not $a) { $a = Test-Connection 8.8.8.8 -Count 1 -Quiet -ErrorAction SilentlyContinue }
  $b = $false
  try { $b = ((Resolve-DnsName www.google.com -ErrorAction Stop) | Measure-Object).Count -gt 0 } catch { }
  return ($a -and $b)
}

function FindTool($name,$extra){
  $aday = @((Join-Path $kok 'tools'), $kok, (Get-Location).Path, [Environment]::GetFolderPath('Desktop'), (Join-Path $env:USERPROFILE 'Downloads'), $extra)
  foreach($r in $aday){
    if (-not $r) { continue }
    if (-not (Test-Path -LiteralPath $r)) { continue }
    $f = Get-ChildItem -LiteralPath $r -Recurse -File -Filter $name -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($f) { return $f.FullName }
  }
  return $null
}

$ami = FindTool 'AMIDEWIN*.EXE' ''
$vid = FindTool 'Volumeid*.exe' ''

function VolSer {
  $o = (& cmd /c 'vol C:' 2>&1 | Out-String)
  $m = [regex]::Match($o,'([0-9A-Fa-f]{4}-[0-9A-Fa-f]{4})')
  if ($m.Success) { return $m.Groups[1].Value }
  return ''
}

function GetIds {
  $d = [ordered]@{}
  $d['uuid'] = [string](Get-CimInstance Win32_ComputerSystemProduct -ErrorAction SilentlyContinue).UUID
  $d['board'] = [string](Get-CimInstance Win32_BaseBoard -ErrorAction SilentlyContinue).SerialNumber
  $d['bios'] = [string](Get-CimInstance Win32_BIOS -ErrorAction SilentlyContinue).SerialNumber
  $se = @((Get-CimInstance Win32_SystemEnclosure -ErrorAction SilentlyContinue).SerialNumber)
 $d['chassis'] = [string](@($se | Where-Object { $_ }) | Select-Object -First 1)
  $d['machine_guid'] = [string](Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Cryptography' -ErrorAction SilentlyContinue).MachineGuid
  $d['hw_profile'] = [string](Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\IDConfigDB\Hardware Profiles\0001' -ErrorAction SilentlyContinue).HwProfileGuid
  $d['sqm_id'] = [string](Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\SQMClient' -ErrorAction SilentlyContinue).MachineId
  $d['volume'] = VolSer
  $nic = Get-NetAdapter -Physical -ErrorAction SilentlyContinue | Where-Object { $_.Status -eq 'Up' } | Select-Object -First 1
  if ($nic) { $d['mac'] = [string]$nic.MacAddress; $d['adapter'] = [string]$nic.Name } else { $d['mac'] = ''; $d['adapter'] = '' }
  return $d
}

function SaveBackup($d){
  $z = [ordered]@{ tarih = (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'); ids = $d }
  $j = $z | ConvertTo-Json -Depth 6
  if (-not (Test-Path -LiteralPath $ilkYedek)) { $j | Out-File -LiteralPath $ilkYedek -Encoding UTF8 }
  $j | Out-File -LiteralPath $sonYedek -Encoding UTF8
  $j | Out-File -LiteralPath (Join-Path $yedekKlasor ('yedek_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.json')) -Encoding UTF8
  Log ('Yedek alindi: ' + $sonYedek)
}

function Gecerli($s){
  if (-not $s) { return $false }
  $t = ([string]$s).Trim()
  $k = $t.Replace('-','').Replace(' ','')
  if ($k.Length -lt 3) { return $false }
  return $true
}

function SetSmbios($d){
  if (-not $ami) { Say '[!] AMIDEWIN bulunamadi - SMBIOS atlandi. tools\amidewin klasorune koyun.' Yellow; return }
  Say ('[*] AMIDEWIN: ' + $ami)
  $c = @()
  if (Gecerli $d['uuid']) { $c += ,@('/SU', ([string]$d['uuid']).Replace('-','')) }
  if (Gecerli $d['bios']) { $c += ,@('/SS', $d['bios']) }
  if (Gecerli $d['board']) { $c += ,@('/BS', $d['board']) }
  if (Gecerli $d['chassis']) { $c += ,@('/CS', $d['chassis']) }
  foreach($x in $c){
    try { $o = & $ami $x[0] $x[1] 2>&1; $s = Duz $o; Log ('AMIDEWIN ' + $x[0] + ' ' + $x[1] + ' => ' + $s); if ($s -match 'Error|Failed|Unable|not loaded') { Say ('[!] AMIDEWIN ' + $x[0] + ' basarisiz: ' + $s) Yellow } }
    catch { Log ('AMIDEWIN hata ' + $x[0] + ': ' + $_) }
  }
}

function SetRegistry($d){
  try { Set-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Cryptography' -Name MachineGuid -Value $d['machine_guid']; Log ('MachineGuid => ' + $d['machine_guid']) } catch { Log ('MachineGuid hata: ' + $_) }
  try { Set-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\IDConfigDB\Hardware Profiles\0001' -Name HwProfileGuid -Value $d['hw_profile']; Log ('HwProfileGuid => ' + $d['hw_profile']) } catch { Log ('HwProfileGuid hata: ' + $_) }
  try { Set-ItemProperty 'HKLM:\SOFTWARE\Microsoft\SQMClient' -Name MachineId -Value $d['sqm_id']; Log ('SQM => ' + $d['sqm_id']) } catch { Log ('SQM hata: ' + $_) }
}

function SetVolume($ser){
  if (-not $vid) { Say '[!] Volumeid64.exe bulunamadi - volume seri atlandi (tools\volumeid).' Yellow; return $false }
  try { $o = & cmd /c ('echo Y| "' + $vid + '" C: ' + $ser) 2>&1; Log ('VolumeID => ' + (Duz $o)) } catch { Log ('VolumeID hata: ' + $_) }
  $n = VolSer
  Say ('[*] Yeni VolumeID: ' + $n)
  return ($n -eq $ser)
}

function NicKey($desc){
  $b = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e972-e325-11ce-bfc1-08002be10318}'
  foreach($k in (Get-ChildItem $b -ErrorAction SilentlyContinue)){
    $dd = (Get-ItemProperty $k.PSPath -ErrorAction SilentlyContinue).DriverDesc
    if ($dd -and $dd -eq $desc) { return $k.PSPath }
  }
  return $null
}

function SetMac($nic,$mac){
  if (-not $nic) { Say '[!] Aktif ag karti yok - MAC atlandi.' Yellow; return $false }
  $key = NicKey $nic.InterfaceDescription
  if (-not $key) { Say '[!] MAC kayit anahtari yok - atlandi.' Yellow; return $false }
  $eski = (Get-ItemProperty $key -ErrorAction SilentlyContinue).NetworkAddress
  try { Set-ItemProperty -Path $key -Name NetworkAddress -Value ($mac.Replace('-','')) -ErrorAction Stop } catch { Say ('[!] MAC yazilamadi: ' + $_.Exception.Message) Yellow; return $false }
  Say '[*] Ag karti yeniden baslatiliyor...'
  Restart-NetAdapter -Name $nic.Name -Confirm:$false -ErrorAction SilentlyContinue
  Start-Sleep -Seconds 12
  if (-not (TestNet)) {
    Say '[!] Internet gelmedi - MAC geri aliniyor.' Yellow
    if ($eski) { Set-ItemProperty -Path $key -Name NetworkAddress -Value $eski -ErrorAction SilentlyContinue } else { Remove-ItemProperty -Path $key -Name NetworkAddress -ErrorAction SilentlyContinue }
    Restart-NetAdapter -Name $nic.Name -Confirm:$false -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 12
    Log 'MAC geri alindi (internet yoktu)'
    return $false
  }
  Log ('MAC => ' + $mac)
  return $true
}

function YeniIds {
  $n = [ordered]@{}
  $n['uuid'] = ([guid]::NewGuid().ToString('D')).ToUpper()
  $n['board'] = (Num 4) + '-' + (Num 4) + '-' + (Num 4) + '-' + (Num 4)
  $n['bios'] = (Num 4) + '-' + (Num 4)
  $n['chassis'] = (Num 4) + '-' + (Num 4) + '-' + (Num 4)
  $n['machine_guid'] = [guid]::NewGuid().ToString()
  $n['hw_profile'] = '{' + [guid]::NewGuid().ToString() + '}'
  $n['sqm_id'] = '{' + [guid]::NewGuid().ToString() + '}'
  $n['volume'] = (RH 4) + '-' + (RH 4)
  $n['mac'] = ''
  return $n
}

function Yazdir($d){
  foreach($k in $d.Keys){ Say ('{0,-14} : {1}' -f $k, $d[$k]) }
}

function Menu {
  Say ''
  Say '==========================================================' Cyan
  Say '           HWID CHANGER  -  Rob Run / Kefir' Cyan
  Say '==========================================================' Cyan
  Say ' [1] TAM DEGISTIR  (UUID, seriler, MachineGuid, VolumeID, MAC)' White
  Say ' [2] SADECE SMBIOS + REGISTRY  (ag kartina dokunmaz)' White
  Say ' [3] GERI YUKLE  (son yedek)' White
  Say ' [4] DURUM  (hicbir sey degistirmez)' White
  Say ' [0] CIKIS' White
  Say '==========================================================' Cyan
  return (Read-Host 'Secim')
}

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $Durum -and -not $admin -and -not $Elevated) {
  Say '[*] Yonetici izni isteniyor (UAC -> Evet)...' Cyan
  try { Start-Process powershell -Verb RunAs -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-NoExit','-File',('"' + $PSCommandPath + '"'),'-Elevated') -ErrorAction Stop; return }
  catch { Say '[HATA] Yonetici izni alinamadi.' Red; return }
}

$secim = '0'
if ($Yap) { $secim = '1' }
elseif ($Sadece) { $secim = '2' }
elseif ($Geri) { $secim = '3' }
elseif ($Durum) { $secim = '4' }
else {
  while ($true) {
    $secim = Menu
    if ($secim -eq '0') { Say 'Cikiliyor.' Gray; return }
    if (@('1','2','3','4') -contains $secim) { break }
    Say 'Gecersiz secim, tekrar dene.' Yellow
    Say ''
  }
}

if ($secim -eq '4') {
  $d = GetIds
  Say ''
  Yazdir $d
  Say ''
  if (Test-Path -LiteralPath $sonYedek) {
    Say '--- SON YEDEK ---' Cyan
    try {
      $y = Get-Content -LiteralPath $sonYedek -Raw | ConvertFrom-Json
      Say ('   tarih: ' + $y.tarih)
      foreach($p in $y.ids.PSObject.Properties){ Say ('   ' + $p.Name.PadRight(13) + ' : ' + $p.Value) }
    } catch { Say '   yedek okunamadi' Red }
  }
  Say ''
  return
}

if ($secim -eq '1' -or $secim -eq '2') {
  $eski = GetIds
  SaveBackup $eski
  Say ''
  Say '[i] Eski degerler yedeklendi.' Green
  $y = YeniIds
  Say ('[*] Yeni UUID   : ' + $y['uuid'])
  Say ('[*] Yeni seriler: board=' + $y['board'] + ' bios=' + $y['bios'] + ' chassis=' + $y['chassis'])
  Say ('[*] MachineGuid : ' + $y['machine_guid'])
  Say ('[*] VolumeID    : ' + $y['volume'])
  Say ''
  SetSmbios $y
  SetRegistry $y
  SetVolume $y['volume'] | Out-Null
  if ($secim -eq '1') {
    $nic = Get-NetAdapter -Physical -ErrorAction SilentlyContinue | Where-Object { $_.Status -eq 'Up' } | Select-Object -First 1
    $y['mac'] = '02-' + (RH 2) + '-' + (RH 2) + '-' + (RH 2) + '-' + (RH 2) + '-' + (RH 2)
    Say ('[*] MAC         : ' + $y['mac'])
    SetMac $nic $y['mac'] | Out-Null
  }
  Say ''
  Say '=== YENI DEGERLER ===' Cyan
  Yazdir (GetIds)
  Say ''
  Say '[OK] Bitti. SMBIOS degerlerinin gorunmesi icin BILGISAYARI YENIDEN BASLAT.' Green
  Log 'Spoof tamamlandi'
  return
}

if ($secim -eq '3') {
  if (-not (Test-Path -LiteralPath $sonYedek)) { Say '[HATA] Yedek yok.' Red; return }
  $y = Get-Content -LiteralPath $sonYedek -Raw | ConvertFrom-Json
  $o = $y.ids
  Say ('[*] Yedek tarihi: ' + $y.tarih)
  $r = [ordered]@{}
  foreach($p in $o.PSObject.Properties){ $r[$p.Name] = $p.Value }
  SetSmbios $r
  SetRegistry $r
  if ($r['volume']) { SetVolume $r['volume'] | Out-Null }
  $nic = Get-NetAdapter -Physical -ErrorAction SilentlyContinue | Where-Object { $_.Status -eq 'Up' } | Select-Object -First 1
  if ($nic) {
    $key = NicKey $nic.InterfaceDescription
    if ($key) { Remove-ItemProperty -Path $key -Name NetworkAddress -ErrorAction SilentlyContinue; Restart-NetAdapter -Name $nic.Name -Confirm:$false -ErrorAction SilentlyContinue; Start-Sleep -Seconds 8 }
  }
  Say ''
  Say '=== GERI YUKLENDI ===' Green
  Yazdir (GetIds)
  Log 'Geri yukleme tamamlandi'
  return
}


