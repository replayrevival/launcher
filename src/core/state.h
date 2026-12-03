#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// What the launcher remembers between runs (launcher_state.json in the data dir).
struct LauncherState {
    std::string gamePath;    // folder or disc image the user chose
    std::string gameKind;    // "folder" | "disc image"
    std::string gameTitle;   // from the game's certificate when it was verified
    std::string gameRegion;
    std::string sha256;      // of the game's main program file when verified
    uint64_t pathSize = 0;   // size and mtime of the chosen file, to notice changes
    int64_t pathMtime = 0;
    // Set when the game folder was unpacked from a disc image by the launcher: the image it came from (so picking it again reuses the folder).
    std::string sourceImage;
    uint64_t sourceSize = 0;
    int64_t sourceMtime = 0;

    bool vrrDefaultedOff = false;  // variable refresh was set to Off by the launcher's own default, not by the user
    int uiSize = 0;         // "UI size": 0 = Auto (the larger of the Windows display scaling and window height / 1080), else 75..200 percent
    int backupKeep = 5;     // how many backup copies to keep: 3, 5 or 10
    bool autoBackup = true; // back up before an update and after a play session
    std::string lastRunVersion;   // launcher version that ran last (a change means an update happened: back up first)
    std::string lastBackupSig;    // signature of the saves at the last automatic backup (nothing changed = no new copy)
    std::string tvMode = "auto";  // "auto" (on in Steam Game Mode / Steam Deck), "on" or "off"
    std::vector<std::string> recentDirs;  // folders chosen in the file browser, newest first (at most 8)
    bool firstStartNote = false;  // show the one-time "your settings started on MAX" note on Overview until the first PLAY or preset click
    bool devGameConsole = false;  // hidden developer toggle ("dev_game_console" in launcher_state.json): the game opens its own console
    bool updateCheck = true;      // look for a newer launcher release now and then (a quiet request to GitHub)
    int64_t lastUpdateCheck = 0;  // unix seconds of the last request
    std::string latestTag, latestUrl;  // newest release seen, kept so the note shows even when offline later
    int displayChoice = -1;  // monitor the user picked on the Video tab (-1 = never chose: use the one the launcher is on)

    bool load(const std::filesystem::path& file);
    bool save(const std::filesystem::path& file, std::string& err) const;
    void clearGame();
};

// Size and modification time of `p` (0 when unavailable); used to detect a changed file.
void statPath(const std::filesystem::path& p, uint64_t& size, int64_t& mtime);
