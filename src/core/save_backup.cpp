#include "core/save_backup.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>

#include <nlohmann/json.hpp>

#include "core/sha256.h"

namespace fs = std::filesystem;

namespace {

bool isCacheName(const std::string& n) { return n == "Cache" || n.rfind("Cache.", 0) == 0; }

std::string nowStamp() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char b[32];
    std::strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tm);
    return b;
}

std::string isoFromStamp(const std::string& id) {   // 20261203-131500-xyz -> 2026-12-03 13:15
    if (id.size() < 15 || id[8] != '-') return id;
    return id.substr(0, 4) + "-" + id.substr(4, 2) + "-" + id.substr(6, 2) + " " + id.substr(9, 2) + ":" + id.substr(11, 2);
}

std::string safeReason(const std::string& r) {
    std::string o;
    for (char c : r) o += (std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '-');
    if (o.empty()) o = "manual";
    if (o.size() > 24) o.resize(24);
    return o;
}

bool ownMod(const std::string& name, const BackupOptions& o) { return !name.empty() && name[0] != '_' && !o.bundledModIds.count(name); }

// Items outside saves\: relative paths below <root>\data and what kind they are.
struct Item { std::string rel; bool dir; };
std::vector<Item> dataItems(const fs::path& root, const BackupOptions& o) {
    std::vector<Item> v = {{"launcher_state.json", false}, {"input_mapping.json", false}, {"game_settings", true}, {"mods/order.json", false}};
    std::error_code ec;
    const fs::path mods = root / "data" / "mods";
    if (fs::is_directory(mods, ec))
        for (fs::directory_iterator it(mods, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            const std::string name = it->path().filename().string();
            if (it->is_directory(e2) && ownMod(name, o)) v.push_back({"mods/" + name, true});
        }
    return v;
}

uint64_t savesBytes(const fs::path& savesDir) {
    uint64_t n = 0;
    std::error_code ec;
    if (!fs::is_directory(savesDir, ec)) return 0;
    for (fs::directory_iterator it(savesDir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (isCacheName(it->path().filename().string())) continue;
        n += it->is_directory(e2) ? dirBytes(it->path()) : estimatedBytes(it->path());
    }
    return n;
}

// Disk images at the top of a saves folder.
std::vector<std::string> imageNames(const fs::path& savesDir) {
    std::vector<std::string> v;
    std::error_code ec;
    if (fs::is_directory(savesDir, ec))
        for (fs::directory_iterator it(savesDir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            if (isDiskImage(n)) v.push_back(n);
        }
    std::sort(v.begin(), v.end());
    return v;
}

std::set<std::string> cacheNames(const fs::path& savesDir) {
    std::set<std::string> s;
    std::error_code ec;
    if (fs::is_directory(savesDir, ec))
        for (fs::directory_iterator it(savesDir, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            if (isCacheName(n)) s.insert(n);
        }
    return s;
}

void writeMeta(const fs::path& dir, const BackupMeta& m) {
    nlohmann::json j;
    j["id"] = m.id;
    j["created"] = m.created;
    j["reason"] = m.reason;
    j["game_version"] = m.gameVersion;
    j["launcher_version"] = m.launcherVersion;
    j["bytes"] = m.bytes;
    j["items"] = m.items;
    if (!m.contentHash.empty()) j["content_hash"] = m.contentHash;
    std::ofstream f(dir / "backup.json", std::ios::binary | std::ios::trunc);
    f << j.dump(2);
}

BackupMeta readMeta(const fs::path& dir) {
    BackupMeta m;
    m.id = dir.filename().string();
    std::ifstream f(dir / "backup.json", std::ios::binary);
    if (!f) return m;
    const nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    if (!j.is_object()) return m;
    auto str = [&](const char* k) { return j.contains(k) && j[k].is_string() ? j[k].get<std::string>() : std::string(); };
    if (!str("id").empty()) m.id = str("id");
    m.created = str("created");
    m.reason = str("reason");
    m.gameVersion = str("game_version");
    m.contentHash = str("content_hash");
    m.launcherVersion = str("launcher_version");
    m.bytes = j.value("bytes", uint64_t(0));
    if (j.contains("items") && j["items"].is_array())
        for (auto& i : j["items"])
            if (i.is_string()) m.items.push_back(i.get<std::string>());
    return m;
}

bool copyItem(const fs::path& from, const fs::path& to, const Item& it, bool replace, CopyProgress* p, std::string& err) {
    std::error_code ec;
    if (it.dir) {
        if (!fs::is_directory(from, ec)) return true;
        return copyTree(from, to, {}, p, err);   // existing files stay; callers needing replacement clear the way by moving first
    }
    if (!fs::is_regular_file(from, ec)) return true;
    return copyFileChunked(from, to, replace, p, err);
}

}  // namespace

fs::path backupsDir(const fs::path& root) { return root / "data" / "save_backups"; }

std::vector<BackupEntry> listBackups(const fs::path& root) {
    std::vector<BackupEntry> v;
    std::error_code ec;
    const fs::path d = backupsDir(root);
    if (!fs::is_directory(d, ec)) return v;
    for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        const std::string name = it->path().filename().string();
        if (!it->is_directory(e2) || name.empty() || name[0] == '_') continue;
        v.push_back({readMeta(it->path()), it->path()});
    }
    std::sort(v.begin(), v.end(), [](const BackupEntry& a, const BackupEntry& b) { return a.dir.filename().string() > b.dir.filename().string(); });
    return v;
}

uint64_t backupBytes(const fs::path& root, const BackupOptions& o) {
    uint64_t n = savesBytes(root / "saves");
    for (const Item& i : dataItems(root, o)) {
        const fs::path p = root / "data" / i.rel;
        n += i.dir ? dirBytes(p) : fileBytes(p);
    }
    return n;
}

// True only for a folder this code made: directly inside <root>\data\save_backups, named like a backup id, holding a backup.json whose
// "id" is the folder name and that lists items. Nothing else is ever removed by pruning.
bool isOwnBackup(const fs::path& root, const fs::path& dir) {
    std::error_code ec;
    if (dir.empty() || dir.filename().empty()) return false;
    const fs::path parent = dir.parent_path();
    if (!fs::equivalent(parent, backupsDir(root), ec) || ec) return false;
    const std::string name = dir.filename().string();
    if (name.size() < 16 || name[8] != '-' || !std::isdigit(static_cast<unsigned char>(name[0]))) return false;
    if (fs::is_symlink(dir, ec)) return false;
    std::ifstream f(dir / "backup.json", std::ios::binary);
    if (!f) return false;
    const nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    return j.is_object() && j.contains("id") && j["id"].is_string() && j["id"].get<std::string>() == name && j.contains("items") && j["items"].is_array();
}

bool removeOwnBackup(const fs::path& root, const std::string& id) {
    const fs::path dir = backupsDir(root) / id;
    if (id.find('/') != std::string::npos || id.find('\\') != std::string::npos || id.find("..") != std::string::npos) return false;
    if (!isOwnBackup(root, dir)) return false;
    std::error_code ec;
    fs::remove_all(dir, ec);
    return !ec;
}

int pruneBackups(const fs::path& root, int keep) {
    if (keep < 1) keep = 1;
    std::vector<std::string> own;   // newest first; only the launcher's own copies count and can ever be removed
    for (const auto& e : listBackups(root))
        if (isOwnBackup(root, e.dir)) own.push_back(e.dir.filename().string());
    int removed = 0;
    for (size_t i = size_t(keep); i < own.size(); ++i)
        if (removeOwnBackup(root, own[i])) ++removed;
    return removed;
}

std::string backupContentHash(const fs::path& root, const BackupOptions& o) {
    std::vector<std::pair<std::string, fs::path>> files;
    std::error_code ec;
    auto addTree = [&](const fs::path& p, const std::string& rel) {
        std::error_code e;
        if (fs::is_regular_file(p, e)) { files.push_back({rel, p}); return; }
        for (fs::recursive_directory_iterator it(p, e), end; !e && it != end; it.increment(e)) {
            std::error_code e2;
            if (it->is_regular_file(e2)) files.push_back({rel + "/" + it->path().lexically_relative(p).generic_string(), it->path()});
        }
    };
    const fs::path saves = root / "saves";
    if (fs::is_directory(saves, ec))
        for (fs::directory_iterator it(saves, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            // the partition table (0) and the cache partitions (3-5) are rewritten by the game at every start: copied, but not
            // counted as a change
            const bool rewritten = isDiskImage(n) && (n[9] == '0' || n[9] >= '3');
            if (!isCacheName(n) && !rewritten) addTree(it->path(), "saves/" + n);
        }
    for (const Item& i : dataItems(root, o))
        if (i.rel != "launcher_state.json") addTree(root / "data" / i.rel, "data/" + i.rel);   // rewritten at every start
    std::sort(files.begin(), files.end());
    Sha256 sha;
    for (const auto& f : files) {
        const std::string line = f.first + "\n" + contentHashOfFile(f.second) + "\n";
        sha.update(line.data(), line.size());
    }
    return sha.finishHex();
}

void appendLauncherLog(const fs::path& root, const std::string& line) {
    std::error_code ec;
    fs::create_directories(root / "data" / "logs", ec);
    std::ofstream f(root / "data" / "logs" / "launcher.log", std::ios::binary | std::ios::app);
    f << isoFromStamp(nowStamp() + "-") << " " << line << "\n";
}

bool needsCompaction(const fs::path& root) {
    for (const auto& e : listBackups(root))
        if (isOwnBackup(root, e.dir) && !imageNames(e.dir / "saves").empty()) return true;
    return false;
}

namespace {

// One copy: compress each image, read it back, and only then delete the full one. Returns false if any image was left as it was.
bool compactOne(const fs::path& dir, const BackupOptions& o, CopyProgress* p, uint64_t& freed) {
    BackupMeta m = readMeta(dir);
    if (m.contentHash.empty()) m.contentHash = backupContentHash(dir, o);   // a copy has the same layout as an install
    bool all = true;
    for (const std::string& n : imageNames(dir / "saves")) {
        const fs::path img = dir / "saves" / n, packed = dir / "saves" / (n + ".zlib");
        const uint64_t before = allocatedBytes(img);
        std::string err;
        const std::string want = contentHashOfFile(img);
        if (want.empty() || !packImage(img, packed, p, err) || contentHashOfPacked(packed) != want) { all = false; continue; }
        std::error_code ec;
        if (!fs::remove(img, ec)) { all = false; continue; }
        for (const char* rest : {".zlib.importing", ".zlib.importing.failed"}) fs::remove(dir / "saves" / (n + rest), ec);   // from an interrupted run
        const uint64_t after = fileBytes(packed);
        if (before > after) freed += before - after;
        if (p && p->cancel) return false;
    }
    m.bytes = dirBytes(dir);
    writeMeta(dir, m);
    return all;
}

}  // namespace

CompactResult compactBackups(const fs::path& root, const BackupOptions& o, CopyProgress* p, uint64_t tightBytes) {
    CompactResult r;
    if (!needsCompaction(root)) return r;
    std::error_code ec;
    const auto sp = fs::space(root, ec);
    if (!ec && sp.available < tightBytes) {
        std::vector<BackupEntry> own;   // newest first
        for (const auto& e : listBackups(root))
            if (isOwnBackup(root, e.dir)) own.push_back(e);
        for (size_t i = 1; i < own.size(); ++i) {
            uint64_t held = 0;
            std::error_code e2;
            for (fs::recursive_directory_iterator it(own[i].dir, e2), end; !e2 && it != end; it.increment(e2))
                if (it->is_regular_file(e2)) held += allocatedBytes(it->path());
            if (removeOwnBackup(root, own[i].dir.filename().string())) { ++r.removed; r.freed += held; }
        }
    }
    std::vector<fs::path> todo;
    uint64_t total = 0;
    for (const auto& e : listBackups(root))
        if (isOwnBackup(root, e.dir) && !imageNames(e.dir / "saves").empty()) {
            todo.push_back(e.dir);
            for (const std::string& n : imageNames(e.dir / "saves")) total += fileBytes(e.dir / "saves" / n);
        }
    if (p) { p->done = 0; p->total = total ? total : 1; }
    for (const fs::path& d : todo) {
        if (p && p->cancel) break;
        if (compactOne(d, o, p, r.freed)) ++r.converted; else ++r.failed;
    }
    char b[200], gone[80] = "";
    if (r.removed) std::snprintf(gone, sizeof gone, ", %d older removed (drive nearly full)", r.removed);
    std::snprintf(b, sizeof b, "save backups: %d compressed, %d left as they were%s, %.2f GB freed",
                  r.converted, r.failed, gone, double(r.freed) / 1073741824.0);
    appendLauncherLog(root, b);
    return r;
}

BackupResult createBackup(const fs::path& root, const std::string& reason, const std::string& gameVersion, const BackupOptions& o, CopyProgress* p) {
    BackupResult r;
    std::error_code ec;
    const uint64_t need = backupBytes(root, o);
    const auto sp = fs::space(root, ec);
    if (!ec && sp.available < need + (64ull << 20)) {
        char b[200];
        std::snprintf(b, sizeof b, "There is not enough free space for a backup: it needs about %.1f GB.", double(need) / 1073741824.0);
        r.error = b;
        return r;
    }
    const std::string hash = backupContentHash(root, o);
    if (reason == "session" || reason == "update") {   // automatic copies only: a manual one is always made
        for (const auto& e : listBackups(root)) {
            if (!isOwnBackup(root, e.dir)) continue;
            if (e.meta.contentHash == hash) { r.ok = true; r.skipped = true; r.id = e.meta.id; return r; }
            break;   // only the newest counts
        }
    }
    uint64_t readBytes = need;
    for (const std::string& n : imageNames(root / "saves")) readBytes += fileBytes(root / "saves" / n) - estimatedBytes(root / "saves" / n);
    if (p) { p->total = readBytes; p->done = 0; }
    std::string id = nowStamp() + "-" + safeReason(reason);
    for (int n = 2; fs::exists(backupsDir(root) / id, ec); ++n) id = nowStamp() + "-" + safeReason(reason) + "-" + std::to_string(n);
    const fs::path dir = backupsDir(root) / id;
    fs::create_directories(dir, ec);
    if (ec) { r.error = "Could not create the backup folder."; return r; }
    std::string err;
    bool ok = true;
    BackupMeta m;
    m.id = id;
    m.reason = reason;
    m.gameVersion = gameVersion;
    m.launcherVersion = o.launcherVersion;
    m.contentHash = hash;
    // saves (everything except the game's own rebuildable Cache folders)
    const fs::path savesSrc = root / "saves";
    if (fs::is_directory(savesSrc, ec)) {
        std::set<std::string> skip = cacheNames(savesSrc);
        for (const std::string& n : imageNames(savesSrc)) skip.insert(n);
        ok = copyTree(savesSrc, dir / "saves", skip, p, err);
        for (const std::string& n : imageNames(savesSrc)) {
            if (!ok) break;
            ok = packImage(savesSrc / n, dir / "saves" / (n + ".zlib"), p, err);
        }
        if (ok) m.items.push_back("saves");
    }
    for (const Item& it : dataItems(root, o)) {
        if (!ok) break;
        const fs::path from = root / "data" / it.rel;
        if (!fs::exists(from, ec)) continue;
        ok = copyItem(from, dir / "data" / it.rel, it, false, p, err);
        if (ok) m.items.push_back("data/" + it.rel);
    }
    if (!ok) {
        r.cancelled = p && p->cancel;
        r.error = r.cancelled ? "The backup was cancelled." : (err.empty() ? "The backup did not finish." : err);
        // the unfinished copy was made by this call (no backup.json yet): it is cleared away so a failed backup leaves nothing behind
        if (fs::equivalent(dir.parent_path(), backupsDir(root), ec) && !fs::exists(dir / "backup.json", ec)) fs::remove_all(dir, ec);
        return r;
    }
    m.bytes = dirBytes(dir);
    {
        const std::time_t t = std::time(nullptr);
        char b[32];
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", &tm);
        m.created = b;
    }
    writeMeta(dir, m);
    r.ok = true;
    r.id = id;
    r.bytes = m.bytes;
    r.pruned = pruneBackups(root, o.keep);
    return r;
}

RestoreResult restoreBackup(const fs::path& root, const std::string& id, const std::string& gameVersion, const BackupOptions& o, CopyProgress* p) {
    RestoreResult r;
    std::error_code ec;
    const fs::path src = backupsDir(root) / id;
    if (!fs::is_directory(src, ec)) { r.error = "That backup could not be found."; return r; }
    // 1. the safety copy: the live saves are moved in (instant, no extra disk), the small files are copied
    std::string safetyId = nowStamp() + "-before-restore";
    for (int n = 2; fs::exists(backupsDir(root) / safetyId, ec); ++n) safetyId = nowStamp() + "-before-restore-" + std::to_string(n);
    const fs::path safety = backupsDir(root) / safetyId;
    fs::create_directories(safety, ec);
    BackupMeta sm;
    sm.id = safetyId;
    sm.reason = "before restore";
    sm.gameVersion = gameVersion;
    sm.launcherVersion = o.launcherVersion;
    sm.created = isoFromStamp(safetyId);
    const fs::path live = root / "saves";
    if (fs::is_directory(live, ec)) {
        fs::rename(live, safety / "saves", ec);
        if (ec) { r.error = "Your current saves could not be set aside (is the game still running?). Close it and try again. Nothing was changed."; return r; }
        sm.items.push_back("saves");
    }
    for (const Item& it : dataItems(root, o)) {
        const fs::path from = root / "data" / it.rel;
        if (!fs::exists(from, ec)) continue;
        std::string err;
        if (!copyItem(from, safety / "data" / it.rel, it, false, nullptr, err)) { r.error = err; return r; }
        sm.items.push_back("data/" + it.rel);
    }
    sm.bytes = dirBytes(safety);
    writeMeta(safety, sm);
    r.safetyId = safetyId;
    // 2. put the chosen copy back
    if (p) { p->done = 0; p->total = dirBytes(src); }
    std::string err;
    bool ok = true;
    if (fs::is_directory(src / "saves", ec)) {
        fs::create_directories(live, ec);
        std::vector<std::string> packed;
        std::set<std::string> skip;
        for (fs::directory_iterator it(src / "saves", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            if (n.rfind("Partition", 0) == 0 && n.find(".importing") != std::string::npos) { skip.insert(n); continue; }   // never restored
            if (n.size() > 5 && n.compare(n.size() - 5, 5, ".zlib") == 0 && isDiskImage(n.substr(0, n.size() - 5))) { packed.push_back(n); skip.insert(n); }
        }
        ok = copyTree(src / "saves", live, skip, p, err);
        for (const std::string& n : packed) {
            if (!ok) break;
            ok = unpackImage(src / "saves" / n, live / n.substr(0, n.size() - 5), p, err);
        }
    }
    const BackupMeta bm = readMeta(src);
    for (const std::string& item : bm.items) {
        if (!ok) break;
        if (item.rfind("data/", 0) != 0) continue;
        const std::string rel = item.substr(5);
        const fs::path from = src / "data" / rel, to = root / "data" / rel;
        std::error_code e2;
        if (fs::is_directory(from, e2)) {
            // folders: the chosen copy's files replace the current ones of the same name (the current ones are in the safety copy)
            for (fs::recursive_directory_iterator it(from, ec), end; ok && !ec && it != end; it.increment(ec)) {
                if (!it->is_regular_file(e2)) continue;
                ok = copyFileChunked(it->path(), to / fs::relative(it->path(), from), true, p, err);
            }
        } else if (fs::is_regular_file(from, e2)) {
            ok = copyFileChunked(from, to, true, p, err);
        }
    }
    if (!ok) {
        r.cancelled = p && p->cancel;
        r.error = r.cancelled ? "The restore was cancelled. Your previous files are in the backup \"" + safetyId + "\"." : (err.empty() ? "The restore did not finish." : err + " Your previous files are in the backup \"" + safetyId + "\".");
        return r;
    }
    r.ok = true;
    if (isOwnBackup(root, safety)) { uint64_t freed = 0; compactOne(safety, o, nullptr, freed); }   // the moved-aside images, compressed
    return r;
}

std::string describeBackup(const BackupMeta& m) {
    std::string why = m.reason;
    if (why == "update") why = "Before an update";
    else if (why == "session") why = "After a play session";
    else if (why == "before restore") why = "Before a restore";
    else if (why.empty() || why == "manual") why = "Manual copy";
    std::string s = why;
    if (!m.gameVersion.empty()) s += " · game " + m.gameVersion;
    s += " · " + (m.created.empty() ? isoFromStamp(m.id) : m.created);
    char b[40];
    if (m.bytes >= (100ull << 20)) std::snprintf(b, sizeof b, " · %.1f GB", double(m.bytes) / 1073741824.0);
    else std::snprintf(b, sizeof b, " · %.0f MB", double(m.bytes) / 1048576.0);
    return s + b;
}
