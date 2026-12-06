#include "gui_lang.h"
#include "transport.h"
#include <stdio.h>
#include <wchar.h>

static GUI_LANG g_Lang = GUI_LANG_EN;

static const wchar_t* const kEn[GUI_STR_COUNT] = {
    L"C4",
    L"HARDWARE IDENTITY SUITE",
    L"PERMANENT IDENTIFIERS.  REVERSIBLE BY DESIGN.",
    L"TOTAL IDENTITY CONTROL",
    L"Rewrite disks, firmware, BIOS identity/UUID, network MACs and Windows identity - with a verified path back.",
    L"THE VECTORS",
    L"Choose exactly what gets rewritten.",
    L"OPERATION LOG",
    L"LOCAL ENGINE",
    L"Runtime writes are session-scoped.\r\nPersistent writes restore from protected journals.",
    L"C4  /  IDENTITY SUITE",
    L"TESTED BUILDS. CLEAN RESTORES.",
    L"SCAN", L"APPLY", L"VERIFY", L"RESTORE", L"DISABLE",
    L"SELF-TEST", L"CLEAR", L"AC CHECK", L"AC CLEAN", L"GAME FIX",
    L"Physical disk serials",
    L"SMBIOS identity + UUID",
    L"BIOS registry identity",
    L"Network adapter MACs + permanent",
    L"Windows MachineGuid",
    L"Windows machine SID",
    L"Windows ProductId",
    L"GPU OS identity",
    L"Monitor EDID override",
    L"Windows install identity",
    L"NTFS volume serial (install drive, e.g. C:):",
    L"Allow Windows system volume (required for C:)",
    L"READY - START WITH SCAN OR SELF-TEST",
    L"RUNNING - KEEP C4 OPEN",
    L"COMPLETE - NO ISSUES REPORTED",
    L"ATTENTION - REVIEW THE OPERATION LOG",
    L"Could not start the operation.",
    L"C4",
    L"Select at least one vector to apply.",
    L"Enter a volume drive letter from C to Z.",
    L"CONFIRM APPLY",
    L"Apply the selected identity vectors?\r\n\r\n"
    L"Originals and replacements are saved to:\r\n"
    L"%ProgramData%\\FeloniousSpoofer\\backup.dat\r\n\r\n"
    L"Network adapters and monitors will restart briefly. Keep the "
    L"backup until restore verifies every original.",
    L"CONFIRM RESTORE",
    L"Restore every recorded original value?\r\n\r\n"
    L"Unexpected third-party changes will be left untouched.",
    L"CONFIRM AC CLEAN",
    L"Stop Razer Cortex, GCC, DPI tools and remove known vulnerable\r\n"
    L"kernel drivers (BYOVD list)?\r\n\r\n"
    L"ndisrd / WinpkFilter is not touched.",
    L"CONFIRM GAME FIX",
    L"This runs fix.bat: it removes Steam, ROB RUN, Easy Anti-Cheat,\r\n"
    L"related drivers, folders, and uninstall entries.\r\n\r\n"
    L"This cannot be undone from C4. Continue?",
    L"C4",
    L"An operation is still running. Keep C4 open until it finishes.",
    L"Language",
    L"C4 - License",
    L"C4",
    L"License validation",
    L"C4  /  protected launcher",
    L"HARDWARE ID",
    L"LICENSE KEY",
    L"Enter the license key you received to continue.",
    L"Activate",
    L"Exit",
    L"Copy HWID",
    L"Contacting license server...",
    L"License server unreachable. On another PC, 127.0.0.1 does not work - set api_url to your server IP or domain in guard.ini.",
    L"License denied. Key invalid, expired, or bound to another PC.",
    L"License activated.",
    L"Could not save the license on this PC.",
    L"Enter a license key.",
    L"HWID copied to clipboard."
};

static const wchar_t* const kTr[GUI_STR_COUNT] = {
    L"C4",
    L"DONANIM KIMLIGI ARACI",
    L"KALICI KIMLIKLER.  TASARIM GEREI ALINABILIR.",
    L"TAM KIMLIK KONTROLU",
    L"Disk, firmware, BIOS/UUID, ag MAC ve Windows kimligini degistir - dogrulanmis geri yukleme ile.",
    L"VEKTORLER",
    L"Neyin degisecegini sec.",
    L"ISLEM GUNLUGU",
    L"YEREL MOTOR",
    L"Oturum yazilari gecicidir.\r\nKalici yazilar korunan gunluklerden geri yuklenir.",
    L"C4  /  KIMLIK ARACI",
    L"TEST EDILMIS SURUMLER. TEMIZ GERI YUKLEME.",
    L"TARA", L"UYGULA", L"DOGRULA", L"GERI AL", L"KAPAT",
    L"TEST", L"TEMIZLE", L"AC KONTROL", L"AC TEMIZLE", L"OYUN FIX",
    L"Fiziksel disk seri numaralari",
    L"SMBIOS kimlik + UUID",
    L"BIOS kayit kimligi",
    L"Ag karti MAC (kalici dahil)",
    L"Windows MachineGuid",
    L"Windows makine SID",
    L"Windows ProductId",
    L"GPU isletim sistemi kimligi",
    L"Monitor EDID override",
    L"Windows kurulum kimligi (kayit; surucu harfi degil)",
    L"NTFS birim seri (kurulum surucusu, ornek C:):",
    L"Windows sistem birimine izin ver (C: icin zorunlu)",
    L"HAZIR - TARA VEYA TEST ILE BASLA",
    L"CALISIYOR - C4 ACIL KALSIN",
    L"TAMAMLANDI - SORUN RAPORLANMADI",
    L"DIKKAT - ISLEM GUNLUGUNU INCELE",
    L"Islem baslatilamadi.",
    L"C4",
    L"Uygulamak icin en az bir vektor sec.",
    L"C ile Z arasinda bir surucu harfi gir.",
    L"UYGULAMAYI ONAYLA",
    L"Secili kimlik vektorleri uygulansin mi?\r\n\r\n"
    L"Orijinaller ve yedekler su konuma kaydedilir:\r\n"
    L"%ProgramData%\\FeloniousSpoofer\\backup.dat\r\n\r\n"
    L"Ag kartlari ve monitorler kisa sureligine yeniden baslar. Geri yukleme "
    L"dogrulanana kadar yedeği sakla.",
    L"GERI YUKLEMEYI ONAYLA",
    L"Kayitli tum orijinal degerler geri yuklensin mi?\r\n\r\n"
    L"Beklenmeyen ucuncu parti degisikliklere dokunulmaz.",
    L"AC TEMIZLIGI ONAYLA",
    L"Razer Cortex, GCC, DPI araclari kapatilsin ve bilinen savunmasiz\r\n"
    L"kernel suruculeri (BYOVD) kaldirilsin mi?\r\n\r\n"
    L"ndisrd / WinpkFilter'a dokunulmaz.",
    L"OYUN FIX ONAYLA",
    L"fix.bat calisir: Steam, ROB RUN, Easy Anti-Cheat,\r\n"
    L"ilgili suruculer, klasorler ve uninstall kayitlari silinir.\r\n\r\n"
    L"Bu C4'ten geri alinamaz. Devam?",
    L"C4",
    L"Islem suruyor. Bitene kadar C4 acik kalsin.",
    L"Dil",
    L"C4 - Lisans",
    L"C4",
    L"Lisans dogrulama",
    L"C4  /  korumali baslatici",
    L"DONANIM KIMLIGI",
    L"LISANS ANAHTARI",
    L"Devam etmek icin size verilen lisans anahtarini girin.",
    L"Aktif et",
    L"Cikis",
    L"HWID kopyala",
    L"Lisans sunucusuna baglaniliyor...",
    L"Lisans sunucusuna ulasilamadi. Baska PC'de 127.0.0.1 calismaz - guard.ini icinde sunucu IP/domain yaz.",
    L"Lisans reddedildi. Gecersiz, suresi dolmus veya baska PC'ye bagli.",
    L"Lisans aktif edildi.",
    L"Lisans bu bilgisayara kaydedilemedi.",
    L"Lisans anahtari girin.",
    L"HWID panoya kopyalandi."
};

const wchar_t* gui_string(GUI_TX id)
{
    if ((unsigned)id >= GUI_STR_COUNT)
        return L"";
    return g_Lang == GUI_LANG_TR ? kTr[id] : kEn[id];
}

GUI_LANG gui_lang_get(void)
{
    return g_Lang;
}

void gui_lang_set(GUI_LANG lang)
{
    if (lang != GUI_LANG_EN && lang != GUI_LANG_TR)
        lang = GUI_LANG_EN;
    g_Lang = lang;
}

void gui_lang_load(void)
{
    wchar_t state[MAX_PATH * 2];
    wchar_t path[MAX_PATH * 4];
    FILE* file;
    char buffer[16];

    gui_lang_set(GUI_LANG_EN);
    if (!rs_state_directory(state, _countof(state)))
        return;
    _snwprintf_s(path, _countof(path), _TRUNCATE, L"%s\\gui.lang", state);
    file = _wfopen(path, L"r");
    if (!file)
        return;
    if (fgets(buffer, (int)sizeof(buffer), file)) {
        if (buffer[0] == 't' || buffer[0] == 'T')
            gui_lang_set(GUI_LANG_TR);
    }
    fclose(file);
}

void gui_lang_save(void)
{
    wchar_t state[MAX_PATH * 2];
    wchar_t path[MAX_PATH * 4];
    FILE* file;

    if (!rs_state_directory(state, _countof(state)))
        return;
    _snwprintf_s(path, _countof(path), _TRUNCATE, L"%s\\gui.lang", state);
    file = _wfopen(path, L"w");
    if (!file)
        return;
    fputs(g_Lang == GUI_LANG_TR ? "tr\n" : "en\n", file);
    fclose(file);
}