#pragma once
// Backups of what cannot be rebuilt (Miko, 2026-12-03): the saves, the settings, the mod switches and the player's own mods.
// NEVER the unpacked game or disc data (data\game\), caches, logs, the shader cache, built mod files (_built) or the mods the
// download itself ships (they come back with every download). Keeps the newest N copies (3, 5 or 10; default 5) and DELETES the
// launcher's own older copies beyond that (only folders that carry its own backup.json inside the backups folder; never the saves or
// anything else), so the backups never grow without limit on a player's PC. A restore first sets the current files aside as a
// copy of its own, so a restore can always be undone. No UI and no SDL in here.
//
// Layout of one copy:  <install>\data\save_backups\<YYYYMMDD-HHMMSS>-<reason>\
//     backup.json            {id, created, reason, game_version, launcher_version, bytes, items[]}
//     saves\                 the whole saves folder except top-level Cache* folders (the game rebuilds them)
//     data\launcher_state.json, data\input_mapping.json, data\game_settings\, data\mods\order.json,
//     data\mods\<player's own mod folders>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

#include "core/fs_copy.h"

struct BackupMeta {
    std::string id, created, reason, gameVersion, launcherVersion;
    uint64_t bytes = 0;
    std::vector<std::string> items;
};

struct BackupEntry {
    BackupMeta meta;
    std::filesystem::path dir;
};

struct BackupOptions {
    int keep = 5;
    std::set<std::string> bundledModIds;   // mod folders the download ships: not backed up (the player's own mods are)
    std::string launcherVersion;
};

std::filesystem::path backupsDir(const std::filesystem::path& root);
// Newest first. Copies without a readable backup.json are listed with the folder name as id and no details.
std::vector<BackupEntry> listBackups(const std::filesystem::path& root);
// What a copy would hold, in bytes (for the "needs about X GB" line and the free-space check).
uint64_t backupBytes(const std::filesystem::path& root, const BackupOptions& o);

struct BackupResult {
    bool ok = false, cancelled = false;
    std::string error;       // plain words
    std::string id;
    uint64_t bytes = 0;
    int pruned = 0;          // older copies deleted to stay within the keep count
};
// reason: "update", "session", "manual", ... (a short word; made safe for a folder name). Prunes down to o.keep afterwards.
BackupResult createBackup(const std::filesystem::path& root, const std::string& reason, const std::string& gameVersion, const BackupOptions& o,
                          CopyProgress* progress);
// Deletes the launcher's own copies beyond the newest `keep` (a folder is only touched if isOwnBackup says it is one). Returns how many.
int pruneBackups(const std::filesystem::path& root, int keep);
// True for a folder made by this code: directly inside <root>\data\save_backups, named like a backup id, with a matching backup.json.
bool isOwnBackup(const std::filesystem::path& root, const std::filesystem::path& dir);
// Deletes one copy by id after the same check (for "Delete this copy" on the Saves screen). False if it is not one of ours.
bool removeOwnBackup(const std::filesystem::path& root, const std::string& id);

struct RestoreResult {
    bool ok = false, cancelled = false;
    std::string error;
    std::string safetyId;    // the copy of what was there before the restore
};
// Puts copy `id` back. The current saves are first MOVED (not copied) into a "before-restore" copy, together with copies of the
// current settings and mod switches, so nothing is lost and a restore can be undone by restoring that copy.
RestoreResult restoreBackup(const std::filesystem::path& root, const std::string& id, const std::string& gameVersion, const BackupOptions& o,
                            CopyProgress* progress);
// A plain one-line description for the Saves screen: "Before update to v0.4.3 · 2026-12-03 11:12 · 4.9 GB".
std::string describeBackup(const BackupMeta& m);
