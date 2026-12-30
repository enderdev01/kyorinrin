// Lo mismo que `mac.m`, en Windows. Los textos entran y salen en UTF-8.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <richedit.h>
#include <shellapi.h>
#include <objbase.h>
#include <shobjidl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define MAX_LONG_PATH 32768
static wchar_t waiting[MAX_LONG_PATH];
static HWND window;
static void place_editor(void);

static int32_t copy_out(const wchar_t *path, uint8_t *out, size_t cap) {
    if (!path[0] || cap > INT32_MAX) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, (char *)out, (int)cap, NULL, NULL);
    return n > 1 ? n - 1 : 0;
}

static LRESULT CALLBACK on_message(HWND hwnd, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (message == WM_DROPFILES) {
        HDROP drop = (HDROP)w;
        if (DragQueryFileW(drop, 0, NULL, 0) < MAX_LONG_PATH) DragQueryFileW(drop, 0, waiting, MAX_LONG_PATH);
        DragFinish(drop);
        return 0;
    }
    // El editor es otra ventana: va con esta.
    if (message == WM_WINDOWPOSCHANGED) { LRESULT r = DefSubclassProc(hwnd, message, w, l); place_editor(); return r; }
    if (message == WM_NCDESTROY) RemoveWindowSubclass(hwnd, on_message, id);
    return DefSubclassProc(hwnd, message, w, l);
}

static BOOL CALLBACK on_window(HWND hwnd, LPARAM data) {
    (void)data;
    if (IsWindowVisible(hwnd) && GetWindowTextLengthW(hwnd) > 0) {
        window = hwnd;
        SetWindowSubclass(hwnd, on_message, 1, 0);
        DragAcceptFiles(hwnd, TRUE);
    }
    return TRUE;
}

void kyorinrin_setup(void) {}
void kyorinrin_ready(void) { EnumThreadWindows(GetCurrentThreadId(), on_window, 0); }

int32_t kyorinrin_take(uint8_t *out, size_t cap) {
    int32_t n = copy_out(waiting, out, cap);
    waiting[0] = 0;
    return n;
}

static int32_t pick_folder(uint8_t *out, size_t cap) {
    HRESULT started = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *dialog = NULL;
    IShellItem *item = NULL;
    PWSTR path = NULL;
    int32_t n = 0;
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&dialog))) {
        IFileOpenDialog_SetOptions(dialog, FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR);
        IFileOpenDialog_SetTitle(dialog, L"Elige una carpeta con documentos Markdown");
        if (SUCCEEDED(IFileOpenDialog_Show(dialog, GetActiveWindow())) && SUCCEEDED(IFileOpenDialog_GetResult(dialog, &item))) {
            if (SUCCEEDED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path))) { n = copy_out(path, out, cap); CoTaskMemFree(path); }
            IShellItem_Release(item);
        }
        IFileOpenDialog_Release(dialog);
    }
    if (SUCCEEDED(started)) CoUninitialize();
    return n;
}

int32_t kyorinrin_pick(int32_t folder, uint8_t *out, size_t cap) {
    if (folder) return pick_folder(out, cap);
    static wchar_t path[MAX_LONG_PATH];
    path[0] = 0;
    OPENFILENAMEW o = { .lStructSize = sizeof o };
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"Markdown\0*.md;*.markdown;*.mdown;*.mkd;*.mdx;*.txt\0Todos los archivos\0*.*\0";
    o.lpstrFile = path;
    o.nMaxFile = MAX_LONG_PATH;
    o.lpstrTitle = L"Elige un documento Markdown";
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_EXPLORER;
    return GetOpenFileNameW(&o) ? copy_out(path, out, cap) : 0;
}

// El archivo copiado en el Explorador, si lo hay.
int32_t kyorinrin_copied(uint8_t *out, size_t cap) {
    static wchar_t path[MAX_LONG_PATH];
    path[0] = 0;
    if (!IsClipboardFormatAvailable(CF_HDROP) || !OpenClipboard(NULL)) return 0;
    HDROP files = (HDROP)GetClipboardData(CF_HDROP);
    if (files) DragQueryFileW(files, 0, path, MAX_LONG_PATH);
    CloseClipboard();
    return copy_out(path, out, cap);
}

int32_t kyorinrin_open(const uint8_t *url, size_t len) {
    static wchar_t text[8192];
    if (len == 0 || len > 8000) return 0;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)url, (int)len, text, 8191);
    if (n <= 0) return 0;
    text[n] = 0;
    // Solo la web y el correo: ShellExecute también abriría programas.
    if (_wcsnicmp(text, L"http://", 7) && _wcsnicmp(text, L"https://", 8) && _wcsnicmp(text, L"mailto:", 7)) return 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", text, NULL, NULL, SW_SHOWNORMAL) > 32;
}

int32_t kyorinrin_dark(void) {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &size);
    return light == 0;
}

int32_t kyorinrin_still(void) {
    BOOL moves = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &moves, 0);
    return !moves;
}

// ---- Guardar

static wchar_t *wide(const uint8_t *bytes, size_t len) {
    if (len > INT32_MAX / 4) return NULL;
    wchar_t *out = malloc((len + 1) * sizeof *out);
    if (!out) return NULL;
    int n = len ? MultiByteToWideChar(CP_UTF8, 0, (const char *)bytes, (int)len, out, (int)len) : 0;
    out[n] = 0;
    return out;
}

int32_t kyorinrin_name(uint8_t *out, size_t cap) {
    static wchar_t path[MAX_LONG_PATH];
    wcscpy(path, L"Sin título.md");
    OPENFILENAMEW o = { .lStructSize = sizeof o };
    o.hwndOwner = window;
    o.lpstrFilter = L"Markdown\0*.md;*.markdown;*.mdown;*.mkd;*.mdx;*.txt\0Todos los archivos\0*.*\0";
    o.lpstrFile = path;
    o.nMaxFile = MAX_LONG_PATH;
    o.lpstrTitle = L"Guardar el documento Markdown";
    o.lpstrDefExt = L"md";
    o.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_EXPLORER;
    return GetSaveFileNameW(&o) ? copy_out(path, out, cap) : 0;
}

int32_t kyorinrin_write(const uint8_t *path, size_t path_len, const uint8_t *bytes, size_t len) {
    wchar_t *name = wide(path, path_len);
    if (!name || len > UINT32_MAX) { free(name); return 0; }
    static wchar_t file[MAX_LONG_PATH], fresh[MAX_LONG_PATH + 16];
    wcsncpy(file, name, MAX_LONG_PATH - 1);
    free(name);
    // Un enlace simbólico se sigue hasta el archivo de verdad.
    HANDLE old = CreateFileW(file, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    bool exists = old != INVALID_HANDLE_VALUE;
    if (exists) {
        DWORD n = GetFinalPathNameByHandleW(old, fresh, MAX_LONG_PATH, 0);
        if (n > 0 && n < MAX_LONG_PATH) wcscpy(file, fresh);
        CloseHandle(old);
        DWORD kind = GetFileAttributesW(file);
        if (kind != INVALID_FILE_ATTRIBUTES && kind & FILE_ATTRIBUTE_READONLY) return 0;
    }
    swprintf(fresh, MAX_LONG_PATH + 16, L"%ls.kyorinrin", file);
    HANDLE h = CreateFileW(fresh, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD done = 0;
    BOOL ok = WriteFile(h, bytes, (DWORD)len, &done, NULL) && done == len && FlushFileBuffers(h);
    CloseHandle(h);
    // `ReplaceFileW` conserva los permisos del archivo que había.
    ok = ok && (exists ? ReplaceFileW(file, fresh, NULL, 0, NULL, NULL) : MoveFileExW(fresh, file, 0));
    if (!ok) DeleteFileW(fresh);
    return ok != 0;
}

int32_t kyorinrin_question(int32_t kind, const uint8_t *name, size_t len) {
    static wchar_t line[1024];
    wchar_t *file = wide(name, len);
    swprintf(line, 1024, kind == 1 ? L"«%.200ls» cambió fuera de Kyorinrin. ¿Reemplazarlo? Se perderá lo que escribió el otro programa." : L"¿Guardar los cambios de «%.200ls»? Si no los guardas, se pierden.", file ? file : L"");
    free(file);
    int got = MessageBoxW(window, line, L"Kyorinrin", kind == 1 ? MB_OKCANCEL | MB_ICONWARNING | MB_DEFBUTTON2 : MB_YESNOCANCEL | MB_ICONWARNING);
    return got == IDYES || got == IDOK ? 1 : got == IDNO ? 2 : 0;
}

// ---- El editor: un RichEdit del sistema
// Blood pinta por encima de las ventanas hijas, así que va en una ventana propia, sin marco, pegada a la principal.

static HWND pane, text;
static int32_t revision, command, painted = -1;
static float at_x, at_y, at_shown, at_w, at_h, at_size;
static bool filling;

static void place_editor(void) {
    if (!pane || !window) return;
    float k = GetDpiForWindow(window) / 96.0f;
    RECT r;
    GetClientRect(window, &r);
    POINT p = { (LONG)(at_x * k), (LONG)(at_y * k) };
    ClientToScreen(window, &p);
    // Abierto del todo, sigue a la ventana mientras se cambia de tamaño: la mitad sigue siendo la mitad.
    bool open = at_shown >= at_w - 0.5f;
    int w = open ? r.right / 2 : (int)(at_w * k), shown = open ? w : (int)(at_shown * k), h = r.bottom - (int)(at_y * k);
    SetWindowPos(pane, NULL, p.x, p.y, shown > 0 ? shown : 0, h, SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
    int edge = (int)(20 * k);
    SetWindowPos(text, NULL, edge, (int)(12 * k), w - edge - (int)(4 * k), h - (int)(12 * k), SWP_NOACTIVATE | SWP_NOZORDER);
}

static LRESULT CALLBACK on_text(HWND hwnd, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    bool ctrl = GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0;
    if (message == WM_KEYDOWN && ctrl) {
        int c = w == VK_OEM_PLUS || w == VK_ADD ? '+' : w == VK_OEM_MINUS || w == VK_SUBTRACT ? '-' : w == '0' || w == VK_NUMPAD0 ? '0' : w == 'E' || w == 'S' || w == 'N' || w == 'O' || w == 'W' ? (int)w + 32 : 0;
        if (c) { command = c; return 0; }
        // Formatos de RichEdit que aquí no existen.
        if (w == 'B' || w == 'I' || w == 'U' || w == 'L' || w == 'R' || w == 'J' || w == '1' || w == '2' || w == '5') return 0;
    }
    if (message == WM_CHAR && ctrl && w < 32) return 0;
    return DefSubclassProc(hwnd, message, w, l);
}

static LRESULT CALLBACK on_pane(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    if (message == WM_COMMAND && HIWORD(w) == EN_CHANGE) { if (!filling) revision++; return 0; }
    if (message == WM_ERASEBKGND) {
        RECT r;
        GetClientRect(hwnd, &r);
        HBRUSH b = CreateSolidBrush(painted ? RGB(8, 8, 9) : RGB(250, 250, 250));
        FillRect((HDC)w, &r, b);
        DeleteObject(b);
        return 1;
    }
    if (message == WM_SETFOCUS) { SetFocus(text); return 0; }
    if (message == WM_CLOSE) { PostMessageW(window, WM_CLOSE, 0, 0); return 0; }
    return DefWindowProcW(hwnd, message, w, l);
}

void kyorinrin_edit_place(float x, float y, float shown, float w, float h, float size, int32_t dark) {
    if (!window) return;
    if (!pane) {
        LoadLibraryW(L"Msftedit.dll");
        WNDCLASSW c = { .lpfnWndProc = on_pane, .hInstance = GetModuleHandleW(NULL), .lpszClassName = L"KyorinrinEditor", .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW) };
        RegisterClassW(&c);
        pane = CreateWindowExW(WS_EX_TOOLWINDOW, c.lpszClassName, L"", WS_POPUP | WS_CLIPCHILDREN, 0, 0, 0, 0, window, NULL, c.hInstance, NULL);
        text = CreateWindowExW(0, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | ES_NOHIDESEL, 0, 0, 0, 0, pane, NULL, c.hInstance, NULL);
        if (!text) { DestroyWindow(pane); pane = NULL; return; }
        SendMessageW(text, EM_SETTEXTMODE, TM_PLAINTEXT | TM_MULTILEVELUNDO, 0);
        SendMessageW(text, EM_EXLIMITTEXT, 0, 0x7ffffffe);
        SendMessageW(text, EM_SETEVENTMASK, 0, ENM_CHANGE);
        SetWindowSubclass(text, on_text, 1, 0);
    }
    if (painted != dark || at_size != size) {
        painted = dark;
        // Los mismos colores que `theme.blood`.
        SendMessageW(text, EM_SETBKGNDCOLOR, 0, dark ? RGB(8, 8, 9) : RGB(250, 250, 250));
        CHARFORMAT2W f = { .cbSize = sizeof f, .dwMask = CFM_COLOR | CFM_FACE | CFM_SIZE, .yHeight = (LONG)(size * 15), .crTextColor = dark ? RGB(237, 237, 238) : RGB(23, 23, 24) };
        wcscpy(f.szFaceName, L"Consolas");
        filling = true;
        SendMessageW(text, EM_SETCHARFORMAT, SCF_DEFAULT, (LPARAM)&f);
        SendMessageW(text, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&f);
        filling = false;
        InvalidateRect(pane, NULL, TRUE);
    }
    at_x = x; at_y = y; at_shown = shown; at_w = w; at_h = h; at_size = size;
    place_editor();
    if (!IsWindowVisible(pane)) { ShowWindow(pane, SW_SHOWNOACTIVATE); SetFocus(text); }
}

void kyorinrin_edit_focus(void) { if (text) SetFocus(text); }

void kyorinrin_edit_hide(void) {
    if (!pane) return;
    ShowWindow(pane, SW_HIDE);
    SetFocus(window);
}

// El texto entero. RichEdit separa las líneas con `\r`.
static wchar_t *all_text(LONG *length) {
    GETTEXTLENGTHEX q = { .flags = GTL_NUMCHARS | GTL_PRECISE, .codepage = 1200 };
    LONG n = (LONG)SendMessageW(text, EM_GETTEXTLENGTHEX, (WPARAM)&q, 0);
    wchar_t *out = n >= 0 ? calloc((size_t)n + 1, sizeof *out) : NULL;
    if (!out) return NULL;
    GETTEXTEX g = { .cb = (DWORD)((n + 1) * sizeof *out), .flags = GT_DEFAULT, .codepage = 1200 };
    *length = (LONG)SendMessageW(text, EM_GETTEXTEX, (WPARAM)&g, (LPARAM)out);
    for (LONG i = 0; i < *length; i++) if (out[i] == L'\r') out[i] = L'\n';
    return out;
}

void kyorinrin_edit_fill(const uint8_t *bytes, size_t len, float line) {
    if (!text) return;
    wchar_t *all = wide(bytes, len);
    if (!all) return;
    filling = true;
    SetWindowTextW(text, all);
    SendMessageW(text, EM_EMPTYUNDOBUFFER, 0, 0);
    LONG at = 0;
    for (int i = 0; i < (int)line; i++) { wchar_t *next = wcschr(all + at, L'\n'); if (!next) break; at = (LONG)(next - all) + 1; }
    free(all);
    SendMessageW(text, EM_SETSEL, at, at);
    LONG row = (LONG)SendMessageW(text, EM_EXLINEFROMCHAR, 0, at);
    SendMessageW(text, EM_LINESCROLL, 0, row - (LONG)SendMessageW(text, EM_GETFIRSTVISIBLELINE, 0, 0));
    filling = false;
    SetFocus(text);
}

int32_t kyorinrin_edit_revision(void) { return revision; }
int32_t kyorinrin_edit_length(void) {
    LONG n = 0;
    wchar_t *all = text ? all_text(&n) : NULL;
    int32_t got = all && n ? WideCharToMultiByte(CP_UTF8, 0, all, n, NULL, 0, NULL, NULL) : 0;
    free(all);
    return got;
}
int32_t kyorinrin_edit_read(uint8_t *out, size_t cap) {
    LONG n = 0;
    wchar_t *all = text ? all_text(&n) : NULL;
    int32_t got = all && n && cap <= INT32_MAX ? WideCharToMultiByte(CP_UTF8, 0, all, n, (char *)out, (int)cap, NULL, NULL) : 0;
    free(all);
    return got;
}
int32_t kyorinrin_edit_key(void) { int32_t c = command; command = 0; return c; }

float kyorinrin_edit_spot(int32_t what) {
    if (!text) return 0;
    SCROLLINFO s = { .cbSize = sizeof s, .fMask = SIF_ALL };
    float share = 0;
    if (GetScrollInfo(text, SB_VERT, &s) && s.nMax - (int)s.nPage > 0) share = (float)s.nPos / (float)(s.nMax - (int)s.nPage);
    if (share > 1) share = 1;
    if (what == 0) return share;
    LONG at = 0;
    if (what == 2) {
        CHARRANGE r;
        SendMessageW(text, EM_EXGETSEL, 0, (LPARAM)&r);
        at = r.cpMin;
    } else {
        RECT r;
        GetClientRect(text, &r);
        POINTL p = { 2, (LONG)(share * (float)(r.bottom - 1)) };
        at = (LONG)SendMessageW(text, EM_CHARFROMPOS, 0, (LPARAM)&p);
    }
    LONG n = 0;
    wchar_t *all = all_text(&n);
    float line = 0;
    for (LONG i = 0; all && i < at && i < n; i++) if (all[i] == L'\n') line++;
    free(all);
    return line;
}
#endif
