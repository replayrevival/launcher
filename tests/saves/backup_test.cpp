// Checks of the save backups (src/core/save_backup.cpp). Works in a temp folder given as argv[1]. Exit code 0 = all pass.
#include "core/save_backup.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <thread>

namespace fs = std::filesystem;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}
static std::string get(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("usage: backup_test <empty temp folder>\n"); return 2; }
    const fs::path root = argv[1];
    std::error_code ec;
    put(root / "saves/UDATA/49470073/SaveImage.xbx", "save-A");
    put(root / "saves/Partition1.img", std::string(5000, 'p'));
    put(root / "saves/Cache/c.bin", "cache");
    put(root / "saves/Cache.mods_1/c2.bin", "cache2");
    put(root / "data/launcher_state.json", "{\"a\":1}");
    put(root / "data/input_mapping.json", "{}");
    put(root / "data/game_settings/ste_video.ini", "v=1");
    put(root / "data/mods/order.json", "{\"enabled\":{\"my.mod\":true}}");
    put(root / "data/mods/my.mod/manifest.json", "{\"id\":\"my.mod\"}");
    put(root / "data/mods/ste.biollante/manifest.json", "{\"id\":\"ste.biollante\"}");
    put(root / "data/mods/_built/x.bin", "built");
    put(root / "data/game/STE/default.xbe", std::string(20000, 'g'));
    put(root / "data/logs/play.out", "log");

    BackupOptions o;
    o.bundledModIds = {"ste.biollante", "ste.solo-destruction"};
    o.launcherVersion = "0.4.4";
    o.keep = 5;

    BackupResult b = createBackup(root, "update", "0.4.3+c460", o, nullptr);
    CHECK(b.ok);
    const fs::path d = backupsDir(root) / b.id;
    CHECK(get(d / "saves/UDATA/49470073/SaveImage.xbx") == "save-A");
    CHECK(fs::exists(d / "saves/Partition1.img.zlib") && !fs::exists(d / "saves/Partition1.img"));   // stored compressed
    CHECK(!fs::exists(d / "saves/Cache") && !fs::exists(d / "saves/Cache.mods_1"));          // rebuildable caches are not backed up
    CHECK(fs::exists(d / "data/launcher_state.json") && fs::exists(d / "data/input_mapping.json") && fs::exists(d / "data/game_settings/ste_video.ini"));
    CHECK(fs::exists(d / "data/mods/order.json") && fs::exists(d / "data/mods/my.mod/manifest.json"));   // mod switches and the player's own mod
    CHECK(!fs::exists(d / "data/mods/ste.biollante"));                                         // a mod the download ships
    CHECK(!fs::exists(d / "data/mods/_built") && !fs::exists(d / "data/game") && !fs::exists(d / "data/logs"));   // rebuilt or game data: never
    auto list = listBackups(root);
    CHECK(list.size() == 1 && list[0].meta.reason == "update" && list[0].meta.gameVersion == "0.4.3+c460" && list[0].meta.launcherVersion == "0.4.4");
    CHECK(describeBackup(list[0].meta).find("Before an update") == 0 && describeBackup(list[0].meta).find("game 0.4.3+c460") != std::string::npos);
    CHECK(backupBytes(root, o) < 15000);   // the 20 KB game file is not counted

    // retention: 7 copies in total, the newest 5 stay, the 2 oldest are DELETED (no _removed folder: it must not grow on a player's PC)
    for (int i = 0; i < 6; ++i) CHECK(createBackup(root, "manual", "0.4.3", o, nullptr).ok);
    list = listBackups(root);
    CHECK(list.size() == 5);
    CHECK(!fs::exists(backupsDir(root) / "_removed"));
    int dirs = 0;
    for (auto& e : fs::directory_iterator(backupsDir(root))) { (void)e; ++dirs; }
    CHECK(dirs == 5);

    // safety: pruning only ever touches the launcher's own copies inside the backups folder
    put(backupsDir(root) / "20200101-000000-decoy-no-marker/precious.txt", "mine");                    // looks like an id, no backup.json
    put(backupsDir(root) / "20200101-000001-decoy-wrong-id/backup.json", "{\"id\":\"other\",\"items\":[]}");   // marker with another id
    put(backupsDir(root) / "notes-not-a-backup/backup.json", "{\"id\":\"notes-not-a-backup\",\"items\":[]}");  // not named like a backup
    put(root / "precious-outside.txt", "outside");
    CHECK(!isOwnBackup(root, backupsDir(root) / "20200101-000000-decoy-no-marker"));
    CHECK(!isOwnBackup(root, backupsDir(root) / "20200101-000001-decoy-wrong-id"));
    CHECK(!isOwnBackup(root, backupsDir(root) / "notes-not-a-backup"));
    CHECK(!isOwnBackup(root, root / "saves"));                       // not inside the backups folder
    CHECK(!isOwnBackup(root, backupsDir(root) / ".." / ".." / "saves"));
    CHECK(!removeOwnBackup(root, "..") && !removeOwnBackup(root, "../saves") && !removeOwnBackup(root, "..\\saves"));
    CHECK(pruneBackups(root, 3) == 2);                                // keep-count 3: two of ours go, the decoys stay
    CHECK(listBackups(root).size() == 3 + 3);                         // 3 own + 3 decoy folders are listed (decoys have no details)
    CHECK(fs::exists(backupsDir(root) / "20200101-000000-decoy-no-marker/precious.txt"));
    CHECK(fs::exists(backupsDir(root) / "notes-not-a-backup/backup.json"));
    CHECK(fs::exists(root / "precious-outside.txt") && fs::exists(root / "saves/UDATA/49470073/SaveImage.xbx") && fs::exists(root / "data/game/STE/default.xbe"));
    CHECK(pruneBackups(root, 10) == 0);
    {   // listBackups shows folders without a readable marker; an own-copy check keeps them out of any delete
        int own = 0;
        for (auto& e : listBackups(root)) own += isOwnBackup(root, e.dir) ? 1 : 0;
        CHECK(own == 3);
    }
    list = listBackups(root);
    {   // the newest own copy is the one to restore below
        std::vector<BackupEntry> ours;
        for (auto& e : list) if (isOwnBackup(root, e.dir)) ours.push_back(e);
        list = ours;
    }

    // restore: change the live saves, restore the newest copy, check the change is undone and the current files were kept as a copy
    put(root / "saves/UDATA/49470073/SaveImage.xbx", "save-B-changed");
    put(root / "data/game_settings/ste_video.ini", "v=2");
    const std::string newest = list[0].meta.id;
    RestoreResult r = restoreBackup(root, newest, "0.4.3", o, nullptr);
    CHECK(r.ok);
    CHECK(get(root / "saves/UDATA/49470073/SaveImage.xbx") == "save-A");
    CHECK(get(root / "data/game_settings/ste_video.ini") == "v=1");
    CHECK(fs::exists(backupsDir(root) / r.safetyId / "saves/UDATA/49470073/SaveImage.xbx") && get(backupsDir(root) / r.safetyId / "saves/UDATA/49470073/SaveImage.xbx") == "save-B-changed");
    CHECK(get(backupsDir(root) / r.safetyId / "data/game_settings/ste_video.ini") == "v=2");
    CHECK(fs::exists(root / "data/game/STE/default.xbe"));   // game data untouched
    CHECK(!restoreBackup(root, "does-not-exist", "0.4.3", o, nullptr).ok);
    CHECK(get(root / "saves/Partition1.img") == std::string(5000, 'p'));   // the compressed image comes back byte for byte

    // unchanged content = no new automatic copy, whatever the file times say; a manual copy is always made
    {
        put(root / "saves/UDATA/49470073/SaveImage.xbx", "save-new");
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));   // ids sort by the second they were made
        const BackupResult first = createBackup(root, "session", "0.4.3", o, nullptr);
        CHECK(first.ok && !first.skipped);
        fs::last_write_time(root / "saves/Partition1.img", fs::file_time_type::clock::now() + std::chrono::hours(1));
        put(root / "data/launcher_state.json", "{\"a\":2}");
        put(root / "saves/Partition5.img", "cache the game rewrites at every start");
        const BackupResult same = createBackup(root, "session", "0.4.3", o, nullptr);
        CHECK(same.ok && same.skipped && same.id == first.id);
        const BackupResult manual = createBackup(root, "manual", "0.4.3", o, nullptr);
        CHECK(manual.ok && !manual.skipped);
        put(root / "saves/UDATA/49470073/SaveImage.xbx", "save-C");
        const BackupResult changed = createBackup(root, "session", "0.4.3", o, nullptr);
        CHECK(changed.ok && !changed.skipped);
    }

    // conversion of copies made by 0.4.4 - 0.4.5 (images stored in full): compressed, verified, restorable byte for byte
    {
        const fs::path r2 = root / "upgrade";
        std::string big(3 << 20, '\0');
        big.replace(100000, 7, "payload");
        put(r2 / "saves/Partition1.img", big);
        put(r2 / "saves/UDATA/s.xbx", "old-save");
        auto oldCopy = [&](const std::string& id) {
            const fs::path c = backupsDir(r2) / id;
            put(c / "saves/Partition1.img", big);
            put(c / "saves/UDATA/s.xbx", "old-save");
            put(c / "backup.json", "{\"id\":\"" + id + "\",\"reason\":\"session\",\"items\":[\"saves\"]}");
        };
        oldCopy("20260101-000000-session");
        oldCopy("20260102-000000-session");
        put(backupsDir(r2) / "20260103-000000-mine/saves/Partition1.img", big);   // no marker: never touched
        put(backupsDir(r2) / "20260101-000000-session/saves/Partition1.img.zlib.importing.failed", "cut short");
        CHECK(needsCompaction(r2));
        const CompactResult c = compactBackups(r2, o, nullptr, 0);
        CHECK(c.converted == 2 && c.failed == 0 && c.removed == 0 && c.freed > 0);
        CHECK(!needsCompaction(r2));
        CHECK(!fs::exists(backupsDir(r2) / "20260101-000000-session/saves/Partition1.img.zlib.importing.failed"));
        CHECK(fs::exists(backupsDir(r2) / "20260101-000000-session/saves/Partition1.img.zlib") && !fs::exists(backupsDir(r2) / "20260101-000000-session/saves/Partition1.img"));
        CHECK(fs::file_size(backupsDir(r2) / "20260103-000000-mine/saves/Partition1.img") == big.size());
        CHECK(fs::exists(r2 / "saves/Partition1.img") && get(r2 / "data/logs/launcher.log").find("2 compressed") != std::string::npos);
        const BackupResult same = createBackup(r2, "update", "0.4.5", o, nullptr);
        CHECK(same.ok && same.skipped);   // converted copies carry their content hash
        put(r2 / "saves/Partition1.img", "changed");
        CHECK(restoreBackup(r2, "20260101-000000-session", "0.4.5", o, nullptr).ok);
        CHECK(get(r2 / "saves/Partition1.img") == big && get(r2 / "saves/UDATA/s.xbx") == "old-save");
        // a nearly full drive: only the newest copy is kept
        const fs::path r3 = root / "tight";
        for (const char* id : {"20260101-000000-session", "20260102-000000-session"}) {
            put(backupsDir(r3) / id / "saves/Partition1.img", big);
            put(backupsDir(r3) / id / "backup.json", std::string("{\"id\":\"") + id + "\",\"items\":[\"saves\"]}");
        }
        const CompactResult t = compactBackups(r3, o, nullptr, ~0ull);
        CHECK(t.removed == 1 && t.converted == 1 && listBackups(r3).size() == 1 && listBackups(r3)[0].meta.id == "20260102-000000-session");
    }

    std::printf(failures ? "%d failure(s)\n" : "all passed\n", failures);
    return failures ? 1 : 0;
}
