#pragma once
// "Bring over my saves, settings and mods from my old version": copies the player's own data from an older Replay Revival install
// (the download runs portable: saves\ and data\ sit next to the program) into the running install.
// The old install is only read: nothing in it is moved, changed or removed. No UI and no SDL in here.
//
// What is copied (into <new>):
//   saves\                         only when the new install has no saves yet (never mixed with another set of save images)
//   data\launcher_state.json       the remembered game, window choices, other launcher choices
//   data\input_mapping.json        controller mapping
//   data\game_settings\            the ini files passed to the game
//   data\mods\                     order.json (on/off and load order) and the player's own mods; a mod the new version already ships
//                                  keeps the new copy (the launcher swaps a changed bundled mod in by itself); _built, _removed and
//                                  _seeded are not copied (the player re-runs Prepare mods)
//   texturepacks\                  folders the new install does not have
// Not copied: data\game\ (an unpacked disc stays in the old folder and is used from there), logs, shadercache, crash reports.
// Files in the new install that an import replaces (state, mapping, ini files, order.json) are first moved to data\_before_import\.
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "core/fs_copy.h"

struct OldInstall {
    std::filesystem::path root;
    std::string label;          // the folder name, e.g. ReplayRevival-STE-v0.4.3-alpha
    uint64_t savesBytes = 0;
    bool hasSettings = false;
    int modCount = 0;
};

// True when `dir` looks like a Replay Revival install: launcher.exe plus a data\ or saves\ folder with something in it.
bool looksLikeOldInstall(const std::filesystem::path& dir);
OldInstall describeOldInstall(const std::filesystem::path& dir);
// Looks in the folder that holds `exeDir` (the new install's parent) and in that folder's parent one level down
// (e.g. a "Downloads" full of version folders). Skips `exeDir` itself. Newest folder name first.
std::vector<OldInstall> findOldInstalls(const std::filesystem::path& exeDir);

using ImportProgress = CopyProgress;   // see core/fs_copy.h

struct ImportResult {
    bool ok = false;
    bool cancelled = false;
    std::string error;                // plain words when !ok
    std::string summary;              // plain words when ok: what was brought over
    bool savesCopied = false, savesSkipped = false, settingsCopied = false;
    int modsCopied = 0;
    uint64_t bytes = 0;
};

// Size of what an import would copy into `newRoot` (used for the progress bar and the free-space check).
uint64_t importBytes(const std::filesystem::path& oldRoot, const std::filesystem::path& newRoot);
// Copies as described above. `newRoot` is the new install's folder (the one holding launcher.exe).
ImportResult importFromOld(const std::filesystem::path& oldRoot, const std::filesystem::path& newRoot, ImportProgress* progress);
