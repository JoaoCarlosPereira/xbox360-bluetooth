@echo off & setlocal
title Xbox 360 Bluetooth - Auto-Installer
set "_BT360_BAT=%~f0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$src = Get-Content -LiteralPath $env:_BT360_BAT -Raw -Encoding UTF8; $marker = '#__PS_START__'; $idx = $src.IndexOf($marker); if ($idx -lt 0) { Write-Error 'Installer payload not found.'; exit 1 }; Invoke-Expression $src.Substring($idx)"
echo.
pause
exit /b %errorlevel%
#__PS_START__
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Repo = 'JoaoCarlosPereira/xbox360-bluetooth'
$ReleaseApi = "https://api.github.com/repos/$Repo/releases/latest"

$RequiredFiles = @(
    @{ Name = 'bt360_proto.xex';      Dest = 'Apps/BTManager/bt360_proto.xex' },
    @{ Name = 'BTManager.xex';        Dest = 'Apps/BTManager/BTManager.xex' },
    @{ Name = 'rtl8761bu_fw.bin';     Dest = 'rtl8761bu_fw.bin' },
    @{ Name = 'rtl8761bu_config.bin'; Dest = 'rtl8761bu_config.bin' }
)

$VolumeToPrefix = @{
    'usb0'   = 'Usb:'
    'usb'    = 'Usb:'
    'usb1'   = 'Usb1:'
    'usb2'   = 'Usb2:'
    'hdd1'   = 'Hdd:'
    'hdd'    = 'Hdd:'
    'intmu'  = 'IntMu:'
    'usbmu0' = 'UsbMu0:'
    'usbmu1' = 'UsbMu1:'
}

$IsPt = ([System.Globalization.CultureInfo]::CurrentUICulture.TwoLetterISOLanguageName -eq 'pt')

function Msg([string]$en, [string]$pt) {
    if ($IsPt) { return $pt } else { return $en }
}

Write-Host (Msg '=== Xbox 360 Bluetooth — Auto-Installer ===' '=== Xbox 360 Bluetooth — Auto-Instalador ===') -ForegroundColor Green
Write-Host ''

function Get-Sha256Hex([byte[]]$Bytes) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        $hash = $sha.ComputeHash($Bytes)
        return ([System.BitConverter]::ToString($hash) -replace '-', '').ToLowerInvariant()
    } finally {
        $sha.Dispose()
    }
}

function Load-ReleaseFiles {
    $batDir = Split-Path -Parent $env:_BT360_BAT
    $candidates = @(
        (Join-Path (Split-Path -Parent $batDir) 'xbox'),
        (Join-Path (Get-Location).Path 'xbox'),
        $batDir
    )
    foreach ($dir in $candidates) {
        if ($dir -and (Test-Path -LiteralPath $dir -PathType Container)) {
            $allOk = $true
            foreach ($f in $RequiredFiles) {
                if (-not (Test-Path -LiteralPath (Join-Path $dir $f.Name) -PathType Leaf)) {
                    $allOk = $false; break
                }
            }
            if ($allOk) {
                Write-Host (Msg "Using local files from: $dir" "Usando arquivos locais de: $dir") -ForegroundColor Cyan
                $map = @{}
                foreach ($f in $RequiredFiles) {
                    $map[$f.Name] = [System.IO.File]::ReadAllBytes((Join-Path $dir $f.Name))
                }
                return $map
            }
        }
    }

    Write-Host (Msg "Downloading latest release from GitHub ($Repo)..." "Baixando ultima versao do GitHub ($Repo)...") -ForegroundColor Cyan
    $headers = @{ 'User-Agent' = 'xbox360-bluetooth-installer' }
    $rel = Invoke-RestMethod -Uri $ReleaseApi -Headers $headers -TimeoutSec 30
    $assets = @{}
    foreach ($a in $rel.assets) {
        $assets[$a.name] = $a.browser_download_url
    }

    $expected = @{}
    if ($assets.ContainsKey('SHA256SUMS.txt')) {
        $sumText = (Invoke-WebRequest -Uri $assets['SHA256SUMS.txt'] -Headers $headers -UseBasicParsing -TimeoutSec 30).Content
        foreach ($line in ($sumText -split "`r?`n")) {
            $parts = $line.Trim() -split '\s+'
            if ($parts.Length -ge 2) {
                $expected[$parts[1].TrimStart('*')] = $parts[0].ToLowerInvariant()
            }
        }
    }

    $wc = New-Object System.Net.WebClient
    $wc.Headers.Add('User-Agent', 'xbox360-bluetooth-installer')
    try {
        $map = @{}
        foreach ($f in $RequiredFiles) {
            if (-not $assets.ContainsKey($f.Name)) {
                throw "Asset '$($f.Name)' not found in latest GitHub release."
            }
            $data = $wc.DownloadData($assets[$f.Name])
            if ($expected.ContainsKey($f.Name)) {
                $actual = Get-Sha256Hex $data
                if ($actual -ne $expected[$f.Name]) {
                    throw (Msg "SHA-256 mismatch for $($f.Name)! Aborting." "SHA-256 invalido para $($f.Name)! Abortando.")
                }
            }
            $map[$f.Name] = $data
            Write-Host (Msg "Downloaded and verified: $($f.Name)" "Baixado e verificado (SHA-256): $($f.Name)")
        }
        return $map
    } finally {
        $wc.Dispose()
    }
}

function Patch-LaunchIni([string]$ExistingText, [string]$PluginPath, [int]$ReplaceSlot = 0) {
    if ([string]::IsNullOrWhiteSpace($ExistingText)) {
        return @{ Text = "[Plugins]`r`nplugin1 = $PluginPath`r`n"; Status = 'created'; Slot = 'plugin1'; Occupied = @{} }
    }

    $eol = if ($ExistingText.Contains("`r`n")) { "`r`n" } else { "`n" }
    $lines = [System.Collections.Generic.List[string]]::new()
    foreach ($l in ($ExistingText -split "`r?`n")) { [void]$lines.Add($l) }
    while ($lines.Count -gt 0 -and $lines[$lines.Count - 1] -eq '') { $lines.RemoveAt($lines.Count - 1) }

    $pStart = -1
    $pEnd = $lines.Count
    for ($i = 0; $i -lt $lines.Count; $i++) {
        $s = $lines[$i].Trim()
        if ($s.StartsWith('[') -and $s.EndsWith(']')) {
            if ($s.ToLowerInvariant() -eq '[plugins]') { $pStart = $i }
            elseif ($pStart -ne -1) { $pEnd = $i; break }
        }
    }

    if ($pStart -eq -1) {
        if ($lines.Count -gt 0 -and $lines[$lines.Count - 1].Trim() -ne '') { [void]$lines.Add('') }
        [void]$lines.Add('[Plugins]')
        [void]$lines.Add("plugin1 = $PluginPath")
        return @{ Text = (($lines -join $eol) + $eol); Status = 'updated'; Slot = 'plugin1'; Occupied = @{} }
    }

    $slotIdx = @{}
    $slotVal = @{}
    for ($i = $pStart + 1; $i -lt $pEnd; $i++) {
        if ($lines[$i] -match '^\s*plugin([1-5])\s*=\s*(.*?)\s*$') {
            $num = [int]$Matches[1]
            $val = $Matches[2]
            $slotIdx[$num] = $i
            if ($val -ne '') { $slotVal[$num] = $val }
        }
    }

    foreach ($num in ($slotVal.Keys | Sort-Object)) {
        if ($slotVal[$num].ToLowerInvariant().Contains('bt360_proto.xex')) {
            $lines[$slotIdx[$num]] = "plugin$num = $PluginPath"
            return @{ Text = (($lines -join $eol) + $eol); Status = 'already'; Slot = "plugin$num"; Occupied = $slotVal }
        }
    }

    $chosen = $ReplaceSlot
    if ($chosen -eq 0) {
        for ($n = 1; $n -le 5; $n++) {
            if (-not $slotVal.ContainsKey($n)) { $chosen = $n; break }
        }
    }
    if ($chosen -eq 0) {
        return @{ Text = $null; Status = 'full'; Slot = ''; Occupied = $slotVal }
    }

    $newLine = "plugin$chosen = $PluginPath"
    if ($slotIdx.ContainsKey($chosen)) {
        $lines[$slotIdx[$chosen]] = $newLine
    } else {
        $ins = $pEnd
        while ($ins -gt ($pStart + 1) -and $lines[$ins - 1].Trim() -eq '') { $ins-- }
        $lines.Insert($ins, $newLine)
    }

    return @{ Text = (($lines -join $eol) + $eol); Status = 'updated'; Slot = "plugin$chosen"; Occupied = $slotVal }
}

function Apply-LaunchIniInteractive([string]$ExistingText, [string]$PluginPath) {
    $res = Patch-LaunchIni $ExistingText $PluginPath 0
    if ($res.Status -eq 'full') {
        Write-Host ''
        Write-Host (Msg 'All 5 DashLaunch plugin slots (plugin1..plugin5) are in use:' 'Todos os 5 slots do DashLaunch (plugin1..plugin5) estao ocupados:') -ForegroundColor Yellow
        for ($n = 1; $n -le 5; $n++) {
            Write-Host "  plugin$n = $($res.Occupied[$n])"
        }
        $ans = (Read-Host (Msg 'Enter slot [1-5] to replace, or press Enter to skip launch.ini' 'Digite o slot [1-5] para substituir, ou Enter para pular o launch.ini')).Trim()
        if ($ans -match '^[1-5]$') {
            $res = Patch-LaunchIni $ExistingText $PluginPath ([int]$ans)
        } else {
            Write-Host (Msg "Skipped launch.ini. Please add $PluginPath manually." "launch.ini nao alterado. Adicione $PluginPath manualmente.") -ForegroundColor Yellow
            return $null
        }
    }
    if ($res.Status -eq 'created') {
        Write-Host (Msg "Created new launch.ini with $($res.Slot) = $PluginPath" "Novo launch.ini criado com $($res.Slot) = $PluginPath") -ForegroundColor Green
    } elseif ($res.Status -eq 'already') {
        Write-Host (Msg "launch.ini already had $($res.Slot) = $PluginPath (updated in place)." "launch.ini ja tinha $($res.Slot) = $PluginPath (atualizado no mesmo slot).") -ForegroundColor Green
    } else {
        Write-Host (Msg "Updated launch.ini: $($res.Slot) = $PluginPath" "launch.ini atualizado: $($res.Slot) = $PluginPath") -ForegroundColor Green
    }
    return $res.Text
}

function New-FtpReq([string]$Uri, [string]$Method, [string]$User, [string]$Pass) {
    $req = [System.Net.FtpWebRequest]::Create($Uri)
    $req.Method = $Method
    $req.Credentials = New-Object System.Net.NetworkCredential($User, $Pass)
    $req.UsePassive = $true
    $req.UseBinary = $true
    $req.KeepAlive = $false
    $req.Timeout = 15000
    return $req
}

function Ftp-List([string]$BaseUrl, [string]$Path, [string]$User, [string]$Pass) {
    $req = New-FtpReq "$BaseUrl$Path" ([System.Net.WebRequestMethods+Ftp]::ListDirectory) $User $Pass
    $resp = $req.GetResponse()
    try {
        $sr = New-Object System.IO.StreamReader($resp.GetResponseStream())
        $raw = $sr.ReadToEnd()
        $sr.Dispose()
        return ($raw -split "`r?`n" | ForEach-Object { $_.Trim().Trim('/') } | Where-Object { $_ -ne '' })
    } finally {
        $resp.Close()
    }
}

function Ftp-EnsureDir([string]$BaseUrl, [string]$RemoteDir, [string]$User, [string]$Pass) {
    $parts = $RemoteDir.Trim('/') -split '/'
    $cur = ''
    foreach ($p in $parts) {
        if (-not $p) { continue }
        $cur = "$cur/$p"
        try {
            $req = New-FtpReq "$BaseUrl$cur" ([System.Net.WebRequestMethods+Ftp]::MakeDirectory) $User $Pass
            $resp = $req.GetResponse()
            $resp.Close()
        } catch {
            # Directory likely already exists
        }
    }
}

function Ftp-Upload([string]$BaseUrl, [string]$RemotePath, [byte[]]$Bytes, [string]$User, [string]$Pass) {
    $req = New-FtpReq "$BaseUrl$RemotePath" ([System.Net.WebRequestMethods+Ftp]::UploadFile) $User $Pass
    $req.ContentLength = $Bytes.Length
    $st = $req.GetRequestStream()
    $st.Write($Bytes, 0, $Bytes.Length)
    $st.Close()
    $resp = $req.GetResponse()
    $resp.Close()
}

function Ftp-DownloadOptional([string]$BaseUrl, [string]$RemotePath, [string]$User, [string]$Pass) {
    try {
        $req = New-FtpReq "$BaseUrl$RemotePath" ([System.Net.WebRequestMethods+Ftp]::DownloadFile) $User $Pass
        $resp = $req.GetResponse()
        try {
            $ms = New-Object System.IO.MemoryStream
            $resp.GetResponseStream().CopyTo($ms)
            return $ms.ToArray()
        } finally {
            $resp.Close()
        }
    } catch {
        return $null
    }
}

function Install-ViaFtp([hashtable]$Files) {
    $ip = ("$(Read-Host (Msg 'Xbox 360 IP address (e.g. 192.168.1.100)' 'IP do Xbox 360 (ex.: 192.168.2.184)'))").Trim()
    if (-not $ip) { Write-Host (Msg 'Cancelled.' 'Cancelado.'); return }
    $portIn = ("$(Read-Host (Msg 'FTP port (Enter = 21)' 'Porta FTP (Enter = 21)'))").Trim()
    $port = if ($portIn -match '^\d+$') { [int]$portIn } else { 21 }
    $userIn = ("$(Read-Host (Msg 'FTP username (Enter = xboxftp)' 'Usuario FTP (Enter = xboxftp)'))").Trim()
    $user = if ($userIn) { $userIn } else { 'xboxftp' }
    $passIn = ("$(Read-Host (Msg 'FTP password (Enter = xboxftp)' 'Senha FTP (Enter = xboxftp)'))").Trim()
    $pass = if ($passIn) { $passIn } else { 'xboxftp' }

    $baseUrl = "ftp://${ip}:${port}"
    Write-Host (Msg "Connecting to ${ip}:${port} as '$user'..." "Conectando em ${ip}:${port} como '$user'...") -ForegroundColor Cyan

    $entries = $null
    try {
        $entries = Ftp-List $baseUrl '/' $user $pass
    } catch {
        if ($user -eq 'xboxftp') {
            Write-Host (Msg "Auth failed with '$user', retrying xbox/xbox..." "Login falhou com '$user', tentando xbox/xbox...") -ForegroundColor Yellow
            $user = 'xbox'; $pass = 'xbox'
            $entries = Ftp-List $baseUrl '/' $user $pass
        } else {
            throw
        }
    }

    Write-Host (Msg 'Connected to Xbox 360 FTP!' 'Conectado ao FTP do Xbox 360!') -ForegroundColor Green

    $vols = @()
    foreach ($e in $entries) {
        $name = ($e -split '\s+')[-1].Trim('/')
        if ($VolumeToPrefix.ContainsKey($name.ToLowerInvariant()) -and -not ($vols -contains $name)) {
            $vols += $name
        }
    }
    if ($vols.Count -eq 0) { $vols = @('Usb0', 'Hdd1') }

    Write-Host ''
    Write-Host (Msg 'Detected storage volumes on Xbox 360:' 'Volumes encontrados no Xbox 360:')
    foreach ($v in $vols) {
        $pfx = $VolumeToPrefix[$v.ToLowerInvariant()]
        Write-Host "  - $v  ($pfx\)"
    }
    $defVol = if ($vols -contains 'Usb0') { 'Usb0' } elseif ($vols -contains 'Hdd1') { 'Hdd1' } else { $vols[0] }
    $volIn = (Read-Host (Msg "Select volume [$defVol]" "Escolha o volume [$defVol]")).Trim()
    $vol = if ($volIn) { $volIn } else { $defVol }

    Ftp-EnsureDir $baseUrl "/$vol/Apps/BTManager" $user $pass
    foreach ($f in $RequiredFiles) {
        $remote = "/$vol/$($f.Dest)"
        Write-Host (Msg "Uploading $($f.Name) -> $remote ..." "Enviando $($f.Name) -> $remote ...")
        Ftp-Upload $baseUrl $remote $Files[$f.Name] $user $pass
    }

    $latin1 = [System.Text.Encoding]::GetEncoding(28591)
    $rawIni = Ftp-DownloadOptional $baseUrl "/$vol/launch.ini" $user $pass
    $existing = if ($null -ne $rawIni) { $latin1.GetString($rawIni) } else { $null }

    $dlPrefix = if ($VolumeToPrefix.ContainsKey($vol.ToLowerInvariant())) { $VolumeToPrefix[$vol.ToLowerInvariant()] } else { "${vol}:" }
    $pluginPath = "$dlPrefix\Apps\BTManager\bt360_proto.xex"
    $newIni = Apply-LaunchIniInteractive $existing $pluginPath
    if ($null -ne $newIni) {
        if ($null -ne $rawIni) {
            $stamp = (Get-Date).ToString('yyyyMMdd-HHmmss')
            $bak = "launch.ini.bak-$stamp"
            Ftp-Upload $baseUrl "/$vol/$bak" $rawIni $user $pass
            Write-Host (Msg "Backed up existing launch.ini -> $bak" "Backup criado do launch.ini -> $bak")
        }
        Ftp-Upload $baseUrl "/$vol/launch.ini" ($latin1.GetBytes($newIni)) $user $pass
    }
}

function Install-ViaUsb([hashtable]$Files) {
    $drives = @([System.IO.DriveInfo]::GetDrives() | Where-Object { $_.IsReady -and $_.Name -ne 'C:\' })
    if ($drives.Count -gt 0) {
        Write-Host ''
        Write-Host (Msg 'Detected drives:' 'Drives encontrados:')
        for ($i = 0; $i -lt $drives.Count; $i++) {
            $d = $drives[$i]
            $gb = [math]::Round($d.TotalSize / 1GB, 1)
            $lbl = if ($d.VolumeLabel) { $d.VolumeLabel } else { 'No Label' }
            Write-Host "  [$($i + 1)] $($d.Name)  ($lbl - ${gb} GB)"
        }
    }
    $raw = (Read-Host (Msg 'Enter drive number or full path (e.g. E:\)' 'Digite o numero do drive ou caminho completo (ex.: E:\)')).Trim()
    if (-not $raw) { Write-Host (Msg 'Cancelled.' 'Cancelado.'); return }

    if ($raw -match '^\d+$' -and [int]$raw -ge 1 -and [int]$raw -le $drives.Count) {
        $target = $drives[[int]$raw - 1].Name
    } elseif ($raw -match '^[A-Za-z]:?$') {
        $target = "$($raw.Substring(0,1).ToUpper()):\"
    } else {
        $target = $raw
    }

    if (-not (Test-Path -LiteralPath $target -PathType Container)) {
        throw (Msg "Path does not exist: $target" "Caminho nao existe: $target")
    }

    Write-Host ''
    Write-Host (Msg "How will this drive be mounted on the Xbox 360?" "Como este disco sera montado no Xbox 360?")
    Write-Host (Msg "  [1] Usb:\ (USB drive / external HDD - recommended)" "  [1] Usb:\ (Pendrive / HD externo USB - recomendado)")
    Write-Host (Msg "  [2] Hdd:\ (Internal Xbox 360 HDD)" "  [2] Hdd:\ (HD interno do Xbox 360)")
    $pfxAns = (Read-Host (Msg 'Choice [1]' 'Opcao [1]')).Trim()
    $dlPrefix = if ($pfxAns -eq '2') { 'Hdd:' } else { 'Usb:' }

    foreach ($f in $RequiredFiles) {
        $dst = Join-Path $target ($f.Dest -replace '/', '\')
        $parent = Split-Path -Parent $dst
        if (-not (Test-Path -LiteralPath $parent)) { [void](New-Item -ItemType Directory -Path $parent -Force) }
        Write-Host (Msg "Copying $($f.Name) -> $dst" "Copiando $($f.Name) -> $dst")
        [System.IO.File]::WriteAllBytes($dst, $Files[$f.Name])
    }

    $latin1 = [System.Text.Encoding]::GetEncoding(28591)
    $iniPath = Join-Path $target 'launch.ini'
    $rawIni = if (Test-Path -LiteralPath $iniPath -PathType Leaf) { [System.IO.File]::ReadAllBytes($iniPath) } else { $null }
    $existing = if ($null -ne $rawIni) { $latin1.GetString($rawIni) } else { $null }

    $pluginPath = "$dlPrefix\Apps\BTManager\bt360_proto.xex"
    $newIni = Apply-LaunchIniInteractive $existing $pluginPath
    if ($null -ne $newIni) {
        if ($null -ne $rawIni) {
            $stamp = (Get-Date).ToString('yyyyMMdd-HHmmss')
            $bak = "launch.ini.bak-$stamp"
            [System.IO.File]::WriteAllBytes((Join-Path $target $bak), $rawIni)
            Write-Host (Msg "Backed up existing launch.ini -> $bak" "Backup criado do launch.ini -> $bak")
        }
        [System.IO.File]::WriteAllBytes($iniPath, $latin1.GetBytes($newIni))
    }
}

try {
    $files = Load-ReleaseFiles
    Write-Host ''
    Write-Host (Msg 'Select installation method:' 'Escolha o modo de instalacao:')
    Write-Host (Msg '  [1] FTP over network (Aurora / Freestyle / XeXMenu)' '  [1] FTP pela rede (Aurora / Freestyle / XeXMenu)')
    Write-Host (Msg '  [2] USB drive / HDD connected to this PC' '  [2] Pendrive / HD USB conectado neste PC')
    while ($true) {
        $choice = (Read-Host (Msg 'Choice [1-2]' 'Opcao [1-2]')).Trim()
        if ($choice -eq '1') { Install-ViaFtp $files; break }
        if ($choice -eq '2') { Install-ViaUsb $files; break }
        Write-Host (Msg 'Invalid choice. Enter 1 or 2.' 'Opcao invalida. Digite 1 ou 2.') -ForegroundColor Yellow
    }
    Write-Host ''
    Write-Host (Msg 'Installation complete!' 'Instalacao concluida!') -ForegroundColor Green
    Write-Host (Msg 'Reboot your Xbox 360 to load bt360_proto.xex, then launch BTManager.xex.' 'Reinicie o Xbox 360 para carregar o bt360_proto.xex e depois abra o BTManager.xex.')
} catch {
    Write-Host ''
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
