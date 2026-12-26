#include "platform/RunningGame.h"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <cwctype>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool nameIsGame(const fs::path& exe) {
    std::wstring s = exe.stem().wstring();
    for (auto& c : s) c = wchar_t(std::towlower(c));
    if (s.size() < 10 || s.compare(0, 3, L"ste") != 0 || (s[3] != L'-' && s[3] != L'_') || s.compare(4, 6, L"recomp") != 0)
        return false;
    return s.size() == 10 || s[10] == L'-' || s[10] == L'_';
}

bool resourceIsGame(const fs::path& exe) {
    const std::wstring w = exe.wstring();
    DWORD handle = 0;
    const DWORD size = GetFileVersionInfoSizeW(w.c_str(), &handle);
    if (!size) return false;
    std::vector<char> data(size);
    if (!GetFileVersionInfoW(w.c_str(), 0, size, data.data())) return false;
    struct LangCp { WORD lang, cp; } *tr = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&tr), &len) || len < sizeof(LangCp))
        return false;
    wchar_t sub[64];
    swprintf(sub, 64, L"\\StringFileInfo\\%04x%04x\\InternalName", tr->lang, tr->cp);
    wchar_t* val = nullptr;
    if (!VerQueryValueW(data.data(), sub, reinterpret_cast<void**>(&val), &len) || !val) return false;
    return _wcsicmp(val, L"ste-recomp") == 0;
}

// The program is in the install folder or below it (compared as folders, so junctions and drive aliases still match).
bool isUnder(const fs::path& exe, const fs::path& dir) {
    std::error_code ec;
    for (fs::path p = exe.parent_path(); !p.empty(); p = p.parent_path()) {
        if (fs::equivalent(p, dir, ec)) return true;
        if (p == p.parent_path()) break;
    }
    return false;
}

struct WindowSearch {
    DWORD pid = 0;
    HWND best = nullptr;
    long long area = -1;
};

BOOL CALLBACK pickWindow(HWND h, LPARAM lp) {
    auto* s = reinterpret_cast<WindowSearch*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != s->pid || !IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    RECT r{};
    GetWindowRect(h, &r);
    const long long area = IsIconic(h) ? 0 : static_cast<long long>(r.right - r.left) * (r.bottom - r.top);
    if (area > s->area) { s->area = area; s->best = h; }
    return TRUE;
}

HWND mainWindow(DWORD pid) {
    WindowSearch s;
    s.pid = pid;
    EnumWindows(pickWindow, reinterpret_cast<LPARAM>(&s));
    return s.best;
}

}  // namespace

RunningGame findRunningGame(const fs::path& installDir) {
    RunningGame found;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return found;
    PROCESSENTRY32W e{};
    e.dwSize = sizeof e;
    for (BOOL more = Process32FirstW(snap, &e); more; more = Process32NextW(snap, &e)) {
        HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, e.th32ProcessID);
        if (!p) continue;
        std::vector<wchar_t> buf(32768);
        DWORD n = DWORD(buf.size());
        const bool alive = WaitForSingleObject(p, 0) == WAIT_TIMEOUT && QueryFullProcessImageNameW(p, 0, buf.data(), &n);
        CloseHandle(p);
        if (!alive) continue;
        const fs::path exe(std::wstring(buf.data(), n));
        if (!isUnder(exe, installDir) || (!nameIsGame(exe) && !resourceIsGame(exe))) continue;
        found.running = true;
        found.pid = e.th32ProcessID;
        if (mainWindow(e.th32ProcessID)) break;  // prefer the copy that can be shown
    }
    CloseHandle(snap);
    return found;
}

bool bringGameToFront(unsigned long pid) {
    HWND h = mainWindow(pid);
    if (!h) return false;
    if (IsIconic(h)) ShowWindowAsync(h, SW_RESTORE);  // async: a game that stopped responding must not hang us
    SetForegroundWindow(h);  // Windows may refuse focus; the window is there all the same
    return true;
}
#else
RunningGame findRunningGame(const std::filesystem::path&) { return {}; }
bool bringGameToFront(unsigned long) { return false; }
#endif
