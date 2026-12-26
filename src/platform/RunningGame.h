#pragma once
#include <filesystem>

// Is the game from this install folder already running, whoever started it (this launcher, another launcher window,
// an earlier one that was closed, or a double click)? Read-only: never stops or changes a process.
// "The game" is what the project's tools\game_running.ps1 counts: a program whose version resource says InternalName
// 'ste-recomp', or whose file name is ste-recomp / ste_recomp with an optional -suffix or _suffix.
// Windows only; other platforms always report "not running".
struct RunningGame {
    bool running = false;
    unsigned long pid = 0;  // the copy with a window, when there is one
};
RunningGame findRunningGame(const std::filesystem::path& installDir);

// Restores (if minimised) and focuses that process's main window. False only when it has no visible window (still
// starting or closing).
bool bringGameToFront(unsigned long pid);
