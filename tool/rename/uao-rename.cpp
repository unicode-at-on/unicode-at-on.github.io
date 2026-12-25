// UAO-Rename: 把檔名在「使用者造字區」與「正式 Unicode 字」之間轉換。
// 對照全部取自內附的 NLS：造字區字 -> 原廠 c_950.nls 的 Big5 碼 -> c_uao.nls 的 Unicode。
// 不讀系統的 c_950.nls，因為它可能已被舊版 UAO 換掉。
// UAO 有多對一的單向字。造字區 -> 正字時單向、雙向都轉；反方向只轉雙向字。
// 取代胡克儀先生的 UcFileRenamer，重新撰寫。
#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <algorithm>
#include <atomic>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <vector>
using std::wstring;

// ---------------------------------------------------------------- 字碼表
constexpr size_t kNlsSize = 196642;
struct Nls {
    std::vector<BYTE> d;
    static WORD at(const BYTE* p) { return WORD(p[0] | p[1] << 8); }
    bool ok() const { return d.size() == kNlsSize && at(&d[0]) == 13 && at(&d[2]) == 950; }
    WORD toUni(WORD b) const {
        BYTE h = b >> 8, l = BYTE(b);
        return h < 0x81 || h > 0xFE || l < 0x40 ? 0 : at(&d[1184 + (h - 0x81) * 512 + (l - 0x40) * 2]);
    }
    WORD toB5(wchar_t u) const { return at(&d[65570 + size_t(u) * 2]); }
};
bool isPua(wchar_t c) { return c >= 0xE000 && c <= 0xF848; }
struct Map {
    wchar_t fwd[65536]{}, rev[65536]{};
    WORD b5[65536]{};
    bool oneWay[65536]{};
    void build(const Nls& stock, const Nls& uao) {
        auto good = [](WORD v) { return v && v != 0x3F && v != 0xFFFD; };
        for (int u = 0xE000; u <= 0xF848; u++) {
            WORD b = stock.toB5(wchar_t(u));
            b5[u] = b;
            WORD v = b > 0xFF ? uao.toUni(b) : 0;
            if (!good(v) || isPua(v) || v < 0x80) continue;
            fwd[u] = v;
            if (uao.toB5(v) == b) rev[v] = wchar_t(u);
            else oneWay[u] = true;
        }
    }
};
Map g_map;

std::vector<BYTE> readFile(const wstring& p, size_t max) {
    std::vector<BYTE> v;
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return v;
    LARGE_INTEGER n{};
    if (GetFileSizeEx(h, &n) && n.QuadPart > 0 && ULONGLONG(n.QuadPart) <= max) {
        v.resize(size_t(n.QuadPart));
        DWORD r = 0;
        if (!ReadFile(h, v.data(), DWORD(v.size()), &r, nullptr) || r != v.size()) v.clear();
    }
    CloseHandle(h);
    return v;
}
bool fromResource(const wchar_t* name, Nls& n) {
    HRSRC r = FindResourceW(nullptr, name, RT_RCDATA);
    if (!r) return false;
    auto* b = static_cast<const BYTE*>(LockResource(LoadResource(nullptr, r)));
    n.d.assign(b, b + SizeofResource(nullptr, r));
    return n.ok();
}
bool loadMaps() {
    wchar_t p[MAX_PATH];
    Nls stock, uao;
    GetModuleFileNameW(nullptr, p, MAX_PATH);
    wstring dir = p;
    dir.resize(dir.rfind(L'\\') + 1);
    uao.d = readFile(dir + L"c_uao.nls", kNlsSize);  // 旁邊有就用旁邊的
    if (!uao.ok() && !fromResource(L"UAONLS", uao)) return false;
    if (!fromResource(L"STOCKNLS", stock)) return false;
    g_map.build(stock, uao);
    return true;
}

// ---------------------------------------------------------------- 掃描與改名
struct Item {
    wstring dir, from, to, note;
    bool isDir = false, on = true, done = false, failed = false;
};
struct Scan {
    std::vector<Item> items;
    unsigned files = 0, unmapped = 0, denied = 0;
};
std::atomic<bool> g_stop{false};
std::atomic<unsigned> g_seen{0};

wstring longPath(const wstring& p) {
    if (p.rfind(L"\\\\?\\", 0) == 0) return p;
    if (p.rfind(L"\\\\", 0) == 0) return L"\\\\?\\UNC\\" + p.substr(2);
    return L"\\\\?\\" + p;
}
wstring join(const wstring& d, const wstring& n) { return !d.empty() && d.back() == L'\\' ? d + n : d + L'\\' + n; }
// 這個路徑實際對到的檔名。8.3 短檔名也會對到，所以傳回的名字可能和查的不同；沒有就是空字串。
wstring actual(const wstring& dir, const wstring& name) {
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW(longPath(join(dir, name)).c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return L"";
    FindClose(h);
    return d.cFileName;
}
// 新名字是否已被別的項目占用；對到的若是自己的短檔名，就不算撞名。
bool taken(const wstring& dir, const wstring& from, const wstring& to) {
    wstring a = actual(dir, to);
    return !a.empty() && a != from;
}
wstring convert(const wstring& s, bool reverse, unsigned& left, unsigned& single) {
    wstring r = s;
    left = single = 0;
    for (auto& c : r) {
        if (reverse) {
            if (g_map.rev[c]) c = g_map.rev[c];
        } else if (isPua(c)) {
            if (!g_map.fwd[c]) left++;
            else single += g_map.oneWay[c], c = g_map.fwd[c];
        }
    }
    return r;
}
// 先收子項目再收資料夾本身，改名時上層路徑才不會先變掉。
void walk(const wstring& dir, bool reverse, const wstring& skip, Scan& out) {
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileExW(longPath(join(dir, L"*")).c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, 0);
    if (h == INVALID_HANDLE_VALUE) { out.denied++; return; }
    std::vector<std::pair<wstring, DWORD>> all;
    do {
        wstring n = d.cFileName;
        if (n != L"." && n != L"..") all.emplace_back(n, d.dwFileAttributes);
    } while (!g_stop && FindNextFileW(h, &d));
    FindClose(h);
    std::set<wstring> planned;
    for (auto& [n, attr] : all) {
        if (g_stop) return;
        g_seen = ++out.files;
        bool sub = attr & FILE_ATTRIBUTE_DIRECTORY;
        wstring full = join(dir, n);
        // 不進入連結與接合點，避免改到別處；也不碰 Windows 資料夾。
        if (sub && !(attr & FILE_ATTRIBUTE_REPARSE_POINT)) {
            if (!_wcsicmp(full.c_str(), skip.c_str())) continue;
            walk(full, reverse, skip, out);
        }
        unsigned left, single;
        wstring to = convert(n, reverse, left, single);
        if (left) out.unmapped++;
        if (to == n) continue;
        Item i{dir, n, to, L"", sub};
        wstring key = to;
        CharLowerW(key.data());
        if (taken(dir, n, to) || !planned.insert(key).second) i.on = false, i.note = L"已有同名項目，不改";
        else if (left) i.note = L"部分字沒有對應，保留原碼";
        else if (single) i.note = L"含單向字，請用復原紀錄還原";
        out.items.push_back(std::move(i));
    }
}

std::string utf8(const wstring& s) {
    // 檔名可能含不成對的代理碼，UTF-8 存不了，所以紀錄用 UTF-16；這裡只供輸出測試報告。
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), int(s.size()), nullptr, 0, nullptr, nullptr);
    std::string r(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), int(s.size()), r.data(), n, nullptr, nullptr);
    return r;
}
wstring logDir() {
    PWSTR p = nullptr;
    wstring r;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) r = wstring(p) + L"\\UAO-Rename";
    CoTaskMemFree(p);
    CreateDirectoryW(r.c_str(), nullptr);
    return r;
}
struct Log {
    HANDLE h = INVALID_HANDLE_VALUE;
    wstring path;
    bool open() {
        SYSTEMTIME t;
        GetLocalTime(&t);
        wchar_t n[64];
        wsprintfW(n, L"\\%04d%02d%02d-%02d%02d%02d-%03d.log", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
        path = logDir() + n;
        h = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_FLAG_WRITE_THROUGH, nullptr);
        return h != INVALID_HANDLE_VALUE && write(L"\xFEFF");
    }
    bool write(const wstring& s) {
        DWORD w = 0, n = DWORD(s.size() * 2);
        return WriteFile(h, s.data(), n, &w, nullptr) && w == n;
    }
    ~Log() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
};
wstring errorText(DWORD e) {
    if (e == ERROR_ALREADY_EXISTS || e == ERROR_FILE_EXISTS) return L"已有同名項目，沒有改";
    if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return L"找不到，沒有改";
    if (e == ERROR_ACCESS_DENIED) return L"沒有權限，沒有改";
    if (e == ERROR_SHARING_VIOLATION) return L"使用中，沒有改";
    return L"錯誤 " + std::to_wstring(e) + L"，沒有改";
}
// 先寫紀錄再改名，中途當機也能復原；失敗的補一行 ! 取消。寫不了紀錄就傳回 false。
bool renameOne(Log& log, const wstring& dir, const wstring& from, const wstring& to, DWORD& err) {
    err = 0;
    if (!log.write(dir + L"\t" + from + L"\t" + to + L"\r\n")) return false;
    if (!MoveFileExW(longPath(join(dir, from)).c_str(), longPath(join(dir, to)).c_str(), 0)) err = GetLastError();
    else if (actual(dir, to) != to) err = ERROR_CANNOT_MAKE;
    return !err || log.write(L"!\r\n");
}
bool apply(std::vector<Item>& items, unsigned& good, unsigned& bad, wstring& logPath) {
    Log log;
    good = bad = 0;
    if (!log.open()) return false;
    logPath = log.path;
    for (auto& i : items) {
        if (g_stop) break;
        if (!i.on || i.done) continue;
        DWORD err;
        wstring now = i.from;
        // 新名字正好是自己的 8.3 短檔名時，系統會回報成功卻沒有改，要先換成暫時的名字。
        if (actual(i.dir, i.to) == i.from) {
            wstring tmp;
            for (unsigned n = 0; tmp.empty() || !actual(i.dir, tmp).empty(); n++) tmp = L"~uao-rename-" + std::to_wstring(n) + L".tmp";
            if (!renameOne(log, i.dir, i.from, tmp, err)) return false;
            if (!err) now = tmp;
        } else err = 0;
        if (!err && !renameOne(log, i.dir, now, i.to, err)) return false;
        if (err && now != i.from) {
            DWORD back;
            if (!renameOne(log, i.dir, now, i.from, back)) return false;
        }
        if (!err) i.done = true, i.failed = false, i.note = L"完成", good++;
        else i.note = errorText(err), i.failed = true, bad++;
        g_seen = good + bad;
    }
    return true;
}
bool loadUndo(const wstring& file, std::vector<Item>& out) {
    auto b = readFile(file, 512u << 20);
    if (b.size() < 2 || b.size() % 2 || b[0] != 0xFF || b[1] != 0xFE) return false;
    wstring s(reinterpret_cast<wchar_t*>(&b[2]), b.size() / 2 - 1);
    for (size_t p = 0; p < s.size();) {
        size_t e = s.find(L"\r\n", p);
        if (e == wstring::npos) break;
        wstring l = s.substr(p, e - p);
        p = e + 2;
        if (l == L"!") { if (out.empty()) return false; out.pop_back(); continue; }
        size_t a = l.find(L'\t'), c = a == wstring::npos ? a : l.find(L'\t', a + 1);
        if (c == wstring::npos) return false;
        Item i{l.substr(0, a), l.substr(c + 1), l.substr(a + 1, c - a - 1), L"復原"};
        if (i.from.find_first_of(L"\\/") != wstring::npos || i.to.find_first_of(L"\\/") != wstring::npos) return false;
        out.push_back(std::move(i));
    }
    std::reverse(out.begin(), out.end());  // 由外而內還原
    return true;
}
wstring winDir() { wchar_t w[MAX_PATH]; GetWindowsDirectoryW(w, MAX_PATH); return w; }
wstring fullPath(const wstring& p) {
    DWORD n = GetFullPathNameW(p.c_str(), 0, nullptr, nullptr);
    if (!n) return L"";
    wstring r(n, 0);
    r.resize(GetFullPathNameW(p.c_str(), n, r.data(), nullptr));
    while (r.size() > 3 && r.back() == L'\\') r.pop_back();
    return r;
}

// 造字區的字在別的電腦上只會是空白或方塊：原檔名一律畫成 □，改完仍沒對應的標出 Big5 碼。
wstring shown(const wstring& s, bool code) {
    wstring r;
    for (wchar_t c : s) {
        if (!isPua(c)) r += c;
        else if (code) { wchar_t t[16]; wsprintfW(t, L"〔%04X〕", g_map.b5[c]); r += t; }
        else r += L'□';
    }
    return r;
}

// ---------------------------------------------------------------- 視窗
enum { ID_PATH = 100, ID_BROWSE, ID_FWD, ID_REV, ID_SCAN, ID_LIST, ID_ALL, ID_NONE, ID_GO, ID_UNDO, ID_STATUS, ID_LABEL };
constexpr UINT WM_SCANNED = WM_APP + 1, WM_APPLIED = WM_APP + 2;
HWND g_wnd, g_list;
HFONT g_font;
int g_dpi = 96;
std::vector<Item> g_items;
bool g_reverse = false, g_undo = false, g_busy = false;
std::thread g_work;
unsigned g_good, g_bad;
wstring g_log;
bool g_applyOk;

int px(int v) { return MulDiv(v, g_dpi, 96); }
HWND item(int id) { return GetDlgItem(g_wnd, id); }
void status(const wstring& s) { SetWindowTextW(item(ID_STATUS), s.c_str()); }
wstring num(size_t n) { return std::to_wstring(n); }
size_t selected() { return std::count_if(g_items.begin(), g_items.end(), [](auto& i) { return i.on && !i.done; }); }
void refresh() {
    for (int id : {ID_PATH, ID_BROWSE, ID_FWD, ID_REV, ID_UNDO}) EnableWindow(item(id), !g_busy);
    for (int id : {ID_ALL, ID_NONE}) EnableWindow(item(id), !g_busy && !g_items.empty());
    size_t n = g_busy ? 0 : selected();
    EnableWindow(item(ID_GO), n > 0);
    SetWindowTextW(item(ID_GO), ((g_undo ? L"復原" : L"改名") + (n ? L"（" + num(n) + L"）" : wstring())).c_str());
    SetWindowTextW(item(ID_SCAN), g_busy ? L"停止" : L"列出要改的檔名");
    InvalidateRect(g_list, nullptr, FALSE);
}
void showItems() {
    ListView_SetItemCountEx(g_list, 0, 0);
    ListView_SetItemCountEx(g_list, int(g_items.size()), 0);
}
void layout() {
    RECT r;
    GetClientRect(g_wnd, &r);
    int m = px(12), h = px(28), w = r.right - m * 2, y = m;
    auto put = [](int id, int x, int y, int w, int h) { MoveWindow(item(id), x, y, w, h, TRUE); };
    put(ID_LABEL, m, y + px(5), px(60), h);
    put(ID_PATH, m + px(60), y, w - px(60 + 88), h);
    put(ID_BROWSE, m + w - px(80), y, px(80), h);
    y += h + px(8);
    put(ID_FWD, m, y, px(190), h);
    put(ID_REV, m + px(196), y, px(190), h);
    put(ID_SCAN, m + w - px(140), y, px(140), h);
    y += h + px(8);
    int by = r.bottom - m - h;
    put(ID_LIST, m, y, w, by - px(8) - y);
    put(ID_ALL, m, by, px(64), h);
    put(ID_NONE, m + px(70), by, px(76), h);
    put(ID_STATUS, m + px(156), by + px(5), std::max(0, w - px(156 + 252)), h - px(5));
    put(ID_UNDO, m + w - px(246), by, px(98), h);
    put(ID_GO, m + w - px(140), by, px(140), h);
}
wstring getPath() {
    HWND e = item(ID_PATH);
    wstring s(GetWindowTextLengthW(e) + 1, 0);
    s.resize(GetWindowTextW(e, s.data(), int(s.size())));
    while (!s.empty() && (s.back() == L' ' || s.back() == L'"')) s.pop_back();
    while (!s.empty() && (s.front() == L' ' || s.front() == L'"')) s.erase(0, 1);
    return s;
}
void startScan() {
    wstring p = getPath();
    if (p.empty()) { status(L"請先選擇資料夾。"); SetFocus(item(ID_PATH)); return; }
    p = fullPath(p);
    DWORD a = GetFileAttributesW(longPath(p).c_str());
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) { status(L"找不到這個資料夾。"); return; }
    g_reverse = IsDlgButtonChecked(g_wnd, ID_REV) == BST_CHECKED;
    g_undo = false, g_busy = true, g_stop = false, g_seen = 0;
    g_items.clear();
    showItems();
    refresh();
    SetTimer(g_wnd, 1, 200, nullptr);
    if (g_work.joinable()) g_work.join();
    g_work = std::thread([p, rev = g_reverse] {
        auto s = std::make_unique<Scan>();
        walk(p, rev, winDir(), *s);
        PostMessageW(g_wnd, WM_SCANNED, 0, LPARAM(s.release()));
    });
}
void startApply() {
    size_t n = selected();
    wstring q = (g_undo ? L"要復原 " : L"要改名 ") + num(n) + L" 個項目嗎？";
    if (MessageBoxW(g_wnd, q.c_str(), L"UAO 檔名修改程式", MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return;
    g_busy = true, g_stop = false, g_seen = 0;
    refresh();
    SetTimer(g_wnd, 1, 200, nullptr);
    if (g_work.joinable()) g_work.join();
    g_work = std::thread([] {
        g_applyOk = apply(g_items, g_good, g_bad, g_log);
        PostMessageW(g_wnd, WM_APPLIED, 0, 0);
    });
}
void openUndo() {
    wchar_t f[1024] = L"";
    wstring dir = logDir();
    OPENFILENAMEW o{sizeof o};
    o.hwndOwner = g_wnd;
    o.lpstrFilter = L"改名紀錄 (*.log)\0*.log\0";
    o.lpstrFile = f;
    o.nMaxFile = 1024;
    o.lpstrInitialDir = dir.c_str();
    o.lpstrTitle = L"選擇要復原的改名紀錄";
    o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&o)) return;
    std::vector<Item> v;
    if (!loadUndo(f, v)) { MessageBoxW(g_wnd, L"這不是有效的改名紀錄。", L"UAO 檔名修改程式", MB_ICONWARNING); return; }
    g_items = std::move(v);
    g_undo = true;
    showItems();
    refresh();
    status(L"共 " + num(g_items.size()) + L" 項可復原，確認後按右下角的「復原」。");
}
void browse() {
    BROWSEINFOW b{g_wnd};
    b.lpszTitle = L"選擇要處理的資料夾";
    b.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE | BIF_NONEWFOLDERBUTTON;
    if (PIDLIST_ABSOLUTE id = SHBrowseForFolderW(&b)) {
        wchar_t p[MAX_PATH];
        if (SHGetPathFromIDListW(id, p)) SetWindowTextW(item(ID_PATH), p);
        CoTaskMemFree(id);
    }
}
void toggle(int i) {
    if (g_busy || i < 0 || i >= int(g_items.size()) || g_items[i].done) return;
    g_items[i].on = !g_items[i].on;
    refresh();
}
LRESULT onNotify(NMHDR* n) {
    if (n->idFrom != ID_LIST) return 0;
    if (n->code == LVN_GETDISPINFOW) {
        auto& t = reinterpret_cast<NMLVDISPINFOW*>(n)->item;
        if (t.iItem < 0 || t.iItem >= int(g_items.size())) return 0;
        auto& i = g_items[t.iItem];
        if (t.mask & LVIF_TEXT) {
            wstring s;
            if (t.iSubItem == 0) s = shown(i.from, false);
            else if (t.iSubItem == 1) s = shown(i.to, !g_undo && !g_reverse);
            else if (t.iSubItem == 2) s = shown(i.dir, false);
            else if (!g_busy) s = i.note;
            lstrcpynW(t.pszText, s.c_str(), t.cchTextMax);
        }
        if (t.mask & LVIF_STATE) t.state = INDEXTOSTATEIMAGEMASK(i.on ? 2 : 1), t.stateMask = LVIS_STATEIMAGEMASK;
    } else if (n->code == NM_CLICK || n->code == NM_DBLCLK) {
        LVHITTESTINFO h{};
        h.pt = reinterpret_cast<NMITEMACTIVATE*>(n)->ptAction;
        int i = ListView_HitTest(g_list, &h);
        if (h.flags == LVHT_ONITEMSTATEICON) toggle(i);
    } else if (n->code == LVN_KEYDOWN && reinterpret_cast<NMLVKEYDOWN*>(n)->wVKey == VK_SPACE) {
        toggle(ListView_GetNextItem(g_list, -1, LVNI_FOCUSED));
    }
    return 0;
}
void create() {
    auto add = [](const wchar_t* cls, const wchar_t* text, DWORD st, int id, DWORD ex = 0) {
        HWND h = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | st, 0, 0, 0, 0, g_wnd, HMENU(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
        SendMessageW(h, WM_SETFONT, WPARAM(g_font), TRUE);
        return h;
    };
    add(L"STATIC", L"資料夾", 0, ID_LABEL);
    add(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, ID_PATH, WS_EX_CLIENTEDGE);
    add(L"BUTTON", L"瀏覽…", WS_TABSTOP, ID_BROWSE);
    add(L"BUTTON", L"造字區 → 正式的字", WS_TABSTOP | WS_GROUP | BS_AUTORADIOBUTTON, ID_FWD);
    add(L"BUTTON", L"正式的字 → 造字區", BS_AUTORADIOBUTTON, ID_REV);
    add(L"BUTTON", L"列出要改的檔名", WS_TABSTOP | WS_GROUP, ID_SCAN);
    g_list = add(WC_LISTVIEWW, L"", WS_TABSTOP | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER, ID_LIST, WS_EX_CLIENTEDGE);
    ListView_SetExtendedListViewStyle(g_list, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
    ListView_SetCallbackMask(g_list, LVIS_STATEIMAGEMASK);
    const struct { const wchar_t* t; int w; } cols[] = {{L"目前檔名", 210}, {L"改成", 230}, {L"位置", 230}, {L"備註", 200}};
    for (int i = 0; i < 4; i++) {
        LVCOLUMNW c{LVCF_TEXT | LVCF_WIDTH};
        c.pszText = const_cast<wchar_t*>(cols[i].t);
        c.cx = px(cols[i].w);
        ListView_InsertColumn(g_list, i, &c);
    }
    add(L"BUTTON", L"全選", WS_TABSTOP, ID_ALL);
    add(L"BUTTON", L"全不選", WS_TABSTOP, ID_NONE);
    add(L"STATIC", L"選擇或拖曳資料夾進來，先列出再決定要不要改。", SS_ENDELLIPSIS | SS_NOPREFIX, ID_STATUS);
    add(L"BUTTON", L"復原紀錄…", WS_TABSTOP, ID_UNDO);
    add(L"BUTTON", L"改名", WS_TABSTOP, ID_GO);
    CheckRadioButton(g_wnd, ID_FWD, ID_REV, ID_FWD);
    DragAcceptFiles(g_wnd, TRUE);
    refresh();
}
LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_CREATE: g_wnd = w; create(); return 0;
    case WM_SIZE: layout(); return 0;
    case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {px(760), px(360)}; return 0;
    case WM_NOTIFY: return onNotify(reinterpret_cast<NMHDR*>(lp));
    case WM_CTLCOLORSTATIC: SetBkMode(HDC(wp), TRANSPARENT); return LRESULT(GetSysColorBrush(COLOR_BTNFACE));
    case WM_TIMER: status((g_busy ? L"處理中… " : L"") + num(g_seen)); return 0;
    case WM_DROPFILES: {
        wstring p(DragQueryFileW(HDROP(wp), 0, nullptr, 0) + 1, 0);
        p.resize(DragQueryFileW(HDROP(wp), 0, p.data(), UINT(p.size())));
        DragFinish(HDROP(wp));
        if (!g_busy) SetWindowTextW(item(ID_PATH), p.c_str());
        return 0;
    }
    case WM_SCANNED: {
        std::unique_ptr<Scan> s(reinterpret_cast<Scan*>(lp));
        KillTimer(w, 1);
        g_busy = false;
        g_items = std::move(s->items);
        showItems();
        refresh();
        wstring t = (g_stop ? L"已停止。" : L"") + (L"看過 " + num(s->files) + L" 項，列出 " + num(g_items.size()) + L" 項，勾選 " + num(selected()) + L" 項。");
        if (s->unmapped) t += L"有 " + num(s->unmapped) + L" 項含沒有對應的字。";
        if (s->denied) t += num(s->denied) + L" 個資料夾讀不到。";
        status(t);
        return 0;
    }
    case WM_APPLIED:
        KillTimer(w, 1);
        g_busy = false;
        refresh();
        status(!g_applyOk ? L"無法寫入改名紀錄，已停止。" : L"完成 " + num(g_good) + L" 項" + (g_bad ? L"，" + num(g_bad) + L" 項沒有改" : L"") + L"。要還原請按「復原紀錄…」。");
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BROWSE: browse(); break;
        case ID_SCAN: if (g_busy) g_stop = true; else startScan(); break;
        case IDOK: if (!g_busy && GetFocus() == item(ID_PATH)) startScan(); break;
        case ID_GO: startApply(); break;
        case ID_UNDO: openUndo(); break;
        case ID_ALL: case ID_NONE:
            for (auto& i : g_items) if (!i.done) i.on = LOWORD(wp) == ID_ALL && (g_undo || i.note != L"已有同名項目，不改");
            refresh();
            break;
        }
        return 0;
    case WM_CLOSE:
        g_stop = true;
        if (g_work.joinable()) g_work.join();
        DestroyWindow(w);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

// 命令列（供測試與批次）：UAO-Rename.exe scan|apply|undo <資料夾或紀錄檔> <報告檔> [reverse]
int cli(int n, wchar_t** a) {
    wstring mode = a[1];
    bool rev = n > 4 && !wcscmp(a[4], L"reverse");
    std::vector<Item> v;
    unsigned good = 0, bad = 0;
    wstring log;
    std::string out;
    bool ok = true;
    if (mode == L"undo") ok = loadUndo(a[2], v);
    else {
        Scan s;
        walk(fullPath(a[2]), rev, winDir(), s);
        v = std::move(s.items);
        out += "seen " + std::to_string(s.files) + " unmapped " + std::to_string(s.unmapped) + "\n";
    }
    if (ok && mode != L"scan") ok = apply(v, good, bad, log);
    for (auto& i : v) out += utf8(shown(i.from, false) + L" -> " + shown(i.to, mode != L"undo" && !rev) + L" | " + i.note) + "\n";
    out += "ok " + std::to_string(ok) + " good " + std::to_string(good) + " bad " + std::to_string(bad) + "\nlog " + utf8(log) + "\n";
    HANDLE h = CreateFileW(a[3], GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return 2;
    DWORD w;
    WriteFile(h, out.data(), DWORD(out.size()), &w, nullptr);
    CloseHandle(h);
    return ok && !bad ? 0 : 1;
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    if (!loadMaps()) { MessageBoxW(nullptr, L"讀不到 UAO 字碼表。", L"UAO 檔名修改程式", MB_ICONERROR); return 2; }
    int n;
    wchar_t** a = CommandLineToArgvW(GetCommandLineW(), &n);
    if (n >= 4 && (!wcscmp(a[1], L"scan") || !wcscmp(a[1], L"apply") || !wcscmp(a[1], L"undo"))) return cli(n, a);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX ic{sizeof ic, ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&ic);
    HDC dc = GetDC(nullptr);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(nullptr, dc);
    g_font = CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft JhengHei UI");
    WNDCLASSEXW c{sizeof c};
    c.lpfnWndProc = proc;
    c.hInstance = inst;
    c.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    c.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    c.lpszClassName = L"UaoRename";
    RegisterClassExW(&c);
    HWND w = CreateWindowExW(0, c.lpszClassName, L"UAO 檔名修改程式", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, px(920), px(520), nullptr, nullptr, inst, nullptr);
    if (n == 2) SetWindowTextW(item(ID_PATH), a[1]);
    ShowWindow(w, show);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
        if (!IsDialogMessageW(w, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
