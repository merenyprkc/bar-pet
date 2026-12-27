// Bar pet: pixel-art pets that live on the WinRust bar (or the Windows taskbar).
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>
#include <wchar.h>
#include "world.h"

#define CLS L"BarPetStrip"
#define SETCLS L"BarPetSettings"
enum { CMD_SETTINGS = 1, CMD_BALL, CMD_CLOSE };
enum { PL_TOP, PL_INSIDE };
enum { NAME_HOVER, NAME_ALWAYS, NAME_NEVER };
static World W;
static int g_size, g_place, g_names; // size 0 = automatic
static UINT CMD;
static HWND strip, settings;
static HINSTANCE inst;

// ---------------------------------------------------------------- the saved pets
static void ini_path(WCHAR *p) {
    WCHAR d[MAX_PATH] = L"";
    if (GetEnvironmentVariableW(L"APPDATA", d, MAX_PATH) >= MAX_PATH) d[0] = 0;
    swprintf(p, MAX_PATH + 32, L"%ls\\BarPet", d);
    CreateDirectoryW(p, 0);
    wcscat(p, L"\\pets.ini");
}
static void save(void) {
    WCHAR p[MAX_PATH + 32], t[MAX_PATH + 40];
    ini_path(p); swprintf(t, MAX_PATH + 40, L"%ls.new", p);
    FILE *f = _wfopen(t, L"wb");
    if (!f) return;
    fprintf(f, "size = %d\nplace = %d\nnames = %d\n", g_size, g_place, g_names);
    for (int i = 0; i < W.n; i++) {
        char n[NAME_LEN * 4]; Pet *q = &W.pet[i];
        WideCharToMultiByte(CP_UTF8, 0, (WCHAR *)q->name, -1, n, sizeof n, 0, 0);
        fprintf(f, "pet = %s | %s | %s\n", SPEC[q->species].name, SPEC[q->species].coats[q->coat].name, n);
    }
    int ok = !ferror(f);
    if (fclose(f) == 0 && ok) MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING); else DeleteFileW(t);
}
static char *trim(char *s) { while (*s == ' ') s++; char *e = s + strlen(s); while (e > s && strchr(" \r\n", e[-1])) *--e = 0; return s; }
static int load(void) { // false: no file yet
    WCHAR p[MAX_PATH + 32]; ini_path(p);
    FILE *f = _wfopen(p, L"rb");
    if (!f) return 0;
    char l[400];
    while (fgets(l, sizeof l, f)) {
        char *v = strchr(l, '='); if (!v) continue; *v++ = 0;
        char *k = trim(l); v = trim(v);
        if (!strcmp(k, "size")) g_size = min(max(atoi(v), 0), 5);
        if (!strcmp(k, "place")) g_place = atoi(v) == 1;
        if (!strcmp(k, "names")) g_names = min(max(atoi(v), 0), 2);
        if (!strcmp(k, "pet")) {
            char *c = strchr(v, '|'), *n = c ? strchr(c + 1, '|') : 0; int s = 0, o = 0;
            if (c) *c++ = 0; if (n) *n++ = 0;
            for (int i = 0; i < SPECIES; i++) if (!_stricmp(SPEC[i].name, trim(v))) s = i;
            if (c) for (int i = 0; i < SPEC[s].ncoats; i++) if (!_stricmp(SPEC[s].coats[i].name, trim(c))) o = i;
            Pet *q = world_add(&W, s, o); WCHAR w[200] = L"";
            if (q && n) { MultiByteToWideChar(CP_UTF8, 0, trim(n), -1, w, 200); w[199] = 0; wcsncpy((WCHAR *)q->name, w, NAME_LEN - 1); }
        }
    }
    fclose(f);
    return 1;
}

// ---------------------------------------------------------------- where the bar is
typedef struct { RECT bar; int top, show; } Place;
static HWND bar_window(void) {
    HWND h = FindWindowW(L"topbar", 0);
    if (!h || !IsWindowVisible(h)) { HWND t = FindWindowW(L"Shell_TrayWnd", 0); if (t && IsWindowVisible(t)) h = t; }
    return h;
}
static int covered(RECT m) { // a fullscreen program is in front
    HWND f = GetForegroundWindow(); WCHAR c[64] = L""; RECT r;
    if (!f || !GetWindowRect(f, &r)) return 0;
    GetClassNameW(f, c, 64);
    if (!wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW") || !wcscmp(c, L"topbar") || !wcscmp(c, L"RustExplorer") || !wcsncmp(c, L"Shell_", 6) || f == GetDesktopWindow()) return 0;
    if (IsZoomed(f) && (GetWindowLongW(f, GWL_STYLE) & WS_CAPTION) == WS_CAPTION) return 0;
    return r.left <= m.left && r.top <= m.top && r.right >= m.right && r.bottom >= m.bottom;
}
static Place find_bar(HWND bar) {
    Place p = {0};
    MONITORINFO mi = {.cbSize = sizeof mi};
    HMONITOR mon = bar ? MonitorFromWindow(bar, MONITOR_DEFAULTTOPRIMARY) : MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY);
    GetMonitorInfoW(mon, &mi);
    RECT m = mi.rcMonitor, r;
    if (!bar) { r = mi.rcWork; r.top = r.bottom; r.bottom += 1; p.show = 1; } // no bar at all: the bottom of the desktop
    else {
        GetWindowRect(bar, &r);
        if (r.bottom - r.top > r.right - r.left) { r = mi.rcWork; r.top = r.bottom; r.bottom += 1; p.show = 1; } // a side bar: the bottom edge
        else {
            RECT v; int h = r.bottom - r.top;
            p.top = (r.top + r.bottom) / 2 < (m.top + m.bottom) / 2;
            p.show = IsWindowVisible(bar) && IntersectRect(&v, &r, &m) && (v.bottom - v.top) * 2 > h; // slid away: the pets go too
        }
    }
    if (covered(m)) p.show = 0;
    p.bar = r;
    return p;
}

// ---------------------------------------------------------------- the strip
static HDC memdc; static HBITMAP bmp; static Canvas cv;
static void canvas(int w, int h) {
    if (cv.px && cv.w == w && cv.h == h) return;
    if (!memdc) memdc = CreateCompatibleDC(0);
    BITMAPINFO bi = {.bmiHeader = {sizeof bi.bmiHeader, w, -h, 1, 32, BI_RGB}};
    void *bits; HBITMAP b = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (!b) return;
    SelectObject(memdc, b); if (bmp) DeleteObject(bmp);
    bmp = b; cv = (Canvas){bits, w, h};
}
static void tag(const Pet *p, int cx, int y, int scale, int below) { // the name on a small dark plate
    int n = (int)wcslen((WCHAR *)p->name); if (!n) return;
    static HDC dc; static HBITMAP tb; static uint32_t *tp; static HFONT f; static int fs;
    enum { TW = 400, TH = 64 };
    if (!dc) {
        dc = CreateCompatibleDC(0); BITMAPINFO bi = {.bmiHeader = {sizeof bi.bmiHeader, TW, -TH, 1, 32, BI_RGB}};
        tb = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&tp, 0, 0); if (!tb) return; SelectObject(dc, tb); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, 0xFFFFFF);
    }
    int px = min(max(scale * 6, 12), 28);
    if (fs != px) { HFONT o = f; f = CreateFontW(-px, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI"); SelectObject(dc, f); if (o) DeleteObject(o); fs = px; }
    SIZE z; GetTextExtentPoint32W(dc, (WCHAR *)p->name, n, &z);
    int w = min((int)z.cx + 10, TW), h = min((int)z.cy + 2, TH);
    memset(tp, 0, TW * TH * 4); TextOutW(dc, 5, 1, (WCHAR *)p->name, n); GdiFlush();
    int x = min(max(cx - w / 2, 0), max(cv.w - w, 0)); if (!below) y -= h;
    if (y < 0) y = 0;
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        if (y + j >= cv.h || x + i >= cv.w) continue;
        if ((i == 0 || i == w - 1) && (j == 0 || j == h - 1)) continue;
        int a = tp[j * TW + i] & 255, plate = 205, v = a + 28 * plate / 255 * (255 - a) / 255, al = a + plate * (255 - a) / 255; // premultiplied
        cv.px[(y + j) * cv.w + x + i] = (uint32_t)al << 24 | v << 16 | v << 8 | min(v + 6 * (255 - a) / 255, al);
    }
}
static int scale_for(const Place *p) {
    if (g_size) return g_size;
    int h = p->bar.bottom - p->bar.top;
    if (h < 8) h = GetSystemMetrics(SM_CYCAPTION) * 2;
    return p->top || g_place == PL_INSIDE ? max(h / 19, 1) : max((h + 8) / 22, 1);
}
static void tick(void) {
    static ULONGLONG last; static uint32_t seen; static int shown; static POINT at; static int placed, was_scale;
    ULONGLONG now = GetTickCount64(); float dt = last ? min(now - last, 100) / 1000.0f : 0.05f; last = now;
    HWND bar = bar_window(); Place p = find_bar(bar);
    if (!p.show || !W.n) { if (shown) { ShowWindow(strip, SW_HIDE); shown = 0; } if (!p.show) return; if (!W.n) return; }
    int s = scale_for(&p), inside = p.top || g_place == PL_INSIDE, tagh = 32 + s * 2, barh = p.bar.bottom - p.bar.top;
    int up = p.top ? 0 : (CH + 10) * s; // the room over the bar
    RECT r = {p.bar.left, p.bar.top - up, p.bar.right, inside ? p.bar.bottom + (p.top ? tagh : 0) : p.bar.top};
    int w = r.right - r.left, h = r.bottom - r.top, ground = p.top ? barh - 1 : inside ? up + barh - 1 : up;
    if (w < CW * s || h < 1) return; // no room to walk
    canvas(w, h); if (!cv.px || cv.w != w || cv.h != h) return; // no picture of this size: never draw past the old one
    float width = (float)w / s;
    if (placed && W.width != width) for (int i = 0; i < W.n; i++) { W.pet[i].x *= width / W.width; W.pet[i].target *= width / W.width; }
    if (!placed) for (int i = 0; i < W.n; i++) W.pet[i].x = width * (i + 1) / (W.n + 1);
    placed = 1; W.width = width; W.headroom = max((float)ground / s - 20, 0);
    POINT c; GetCursorPos(&c);
    for (int i = 0; i < W.n; i++) {
        Pet *q = &W.pet[i]; float dx = (c.x - r.left) / (float)s - q->x, dy = (ground + r.top - c.y) / (float)s - q->y;
        int over = dx > -11 && dx < 11 && dy > -2 && dy < 20;
        if (!over) q->hover = 0; else if (!q->hover) q->hover = q->act == A_SLEEP ? 2 : 1; // let it sleep
    }
    world_step(&W, dt);
    uint32_t look = world_look(&W, s) + g_names * 7919u;
    int moved = at.x != r.left || at.y != r.top || was_scale != s;
    if (bar) for (HWND a = GetWindow(strip, GW_HWNDPREV); a; a = GetWindow(a, GW_HWNDPREV)) if (a == bar) { SetWindowPos(strip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); break; }
    if (look == seen && !moved && shown) return;
    seen = look; at = (POINT){r.left, r.top}; was_scale = s;
    memset(cv.px, 0, (size_t)w * h * 4);
    world_draw(&W, &cv, s, ground);
    for (int i = 0; i < W.n; i++) {
        Pet *q = &W.pet[i];
        if (g_names == NAME_ALWAYS || (g_names == NAME_HOVER && q->hover)) tag(q, (int)(q->x * s), p.top ? barh + 2 : ground - (24 + (q->bubble ? 9 : 0)) * s - (int)(q->y * s), s, p.top);
    }
    SIZE z = {w, h}; POINT o = {0, 0}; BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(strip, 0, &at, &z, memdc, &o, 0, &bf, ULW_ALPHA);
    if (!shown) { ShowWindow(strip, SW_SHOWNOACTIVATE); SetWindowPos(strip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); shown = 1; }
}

// ---------------------------------------------------------------- the settings window
enum { ID_LIST = 100, ID_KIND, ID_COAT, ID_NAME, ID_ADD, ID_DEL, ID_SIZE, ID_PLACE, ID_NAMES, ID_BALL, ID_VIEW };
static HFONT ui; static int filling; static float dpi = 1; static HBRUSH face;
static HWND ctl(int id) { return GetDlgItem(settings, id); }
static int S_(int v) { return (int)(v * dpi + 0.5f); }
static void row_text(int i, WCHAR *t) { Pet *p = &W.pet[i]; swprintf(t, 80, L"%ls  (%hs)", p->name[0] ? (WCHAR *)p->name : L"No name", SPEC[p->species].name); }
static int sel(void) { int i = ListBox_GetCurSel(ctl(ID_LIST)); return i >= 0 && i < W.n ? i : -1; }
static void fill_coats(int s, int c) {
    ComboBox_ResetContent(ctl(ID_COAT));
    for (int i = 0; i < SPEC[s].ncoats; i++) { WCHAR t[40]; swprintf(t, 40, L"%hs", SPEC[s].coats[i].name); ComboBox_AddString(ctl(ID_COAT), t); }
    ComboBox_SetCurSel(ctl(ID_COAT), c);
}
static void show_pet(void) {
    int i = sel(); filling = 1;
    int ids[] = {ID_KIND, ID_COAT, ID_NAME, ID_DEL}; for (int k = 0; k < 4; k++) EnableWindow(ctl(ids[k]), i >= 0);
    EnableWindow(ctl(ID_ADD), W.n < MAX_PETS);
    if (i >= 0) { Pet *p = &W.pet[i]; ComboBox_SetCurSel(ctl(ID_KIND), p->species); fill_coats(p->species, p->coat); SetWindowTextW(ctl(ID_NAME), (WCHAR *)p->name); }
    else { ComboBox_SetCurSel(ctl(ID_KIND), -1); ComboBox_ResetContent(ctl(ID_COAT)); SetWindowTextW(ctl(ID_NAME), L""); }
    filling = 0; InvalidateRect(ctl(ID_VIEW), 0, 0);
}
static void fill_list(int at) {
    ListBox_ResetContent(ctl(ID_LIST));
    for (int i = 0; i < W.n; i++) { WCHAR t[80]; row_text(i, t); ListBox_AddString(ctl(ID_LIST), t); }
    ListBox_SetCurSel(ctl(ID_LIST), at); show_pet();
}
static HWND add(const WCHAR *cls, const WCHAR *text, DWORD st, int id, int x, int y, int w, int h) {
    HWND c = CreateWindowExW(!wcscmp(cls, L"EDIT") || !wcscmp(cls, L"LISTBOX") ? WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | WS_VISIBLE | st, S_(x), S_(y), S_(w), S_(h), settings, (HMENU)(INT_PTR)id, inst, 0);
    SendMessageW(c, WM_SETFONT, (WPARAM)ui, 0);
    return c;
}
static HWND combo(int id, int x, int y, int w, const WCHAR *const *it, int n, int cur) {
    HWND c = add(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, id, x, y, w, 240);
    for (int i = 0; i < n; i++) ComboBox_AddString(c, it[i]);
    ComboBox_SetCurSel(c, cur); return c;
}
static void view(const DRAWITEMSTRUCT *d) {
    int w = d->rcItem.right, h = d->rcItem.bottom, i = sel(); static int f; f++;
    Canvas c = {calloc((size_t)w * h, 4), w, h}; if (!c.px) return;
    for (int k = 0; k < w * h; k++) c.px[k] = k / w > h - S_(16) ? 0x3A4152 : 0xCFE3F1;
    if (i >= 0) {
        static const int show[] = {P_STAND, P_STAND, P_WALK, P_WALK, P_SIT, P_GROOM, P_RUN, P_HAPPY, P_SLEEP}; int pose = show[f / 16 % 9], s = max(S_(4), 1);
        Art a; art_draw(&a, W.pet[i].species, W.pet[i].coat, pose, f / (pose == P_RUN || pose == P_WALK ? 1 : 4) % art_frames(pose), 0);
        art_blit(&c, &a, (w - CW * s) / 2, h - S_(16) - (CH - 1) * s, s, 0);
    }
    BITMAPINFO bi = {.bmiHeader = {sizeof bi.bmiHeader, w, -h, 1, 32, BI_RGB}};
    SetDIBitsToDevice(d->hDC, 0, 0, w, h, 0, 0, 0, h, c.px, &bi, DIB_RGB_COLORS); free(c.px);
}
static const WCHAR *const NAMES_[] = {L"Mochi", L"Biscuit", L"Pixel", L"Olive", L"Waffle", L"Pepper", L"Noodle", L"Clover", L"Maple", L"Ziggy", L"Peanut", L"Luna"};
static Pet *new_pet(void) {
    int s = W.n % SPECIES; Pet *p = world_add(&W, s, (int)(GetTickCount() % SPEC[s].ncoats));
    if (p) wcscpy((WCHAR *)p->name, NAMES_[W.n * 5 % 12]);
    return p;
}
static LRESULT CALLBACK set_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_COMMAND: {
        int id = LOWORD(wp), ev = HIWORD(wp), i = sel(); if (filling) return 0;
        Pet *p = i >= 0 ? &W.pet[i] : 0;
        if (id == ID_LIST && ev == LBN_SELCHANGE) show_pet();
        else if (id == ID_KIND && ev == CBN_SELCHANGE && p) { p->species = ComboBox_GetCurSel(ctl(ID_KIND)); p->coat = 0; fill_list(i); save(); }
        else if (id == ID_COAT && ev == CBN_SELCHANGE && p) { p->coat = ComboBox_GetCurSel(ctl(ID_COAT)); save(); }
        else if (id == ID_NAME && ev == EN_CHANGE && p) {
            GetWindowTextW(ctl(ID_NAME), (WCHAR *)p->name, NAME_LEN);
            for (WCHAR *c = (WCHAR *)p->name; *c; c++) if (*c < 32) *c = ' ';
            WCHAR t[80]; row_text(i, t); ListBox_DeleteString(ctl(ID_LIST), i); ListBox_InsertString(ctl(ID_LIST), i, t); ListBox_SetCurSel(ctl(ID_LIST), i); save();
        } else if (id == ID_ADD && new_pet()) { fill_list(W.n - 1); save(); SetFocus(ctl(ID_NAME)); Edit_SetSel(ctl(ID_NAME), 0, -1); }
        else if (id == ID_DEL && p) {
            memmove(p, p + 1, sizeof *p * (W.n - i - 1)); W.n--;
            for (int k = 0; k < W.n; k++) { W.pet[k].other = -1; } // a game of tag ends
            fill_list(min(i, W.n - 1)); save();
        } else if (id == ID_BALL) world_ball(&W);
        else if (ev == CBN_SELCHANGE && (id == ID_SIZE || id == ID_PLACE || id == ID_NAMES)) {
            g_size = ComboBox_GetCurSel(ctl(ID_SIZE)); g_place = ComboBox_GetCurSel(ctl(ID_PLACE)); g_names = ComboBox_GetCurSel(ctl(ID_NAMES)); save();
        } else if (id == IDCANCEL) DestroyWindow(h);
        return 0; }
    case WM_DRAWITEM: view((DRAWITEMSTRUCT *)lp); return TRUE;
    case WM_TIMER: InvalidateRect(ctl(ID_VIEW), 0, 0); return 0;
    case WM_CTLCOLORSTATIC: SetBkMode((HDC)wp, TRANSPARENT); return (LRESULT)face;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: settings = 0; return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}
static void open_settings(void) {
    if (settings) { ShowWindow(settings, SW_RESTORE); SetForegroundWindow(settings); return; }
    HDC d = GetDC(0); dpi = GetDeviceCaps(d, LOGPIXELSX) / 96.0f; ReleaseDC(0, d);
    if (!ui) ui = CreateFontW(-S_(13), 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    if (!face) {
        face = CreateSolidBrush(RGB(248, 249, 251));
        WNDCLASSW wc = {.lpfnWndProc = set_proc, .hInstance = inst, .hCursor = LoadCursorW(0, IDC_ARROW), .hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)), .hbrBackground = face, .lpszClassName = SETCLS};
        RegisterClassW(&wc);
    }
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; RECT r = {0, 0, S_(500), S_(384)}; AdjustWindowRect(&r, st, 0);
    int w = r.right - r.left, h = r.bottom - r.top;
    settings = CreateWindowExW(0, SETCLS, L"Bar pet", st, (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, 0, 0, inst, 0);
    filling = 1;
    add(L"STATIC", L"Your pets", 0, 0, 16, 12, 180, 18);
    add(L"LISTBOX", L"", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_TABSTOP, ID_LIST, 16, 32, 190, 176);
    add(L"BUTTON", L"Add a pet", WS_TABSTOP, ID_ADD, 16, 216, 91, 28);
    add(L"BUTTON", L"Remove", WS_TABSTOP, ID_DEL, 115, 216, 91, 28);
    add(L"STATIC", L"", SS_OWNERDRAW, ID_VIEW, 224, 32, 260, 112);
    add(L"STATIC", L"Animal", 0, 0, 224, 158, 60, 18); add(L"STATIC", L"Coat", 0, 0, 224, 189, 60, 18); add(L"STATIC", L"Name", 0, 0, 224, 220, 60, 18);
    WCHAR kn[SPECIES][20]; const WCHAR *kp[SPECIES]; for (int i = 0; i < SPECIES; i++) { swprintf(kn[i], 20, L"%hs", SPEC[i].name); kp[i] = kn[i]; }
    combo(ID_KIND, 290, 154, 194, kp, SPECIES, 0); combo(ID_COAT, 290, 185, 194, 0, 0, 0);
    Edit_LimitText(add(L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, ID_NAME, 290, 217, 194, 25), NAME_LEN - 1);
    add(L"STATIC", L"", SS_ETCHEDHORZ, 0, 16, 258, 468, 2);
    add(L"STATIC", L"Size", 0, 0, 16, 274, 70, 18); add(L"STATIC", L"Bottom bar", 0, 0, 16, 305, 70, 18); add(L"STATIC", L"Names", 0, 0, 16, 336, 70, 18);
    combo(ID_SIZE, 92, 270, 190, (const WCHAR *const[]){L"Automatic", L"1x (tiny)", L"2x", L"3x", L"4x", L"5x (huge)"}, 6, g_size);
    combo(ID_PLACE, 92, 301, 190, (const WCHAR *const[]){L"Walk on its top edge", L"Walk inside the bar"}, 2, g_place);
    combo(ID_NAMES, 92, 332, 190, (const WCHAR *const[]){L"When the pointer is near", L"Always", L"Never"}, 3, g_names);
    add(L"BUTTON", L"Throw a ball", WS_TABSTOP, ID_BALL, 346, 330, 138, 30);
    filling = 0; fill_list(W.n ? 0 : -1); SetTimer(settings, 1, 90, 0);
    ShowWindow(settings, SW_SHOW); SetForegroundWindow(settings);
}

// ---------------------------------------------------------------- putting it into WinRust
static const char MOD[] =
    "# name: Bar pet\n# author: merenyprkc\n# github: https://github.com/merenyprkc\n"
    "# description: Pixel-art pets with names that walk, nap and play on the bar\n"
    "startup Bar pet = \"%LOCALAPPDATA%\\WinRust\\bar-pet\\bar-pet.exe\" --start\n"
    "command Bar pet: settings = \"%LOCALAPPDATA%\\WinRust\\bar-pet\\bar-pet.exe\" --settings\n"
    "command Bar pet: throw a ball = \"%LOCALAPPDATA%\\WinRust\\bar-pet\\bar-pet.exe\" --ball\n"
    "command Bar pet: close = \"%LOCALAPPDATA%\\WinRust\\bar-pet\\bar-pet.exe\" --close\n";
static int is_dir(const WCHAR *var, const WCHAR *sub) {
    WCHAR b[MAX_PATH] = L"", p[MAX_PATH + 40];
    if (!GetEnvironmentVariableW(var, b, MAX_PATH)) return 0;
    swprintf(p, MAX_PATH + 40, L"%ls\\%ls", b, sub);
    DWORD a = GetFileAttributesW(p); return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
// %APPDATA%\\WinRust only appears with the first mod, so look at what the installer itself leaves too
static int has_winrust(void) { return FindWindowW(L"topbar", 0) || is_dir(L"ProgramData", L"WinRust") || is_dir(L"APPDATA", L"WinRust") || is_dir(L"ProgramFiles", L"rs-search") || is_dir(L"ProgramFiles", L"topbar"); }
static int offer_install(WCHAR *to) { // true: installed, `to` is the copy to run
    WCHAR me[MAX_PATH], loc[MAX_PATH] = L"", app[MAX_PATH] = L"", d[MAX_PATH + 40], mods[MAX_PATH + 40], f[MAX_PATH + 60];
    GetModuleFileNameW(0, me, MAX_PATH); GetEnvironmentVariableW(L"LOCALAPPDATA", loc, MAX_PATH); GetEnvironmentVariableW(L"APPDATA", app, MAX_PATH);
    swprintf(to, MAX_PATH + 60, L"%ls\\WinRust\\bar-pet\\bar-pet.exe", loc);
    if (!_wcsicmp(me, to) || !has_winrust()) return 0; // already there, or no WinRust
    if (MessageBoxW(0, L"Add Bar pet to WinRust?\n\nIt will start with Windows, and \"Bar pet\" commands will show up in the search card (Alt+Space).\n\nNo: just run it this once.", L"Bar pet", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
    HWND old = FindWindowW(CLS, 0); if (old) { PostMessageW(old, CMD, CMD_CLOSE, 0); for (int i = 0; i < 40 && FindWindowW(CLS, 0); i++) Sleep(50); Sleep(200); }
    swprintf(d, MAX_PATH + 40, L"%ls\\WinRust", loc); CreateDirectoryW(d, 0); wcscat(d, L"\\bar-pet"); CreateDirectoryW(d, 0);
    swprintf(mods, MAX_PATH + 40, L"%ls\\WinRust", app); CreateDirectoryW(mods, 0); wcscat(mods, L"\\mods"); CreateDirectoryW(mods, 0); swprintf(f, MAX_PATH + 60, L"%ls\\bar-pet.txt", mods);
    FILE *o = CopyFileW(me, to, 0) ? _wfopen(f, L"wb") : 0;
    if (!o) { MessageBoxW(0, L"The files could not be copied. Bar pet will run from here this time.", L"Bar pet", MB_ICONWARNING); return 0; }
    fputs(MOD, o); fclose(o);
    return 1;
}

static LRESULT CALLBACK strip_proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
    if (m == CMD) {
        if (wp == CMD_SETTINGS) open_settings();
        if (wp == CMD_BALL && W.n) world_ball(&W);
        if (wp == CMD_CLOSE) DestroyWindow(h);
        return 0;
    }
    switch (m) {
    case WM_TIMER: tick(); return 0;
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, wp, lp);
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE prev, PWSTR cmd, int show) {
    (void)prev; (void)show; inst = hi;
    CMD = RegisterWindowMessageW(L"BarPetCommand");
    int start = wcsstr(cmd, L"--start") != 0, want = wcsstr(cmd, L"--close") ? CMD_CLOSE : wcsstr(cmd, L"--ball") ? CMD_BALL : start ? 0 : CMD_SETTINGS;
    WCHAR to[MAX_PATH + 60];
    if (!*cmd && offer_install(to)) {
        STARTUPINFOW si = {.cb = sizeof si}; PROCESS_INFORMATION pi; WCHAR line[MAX_PATH + 80]; swprintf(line, MAX_PATH + 80, L"\"%ls\" --settings", to);
        if (CreateProcessW(to, line, 0, 0, 0, 0, 0, 0, &si, &pi)) { AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return 0; }
    }
    HANDLE one = CreateMutexW(0, 0, L"Local\\BarPet");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND h = 0; for (int i = 0; i < 40 && !(h = FindWindowW(CLS, 0)); i++) Sleep(50);
        if (h && want) { DWORD pid; GetWindowThreadProcessId(h, &pid); AllowSetForegroundWindow(pid); PostMessageW(h, CMD, want, 0); }
        return 0;
    }
    if (want == CMD_CLOSE) return 0;
    InitCommonControls();
    LARGE_INTEGER q; QueryPerformanceCounter(&q); world_init(&W, q.LowPart ^ GetCurrentProcessId());
    if (!load()) { Pet *p = world_add(&W, CAT, 0); wcscpy((WCHAR *)p->name, L"Mochi"); p = world_add(&W, DOG, 0); wcscpy((WCHAR *)p->name, L"Biscuit"); save(); }
    WNDCLASSW wc = {.lpfnWndProc = strip_proc, .hInstance = hi, .hCursor = LoadCursorW(0, IDC_ARROW), .lpszClassName = CLS};
    RegisterClassW(&wc);
    strip = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, CLS, L"Bar pet", WS_POPUP, 0, 0, 1, 1, 0, 0, hi, 0);
    if (!strip) return 1;
    SetTimer(strip, 1, 50, 0); tick();
    if (want) PostMessageW(strip, CMD, want, 0);
    MSG m;
    while (GetMessageW(&m, 0, 0, 0) > 0) if (!settings || !IsDialogMessageW(settings, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    CloseHandle(one);
    return 0;
}
