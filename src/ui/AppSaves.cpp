// The Saves tab: the list of backup copies (date, game version, size), BACK UP NOW, RESTORE (undoable), DELETE COPY, and the
// automatic backups (before an update, after a play session). The copying itself is core/save_backup.* (saves, settings, mod switches
// and the player's own mods; never the game files; the newest N copies are kept, older ones are deleted).
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>

#include "ui/App.h"

#ifndef LAUNCHER_VERSION
#define LAUNCHER_VERSION "dev"
#endif

namespace fs = std::filesystem;

namespace {

std::string sizeText(uint64_t bytes) {
    char b[48];
    const double gb = double(bytes) / 1073741824.0;
    if (gb >= 0.1) std::snprintf(b, sizeof b, "%.1f GB", gb);
    else std::snprintf(b, sizeof b, "%.0f MB", double(bytes) / 1048576.0);
    return b;
}

// A cheap fingerprint of the saves (sizes and times of every file outside the game's Cache folders): "nothing changed" = no new copy.
std::string savesSignature(const fs::path& saves) {
    uint64_t h = 1469598103934665603ull;
    auto mixIn = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    std::error_code ec;
    if (!fs::is_directory(saves, ec)) return "";
    for (fs::directory_iterator top(saves, ec), end; !ec && top != end; top.increment(ec)) {
        const std::string name = top->path().filename().string();
        if (name == "Cache" || name.rfind("Cache.", 0) == 0) continue;
        std::error_code e2;
        if (top->is_regular_file(e2)) {
            mixIn(top->file_size(e2));
            mixIn(uint64_t(top->last_write_time(e2).time_since_epoch().count()));
            continue;
        }
        for (fs::recursive_directory_iterator it(top->path(), ec), e3; !ec && it != e3; it.increment(ec)) {
            std::error_code e4;
            if (!it->is_regular_file(e4)) continue;
            mixIn(it->file_size(e4));
            mixIn(uint64_t(it->last_write_time(e4).time_since_epoch().count()));
        }
    }
    char b[24];
    std::snprintf(b, sizeof b, "%016llx", static_cast<unsigned long long>(h));
    return b;
}

}  // namespace

bool App::backupsSupported() const {
    std::error_code ec;
    // the backup layout is <install>\data and <install>\saves: only a portable install has it (the download is portable)
    return fs::equivalent(paths_.dataDir, paths_.exeDir / "data", ec) && !ec;
}

BackupOptions App::backupOptions() const {
    BackupOptions o;
    o.keep = state_.backupKeep;
    o.launcherVersion = LAUNCHER_VERSION;
    std::error_code ec;
    for (fs::directory_iterator it(paths_.exeDir / "bundled_mods", ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_directory(e2)) o.bundledModIds.insert(it->path().filename().string());   // the mods the download itself ships
    }
    return o;
}

std::string App::renderSaves() {
    std::string h;
    if (!backupsSupported()) {
        return "<div class=\"card\"><div class=\"card-title\">SAVES</div><p class=\"secondary\">Backups need the portable download (saves and settings next to the "
               "launcher). This copy keeps its data somewhere else, so the launcher does not back it up.</p></div>";
    }
    const fs::path root = paths_.exeDir;
    const BackupOptions o = backupOptions();
    h += "<p class=\"secondary\">A copy of your saves, settings, mod switches and your own mods is kept before every update and after every play session. "
         "Your game files are never copied. Pick a copy to put it back: your current files are kept as a copy first, so a restore can be undone.</p>";
    h += "<div class=\"card\"><div class=\"card-title\">BACKUPS</div>";
    if (backupBusy_) {
        h += "<div class=\"muted\" id=\"backup-text\">" + esc(backupJobText()) + "</div><div class=\"progress\" id=\"backup-bar\"></div>";
        h += "<div class=\"row\"><button class=\"nav ghost\" data-action=\"saves-cancel\" data-key=\"saves-cancel\"><span class=\"marker\"/>CANCEL</button></div>";
    } else {
        h += "<div class=\"secondary\">A new copy needs about " + esc(sizeText(backupBytes(root, o))) + ". Keeping the newest " + std::to_string(state_.backupKeep) +
             " (change it under Settings, Launcher).</div>";
        h += "<div class=\"row\"><button class=\"nav\" data-action=\"saves-now\" data-key=\"saves-now\"><span class=\"marker\"/>BACK UP NOW</button>"
             "<button class=\"nav ghost\" data-action=\"saves-open\" data-key=\"saves-open\"><span class=\"marker\"/>OPEN BACKUPS FOLDER</button>";
        if (!lastSafetyId_.empty())
            h += "<button class=\"nav\" data-action=\"saves-restore\" data-arg=\"" + esc(lastSafetyId_) + "\" data-key=\"saves-undo\"><span class=\"marker\"/>UNDO LAST RESTORE</button>";
        h += "</div>";
    }
    if (!backupNote_.empty()) h += "<div class=\"note\">" + esc(backupNote_) + "</div>";
    h += "</div>";
    const auto list = listBackups(root);
    int shown = 0;
    for (const auto& e : list) {
        if (!isOwnBackup(root, e.dir)) continue;
        ++shown;
        h += "<div class=\"card modcard\"><div class=\"setlabel\"><div class=\"lbl\">" + esc(describeBackup(e.meta)) + "</div>"
             "<div class=\"muted small\">" + esc(e.meta.items.size() ? std::to_string(e.meta.items.size()) + " parts" : std::string("copy")) + "</div></div>"
             "<div class=\"row\"><button class=\"nav\" data-action=\"saves-restore\" data-arg=\"" + esc(e.meta.id) + "\" data-key=\"restore-" + esc(e.meta.id) +
             "\"><span class=\"marker\"/>RESTORE</button><button class=\"nav ghost\" data-action=\"saves-delete\" data-arg=\"" + esc(e.meta.id) + "\" data-key=\"delete-" +
             esc(e.meta.id) + "\"><span class=\"marker\"/>DELETE COPY</button></div></div>";
    }
    if (!shown) h += "<p class=\"muted\">No copies yet. Press BACK UP NOW, or play once.</p>";
    return h;
}

std::string App::backupJobText() const {
    char b[120];
    std::snprintf(b, sizeof b, "%s... %.2f of %.2f GB", backupJobKind_ == "restore" ? "Restoring" : backupJobKind_ == "compact" ? "Shrinking old copies" : "Backing up",
                  double(backupProg_.done.load()) / 1073741824.0, double(backupProg_.total.load()) / 1073741824.0);
    return b;
}

void App::startBackupJob(const std::string& kind, const std::string& arg, bool quiet) {
    if (backupBusy_ || !backupsSupported()) return;
    if (game_.running()) { backupNote_ = "Close the game first."; if (!quiet) render(); return; }
    backupBusy_ = true;
    backupDone_ = false;
    backupJobKind_ = kind;
    backupQuiet_ = quiet;
    backupProg_.cancel = false;
    backupProg_.done = 0;
    backupProg_.total = 1;
    backupNote_.clear();
    const fs::path root = paths_.exeDir;
    const BackupOptions o = backupOptions();
    const std::string gv = model_.gameVersion;
    if (!quiet) toast(kind == "restore" ? "Restoring your copy..." : "Backing up your saves...", "ok");
    backupThread_ = std::thread([this, kind, arg, root, o, gv] {
        if (kind == "restore") {
            const RestoreResult r = restoreBackup(root, arg, gv, o, &backupProg_);
            backupResult_ = {};
            backupResult_.ok = r.ok;
            backupResult_.cancelled = r.cancelled;
            backupResult_.error = r.error;
            backupResult_.id = r.safetyId;
        } else if (kind == "compact") {   // copies from 0.4.4 - 0.4.5, stored in full; then the usual copy after an update
            compacted_ = compactBackups(root, o, &backupProg_);
            backupResult_ = {};
            backupResult_.ok = true;
            backupResult_.skipped = true;
            if (arg == "update" && !backupProg_.cancel) { backupProg_.done = 0; backupResult_ = createBackup(root, arg, gv, o, &backupProg_); }
        } else {
            backupResult_ = createBackup(root, arg.empty() ? "manual" : arg, gv, o, &backupProg_);
        }
        backupDone_ = true;
    });
    if (screen_ == Screen::Main && tab_ == Tab::Saves) render();
}

void App::pollBackup() {
    if (!backupBusy_) return;
    if (!backupDone_) {
        const uint64_t total = std::max<uint64_t>(backupProg_.total, 1), done = backupProg_.done;
        const std::string t = backupProg_.cancel ? std::string("Cancelling...") : backupJobText();
        if (t != lastBarText_) {
            lastBarText_ = t;
            if (auto* e = doc_->GetElementById("backup-text")) e->SetInnerRML(esc(t));
            if (auto* b = doc_->GetElementById("backup-bar")) {
                char g[160];
                const double pct = 100.0 * double(done) / double(total);
                std::snprintf(g, sizeof g, "linear-gradient(to right, #FFD43B %.1f%%, #00000000 %.1f%%)", pct, pct);
                b->SetProperty("decorator", g);
            }
        }
        return;
    }
    backupThread_.join();
    backupBusy_ = false;
    lastBarText_.clear();
    const BackupResult& r = backupResult_;
    if (backupJobKind_ == "restore") {
        if (r.ok) {
            lastSafetyId_ = r.id;
            model_.reloadUserData();   // the restored settings, mod switches and state are read like at a start
            backupNote_ = "Restored. Your previous files were kept as a copy (\"Before a restore\"); UNDO LAST RESTORE puts them back.";
            toast("Restored", "ok");
        } else {
            backupNote_ = r.error;
            toast("Restore did not finish", "warn");
        }
        render();
        return;
    }
    if (backupJobKind_ == "compact" && compacted_.freed) toast("Old save backups shrunk: " + sizeText(compacted_.freed) + " freed", "ok");
    if (r.ok && r.skipped) {
        state_.lastBackupSig = savesSignature(paths_.exeDir / "saves");
        saveState();
        if (compacted_.freed) backupNote_ = "Older copies were compressed: " + sizeText(compacted_.freed) + " freed.";
    } else if (r.ok) {
        state_.lastBackupSig = savesSignature(paths_.exeDir / "saves");
        saveState();
        if (!backupQuiet_) toast("Saves backed up", "ok");
        backupNote_ = "Backed up (" + sizeText(r.bytes) + ")" + (r.pruned ? "; " + std::to_string(r.pruned) + " older " + (r.pruned == 1 ? "copy was" : "copies were") + " deleted to keep " + std::to_string(state_.backupKeep) + "." : ".");
    } else {
        backupNote_ = r.error;
        if (!backupQuiet_ || !r.cancelled) toast("Backup did not finish", "warn");
    }
    if (screen_ == Screen::Main) render();
}

bool App::savesAct(const std::string& action, const std::string& arg) {
    if (action.rfind("saves-", 0) != 0) return false;
    if (action == "saves-now") {
        startBackupJob("backup", "manual", false);
    } else if (action == "saves-cancel") {
        backupProg_.cancel = true;
    } else if (action == "saves-open") {
        std::error_code ec;
        const fs::path d = backupsDir(paths_.exeDir);
        fs::create_directories(d, ec);
        std::string url = pathToUtf8(fs::absolute(d));
        std::replace(url.begin(), url.end(), '\\', '/');
        SDL_OpenURL(("file:///" + url).c_str());
    } else if (action == "saves-restore") {
        if (game_.running()) { backupNote_ = "Close the game first."; render(); return true; }
        const auto list = listBackups(paths_.exeDir);
        std::string what = arg;
        for (const auto& e : list)
            if (e.meta.id == arg) what = describeBackup(e.meta);
        showModalEx("Put this copy back?", "Your current saves, settings and mod switches are kept as a copy first (\"Before a restore\"), so you can undo this. "
                    "Nothing is uploaded.", what, "", {{"RESTORE", "saves-restore-go", arg}, {"CANCEL", "modal-ok", ""}});
    } else if (action == "saves-restore-go") {
        closeModal();
        startBackupJob("restore", arg, false);
    } else if (action == "saves-delete") {
        showModalEx("Delete this copy?", "This removes this backup copy from your disk. Your saves and your other copies are not touched.", arg, "",
                    {{"DELETE COPY", "saves-delete-go", arg}, {"CANCEL", "modal-ok", ""}});
    } else if (action == "saves-delete-go") {
        closeModal();
        if (!removeOwnBackup(paths_.exeDir, arg)) backupNote_ = "That copy could not be deleted.";
        else backupNote_ = "Copy deleted.";
        if (arg == lastSafetyId_) lastSafetyId_.clear();
        render();
    } else {
        return false;
    }
    return true;
}

// At start: a different launcher version than last time means an update happened: back up right away (the newest files are the
// ones worth protecting). The first start ever (no remembered version) only remembers the version.
void App::autoBackupAtStart() {
    const bool changed = state_.lastRunVersion != LAUNCHER_VERSION;
    const bool had = !state_.lastRunVersion.empty();
    if (changed) { state_.lastRunVersion = LAUNCHER_VERSION; saveState(); }
    const bool update = changed && had && state_.autoBackup && backupsSupported() && !savesSignature(paths_.exeDir / "saves").empty();
    if (backupsSupported() && needsCompaction(paths_.exeDir)) startBackupJob("compact", update ? "update" : "", true);
    else if (update) startBackupJob("backup", "update", true);
}

// After a play session: a new copy, but only if the saves changed since the last automatic copy.
void App::autoBackupAfterSession() {
    if (!state_.autoBackup || !backupsSupported() || backupBusy_) return;
    const std::string sig = savesSignature(paths_.exeDir / "saves");
    if (sig.empty() || sig == state_.lastBackupSig) return;
    startBackupJob("backup", "session", true);
}
