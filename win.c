// Lo mismo que `mac.m`, en Windows. Los textos entran y salen en UTF-8.
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define COBJMACROS
#include <windows.h>
#include <bcrypt.h>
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
// Los documentos que esperan a abrirse, en orden.
static wchar_t **waiting;
static size_t waiting_count;
static HWND window, mailbox;
static void place_editor(void);

static int32_t copy_out(const wchar_t *path, uint8_t *out, size_t cap) {
    if (!path[0] || cap > INT32_MAX) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, (char *)out, (int)cap, NULL, NULL);
    return n > 1 ? n - 1 : 0;
}

static void receive(const wchar_t *path) {
    if (!path[0]) return;
    wchar_t **more = realloc(waiting, (waiting_count + 1) * sizeof *more);
    if (!more) return;
    waiting = more;
    if ((waiting[waiting_count] = _wcsdup(path))) waiting_count++;
}

static int32_t receive_drop(HDROP drop) {
    static wchar_t path[MAX_LONG_PATH];
    UINT n = DragQueryFileW(drop, 0xFFFFFFFF, NULL, 0);
    for (UINT i = 0; i < n; i++) if (DragQueryFileW(drop, i, path, MAX_LONG_PATH)) receive(path);
    return (int32_t)n;
}

// El buzón: otro Kyorinrin que se abre deja aquí su documento y se cierra. Así hay una sola app con todos.
#define MAILBOX L"KyorinrinBuzon"
#define MAIL 0x4B594F52
static LRESULT CALLBACK on_mail(HWND hwnd, UINT message, WPARAM w, LPARAM l) {
    if (message != WM_COPYDATA) return DefWindowProcW(hwnd, message, w, l);
    const COPYDATASTRUCT *c = (const COPYDATASTRUCT *)l;
    size_t n = c->cbData / sizeof(wchar_t);
    const wchar_t *path = c->lpData;
    if (c->dwData != MAIL || !path || n == 0 || n > MAX_LONG_PATH || path[n - 1]) return 0;
    receive(path);
    if (IsIconic(window)) ShowWindow(window, SW_RESTORE);
    SetForegroundWindow(window);
    return 1;
}

static LRESULT CALLBACK on_message(HWND hwnd, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (message == WM_DROPFILES) {
        HDROP drop = (HDROP)w;
        receive_drop(drop);
        DragFinish(drop);
        return 0;
    }
    // El editor es otra ventana: va con esta.
    if (message == WM_WINDOWPOSCHANGED) { LRESULT r = DefSubclassProc(hwnd, message, w, l); place_editor(); return r; }
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, on_message, id);
        // Al actualizarse, la versión nueva no debe entregar su documento a esta, que se está cerrando.
        if (mailbox) { DestroyWindow(mailbox); mailbox = NULL; }
    }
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

// De Blood (`ui_win.h`): la franja de arriba arrastra la ventana, menos en estos rectángulos.
uint32_t blood_win_set_titlebar(void *hwnd, float height, uint32_t flags, const float *rects, uint32_t count);
void kyorinrin_clickable(const float *rects, size_t count) { if (window) blood_win_set_titlebar(window, 36.0f, 0, rects, (uint32_t)(count / 4)); }

void kyorinrin_setup(void) {}
void kyorinrin_ready(void) {
    EnumThreadWindows(GetCurrentThreadId(), on_window, 0);
    if (!window || mailbox) return;
    WNDCLASSW c = { .lpfnWndProc = on_mail, .hInstance = GetModuleHandleW(NULL), .lpszClassName = MAILBOX };
    RegisterClassW(&c);
    mailbox = CreateWindowExW(0, MAILBOX, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, c.hInstance, NULL);
}

int32_t kyorinrin_hand_over(const uint8_t *path, size_t len) {
    static wchar_t name[MAX_LONG_PATH], full[MAX_LONG_PATH];
    HWND other = FindWindowExW(HWND_MESSAGE, NULL, MAILBOX, NULL);
    if (!other) return 0;
    if (len) {
        int n = len < INT32_MAX ? MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)len, name, MAX_LONG_PATH - 1) : 0;
        if (n <= 0) return 0;
        name[n] = 0;
        // La otra puede estar en otra carpeta.
        DWORD got = GetFullPathNameW(name, MAX_LONG_PATH, full, NULL);
        if (!got || got >= MAX_LONG_PATH) return 0;
    }
    DWORD process = 0;
    GetWindowThreadProcessId(other, &process);
    AllowSetForegroundWindow(process);
    COPYDATASTRUCT c = { .dwData = MAIL, .cbData = (DWORD)((wcslen(full) + 1) * sizeof(wchar_t)), .lpData = full };
    DWORD_PTR taken = 0;
    // Si no contesta, esta se abre como siempre.
    return SendMessageTimeoutW(other, WM_COPYDATA, 0, (LPARAM)&c, SMTO_ABORTIFHUNG, 3000, &taken) && taken == 1;
}

int32_t kyorinrin_take(uint8_t *out, size_t cap) {
    if (!waiting_count) return 0;
    int32_t n = copy_out(waiting[0], out, cap);
    free(waiting[0]);
    memmove(waiting, waiting + 1, --waiting_count * sizeof *waiting);
    return n;
}

static void pick_folder(void) {
    HRESULT started = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IFileOpenDialog *dialog = NULL;
    IShellItem *item = NULL;
    PWSTR path = NULL;
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileOpenDialog, (void **)&dialog))) {
        IFileOpenDialog_SetOptions(dialog, FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR);
        IFileOpenDialog_SetTitle(dialog, L"Elige una carpeta con documentos Markdown");
        if (SUCCEEDED(IFileOpenDialog_Show(dialog, GetActiveWindow())) && SUCCEEDED(IFileOpenDialog_GetResult(dialog, &item))) {
            if (SUCCEEDED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &path))) { receive(path); CoTaskMemFree(path); }
            IShellItem_Release(item);
        }
        IFileOpenDialog_Release(dialog);
    }
    if (SUCCEEDED(started)) CoUninitialize();
}

void kyorinrin_pick(int32_t folder) {
    if (folder) { pick_folder(); return; }
    static wchar_t path[8 * MAX_LONG_PATH], full[MAX_LONG_PATH];
    path[0] = 0;
    OPENFILENAMEW o = { .lStructSize = sizeof o };
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"Markdown\0*.md;*.markdown;*.mdown;*.mkd;*.mdx;*.txt\0Todos los archivos\0*.*\0";
    o.lpstrFile = path;
    o.nMaxFile = 8 * MAX_LONG_PATH;
    o.lpstrTitle = L"Elige documentos Markdown";
    o.Flags = OFN_ALLOWMULTISELECT | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetOpenFileNameW(&o)) return;
    // Uno solo llega como ruta entera; varios, como la carpeta y detrás cada nombre.
    if (!o.nFileOffset || path[o.nFileOffset - 1]) { receive(path); return; }
    const wchar_t *slash = path[wcslen(path) - 1] == L'\\' ? L"" : L"\\";
    for (const wchar_t *name = path + o.nFileOffset; *name; name += wcslen(name) + 1) {
        int n = swprintf(full, MAX_LONG_PATH, L"%ls%ls%ls", path, slash, name);
        if (n > 0) receive(full);
    }
}

// Los archivos copiados en el Explorador, si los hay.
int32_t kyorinrin_copied(void) {
    if (!IsClipboardFormatAvailable(CF_HDROP) || !OpenClipboard(NULL)) return 0;
    HDROP files = (HDROP)GetClipboardData(CF_HDROP);
    int32_t n = files ? receive_drop(files) : 0;
    CloseClipboard();
    return n;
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

// Maximizada también cuenta: no queda sitio alrededor.
int32_t kyorinrin_full(void) {
    if (!window) return 0;
    RECT r;
    MONITORINFO m = { .cbSize = sizeof m };
    if (IsZoomed(window)) return 1;
    return GetWindowRect(window, &r) && GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &m) && EqualRect(&r, &m.rcMonitor);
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
    SetWindowPos(text, NULL, edge, (int)(12 * k), w - edge - (int)(4 * k), h - 2 * (int)(12 * k), SWP_NOACTIVATE | SWP_NOZORDER);
}

static LRESULT CALLBACK on_text(HWND hwnd, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    bool ctrl = GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_MENU) >= 0;
    if (message == WM_KEYDOWN && ctrl) {
        int c = w == VK_OEM_PLUS || w == VK_ADD ? '+' : w == VK_OEM_MINUS || w == VK_SUBTRACT ? '-' : w == '0' || w == VK_NUMPAD0 ? '0' : w == 'E' || w == 'S' || w == 'N' || w == 'O' || w == 'W' ? (int)w + 32 : 0;
        if (c) { command = c; return 0; }
        if (w == VK_TAB) { command = GetKeyState(VK_SHIFT) < 0 ? 25 : 9; return 0; }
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

// Lo desplazado, lo que se ve y lo que mide el texto entero, en píxeles.
static SCROLLINFO scrolled(void) {
    SCROLLINFO s = { .cbSize = sizeof s, .fMask = SIF_ALL };
    if (!GetScrollInfo(text, SB_VERT, &s)) s.nMax = s.nPos = 0, s.nPage = 0;
    return s;
}

// Dónde empieza y dónde acaba, en las medidas del texto, el párrafo que empieza en `start`. El primero y el último llegan hasta los bordes.
static void paragraph(const wchar_t *all, LONG n, LONG start, const SCROLLINFO *s, float *top, float *low) {
    const wchar_t *end = start < n ? wcschr(all + start, L'\n') : NULL;
    POINTL p = { 0, 0 };
    if (start) SendMessageW(text, EM_POSFROMCHAR, (WPARAM)&p, start);
    *top = start ? (float)(p.y + s->nPos) : 0;
    *low = (float)s->nMax;
    if (!end || end + 1 - all >= n) return;
    SendMessageW(text, EM_POSFROMCHAR, (WPARAM)&p, end + 1 - all);
    *low = (float)(p.y + s->nPos);
}

float kyorinrin_edit_spot(int32_t what) {
    if (!text) return 0;
    SCROLLINFO s = scrolled();
    int rest = s.nMax - (int)s.nPage;
    float share = rest > 0 ? (float)s.nPos / (float)rest : 0;
    if (share > 1) share = 1;
    if (what == 0) return share;
    LONG at = 0;
    float y = 0;
    if (what == 2) {
        CHARRANGE r;
        SendMessageW(text, EM_EXGETSEL, 0, (LPARAM)&r);
        at = r.cpMin;
    } else {
        RECT r;
        GetClientRect(text, &r);
        POINTL p = { 2, (LONG)(share * (float)(r.bottom - 1)) };
        at = (LONG)SendMessageW(text, EM_CHARFROMPOS, 0, (LPARAM)&p);
        y = (float)s.nPos + share * (float)s.nPage;
    }
    LONG n = 0, start = 0;
    wchar_t *all = all_text(&n);
    float line = 0;
    for (LONG i = 0; all && i < at && i < n; i++) if (all[i] == L'\n') { line++; start = i + 1; }
    // Un párrafo largo ocupa varios renglones: cuenta por dónde va.
    if (all && what == 1 && rest > 0) {
        float top, low;
        paragraph(all, n, start, &s, &top, &low);
        float part = low > top ? (y - top) / (low - top) : 0;
        line += part < 0 ? 0 : part > 1 ? 1 : part;
    }
    free(all);
    return line;
}

void kyorinrin_edit_scroll(float line) {
    if (!text) return;
    SCROLLINFO s = scrolled();
    int rest = s.nMax - (int)s.nPage;
    if (rest <= 0) return;
    LONG n = 0, start = 0;
    wchar_t *all = all_text(&n);
    if (!all) return;
    int left = (int)line;
    while (left > 0) { wchar_t *next = wcschr(all + start, L'\n'); if (!next) break; start = (LONG)(next - all) + 1; left--; }
    float top, low, y = (float)s.nMax;
    if (left <= 0) { paragraph(all, n, start, &s, &top, &low); y = top + (low - top) * (line - (float)(int)line); }
    free(all);
    float to = y * (float)rest / (float)s.nMax;
    // El final se pide por su nombre: redondear dejaría tapado el último renglón.
    if (to >= (float)rest - 1) { SendMessageW(text, WM_VSCROLL, SB_BOTTOM, 0); return; }
    POINT p = { 0, (LONG)(to < 0 ? 0 : to > (float)rest ? (float)rest : to) };
    SendMessageW(text, EM_SETSCROLLPOS, 0, (LPARAM)&p);
    // En textos muy altos RichEdit se queda corto: lo que falte, por renglones.
    SCROLLINFO now = scrolled();
    LONG rows = (LONG)SendMessageW(text, EM_GETLINECOUNT, 0, 0), missing = p.y - now.nPos;
    int tall = rows > 0 ? s.nMax / rows : 0;
    if (tall > 0 && labs(missing) >= tall) SendMessageW(text, EM_LINESCROLL, 0, missing / tall);
}

int32_t kyorinrin_clock(void) {
    SYSTEMTIME now;
    GetLocalTime(&now);
    return now.wHour * 60 + now.wMinute;
}

// Clave pública con la que se comprueban las versiones nuevas (RSA de 3072 bits, exponente 65537). La privada no está aquí.
static const uint8_t release_key[384] = {
    0xC4, 0xDE, 0xA2, 0x93, 0xC8, 0xED, 0x59, 0x26, 0xB8, 0x81, 0x6B, 0x7D, 0x27, 0x57, 0xD9, 0x01,
    0x47, 0xA1, 0xC9, 0xAF, 0x58, 0xFA, 0xCA, 0x17, 0xAE, 0xF5, 0x1D, 0xE5, 0x78, 0x72, 0x5F, 0xB9,
    0x3E, 0x37, 0x5E, 0x12, 0x94, 0x7A, 0xE0, 0x3C, 0x5B, 0x5E, 0xB1, 0xB1, 0xB8, 0x25, 0x3C, 0xA6,
    0x5B, 0xF9, 0xF0, 0x21, 0x61, 0x27, 0xF8, 0xEB, 0x94, 0x03, 0xEA, 0xCC, 0xF6, 0x9F, 0x1C, 0xE7,
    0x80, 0x1F, 0x1D, 0x57, 0x65, 0x79, 0x86, 0x11, 0xAA, 0x0A, 0x6B, 0x13, 0x2C, 0xDA, 0xF6, 0x32,
    0x4C, 0x94, 0x50, 0xD3, 0xD6, 0xA0, 0xDA, 0x8B, 0xE2, 0x6D, 0x36, 0xC9, 0x88, 0x93, 0x29, 0x97,
    0xE2, 0xB8, 0x98, 0x92, 0x41, 0x61, 0xA6, 0x45, 0x2A, 0xC4, 0xBA, 0x6E, 0xFC, 0x4D, 0xAE, 0x7F,
    0xEF, 0xF1, 0xD7, 0x35, 0xB0, 0x8D, 0x62, 0x2C, 0xDA, 0x29, 0xED, 0x57, 0x1E, 0x32, 0xE3, 0x4C,
    0x30, 0x8D, 0x7A, 0xF5, 0xD7, 0xFB, 0x52, 0x06, 0x63, 0x21, 0x4F, 0xF6, 0xDC, 0xA8, 0x16, 0x8E,
    0xE8, 0xE2, 0x92, 0x16, 0x51, 0x36, 0x2C, 0xC1, 0x24, 0xF2, 0x1D, 0xCB, 0x5F, 0xB5, 0x41, 0xAF,
    0x2C, 0x12, 0xEE, 0x00, 0x97, 0xC3, 0x61, 0x1F, 0xB8, 0x04, 0x8C, 0x24, 0xAB, 0x86, 0xC2, 0x3F,
    0x13, 0x9A, 0xEA, 0x30, 0x3C, 0xFB, 0x3F, 0x86, 0xBA, 0xB2, 0x0C, 0x4F, 0x24, 0xA7, 0x46, 0x62,
    0x89, 0xD6, 0x49, 0x25, 0x3D, 0x45, 0x94, 0x3C, 0x70, 0x13, 0x46, 0x3B, 0xF2, 0xF3, 0x18, 0xE0,
    0x11, 0xF5, 0xE1, 0x7A, 0xBB, 0xB6, 0x9A, 0x17, 0x60, 0x86, 0xC4, 0x88, 0x8B, 0xAC, 0xFD, 0xEF,
    0xD3, 0xEC, 0x14, 0xC9, 0x32, 0x30, 0x4A, 0x7C, 0xD3, 0x1F, 0x7E, 0xE6, 0x8D, 0xCC, 0x5B, 0xE8,
    0x77, 0x86, 0x03, 0x58, 0xEB, 0xEB, 0x6B, 0x6F, 0xB6, 0x15, 0x2E, 0xC8, 0xB8, 0x67, 0x92, 0xD2,
    0x7F, 0xD9, 0xBD, 0x00, 0x5F, 0x7C, 0x6A, 0xF3, 0xBE, 0xC2, 0x69, 0x31, 0x43, 0xA8, 0xD9, 0xA8,
    0x40, 0x89, 0xDF, 0x13, 0x52, 0x4F, 0x33, 0x25, 0x6B, 0xE4, 0xFE, 0x98, 0x6C, 0x9A, 0x2D, 0x29,
    0x82, 0xBD, 0x27, 0xA7, 0x22, 0x33, 0x07, 0xDB, 0xBE, 0x5A, 0x0B, 0xAF, 0x72, 0x45, 0x0A, 0x47,
    0x73, 0x45, 0xA9, 0xFD, 0xF6, 0x4D, 0xA1, 0x9B, 0xB0, 0xD2, 0xCE, 0x59, 0x73, 0x90, 0x9A, 0x2A,
    0x14, 0xC5, 0xF7, 0x1B, 0x93, 0x02, 0xB7, 0xA9, 0xEE, 0x98, 0x6C, 0x81, 0x80, 0x21, 0x79, 0x84,
    0xB2, 0x1B, 0xF1, 0x2B, 0x8A, 0x9B, 0x0C, 0xEA, 0x6E, 0xD7, 0x59, 0x4D, 0x4A, 0xE1, 0x88, 0xA3,
    0xF0, 0x4F, 0x25, 0xCF, 0x1A, 0x26, 0x17, 0x30, 0xE1, 0x99, 0xDF, 0x42, 0xE4, 0x4B, 0xAF, 0x35,
    0xC1, 0x2A, 0xC0, 0xFF, 0x45, 0x79, 0x2A, 0xE5, 0x40, 0xE5, 0x7A, 0xDB, 0xCB, 0x98, 0xE6, 0x2F,
};

static bool digest(BCRYPT_HASH_HANDLE hash, uint8_t out[32]) { return BCryptFinishHash(hash, out, 32, 0) == 0; }

// 1 si `seal` firma este archivo con esta versión. Lo firmado es «kyorinrin VERSIÓN SHA256\n»: una versión vieja no pasa por nueva.
int32_t kyorinrin_genuine(const uint8_t *path, size_t len, const uint8_t *version, size_t version_len, const uint8_t *seal, size_t seal_len) {
    if (seal_len != sizeof release_key || version_len > 32) return 0;
    wchar_t *name = wide(path, len);
    if (!name) return 0;
    HANDLE file = CreateFileW(name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    free(name);
    if (file == INVALID_HANDLE_VALUE) return 0;
    int32_t ok = 0;
    BCRYPT_HASH_HANDLE hash = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    uint8_t *buf = malloc(65536), sum[32];
    if (!buf || BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, NULL, 0, NULL, 0, 0) != 0) goto done;
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(file, buf, 65536, &got, NULL)) goto done;
        if (got == 0) break;
        if (BCryptHashData(hash, buf, got, 0) != 0) goto done;
    }
    if (!digest(hash, sum)) goto done;
    BCryptDestroyHash(hash);
    hash = NULL;
    char text[128];
    int n = snprintf(text, sizeof text, "kyorinrin %.*s ", (int)version_len, (const char *)version);
    for (int i = 0; i < 32; i++) n += snprintf(text + n, sizeof text - (size_t)n, "%02x", sum[i]);
    text[n++] = '\n';
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, NULL, 0, NULL, 0, 0) != 0 || BCryptHashData(hash, (uint8_t *)text, (ULONG)n, 0) != 0 || !digest(hash, sum)) goto done;
    struct { BCRYPT_RSAKEY_BLOB head; uint8_t rest[3 + sizeof release_key]; } blob = { { BCRYPT_RSAPUBLIC_MAGIC, 3072, 3, sizeof release_key, 0, 0 }, { 1, 0, 1 } };
    memcpy(blob.rest + 3, release_key, sizeof release_key);
    if (BCryptImportKeyPair(BCRYPT_RSA_ALG_HANDLE, NULL, BCRYPT_RSAPUBLIC_BLOB, &key, (uint8_t *)&blob, sizeof blob.head + sizeof blob.rest, 0) != 0) goto done;
    BCRYPT_PKCS1_PADDING_INFO padding = { BCRYPT_SHA256_ALGORITHM };
    ok = BCryptVerifySignature(key, &padding, sum, 32, (uint8_t *)seal, (ULONG)seal_len, BCRYPT_PAD_PKCS1) == 0;
done:
    if (key) BCryptDestroyKey(key);
    if (hash) BCryptDestroyHash(hash);
    free(buf);
    CloseHandle(file);
    return ok;
}
#endif
