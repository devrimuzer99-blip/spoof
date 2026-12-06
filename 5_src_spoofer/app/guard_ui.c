#include "guard.h"
#include "guard_internal.h"
#include "gui_lang.h"
#include "resources.h"
#include <commctrl.h>
#include <dwmapi.h>
#include <stdio.h>
#include <string.h>
#include <uxtheme.h>
#include <wchar.h>

#define ID_GUARD_KEY      5002
#define ID_GUARD_ACTIVATE 5003
#define ID_GUARD_STATUS   5005
#define ID_GUARD_EXIT     5006
#define RS_GUARD_HOVER_TIMER 42

#define C_BG       RGB(5, 5, 6)
#define C_BG2      RGB(11, 8, 7)
#define C_SURFACE  RGB(20, 12, 9)
#define C_RAISED   RGB(36, 21, 15)
#define C_LINE     RGB(58, 36, 24)
#define C_GOLD     RGB(232, 180, 90)
#define C_ORANGE   RGB(255, 90, 0)
#define C_ERR      RGB(255, 70, 85)
#define C_INK      RGB(245, 233, 220)
#define C_MUTE     RGB(205, 185, 168)
#define C_DARKTEXT RGB(8, 9, 13)

typedef struct RS_GUARD_UI_CTX {
    HINSTANCE instance;
    HWND hwnd;
    HWND key_edit;
    HWND status;
    HWND hot;
    HBRUSH bg_brush;
    HBRUSH edit_brush;
    HFONT title_font;
    HFONT hero_font;
    HFONT eyebrow_font;
    HFONT body_font;
    HFONT button_font;
    HFONT mono_font;
    HBITMAP logo;
    BITMAP logo_info;
    UINT dpi;
    COLORREF status_color;
    int success;
    RECT card;
} RS_GUARD_UI_CTX;

static int gs(RS_GUARD_UI_CTX* ctx, int value)
{
    return MulDiv(value, (int)ctx->dpi, 96);
}

static COLORREF guard_blend(COLORREF fg, COLORREF bg, int percent)
{
    int f = percent;
    int b = 100 - percent;
    return RGB(
        (GetRValue(fg) * f + GetRValue(bg) * b) / 100,
        (GetGValue(fg) * f + GetGValue(bg) * b) / 100,
        (GetBValue(fg) * f + GetBValue(bg) * b) / 100);
}

static void guard_load_font_resource(int id)
{
    HRSRC resource = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    HGLOBAL loaded;
    PVOID data;
    DWORD size;
    DWORD count = 0;
    if (!resource)
        return;
    loaded = LoadResource(NULL, resource);
    data = loaded ? LockResource(loaded) : NULL;
    size = SizeofResource(NULL, resource);
    if (data && size)
        AddFontMemResourceEx(data, size, NULL, &count);
}

static void guard_make_fonts(RS_GUARD_UI_CTX* ctx)
{
    int d = (int)ctx->dpi;
    ctx->title_font = CreateFontW(-MulDiv(36, d, 96), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Barlow Condensed");
    ctx->hero_font = CreateFontW(-MulDiv(22, d, 96), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Barlow Condensed");
    ctx->eyebrow_font = CreateFontW(-MulDiv(10, d, 96), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Inter");
    ctx->body_font = CreateFontW(-MulDiv(13, d, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Inter");
    ctx->button_font = CreateFontW(-MulDiv(15, d, 96), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Barlow Condensed");
    ctx->mono_font = CreateFontW(-MulDiv(11, d, 96), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
}

static void guard_font(HWND control, HFONT font)
{
    if (control && font)
        SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
}

static void guard_panel(HDC dc, int x, int y, int w, int h, COLORREF fill,
    COLORREF border, int radius)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ old_b = SelectObject(dc, brush);
    HGDIOBJ old_p = SelectObject(dc, pen);
    RoundRect(dc, x, y, x + w, y + h, radius, radius);
    SelectObject(dc, old_b);
    SelectObject(dc, old_p);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void guard_text(HDC dc, HFONT font, COLORREF color,
    const wchar_t* text, int x, int y, int w, int h, UINT format)
{
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = x + w;
    rect.bottom = y + h;
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &rect, format);
}

static void guard_logo(RS_GUARD_UI_CTX* ctx, HDC dc, int x, int y, int height)
{
    HDC mem;
    HGDIOBJ old;
    int width;
    if (!ctx->logo)
        return;
    width = MulDiv(height, ctx->logo_info.bmWidth, ctx->logo_info.bmHeight);
    mem = CreateCompatibleDC(dc);
    old = SelectObject(mem, ctx->logo);
    SetStretchBltMode(dc, HALFTONE);
    StretchBlt(dc, x, y, width, height, mem, 0, 0,
        ctx->logo_info.bmWidth, ctx->logo_info.bmHeight, SRCCOPY);
    SelectObject(mem, old);
    DeleteDC(mem);
}

static void guard_trim_key(wchar_t* key)
{
    size_t start = 0;
    size_t end;
    size_t i;

    while (key[start] == L' ' || key[start] == L'\t')
        ++start;
    if (start)
        memmove(key, key + start, (wcslen(key + start) + 1) * sizeof(wchar_t));
    end = wcslen(key);
    while (end > 0 && (key[end - 1] == L' ' || key[end - 1] == L'\t'))
        --end;
    key[end] = L'\0';
    for (i = 0; key[i]; ++i) {
        if (key[i] >= L'a' && key[i] <= L'z')
            key[i] = (wchar_t)(key[i] - L'a' + L'A');
    }
}

static void guard_set_status(RS_GUARD_UI_CTX* ctx, const wchar_t* text, COLORREF color)
{
    if (!ctx->status)
        return;
    ctx->status_color = color;
    SetWindowTextW(ctx->status, text ? text : L"");
    InvalidateRect(ctx->status, NULL, TRUE);
}

static void guard_layout(RS_GUARD_UI_CTX* ctx)
{
    RECT client;
    int margin = gs(ctx, 28);
    int card_top = gs(ctx, 118);
    int card_w;
    int inner;
    int y;

    GetClientRect(ctx->hwnd, &client);
    card_w = client.right - margin * 2;
    ctx->card.left = margin;
    ctx->card.top = card_top;
    ctx->card.right = margin + card_w;
    ctx->card.bottom = client.bottom - gs(ctx, 44);
    inner = card_w - gs(ctx, 40);
    y = ctx->card.top + gs(ctx, 22);

    if (ctx->key_edit) {
        SetWindowPos(ctx->key_edit, NULL,
            ctx->card.left + gs(ctx, 20), y + gs(ctx, 18),
            inner, gs(ctx, 34), SWP_NOZORDER);
        y += gs(ctx, 58);
    }
    if (ctx->status) {
        SetWindowPos(ctx->status, NULL,
            ctx->card.left + gs(ctx, 20), y,
            inner, gs(ctx, 36), SWP_NOZORDER);
        y += gs(ctx, 42);
    }
    SetWindowPos(GetDlgItem(ctx->hwnd, ID_GUARD_ACTIVATE), NULL,
        ctx->card.left + gs(ctx, 20), y,
        inner, gs(ctx, 46), SWP_NOZORDER);
    y += gs(ctx, 54);
    SetWindowPos(GetDlgItem(ctx->hwnd, ID_GUARD_EXIT), NULL,
        ctx->card.left + gs(ctx, 20), y,
        inner, gs(ctx, 32), SWP_NOZORDER);

    InvalidateRect(ctx->hwnd, NULL, TRUE);
}

static void guard_paint(RS_GUARD_UI_CTX* ctx)
{
    PAINTSTRUCT ps;
    HDC dc;
    RECT client;
    int title_x;
    int margin = gs(ctx, 28);

    dc = BeginPaint(ctx->hwnd, &ps);
    GetClientRect(ctx->hwnd, &client);
    FillRect(dc, &client, ctx->bg_brush);
    {
        RECT header = { 0, 0, client.right, gs(ctx, 120) };
        HBRUSH header_brush = CreateSolidBrush(C_BG2);
        FillRect(dc, &header, header_brush);
        DeleteObject(header_brush);
    }

    {
        RECT gold = { 0, 0, client.right, gs(ctx, 2) };
        RECT orange = { client.right - gs(ctx, 160), 0, client.right, gs(ctx, 2) };
        HBRUSH gb = CreateSolidBrush(C_GOLD);
        HBRUSH ob = CreateSolidBrush(C_ORANGE);
        FillRect(dc, &gold, gb);
        FillRect(dc, &orange, ob);
        DeleteObject(gb);
        DeleteObject(ob);
    }

    guard_logo(ctx, dc, margin, gs(ctx, 20), gs(ctx, 48));
    title_x = margin + gs(ctx, 62);
    guard_text(dc, ctx->title_font, C_GOLD, gui_string(GUI_STR_GUARD_TITLE),
        title_x, gs(ctx, 16), gs(ctx, 120), gs(ctx, 40),
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    guard_text(dc, ctx->hero_font, C_INK, gui_string(GUI_STR_GUARD_SUBTITLE),
        title_x, gs(ctx, 48), client.right - title_x - margin, gs(ctx, 28),
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    guard_text(dc, ctx->body_font, C_MUTE, gui_string(GUI_STR_GUARD_FOOTER),
        margin, client.bottom - gs(ctx, 28), client.right - margin * 2, gs(ctx, 20),
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    guard_panel(dc, ctx->card.left, ctx->card.top,
        ctx->card.right - ctx->card.left, ctx->card.bottom - ctx->card.top,
        C_SURFACE, C_LINE, gs(ctx, 14));

    {
        int x = ctx->card.left + gs(ctx, 20);
        int w = ctx->card.right - ctx->card.left - gs(ctx, 40);
        int y_key = ctx->card.top + gs(ctx, 22);
        guard_text(dc, ctx->eyebrow_font, C_GOLD, gui_string(GUI_STR_GUARD_KEY_LABEL),
            x, y_key, w, gs(ctx, 16), DT_LEFT | DT_BOTTOM | DT_SINGLELINE);
        guard_text(dc, ctx->body_font, C_MUTE, gui_string(GUI_STR_GUARD_HINT),
            x, ctx->card.bottom - gs(ctx, 52), w, gs(ctx, 36),
            DT_LEFT | DT_WORDBREAK);
    }

    EndPaint(ctx->hwnd, &ps);
}

static void guard_draw_button(RS_GUARD_UI_CTX* ctx, const DRAWITEMSTRUCT* item)
{
    HDC dc = item->hDC;
    RECT rect = item->rcItem;
    int id = (int)item->CtlID;
    int primary = id == ID_GUARD_ACTIVATE;
    int hover = ctx->hot == item->hwndItem;
    int pressed = (item->itemState & ODS_SELECTED) != 0;
    COLORREF fill;
    COLORREF border;
    COLORREF text;
    wchar_t label[64];

    if (primary) {
        fill = hover ? RGB(244, 199, 116) : C_GOLD;
        border = C_GOLD;
        text = C_DARKTEXT;
    } else if (id == ID_GUARD_EXIT) {
        fill = hover ? C_RAISED : C_BG2;
        border = hover ? guard_blend(C_GOLD, C_LINE, 55) : C_LINE;
        text = C_MUTE;
    } else {
        fill = hover ? C_RAISED : C_BG2;
        border = hover ? guard_blend(C_GOLD, C_LINE, 55) : C_LINE;
        text = C_INK;
    }
    if (pressed) {
        rect.top += gs(ctx, 1);
        rect.bottom += gs(ctx, 1);
    }
    guard_panel(dc, rect.left, rect.top, rect.right - rect.left,
        rect.bottom - rect.top, fill, border, gs(ctx, id == ID_GUARD_ACTIVATE ? 10 : 8));
    GetWindowTextW(item->hwndItem, label, _countof(label));
    guard_text(dc, ctx->button_font, text, label,
        rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static int guard_activate(RS_GUARD_UI_CTX* ctx)
{
    wchar_t api[512];
    wchar_t hwid[128];
    wchar_t key[128];
    RS_GUARD_VALIDATE_RESULT online;

    GetWindowTextW(ctx->key_edit, key, _countof(key));
    guard_trim_key(key);
    if (!key[0]) {
        guard_set_status(ctx, gui_string(GUI_STR_GUARD_KEY_EMPTY), C_ERR);
        return 0;
    }
    rs_guard_hwid(hwid, _countof(hwid));
    rs_guard_config_api(api, _countof(api));
    guard_set_status(ctx, gui_string(GUI_STR_GUARD_CHECKING), C_GOLD);
    UpdateWindow(ctx->hwnd);

    if (!rs_guard_validate_online(api, key, hwid, &online)) {
        wchar_t detail[512];
        _snwprintf_s(detail, _countof(detail), _TRUNCATE,
            L"%s\r\napi_url=%s",
            gui_string(GUI_STR_GUARD_NET_FAIL), api);
        guard_set_status(ctx, detail, C_ERR);
        return 0;
    }
    if (!online.ok) {
        guard_set_status(ctx,
            online.message[0] ? online.message : gui_string(GUI_STR_GUARD_DENIED),
            C_ERR);
        return 0;
    }
    if (!rs_guard_write_session(hwid, key, online.token, online.expires)) {
        guard_set_status(ctx, gui_string(GUI_STR_GUARD_STORE_FAIL), C_ERR);
        return 0;
    }
    guard_set_status(ctx,
        online.message[0] ? online.message : gui_string(GUI_STR_GUARD_OK),
        C_GOLD);
    ctx->success = 1;
    return 1;
}

static void guard_update_hot(RS_GUARD_UI_CTX* ctx)
{
    POINT pt;
    HWND under;
    HWND prev = ctx->hot;

    GetCursorPos(&pt);
    ScreenToClient(ctx->hwnd, &pt);
    under = ChildWindowFromPointEx(ctx->hwnd, pt, CWP_SKIPINVISIBLE);
    if (under && under != ctx->hwnd) {
        wchar_t cls[16];
        int id = GetDlgCtrlID(under);
        if (id == ID_GUARD_ACTIVATE || id == ID_GUARD_EXIT)
            ctx->hot = under;
        else
            ctx->hot = NULL;
        GetClassNameW(under, cls, _countof(cls));
        (void)cls;
    } else {
        ctx->hot = NULL;
    }
    if (prev != ctx->hot) {
        if (prev)
            InvalidateRect(prev, NULL, TRUE);
        if (ctx->hot)
            InvalidateRect(ctx->hot, NULL, TRUE);
    }
}

static LRESULT CALLBACK guard_wndproc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    RS_GUARD_UI_CTX* ctx = (RS_GUARD_UI_CTX*)GetWindowLongPtrW(window, GWLP_USERDATA);

    switch (message) {
    case WM_CREATE: {
        CREATESTRUCTW* create = (CREATESTRUCTW*)lparam;
        INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };

        ctx = (RS_GUARD_UI_CTX*)create->lpCreateParams;
        ctx->hwnd = window;
        ctx->status_color = C_MUTE;
        SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR)ctx);
        ctx->dpi = GetDpiForWindow(window);
        if (!ctx->dpi)
            ctx->dpi = 96;
        InitCommonControlsEx(&icc);

        guard_load_font_resource(RS_RCDATA_FONT_DISPLAY);
        guard_load_font_resource(RS_RCDATA_FONT_DISPLAY_SEMIBOLD);
        guard_load_font_resource(RS_RCDATA_FONT_BODY);
        guard_make_fonts(ctx);
        ctx->bg_brush = CreateSolidBrush(C_BG);
        ctx->edit_brush = CreateSolidBrush(C_BG2);
        ctx->logo = LoadImageW(ctx->instance, MAKEINTRESOURCEW(RS_BITMAP_LOGO),
            IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
        if (ctx->logo)
            GetObject(ctx->logo, sizeof(ctx->logo_info), &ctx->logo_info);

        ctx->key_edit = CreateWindowExW(0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_BORDER,
            0, 0, 10, 10, window, (HMENU)ID_GUARD_KEY, ctx->instance, NULL);
        ctx->status = CreateWindowExW(0, L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP,
            0, 0, 10, 10, window, (HMENU)ID_GUARD_STATUS, ctx->instance, NULL);
        CreateWindowExW(0, L"BUTTON", gui_string(GUI_STR_GUARD_ACTIVATE),
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW | BS_DEFPUSHBUTTON,
            0, 0, 10, 10, window, (HMENU)ID_GUARD_ACTIVATE, ctx->instance, NULL);
        CreateWindowExW(0, L"BUTTON", gui_string(GUI_STR_GUARD_EXIT),
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            0, 0, 10, 10, window, (HMENU)ID_GUARD_EXIT, ctx->instance, NULL);

        guard_font(ctx->key_edit, ctx->mono_font);
        guard_font(ctx->status, ctx->body_font);
        SetWindowTheme(ctx->key_edit, L"DarkMode_CFD", NULL);

        guard_layout(ctx);
        SetTimer(window, RS_GUARD_HOVER_TIMER, 80, NULL);
        return 0;
    }
    case WM_SIZE:
        if (ctx)
            guard_layout(ctx);
        return 0;
    case WM_TIMER:
        if (wparam == RS_GUARD_HOVER_TIMER && ctx)
            guard_update_hot(ctx);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        if (ctx)
            guard_paint(ctx);
        return 0;
    case WM_DRAWITEM:
        if (ctx)
            guard_draw_button(ctx, (const DRAWITEMSTRUCT*)lparam);
        return TRUE;
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wparam;
        HWND ctl = (HWND)lparam;
        if (!ctx)
            break;
        SetBkMode(dc, TRANSPARENT);
        if (ctl == ctx->status) {
            SetTextColor(dc, ctx->status_color);
        } else {
            SetTextColor(dc, C_MUTE);
        }
        return (LRESULT)GetStockObject(NULL_BRUSH);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wparam;
        if (!ctx)
            break;
        SetBkColor(dc, C_BG2);
        SetTextColor(dc, C_INK);
        return (LRESULT)ctx->edit_brush;
    }
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_GUARD_ACTIVATE:
            if (guard_activate(ctx))
                PostMessageW(window, WM_CLOSE, 0, 0);
            return 0;
        case ID_GUARD_EXIT:
            ctx->success = 0;
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        KillTimer(window, RS_GUARD_HOVER_TIMER);
        if (ctx) {
            if (ctx->title_font) DeleteObject(ctx->title_font);
            if (ctx->hero_font) DeleteObject(ctx->hero_font);
            if (ctx->eyebrow_font) DeleteObject(ctx->eyebrow_font);
            if (ctx->body_font) DeleteObject(ctx->body_font);
            if (ctx->button_font) DeleteObject(ctx->button_font);
            if (ctx->mono_font) DeleteObject(ctx->mono_font);
            if (ctx->bg_brush) DeleteObject(ctx->bg_brush);
            if (ctx->edit_brush) DeleteObject(ctx->edit_brush);
            if (ctx->logo) DeleteObject(ctx->logo);
        }
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int rs_guard_ensure_ui(HINSTANCE instance)
{
#if C4_GUARD_DISABLED
    (void)instance;
    return 1;
#else
    RS_GUARD_UI_CTX ctx;
    WNDCLASSEXW wc;
    HWND window;
    MSG msg;
    BOOL dark = TRUE;
    COLORREF caption = C_BG;
    COLORREF border = guard_blend(C_LINE, C_BG, 55);
    int corner = 2;

    gui_lang_load();
    if (rs_guard_ensure())
        return 1;

    ZeroMemory(&ctx, sizeof(ctx));
    ctx.instance = instance;
    ctx.dpi = 96;

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = guard_wndproc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"C4GuardLicense";
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(RS_ICON_APP));
    RegisterClassExW(&wc);

    {
        DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
        RECT frame = { 0, 0, gs(&ctx, 460), gs(&ctx, 460) };
        AdjustWindowRectEx(&frame, style, FALSE, WS_EX_APPWINDOW);
        window = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName,
            gui_string(GUI_STR_GUARD_WINDOW), style,
            CW_USEDEFAULT, CW_USEDEFAULT,
            frame.right - frame.left, frame.bottom - frame.top,
            NULL, NULL, instance, &ctx);
    }
    if (!window)
        return 0;

    DwmSetWindowAttribute(window, 20, &dark, sizeof(dark));
    DwmSetWindowAttribute(window, 35, &caption, sizeof(caption));
    DwmSetWindowAttribute(window, 34, &border, sizeof(border));
    DwmSetWindowAttribute(window, 33, &corner, sizeof(corner));

    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    SetForegroundWindow(window);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return ctx.success;
#endif /* !C4_GUARD_DISABLED */
}