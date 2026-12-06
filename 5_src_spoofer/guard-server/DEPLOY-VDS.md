# C4 Guard — VDS’e kurulum

Lisans sunucusunu VDS’te çalıştırırsan müşteri PC’lerinde `127.0.0.1` kullanmana gerek kalmaz.

## 1. Dosyaları VDS’e at

Windows’tan örnek (PowerShell, kendi IP’n):

```powershell
scp -r C:\Users\C4\Desktop\spoof\5_src_spoofer\guard-server root@VDS_IP:/opt/c4-guard
```

WinSCP / FileZilla ile `guard-server` klasörünü `/opt/c4-guard` altına da kopyalayabilirsin.

## 2. VDS’te Node.js (Ubuntu/Debian)

```bash
curl -fsSL https://deb.nodesource.com/setup_20.x | sudo -E bash -
sudo apt install -y nodejs
cd /opt/c4-guard
npm install --production
```

## 3. Gizli admin token

```bash
sudo nano /opt/c4-guard/.env
```

İçerik:

```env
GUARD_ADMIN_TOKEN=uzun-gizli-token-buraya
GUARD_PORT=4789
GUARD_HOST=127.0.0.1
```

`GUARD_HOST=127.0.0.1` → sunucu sadece localhost’ta dinler; dış dünya **nginx** üzerinden girer (önerilen).

## 4. systemd ile sürekli çalıştır

```bash
sudo nano /etc/systemd/system/c4-guard.service
```

```ini
[Unit]
Description=C4 License Guard
After=network.target

[Service]
Type=simple
WorkingDirectory=/opt/c4-guard
EnvironmentFile=/opt/c4-guard/.env
ExecStart=/usr/bin/node /opt/c4-guard/src/server.js
Restart=always
RestartSec=3

[Install]
WantedBy=multi-user.target
```

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now c4-guard
sudo systemctl status c4-guard
```

Log: `journalctl -u c4-guard -f`

## 5. Nginx + HTTPS (domain örn. `guard.senin-domain.com`)

```bash
sudo apt install -y nginx certbot python3-certbot-nginx
sudo nano /etc/nginx/sites-available/c4-guard
```

```nginx
server {
    listen 80;
    server_name guard.senin-domain.com;

    location / {
        proxy_pass http://127.0.0.1:4789;
        proxy_http_version 1.1;
        proxy_set_header Host $host;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
        proxy_set_header X-Forwarded-Proto $scheme;
    }
}
```

```bash
sudo ln -s /etc/nginx/sites-available/c4-guard /etc/nginx/sites-enabled/
sudo nginx -t && sudo systemctl reload nginx
sudo certbot --nginx -d guard.senin-domain.com
```

DNS: `guard` A kaydı → VDS IP.

Test:

```bash
curl https://guard.senin-domain.com/api/v1/health
```

## 6. Müşteri / C4 ayarı

**A)** Her PC’de (veya sadece testte):

`C:\ProgramData\FeloniousSpoofer\guard.ini`

```ini
api_url=https://guard.senin-domain.com
```

**B)** Hepsinde varsayılan olsun diye derlemeden önce `app\guard.h`:

```c
#define C4_GUARD_DEFAULT_API L"https://guard.senin-domain.com"
```

Sonra `app\build.bat` → dağıtacağın `C4.exe`.

> `api_url` sonunda `/` olmasa da olur; port yazma (443 HTTPS).

## 7. Admin panel

Tarayıcı: `https://guard.senin-domain.com/admin/`  
**Admin API token** = `.env` içindeki `GUARD_ADMIN_TOKEN` → Create license → key’i müşteriye ver.

## 8. Yedek

Lisanslar: `/opt/c4-guard/data/licenses.json` — düzenli kopyala.

## Hızlı kontrol listesi

| Adım | Tamam |
|------|--------|
| `curl` health HTTPS 200 | |
| Panelden key oluştur | |
| Müşteri `guard.ini` veya gömülü API URL | |
| VDS firewall 80/443 açık | |
| `GUARD_ADMIN_TOKEN` güçlü | |