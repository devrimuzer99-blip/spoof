#Requires -Version 5.1
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$script:Root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

$script:Colors = @{
    Bg       = [Drawing.Color]::FromArgb(8, 12, 10)
    Panel    = [Drawing.Color]::FromArgb(14, 20, 16)
    Card     = [Drawing.Color]::FromArgb(18, 28, 22)
    Border   = [Drawing.Color]::FromArgb(0, 200, 106)
    Text     = [Drawing.Color]::FromArgb(220, 255, 235)
    Muted    = [Drawing.Color]::FromArgb(120, 160, 130)
    Green    = [Drawing.Color]::FromArgb(0, 230, 118)
    Yellow   = [Drawing.Color]::FromArgb(255, 193, 7)
    Gray     = [Drawing.Color]::FromArgb(130, 130, 130)
    Red      = [Drawing.Color]::FromArgb(255, 82, 82)
    Accent   = [Drawing.Color]::FromArgb(0, 120, 70)
}

function Test-IsAdmin {
    $p = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
    $p.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Invoke-RootScript {
    param([string]$RelativePath, [string[]]$PsArgs = @())
    $full = Join-Path $script:Root $RelativePath
    if (-not (Test-Path -LiteralPath $full)) { throw "Dosya bulunamadi: $full" }
    if ($RelativePath -match '\.ps1$') {
        $arg = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', $full) + $PsArgs
        if (-not (Test-IsAdmin)) {
            Start-Process powershell -Verb RunAs -ArgumentList $arg
            return $null
        }
        return & powershell @arg 2>&1 | Out-String
    }
    if (-not (Test-IsAdmin)) {
        Start-Process -FilePath $full -Verb RunAs
        return $null
    }
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = 'cmd.exe'
    $psi.Arguments = "/c `"$full`""
    $psi.WorkingDirectory = $script:Root
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    $p = [Diagnostics.Process]::Start($psi)
    $out = $p.StandardOutput.ReadToEnd() + $p.StandardError.ReadToEnd()
    $p.WaitForExit()
    return $out
}

function Get-RiskCount {
    $names = @('cpuz165','cpuz162','uiomap','gdrv3','RTCore64','MSIO','WinDivert')
    $procs = @('RazerCortex.exe','GCC.exe','goodbyedpi.exe','winws.exe')
    $n = 0
    foreach ($s in $names) {
        $q = & sc.exe query $s 2>$null
        if ($LASTEXITCODE -eq 0 -and ($q -notmatch '1060')) { $n++ }
    }
    foreach ($pr in $procs) {
        if (Get-Process -Name ($pr -replace '\.exe$','') -ErrorAction SilentlyContinue) { $n++ }
    }
    return $n
}

function Get-HwidToolsStatus {
    $find = {
        param($filter)
        $paths = @(
            (Join-Path $script:Root 'tools'),
            $script:Root,
            [Environment]::GetFolderPath('Desktop'),
            (Join-Path $env:USERPROFILE 'Downloads')
        )
        foreach ($r in $paths) {
            if (-not (Test-Path -LiteralPath $r)) { continue }
            $f = Get-ChildItem -LiteralPath $r -Recurse -File -Filter $filter -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($f) { return $true }
        }
        return $false
    }
    $ami = & $find 'AMIDEWIN*.EXE'
    $vol = & $find 'Volumeid*.exe'
    if ($ami -and $vol) { return @{ Level = 'ok'; Text = 'AMIDEWIN + VolumeID hazir' } }
    if ($ami -or $vol) { return @{ Level = 'warn'; Text = 'Eksik arac var (tools klasoru)' } }
    return @{ Level = 'warn'; Text = 'Hazir — registry/MAC; SMBIOS icin tools gerekli' }
}

function Get-BootBackupStatus {
    $p = Join-Path $script:Root 'yedek\son_yedek.json'
    if (-not (Test-Path -LiteralPath $p)) {
        return @{ Level = 'muted'; Text = 'Orijinal yedek bulunamadi veya gecersiz' }
    }
    try {
        $j = Get-Content -LiteralPath $p -Raw | ConvertFrom-Json
        if ($j.tarih) { return @{ Level = 'ok'; Text = "Yedek mevcut ($($j.tarih))" } }
    } catch { }
    return @{ Level = 'muted'; Text = 'Yedek dosyasi okunamadi' }
}

function Get-SystemIds {
    $d = [ordered]@{}
    $d['uuid'] = [string](Get-CimInstance Win32_ComputerSystemProduct -EA SilentlyContinue).UUID
    $d['board'] = [string](Get-CimInstance Win32_BaseBoard -EA SilentlyContinue).SerialNumber
    $d['bios'] = [string](Get-CimInstance Win32_BIOS -EA SilentlyContinue).SerialNumber
    $se = @((Get-CimInstance Win32_SystemEnclosure -EA SilentlyContinue).SerialNumber)
    $d['chassis'] = [string](@($se | Where-Object { $_ }) | Select-Object -First 1)
    $d['machine_guid'] = [string](Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Cryptography' -EA SilentlyContinue).MachineGuid
    $d['hw_profile'] = [string](Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\IDConfigDB\Hardware Profiles\0001' -EA SilentlyContinue).HwProfileGuid
    $d['sqm_id'] = [string](Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\SQMClient' -EA SilentlyContinue).MachineId
    $vol = (& cmd /c 'vol C:' 2>&1 | Out-String)
    $m = [regex]::Match($vol,'([0-9A-Fa-f]{4}-[0-9A-Fa-f]{4})')
    $d['volume'] = if ($m.Success) { $m.Groups[1].Value } else { '' }
    $nic = Get-NetAdapter -Physical -EA SilentlyContinue | Where-Object Status -eq 'Up' | Select-Object -First 1
    $d['mac'] = if ($nic) { $nic.MacAddress } else { '' }
    return $d
}

function New-Font($family, $size, [switch]$Bold) {
    $style = if ($Bold) { [Drawing.FontStyle]::Bold } else { [Drawing.FontStyle]::Regular }
    return New-Object Drawing.Font $family, $size, $style
}

function New-Label($text, $parent, $x, $y, $w, $h, $color, $font) {
    $l = New-Object Windows.Forms.Label
    $l.Text = $text
    $l.ForeColor = $color
    $l.BackColor = $parent.BackColor
    $l.Font = $font
    $l.Location = New-Object Drawing.Point $x, $y
    $l.Size = New-Object Drawing.Size $w, $h
    $l.Parent = $parent
    return $l
}

function New-Btn($text, $parent, $x, $y, $w, $h, $onClick) {
    $b = New-Object Windows.Forms.Button
    $b.Text = $text
    $b.FlatStyle = 'Flat'
    $b.FlatAppearance.BorderColor = $script:Colors.Border
    $b.FlatAppearance.BorderSize = 1
    $b.BackColor = $script:Colors.Accent
    $b.ForeColor = $script:Colors.Text
    $b.Font = New-Font 'Segoe UI' 9
    $b.Cursor = [Cursors]::Hand
    $b.Location = New-Object Drawing.Point $x, $y
    $b.Size = New-Object Drawing.Size $w, $h
    $b.Add_Click($onClick)
    $b.Parent = $parent
    return $b
}

function New-StatusCard($parent, $x, $y, $w, $title) {
    $p = New-Object Windows.Forms.Panel
    $p.BackColor = $script:Colors.Card
    $p.Location = New-Object Drawing.Point $x, $y
    $p.Size = New-Object Drawing.Size $w, 110
    $p.Parent = $parent
    $dot = New-Object Windows.Forms.Panel
    $dot.Size = New-Object Drawing.Size 10, 10
    $dot.Location = New-Object Drawing.Point 16, 18
    $dot.BackColor = $script:Colors.Green
    $dot.Parent = $p
    $tl = New-Label $title $p 36 12 280 22 $script:Colors.Muted (New-Font 'Segoe UI' 8 $true)
    $dl = New-Label '...' $p 16 44 ($w - 32) 56 $script:Colors.Text (New-Font 'Segoe UI' 9.5)
    return @{ Panel = $p; Dot = $dot; Detail = $dl }
}

$form = New-Object Windows.Forms.Form
$form.Text = 'ROB RUN SPOOFER — Advanced System Management'
$form.Size = New-Object Drawing.Size 1100, 700
$form.MinimumSize = New-Object Drawing.Size 960, 620
$form.StartPosition = 'CenterScreen'
$form.BackColor = $script:Colors.Bg
$form.ForeColor = $script:Colors.Text
$form.Font = New-Font 'Segoe UI' 9
$form.FormBorderStyle = 'FixedSingle'
$form.MaximizeBox = $true

$header = New-Object Windows.Forms.Panel
$header.Dock = 'Top'
$header.Height = 56
$header.BackColor = $script:Colors.Panel
$header.Parent = $form

$logo = New-Object Windows.Forms.Panel
$logo.Size = New-Object Drawing.Size 36, 36
$logo.Location = New-Object Drawing.Point 16, 10
$logo.BackColor = $script:Colors.Border
$logo.Parent = $header
New-Label 'RR' $logo 0 8 36 20 $script:Colors.Bg (New-Font 'Segoe UI' 10 $true) | ForEach-Object { $_.TextAlign = 'MiddleCenter' }

New-Label 'ROB RUN SPOOFER' $header 60 8 400 24 $script:Colors.Green (New-Font 'Segoe UI' 14 $true)
New-Label 'Advanced System Management' $header 60 32 400 18 $script:Colors.Muted (New-Font 'Segoe UI' 8.5)

$sidebar = New-Object Windows.Forms.Panel
$sidebar.Dock = 'Left'
$sidebar.Width = 220
$sidebar.BackColor = $script:Colors.Panel
$sidebar.Padding = New-Object Windows.Forms.Padding 8, 12, 8, 12
$sidebar.Parent = $form

$content = New-Object Windows.Forms.Panel
$content.Dock = 'Fill'
$content.BackColor = $script:Colors.Bg
$content.Padding = New-Object Windows.Forms.Padding 24, 16, 24, 16
$content.Parent = $form

$navItems = @(
    @{ Key = 'dashboard'; Text = 'Gosterge Paneli' }
    @{ Key = 'spoofer'; Text = 'Spoofer' }
    @{ Key = 'sysinfo'; Text = 'Sistem Bilgisi' }
    @{ Key = 'efi'; Text = 'EFI Araclari' }
    @{ Key = 'boot'; Text = 'Boot Kurtarma' }
    @{ Key = 'clean'; Text = 'Temizlik' }
    @{ Key = 'settings'; Text = 'Ayarlar' }
)

$script:NavButtons = @{}
$y = 16
foreach ($item in $navItems) {
    $btn = New-Object Windows.Forms.Button
    $btn.Text = '  ' + $item.Text
    $btn.TextAlign = 'MiddleLeft'
    $btn.FlatStyle = 'Flat'
    $btn.FlatAppearance.BorderSize = 1
    $btn.FlatAppearance.BorderColor = $script:Colors.Panel
    $btn.BackColor = $script:Colors.Panel
    $btn.ForeColor = $script:Colors.Text
    $btn.Font = New-Font 'Segoe UI' 10
    $btn.Size = New-Object Drawing.Size 196, 40
    $btn.Location = New-Object Drawing.Point 12, $y
    $btn.Cursor = [Cursors]::Hand
    $btn.Tag = $item.Key
    $btn.Parent = $sidebar
    $script:NavButtons[$item.Key] = $btn
    $y += 46
}

$script:Pages = @{}
foreach ($item in $navItems) {
    $page = New-Object Windows.Forms.Panel
    $page.Dock = 'Fill'
    $page.BackColor = $script:Colors.Bg
    $page.Visible = $false
    $page.Parent = $content
    $script:Pages[$item.Key] = $page
}

# Dashboard
$dash = $script:Pages['dashboard']
$welcome = New-Label "Rob Run Spoofer'a Hos Geldiniz" $dash 0 0 600 32 $script:Colors.Green (New-Font 'Segoe UI' 18 $true)
New-Label 'Gelismis Sistem Yonetim Platformu' $dash 0 36 500 22 $script:Colors.Muted (New-Font 'Segoe UI' 10)
$script:VerLabel = New-Label 'v1.3 | Hazir' $dash 0 58 300 20 $script:Colors.Muted (New-Font 'Segoe UI' 9)

$refreshBtn = New-Btn 'Durumu Yenile' $dash 720 8 160 36 {
    & $script:RefreshDashboard
}
$refreshBtn.Anchor = 'Top,Right'

$script:Cards = @{
    System  = New-StatusCard $dash 0 100 480 'SYSTEM STATUS'
    Spoofer = New-StatusCard $dash 500 100 480 'SPOOFER STATUS'
    Efi     = New-StatusCard $dash 0 230 480 'TOOLS STATUS'
    Boot    = New-StatusCard $dash 500 230 480 'BOOT STATUS'
}
foreach ($c in $script:Cards.Values) {
    $c.Panel.Anchor = 'Top,Left,Right'
}

# Spoofer page
$sp = $script:Pages['spoofer']
New-Label 'HWID Spoofer' $sp 0 0 400 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
New-Label 'Mevcut HWID_CHANGER.ps1 betigini kullanir. Islem sonrasi yeniden baslatma gerekebilir.' $sp 0 40 800 40 $script:Colors.Muted (New-Font 'Segoe UI' 9)
$y = 100
New-Btn '[1] Tam Degistir (MAC dahil)' $sp 0 $y 320 40 { Invoke-RootScript 'HWID_CHANGER.ps1' @('-Elevated','-Yap') | Out-Null }
New-Btn '[2] Sadece SMBIOS + Registry' $sp 340 $y 320 40 { Invoke-RootScript 'HWID_CHANGER.ps1' @('-Elevated','-Sadece') | Out-Null }
$y += 52
New-Btn '[3] Geri Yukle (son yedek)' $sp 0 $y 320 40 { Invoke-RootScript 'HWID_CHANGER.ps1' @('-Elevated','-Geri') | Out-Null }
New-Btn 'Interaktif konsol ac' $sp 340 $y 320 40 { Invoke-RootScript 'BASLAT.bat' | Out-Null }

# System info
$si = $script:Pages['sysinfo']
New-Label 'Sistem Bilgisi' $si 0 0 400 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
$script:InfoBox = New-Object Windows.Forms.TextBox
$script:InfoBox.Multiline = $true
$script:InfoBox.ReadOnly = $true
$script:InfoBox.ScrollBars = 'Vertical'
$script:InfoBox.BackColor = $script:Colors.Card
$script:InfoBox.ForeColor = $script:Colors.Text
$script:InfoBox.BorderStyle = 'FixedSingle'
$script:InfoBox.Font = New-Font 'Consolas' 10
$script:InfoBox.Location = New-Object Drawing.Point 0, 48
$script:InfoBox.Size = New-Object Drawing.Size 900, 480
$script:InfoBox.Anchor = 'Top,Bottom,Left,Right'
$script:InfoBox.Parent = $si
New-Btn 'Yenile' $si 0 540 120 36 { & $script:LoadSystemInfo }

# EFI / tools
$efi = $script:Pages['efi']
New-Label 'Harici Araclar' $efi 0 0 500 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
$efiText = @"
SMBIOS ve disk volume seri islemleri icin:

  tools\amidewin\AMIDEWINx64.EXE
  tools\volumeid\Volumeid64.exe

Bu paket EFI boot hook kullanmaz. Standart Windows boot ile calisir.
Araclari tools klasorune koyduktan sonra durumu yenileyin.
"@
$tb = New-Object Windows.Forms.TextBox
$tb.Multiline = $true
$tb.ReadOnly = $true
$tb.Text = $efiText
$tb.BackColor = $script:Colors.Card
$tb.ForeColor = $script:Colors.Text
$tb.BorderStyle = 'None'
$tb.Font = New-Font 'Segoe UI' 10
$tb.Location = New-Object Drawing.Point 0, 48
$tb.Size = New-Object Drawing.Size 900, 300
$tb.Parent = $efi
New-Btn 'tools klasorunu ac' $efi 0 360 200 36 {
    $p = Join-Path $script:Root 'tools'
    if (-not (Test-Path $p)) { New-Item -ItemType Directory -Path $p -Force | Out-Null }
    Start-Process explorer.exe $p
}

# Boot recovery
$boot = $script:Pages['boot']
New-Label 'Boot / Geri Alma' $boot 0 0 400 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
New-Label 'HWID yedegi ve Razer/GCC autostart geri yukleme' $boot 0 36 700 22 $script:Colors.Muted (New-Font 'Segoe UI' 9)
New-Btn 'HWID yedegini geri yukle' $boot 0 80 280 40 { Invoke-RootScript 'HWID_CHANGER.ps1' @('-Elevated','-Geri') | Out-Null }
New-Btn 'Razer + GCC geri al (GERI_AL.bat)' $boot 300 80 320 40 { Invoke-RootScript 'GERI_AL.bat' | Out-Null }
New-Btn 'yedek klasorunu ac' $boot 0 136 280 40 {
    $p = Join-Path $script:Root 'yedek'
    if (-not (Test-Path $p)) { New-Item -ItemType Directory -Path $p -Force | Out-Null }
    Start-Process explorer.exe $p
}

# Clean
$cl = $script:Pages['clean']
New-Label 'Anti-Cheat Temizlik' $cl 0 0 500 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
New-Label 'Savunmasiz suruculeri ve cakisan programlari kaldirir (AC_TEMIZLIK.bat)' $cl 0 36 800 22 $script:Colors.Muted (New-Font 'Segoe UI' 9)
New-Btn 'Temizligi baslat (yonetici)' $cl 0 80 280 40 { Invoke-RootScript 'AC_TEMIZLIK.bat' | Out-Null }
New-Btn 'Durum kontrolu' $cl 300 80 280 40 { Invoke-RootScript 'DURUM_KONTROL.bat' | Out-Null }
$script:CleanLog = New-Object Windows.Forms.TextBox
$script:CleanLog.Multiline = $true
$script:CleanLog.ReadOnly = $true
$script:CleanLog.ScrollBars = 'Vertical'
$script:CleanLog.BackColor = $script:Colors.Card
$script:CleanLog.ForeColor = $script:Colors.Text
$script:CleanLog.Font = New-Font 'Consolas' 9
$script:CleanLog.Location = New-Object Drawing.Point 0, 140
$script:CleanLog.Size = New-Object Drawing.Size 900, 400
$script:CleanLog.Anchor = 'Top,Bottom,Left,Right'
$script:CleanLog.Parent = $cl
New-Btn 'Hizli tarama (GUI)' $cl 600 80 200 40 {
    $n = Get-RiskCount
    if ($n -eq 0) { $script:CleanLog.Text = "SONUC: TEMIZ`r`n" }
    else { $script:CleanLog.Text = "SONUC: RISK VAR - $n adet`r`nAC_TEMIZLIK.bat calistirin.`r`n" }
}

# Settings
$set = $script:Pages['settings']
New-Label 'Ayarlar' $set 0 0 400 28 $script:Colors.Green (New-Font 'Segoe UI' 16 $true)
New-Label ('Kok klasor: ' + $script:Root) $set 0 48 900 22 $script:Colors.Muted (New-Font 'Segoe UI' 9)
New-Label ('Yonetici: ' + (if (Test-IsAdmin) { 'Evet' } else { 'Hayir (bazi islemler UAC acar)' })) $set 0 72 900 22 $script:Colors.Muted (New-Font 'Segoe UI' 9)
New-Btn 'UAC ile yeniden ac' $set 0 110 220 40 {
    if (Test-IsAdmin) { return }
    $self = $MyInvocation.PSCommandPath
    if (-not $self) { $self = (Join-Path $PSScriptRoot 'RobRunGUI.ps1') }
    Start-Process powershell -Verb RunAs -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-File', "`"$self`"")
    $form.Close()
}

function Set-CardState($card, $level, $text) {
    $colors = @{ ok = $script:Colors.Green; warn = $script:Colors.Yellow; muted = $script:Colors.Gray; bad = $script:Colors.Red }
    $card.Dot.BackColor = $colors[$level]
    $card.Detail.Text = $text
}

$script:RefreshDashboard = {
    if (Test-IsAdmin) {
        Set-CardState $script:Cards.System 'ok' 'Yonetici oturumu aktif'
    } else {
        Set-CardState $script:Cards.System 'warn' 'Standart kullanici — UAC ile yonetici gerekli'
    }
    $risk = Get-RiskCount
    if ($risk -eq 0) {
        Set-CardState $script:Cards.Spoofer 'ok' 'Hazir — cakisma tespit edilmedi'
    } else {
        Set-CardState $script:Cards.Spoofer 'bad' "RISK: $risk cakisma — once Temizlik"
    }
    $tools = Get-HwidToolsStatus
    Set-CardState $script:Cards.Efi $tools.Level $tools.Text
    $boot = Get-BootBackupStatus
    Set-CardState $script:Cards.Boot $boot.Level $boot.Text
    $script:VerLabel.Text = "v1.3 | " + (if ($risk -eq 0) { 'Hazir' } else { 'Dikkat' })
}

$script:LoadSystemInfo = {
    $d = Get-SystemIds
    $lines = foreach ($k in $d.Keys) { ('{0,-14} : {1}' -f $k, $d[$k]) }
    $script:InfoBox.Text = ($lines -join "`r`n")
}

function Show-Page($key) {
    foreach ($k in $script:Pages.Keys) {
        $script:Pages[$k].Visible = ($k -eq $key)
        $btn = $script:NavButtons[$k]
        if ($k -eq $key) {
            $btn.BackColor = $script:Colors.Accent
            $btn.FlatAppearance.BorderColor = $script:Colors.Border
        } else {
            $btn.BackColor = $script:Colors.Panel
            $btn.FlatAppearance.BorderColor = $script:Colors.Panel
        }
    }
    if ($key -eq 'sysinfo') { & $script:LoadSystemInfo }
    if ($key -eq 'dashboard') { & $script:RefreshDashboard }
}

foreach ($btn in $script:NavButtons.Values) {
    $btn.Add_Click({ Show-Page $this.Tag })
}

Show-Page 'dashboard'
[void]$form.ShowDialog()