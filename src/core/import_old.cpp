#include "core/import_old.h"

#include "core/fs_copy.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>

namespace fs = std::filesystem;

namespace {

bool nonEmptyDir(const fs::path& d) {
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return false;
    return fs::directory_iterator(d, ec) != fs::directory_iterator();
}

bool sameFolder(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::equivalent(a, b, ec)) return true;
    return false;
}

// A file the import replaces: the new install's own copy is moved to data\_before_import first.
bool replaceFile(const fs::path& from, const fs::path& to, const fs::path& backupDir, ImportProgress* p, std::string& err) {
    std::error_code ec;
    if (!fs::is_regular_file(from, ec)) return true;
    if (fs::exists(to, ec)) {
        fs::create_directories(backupDir, ec);
        fs::path b = backupDir / to.filename();
        for (int i = 1; fs::exists(b, ec); ++i) b = backupDir / (to.filename().string() + "." + std::to_string(i));
        fs::rename(to, b, ec);
        if (ec) { err = "Could not set aside the current " + to.filename().string() + "."; return false; }
    }
    return copyFileChunked(from, to, false, p, err);
}

// The saves folder with the sparse disk images counted as what they take, not as their length.
uint64_t savesNeed(const fs::path& d) {
    uint64_t n = 0;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(d, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_regular_file(e2)) n += estimatedBytes(it->path());
    }
    return n;
}

}  // namespace

bool looksLikeOldInstall(const fs::path& dir) {
    std::error_code ec;
    if (!fs::is_regular_file(dir / "launcher.exe", ec) && !fs::is_regular_file(dir / "launcher", ec)) return false;
    return nonEmptyDir(dir / "saves") || fs::is_regular_file(dir / "data" / "launcher_state.json", ec) || nonEmptyDir(dir / "data" / "mods");
}

OldInstall describeOldInstall(const fs::path& dir) {
    OldInstall o;
    o.root = dir;
    o.label = dir.filename().string();
    o.savesBytes = savesNeed(dir / "saves");
    std::error_code ec;
    o.hasSettings = nonEmptyDir(dir / "data" / "game_settings");
    if (fs::is_directory(dir / "data" / "mods", ec)) {
        for (fs::directory_iterator it(dir / "data" / "mods", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string n = it->path().filename().string();
            std::error_code e2;
            if (!n.empty() && n[0] != '_' && it->is_directory(e2)) ++o.modCount;
        }
    }
    return o;
}

std::vector<OldInstall> findOldInstalls(const fs::path& exeDirIn) {
    fs::path exeDir = exeDirIn;
    if (!exeDir.has_filename()) exeDir = exeDir.parent_path();   // SDL_GetBasePath ends with a separator
    std::vector<OldInstall> out;
    std::set<std::string> seen;
    std::error_code ec;
    auto consider = [&](const fs::path& d) {
        std::error_code e;
        if (sameFolder(d, exeDir)) return;
        const std::string key = fs::weakly_canonical(d, e).string();
        if (seen.count(key)) return;
        if (!looksLikeOldInstall(d)) return;
        seen.insert(key);
        out.push_back(describeOldInstall(d));
    };
    const fs::path parent = exeDir.parent_path();
    auto scan = [&](const fs::path& dir) {
        std::error_code e;
        for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, e), end; !e && it != end; it.increment(e)) {
            std::error_code e2;
            if (it->is_directory(e2)) consider(it->path());
        }
    };
    if (!parent.empty()) {
        scan(parent);
        // one level further: ...\Downloads\ReplayRevival-STE-v0.4.3-alpha-win64\ReplayRevival-STE-v0.4.3-alpha\ (unzipped with an extra folder)
        std::error_code e;
        for (fs::directory_iterator it(parent, fs::directory_options::skip_permission_denied, e), end; !e && it != end; it.increment(e)) {
            std::error_code e2;
            if (it->is_directory(e2) && it->path().filename().string().rfind("ReplayRevival", 0) == 0 && !looksLikeOldInstall(it->path())) scan(it->path());
        }
    }
    std::sort(out.begin(), out.end(), [](const OldInstall& a, const OldInstall& b) { return a.label > b.label; });
    return out;
}

uint64_t importBytes(const fs::path& old, const fs::path& now) {
    uint64_t n = 0;
    if (!nonEmptyDir(now / "saves")) n += savesNeed(old / "saves");
    n += fileBytes(old / "data" / "launcher_state.json") + fileBytes(old / "data" / "input_mapping.json");
    n += dirBytes(old / "data" / "game_settings") + dirBytes(old / "texturepacks");
    std::error_code ec;
    if (fs::is_directory(old / "data" / "mods", ec)) {
        for (fs::directory_iterator it(old / "data" / "mods", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            std::error_code e2;
            if (name.empty() || name[0] == '_') continue;
            if (it->is_directory(e2)) n += dirBytes(it->path()); else n += fileBytes(it->path());
        }
    }
    return n;
}

ImportResult importFromOld(const fs::path& old, const fs::path& now, ImportProgress* p) {
    ImportResult r;
    if (sameFolder(old, now)) { r.error = "That is the folder you are running right now. Choose the folder of your older version."; return r; }
    if (!looksLikeOldInstall(old)) { r.error = "That folder does not look like an older Replay Revival install (it has no launcher program with saves or settings next to it)."; return r; }
    const uint64_t need = importBytes(old, now);
    std::error_code ec;
    const auto sp = fs::space(now, ec);
    if (!ec && sp.available < need + (64ull << 20)) {
        char b[160];
        std::snprintf(b, sizeof b, "There is not enough free space here: about %.1f GB are needed.", double(need) / 1073741824.0);
        r.error = b;
        return r;
    }
    if (p) { p->total = need; p->done = 0; }
    std::string err;
    const fs::path backup = now / "data" / "_before_import" / "replaced";
    const bool freshSaves = !nonEmptyDir(now / "saves");

    // 1. settings and the remembered game
    const fs::path od = old / "data", nd = now / "data";
    fs::create_directories(nd, ec);
    bool ok = replaceFile(od / "launcher_state.json", nd / "launcher_state.json", backup, p, err) &&
              replaceFile(od / "input_mapping.json", nd / "input_mapping.json", backup, p, err);
    if (ok && fs::is_directory(od / "game_settings", ec)) {
        for (fs::directory_iterator it(od / "game_settings", ec), end; ok && !ec && it != end; it.increment(ec)) {
            std::error_code e2;
            if (it->is_regular_file(e2)) ok = replaceFile(it->path(), nd / "game_settings" / it->path().filename(), backup / "game_settings", p, err);
        }
        r.settingsCopied = ok;
    }
    // 2. mods: order.json replaces, the player's own mods are added, shipped ones keep the new copy
    if (ok && fs::is_directory(od / "mods", ec)) {
        ok = replaceFile(od / "mods" / "order.json", nd / "mods" / "order.json", backup / "mods", p, err);
        for (fs::directory_iterator it(od / "mods", ec), end; ok && !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            std::error_code e2;
            if (name.empty() || name[0] == '_' || !it->is_directory(e2)) continue;
            if (fs::exists(nd / "mods" / name, e2)) continue;   // the new version ships (or already has) this one
            int files = 0;
            ok = copyTree(it->path(), nd / "mods" / name, {}, p, err, &files);
            if (ok && files > 0) ++r.modsCopied;
        }
    }
    // 3. texture packs the new install does not have
    if (ok) ok = copyTree(old / "texturepacks", now / "texturepacks", {}, p, err);
    // 4. saves (last: the biggest part), only into an empty saves folder
    if (ok) {
        if (freshSaves) {
            if (nonEmptyDir(old / "saves")) {
                ok = copyTree(old / "saves", now / "saves", {}, p, err);
                r.savesCopied = ok;
            }
        } else if (nonEmptyDir(old / "saves")) {
            r.savesSkipped = true;
        }
    }
    r.bytes = p ? p->done.load() : 0;
    if (!ok) {
        r.cancelled = p && p->cancel;
        r.error = r.cancelled ? "Cancelled. What was copied so far is kept; your old version is untouched." : (err.empty() ? "The copy did not finish." : err);
        return r;
    }
    r.ok = true;
    std::string s = "Brought over from " + old.filename().string() + ": ";
    std::vector<std::string> parts;
    if (r.savesCopied) parts.push_back("your saves");
    if (r.settingsCopied) parts.push_back("your settings");
    if (r.modsCopied > 0) parts.push_back(std::to_string(r.modsCopied) + (r.modsCopied == 1 ? " mod" : " mods"));
    parts.push_back("your on/off choices and the remembered game");
    for (size_t i = 0; i < parts.size(); ++i) s += (i ? (i + 1 == parts.size() ? " and " : ", ") : "") + parts[i];
    s += ".";
    if (r.savesSkipped) s += " This install already has its own saves, so the old saves were not copied (they are still in the old folder).";
    s += " Your old folder was not changed.";
    r.summary = s;
    return r;
}
