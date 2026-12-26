// Checks findRunningGame against stand-in programs: copies of this test, started with "--sleep". Exit code 0 = pass.
#include "platform/RunningGame.h"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>

namespace fs = std::filesystem;

static int failures = 0;
static void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

static PROCESS_INFORMATION startSleeper(const fs::path& exe) {
    std::wstring cmd = L"\"" + exe.wstring() + L"\" --sleep";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) ++failures;
    return pi;
}

static void stop(PROCESS_INFORMATION& pi) {
    if (!pi.hProcess) return;
    TerminateProcess(pi.hProcess, 0);
    WaitForSingleObject(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    pi = {};
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--sleep") == 0) { Sleep(30000); return 0; }
    wchar_t self[32768];
    GetModuleFileNameW(nullptr, self, 32768);
    const fs::path root = fs::temp_directory_path() / "ste_running_test";
    fs::create_directories(root / "install" / "online_test");
    fs::create_directories(root / "other");
    const fs::path named = root / "install" / "ste-recomp.exe", candidate = root / "install" / "online_test" / "ste_recomp_c1.exe",
                   unrelated = root / "install" / "ste_recompiler.exe", elsewhere = root / "other" / "ste-recomp.exe";
    for (const auto& p : {named, candidate, unrelated, elsewhere}) fs::copy_file(self, p, fs::copy_options::overwrite_existing);

    const fs::path install = root / "install";
    check(!findRunningGame(install).running, "nothing running");
    auto a = startSleeper(elsewhere);
    check(!findRunningGame(install).running, "a game in another folder does not count");
    auto b = startSleeper(unrelated);
    check(!findRunningGame(install).running, "a program that only looks similar does not count");
    auto c = startSleeper(named);
    const RunningGame r = findRunningGame(install);
    check(r.running && r.pid == c.dwProcessId, "ste-recomp.exe in this folder counts");
    check(!bringGameToFront(r.pid), "no window to bring forward");
    stop(c);
    check(!findRunningGame(install).running, "gone after it ends");
    auto d = startSleeper(candidate);
    check(findRunningGame(install).running, "a candidate name in a subfolder counts");
    stop(a); stop(b); stop(d);
    return failures ? 1 : 0;
}
